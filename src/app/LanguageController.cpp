#include "LanguageController.h"

#include "AppMenuTranslator.h"
#include "Logging.h"

#include <QCoreApplication>
#include <QDir>
#include <QLibraryInfo>
#include <QLocale>
#include <QQmlEngine>
#include <QSettings>
#include <QTranslator>

#include <utility>

namespace fourclip {

namespace {

const QString SettingsKey = QStringLiteral("interface/language");
const QString FilePrefix = QStringLiteral("fourclip_");

QString sourceLanguage()
{
    return QString::fromLatin1(LanguageController::SourceLanguage);
}

QString capitalized(QString text)
{
    if (!text.isEmpty())
        text[0] = text[0].toUpper();
    return text;
}

} // namespace

LanguageController::LanguageController(QString translationsDir, QSettings *settings, QObject *parent)
    : QObject(parent)
    , m_dir(std::move(translationsDir))
    , m_settings(settings)
{
    if (!m_settings) {
        m_ownSettings = std::make_unique<QSettings>();
        m_settings = m_ownSettings.get();
    }
    m_codes = discover();
    m_effective = sourceLanguage();
}

LanguageController::~LanguageController()
{
    removeTranslators();
}

void LanguageController::attach(QQmlEngine *engine)
{
    m_engine = engine;
    if (m_engine)
        m_engine->setUiLanguage(m_effective);
}

void LanguageController::applySaved()
{
    const QString saved = m_settings->value(SettingsKey).toString();
    m_choice = (saved.isEmpty() || m_codes.contains(saved)) ? saved : QString();
    install(resolve(m_choice));
}

QVariantList LanguageController::available() const
{
    QVariantList result;
    result.append(QVariantMap{
        {QStringLiteral("code"), QString()},
        {QStringLiteral("name"), tr("Igual ao sistema: %1").arg(nativeName(resolve({})))},
    });
    for (const QString &code : m_codes)
        result.append(QVariantMap{{QStringLiteral("code"), code}, {QStringLiteral("name"), nativeName(code)}});
    return result;
}

bool LanguageController::setLanguage(const QString &code)
{
    if (!code.isEmpty() && !m_codes.contains(code))
        return false;
    m_choice = code;
    m_settings->setValue(SettingsKey, code);
    install(resolve(code));
    return true;
}

QStringList LanguageController::discover() const
{
    QStringList codes{sourceLanguage()};
    const QStringList files = QDir(m_dir).entryList({FilePrefix + QStringLiteral("*.qm")}, QDir::Files, QDir::Name);
    for (const QString &file : files) {
        // Arquivo sem nenhuma tradução não conta: o idioma apareceria mostrando português.
        QTranslator probe;
        if (!probe.load(file, m_dir) || probe.isEmpty())
            continue;
        const QString code = file.mid(FilePrefix.size()).chopped(3);
        if (!codes.contains(code))
            codes.append(code);
    }
    return codes;
}

QString LanguageController::resolve(const QString &choice) const
{
    if (!choice.isEmpty())
        return choice;
    // "Igual ao sistema": o primeiro idioma do sistema que tenha tradução, pelo código
    // completo (pt_BR) ou só pela língua (pt).
    for (QString wanted : QLocale::system().uiLanguages()) {
        wanted.replace(QLatin1Char('-'), QLatin1Char('_'));
        for (const QString &code : m_codes) {
            if (code == wanted || code.section(QLatin1Char('_'), 0, 0) == wanted.section(QLatin1Char('_'), 0, 0))
                return code;
        }
    }
    return sourceLanguage();
}

void LanguageController::install(const QString &code)
{
    removeTranslators();

    if (code != sourceLanguage()) {
        m_appTranslator = std::make_unique<QTranslator>();
        if (m_appTranslator->load(FilePrefix + code, m_dir))
            QCoreApplication::installTranslator(m_appTranslator.get());
    }
    // Textos do próprio Qt (botões padrão, diálogos): vale também para o português.
    m_qtTranslator = std::make_unique<QTranslator>();
    if (m_qtTranslator->load(QStringLiteral("qtbase_") + code, QLibraryInfo::path(QLibraryInfo::TranslationsPath)))
        QCoreApplication::installTranslator(m_qtTranslator.get());
    // Depois dos outros, para vencer o "Preferências..." do qtbase; o texto já vem traduzido.
    m_menuTranslator = std::make_unique<AppMenuTranslator>(tr("Ajustes…"));
    QCoreApplication::installTranslator(m_menuTranslator.get());

    QLocale::setDefault(QLocale(code));
    m_effective = code;
    if (m_engine) {
        m_engine->setUiLanguage(code);
        m_engine->retranslate();
    }
    qCInfo(lcApp) << "Idioma da interface:" << code;
    emit changed();
}

void LanguageController::removeTranslators()
{
    if (m_appTranslator)
        QCoreApplication::removeTranslator(m_appTranslator.get());
    if (m_qtTranslator)
        QCoreApplication::removeTranslator(m_qtTranslator.get());
    if (m_menuTranslator)
        QCoreApplication::removeTranslator(m_menuTranslator.get());
    m_appTranslator.reset();
    m_qtTranslator.reset();
    m_menuTranslator.reset();
}

QString LanguageController::nativeName(const QString &code)
{
    const QLocale locale(code);
    const QString language = capitalized(locale.nativeLanguageName());
    return code.contains(QLatin1Char('_')) ? QStringLiteral("%1 (%2)").arg(language, locale.nativeTerritoryName())
                                           : language;
}

} // namespace fourclip
