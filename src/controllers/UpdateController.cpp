#include "UpdateController.h"

#include "Logging.h"
#include "UpdateCheck.h"
#include "UpdateDownload.h"
#include "UpdateNetwork.h"

#include <QSettings>

#include <utility>

namespace fourclip {

namespace {

const QString AutoCheckKey = QStringLiteral("updates/autoCheck");
const QString LastCheckedKey = QStringLiteral("updates/lastChecked");
const QString SkippedKey = QStringLiteral("updates/skippedVersion");

using Block = UpdateInstaller::Block;
using InstallBlock = UpdateController::InstallBlock;
static_assert(int(Block::None) == int(InstallBlock::None) && int(Block::ReadOnlyLocation) == int(InstallBlock::ReadOnlyLocation)
              && int(Block::NoPermission) == int(InstallBlock::NoPermission)
              && int(Block::NotPackaged) == int(InstallBlock::NotPackaged));

} // namespace

UpdateController::UpdateController(Dependencies dependencies, QObject *parent)
    : QObject(parent)
    , m_settings(dependencies.settings)
    , m_network(std::move(dependencies.network))
    , m_installer(std::move(dependencies.installer))
    , m_config(std::move(dependencies.config))
    , m_downloadFolder(std::move(dependencies.downloadFolder))
    , m_now(std::move(dependencies.now))
{
    Q_ASSERT(m_settings && m_network && m_installer);
    m_autoCheck = m_settings->value(AutoCheckKey, true).toBool();
    m_lastChecked = m_settings->value(LastCheckedKey).toDateTime();
    m_skipped = m_settings->value(SkippedKey).toString();
    if (!m_config.isUsable()) {
        m_state = State::Unavailable;
        return;
    }
    UpdateDownload::clearFolder(m_downloadFolder);
    connect(&m_schedule, &QTimer::timeout, this, &UpdateController::runScheduledCheck);
    QTimer::singleShot(StartupDelayMs, this, [this] {
        runScheduledCheck();
        m_schedule.start(ScheduleTickMs);
    });
}

UpdateController::~UpdateController()
{
    delete m_download; // antes da rede (m_network), que os pedidos deles usam
    delete m_check;
}

UpdateController::InstallBlock UpdateController::installBlock() const
{
    return static_cast<InstallBlock>(m_installer->block());
}

bool UpdateController::announce() const
{
    if (m_state == State::Downloading || m_state == State::Ready)
        return true;
    return m_state == State::Available && (m_origin == Origin::Manual || availableVersion() != m_skipped);
}

bool UpdateController::canDownload() const
{
    return m_state == State::Available && !m_onAir && installBlock() == InstallBlock::None;
}

bool UpdateController::canInstall() const
{
    return m_state == State::Ready && !m_onAir && installBlock() == InstallBlock::None;
}

void UpdateController::setAutoCheck(bool on)
{
    if (m_autoCheck == on)
        return;
    m_autoCheck = on;
    m_settings->setValue(AutoCheckKey, on);
    emit autoCheckChanged();
}

void UpdateController::checkNow()
{
    check(Origin::Manual);
}

bool UpdateController::download()
{
    if (!canDownload())
        return false;
    m_received = 0;
    m_interruptedByLive = false;
    m_download = new UpdateDownload(*m_network, m_release.package, m_downloadFolder, this);
    connect(m_download, &UpdateDownload::progress, this, [this](qint64 received) {
        m_received = received;
        emit progressChanged();
    });
    connect(m_download, &UpdateDownload::finished, this,
            [this](UpdateDownload::Outcome outcome) { finishDownload(int(outcome)); });
    m_download->start();
    setState(State::Downloading, Problem::None);
    emit progressChanged();
    return true;
}

void UpdateController::cancelDownload()
{
    if (m_state != State::Downloading)
        return;
    stopDownload();
    setState(State::Available, Problem::None);
}

void UpdateController::skipVersion()
{
    if (m_state != State::Available)
        return;
    m_skipped = availableVersion();
    m_settings->setValue(SkippedKey, m_skipped);
    m_origin = Origin::Automatic; // a partir daqui, só uma procura à mão mostra de novo
    emit changed();
}

bool UpdateController::installNow()
{
    if (!canInstall())
        return false;
    m_relaunch = true;
    emit quitRequested();
    return true;
}

void UpdateController::setOnAir(bool onAir)
{
    if (m_onAir == onAir)
        return;
    m_onAir = onAir;
    if (onAir && m_state == State::Downloading) {
        qCInfo(lcUpdates) << "Algo foi ao ar: download da atualização interrompido";
        stopDownload();
        m_interruptedByLive = true;
        m_state = State::Available;
    }
    emit changed();
}

void UpdateController::runScheduledCheck()
{
    const bool resting = m_state == State::Idle || m_state == State::UpToDate || m_state == State::Available;
    if (m_autoCheck && resting && isCheckDue())
        check(Origin::Automatic);
}

void UpdateController::applyOnQuit()
{
    if (m_state != State::Ready || m_onAir || installBlock() != InstallBlock::None)
        return;
    const auto after = m_relaunch ? UpdateInstaller::AfterInstall::Relaunch : UpdateInstaller::AfterInstall::StayClosed;
    if (!m_installer->start(m_packagePath, after))
        qCWarning(lcUpdates) << "O auxiliar de instalação não começou; o 4clip segue na versão" << currentVersion();
}

void UpdateController::check(Origin origin)
{
    const bool busy = m_state == State::Checking || m_state == State::Downloading || m_state == State::Ready;
    if (busy || m_state == State::Unavailable)
        return;
    m_origin = origin;
    m_check = new UpdateCheck(*m_network, m_config, this);
    connect(m_check, &UpdateCheck::finished, this,
            [this](UpdateCheck::Outcome outcome) { finishCheck(int(outcome)); });
    setState(State::Checking, m_problem);
    m_check->start();
}

void UpdateController::finishCheck(int outcome)
{
    const auto result = static_cast<UpdateCheck::Outcome>(outcome);
    const UpdateRelease release = m_check->release();
    m_check->deleteLater();
    switch (result) {
    case UpdateCheck::Outcome::Offline:
        return setState(restingState(), Problem::Offline);
    case UpdateCheck::Outcome::BadSignature:
        return setState(restingState(), Problem::BadSignature);
    case UpdateCheck::Outcome::BadFeed:
        return setState(restingState(), Problem::BadFeed);
    case UpdateCheck::Outcome::NoUpdate:
    case UpdateCheck::Outcome::Found:
        break;
    }
    m_lastChecked = now();
    m_settings->setValue(LastCheckedKey, m_lastChecked);
    m_release = result == UpdateCheck::Outcome::Found ? release : UpdateRelease {};
    setState(result == UpdateCheck::Outcome::Found ? State::Available : State::UpToDate, Problem::None);
}

void UpdateController::finishDownload(int outcome)
{
    const auto result = static_cast<UpdateDownload::Outcome>(outcome);
    m_packagePath = m_download->filePath();
    m_download->deleteLater();
    switch (result) {
    case UpdateDownload::Outcome::Ready:
        return setState(State::Ready, Problem::None);
    case UpdateDownload::Outcome::Offline:
        return setState(State::Available, Problem::Offline);
    case UpdateDownload::Outcome::Corrupt:
        break;
    }
    setState(State::Available, Problem::CorruptDownload);
}

void UpdateController::stopDownload()
{
    if (!m_download)
        return;
    m_download->cancel();
    m_download->deleteLater();
    m_received = 0;
    emit progressChanged();
}

void UpdateController::setState(State state, Problem problem)
{
    if (m_state == state && m_problem == problem)
        return;
    m_state = state;
    m_problem = problem;
    emit changed();
}

// Para onde volta uma procura que falhou: o que se sabia antes dela.
UpdateController::State UpdateController::restingState() const
{
    if (!m_release.version.isNull())
        return State::Available;
    return m_lastChecked.isValid() ? State::UpToDate : State::Idle;
}

bool UpdateController::isCheckDue() const
{
    return !m_lastChecked.isValid() || m_lastChecked.secsTo(now()) >= CheckIntervalSecs;
}

QDateTime UpdateController::now() const
{
    return m_now ? m_now() : QDateTime::currentDateTime();
}

} // namespace fourclip
