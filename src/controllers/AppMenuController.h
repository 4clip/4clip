#pragma once

#include <QObject>
#include <QString>
#include <QUrl>
#include <QtQml/qqmlregistration.h>

#include <functional>

namespace fourclip {

// O que o "Sobre o 4clip" mostra e que não muda durante a sessão.
struct AboutFacts
{
    QString version;  // FOURCLIP_VERSION ("0.1.2")
    QString build;    // commit do build (FOURCLIP_BUILD_ID); vazio fora do git
    QUrl noticesUrl;  // THIRD-PARTY-NOTICES.txt do pacote; vazio sem o arquivo
    QUrl logsUrl;     // pasta dos logs e dos minidumps (LogFolder)
};

// Menu do sistema (barra do macOS, barra da janela no Windows e no Linux) e a janela "Sobre o
// 4clip". QML `AppMenu`. Os itens do menu chamam os Q_INVOKABLE; quem abre a janela ou o diálogo
// é o QML, pelos sinais. Regra: Ajustes e Atalhos não abrem por cima de outro diálogo (o
// QML liga `dialogOpen` ao ModalState); Sobre e Sair valem sempre.
class AppMenuController : public QObject
{
    Q_OBJECT
    QML_NAMED_ELEMENT(AppMenu)
    QML_SINGLETON

    Q_PROPERTY(QString version READ version CONSTANT)
    Q_PROPERTY(QString build READ build CONSTANT)
    Q_PROPERTY(QUrl websiteUrl READ websiteUrl CONSTANT)
    // "4clip.io", para mostrar.
    Q_PROPERTY(QString websiteLabel READ websiteLabel CONSTANT)
    Q_PROPERTY(bool noticesAvailable READ noticesAvailable CONSTANT)
    Q_PROPERTY(bool dialogOpen READ dialogOpen WRITE setDialogOpen NOTIFY dialogOpenChanged)
    // Ajustes e Atalhos ligados no menu.
    Q_PROPERTY(bool dialogsAvailable READ dialogsAvailable NOTIFY dialogOpenChanged)

public:
    using UrlOpener = std::function<bool(const QUrl &)>;

    // Para o QML: versão do app, build do CMake, avisos ao lado do executável, QDesktopServices.
    explicit AppMenuController(QObject *parent = nullptr);
    AppMenuController(AboutFacts facts, UrlOpener opener, QObject *parent = nullptr);

    static QUrl website();

    QString version() const { return m_facts.version; }
    QString build() const { return m_facts.build; }
    QUrl websiteUrl() const { return website(); }
    QString websiteLabel() const { return website().host(); }
    bool noticesAvailable() const { return !m_facts.noticesUrl.isEmpty(); }
    bool dialogOpen() const { return m_dialogOpen; }
    void setDialogOpen(bool open);
    bool dialogsAvailable() const { return !m_dialogOpen; }

    Q_INVOKABLE void showAbout();
    // false quando outro diálogo está aberto (nada acontece).
    Q_INVOKABLE bool showPreferences();
    Q_INVOKABLE bool showShortcuts();
    Q_INVOKABLE void quit();
    Q_INVOKABLE bool openWebsite();
    // false sem o arquivo de avisos no pacote.
    Q_INVOKABLE bool openThirdPartyNotices();
    // A pasta dos logs no gerenciador de arquivos, para mandar ao suporte depois de um problema.
    Q_INVOKABLE bool openLogsFolder();

signals:
    void aboutRequested();
    void preferencesRequested();
    void shortcutsRequested();
    // O QML fecha a janela principal: a confirmação de fechar com algo no ar vale também aqui.
    void quitRequested();
    void dialogOpenChanged();

private:
    AboutFacts m_facts;
    UrlOpener m_open;
    bool m_dialogOpen = false;
};

} // namespace fourclip
