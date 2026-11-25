#pragma once

#include "UpdateConfig.h"
#include "UpdateInstaller.h"
#include "UpdateRelease.h"

#include <QDateTime>
#include <QObject>
#include <QPointer>
#include <QTimer>
#include <QtQml/qqmlregistration.h>

#include <functional>
#include <memory>

class QSettings;

namespace fourclip {

class UpdateCheck;
class UpdateDownload;
class UpdateNetwork;

// Atualização do próprio 4clip (App.updates; design/mockup/Updates.dc.html, docs/ATUALIZACOES.md).
// Procura uma vez por dia (se ligado) ou quando o operador pede; só avisa. Baixar e instalar é
// sempre pedido do operador e nunca com algo no ar: um download em andamento para quando uma
// transmissão, gravação ou saída começa, e a troca só acontece com o 4clip fechado.
class UpdateController : public QObject
{
    Q_OBJECT
    QML_ELEMENT
    QML_UNCREATABLE("Criado pelo App")

    Q_PROPERTY(State state READ state NOTIFY changed)
    // O último erro (some na próxima procura ou download que der certo).
    Q_PROPERTY(Problem problem READ problem NOTIFY changed)
    Q_PROPERTY(InstallBlock installBlock READ installBlock CONSTANT)
    Q_PROPERTY(QString currentVersion READ currentVersion CONSTANT)
    Q_PROPERTY(QString availableVersion READ availableVersion NOTIFY changed)
    Q_PROPERTY(QString notes READ notes NOTIFY changed)
    Q_PROPERTY(QDateTime publishedAt READ publishedAt NOTIFY changed)
    Q_PROPERTY(double packageSize READ packageSize NOTIFY changed) // bytes
    Q_PROPERTY(double received READ received NOTIFY progressChanged) // bytes
    // O botão discreto da barra superior: versão nova não pulada, baixando ou pronta.
    Q_PROPERTY(bool announce READ announce NOTIFY changed)
    Q_PROPERTY(bool onAir READ onAir NOTIFY changed)
    // O último download parou porque algo foi ao ar.
    Q_PROPERTY(bool interruptedByLive READ interruptedByLive NOTIFY changed)
    Q_PROPERTY(bool canDownload READ canDownload NOTIFY changed)
    Q_PROPERTY(bool canInstall READ canInstall NOTIFY changed)
    Q_PROPERTY(bool autoCheck READ autoCheck WRITE setAutoCheck NOTIFY autoCheckChanged)
    Q_PROPERTY(QDateTime lastChecked READ lastChecked NOTIFY changed)

public:
    enum class State {
        Unavailable, // sem chave embutida ou sem pacote deste sistema: só pelo site
        Idle,        // ainda não procurou
        Checking,
        UpToDate,
        Available,
        Downloading,
        Ready // baixada e conferida: instala ao reiniciar ou ao fechar
    };
    Q_ENUM(State)
    enum class Problem { None, Offline, BadSignature, BadFeed, CorruptDownload };
    Q_ENUM(Problem)
    // Os mesmos valores de UpdateInstaller::Block, para o QML.
    enum class InstallBlock { None, ReadOnlyLocation, NoPermission, NotPackaged };
    Q_ENUM(InstallBlock)

    // Primeira procura depois de abrir (o operador já está montando o culto; não compete com o
    // início) e depois a cada CheckInterval, conferido a cada ScheduleTick.
    static constexpr int StartupDelayMs = 2 * 60 * 1000;
    static constexpr int ScheduleTickMs = 60 * 60 * 1000;
    static constexpr qint64 CheckIntervalSecs = 24 * 60 * 60;

    struct Dependencies
    {
        QSettings *settings = nullptr;
        std::unique_ptr<UpdateNetwork> network;
        std::unique_ptr<UpdateInstaller> installer;
        UpdateConfig config;
        QString downloadFolder;
        std::function<QDateTime()> now; // vazio: a hora do sistema
    };

    explicit UpdateController(Dependencies dependencies, QObject *parent = nullptr);
    ~UpdateController() override;

    State state() const { return m_state; }
    Problem problem() const { return m_problem; }
    InstallBlock installBlock() const;
    QString currentVersion() const { return m_config.currentVersion.toString(); }
    QString availableVersion() const { return m_release.version.toString(); }
    QString notes() const { return m_release.notes; }
    QDateTime publishedAt() const { return m_release.publishedAt; }
    double packageSize() const { return double(m_release.package.size); }
    double received() const { return double(m_received); }
    bool announce() const;
    bool onAir() const { return m_onAir; }
    bool interruptedByLive() const { return m_interruptedByLive; }
    bool canDownload() const;
    bool canInstall() const;
    bool autoCheck() const { return m_autoCheck; }
    void setAutoCheck(bool on);
    QDateTime lastChecked() const { return m_lastChecked; }

    // "Procurar atualizações…" (menu e Configurações › Sobre): mostra até uma versão pulada.
    Q_INVOKABLE void checkNow();
    // false (e nada muda) com algo no ar, sem versão nova ou sem como instalar.
    Q_INVOKABLE bool download();
    Q_INVOKABLE void cancelDownload();
    // Não avisa mais desta versão nas procuras automáticas.
    Q_INVOKABLE void skipVersion();
    // "Reiniciar e instalar": pede para fechar (quitRequested) e instala ao sair, abrindo de novo.
    Q_INVOKABLE bool installNow();

public slots:
    void setOnAir(bool onAir);
    // A procura diária (timer). Pública para os testes.
    void runScheduledCheck();
    // O 4clip está saindo: com a versão pronta e nada no ar, deixa o auxiliar instalando.
    void applyOnQuit();

signals:
    void changed();
    void progressChanged();
    void autoCheckChanged();
    // A tela fecha a janela principal pelo caminho normal (confirmações incluídas).
    void quitRequested();

private:
    enum class Origin { Automatic, Manual };

    void check(Origin origin);
    void finishCheck(int outcome);
    void finishDownload(int outcome);
    void stopDownload();
    void setState(State state, Problem problem);
    State restingState() const;
    bool isCheckDue() const;
    QDateTime now() const;

    QPointer<QSettings> m_settings;
    std::unique_ptr<UpdateNetwork> m_network; // a procura e o download em andamento saem antes (~UpdateController)
    std::unique_ptr<UpdateInstaller> m_installer;
    UpdateConfig m_config;
    QString m_downloadFolder;
    std::function<QDateTime()> m_now;
    QPointer<UpdateCheck> m_check;
    QPointer<UpdateDownload> m_download;
    QTimer m_schedule;
    UpdateRelease m_release;
    QString m_packagePath;
    QString m_skipped;
    QDateTime m_lastChecked;
    State m_state = State::Idle;
    Problem m_problem = Problem::None;
    Origin m_origin = Origin::Automatic;
    qint64 m_received = 0;
    bool m_onAir = false;
    bool m_interruptedByLive = false;
    bool m_autoCheck = true;
    bool m_relaunch = false;
};

} // namespace fourclip
