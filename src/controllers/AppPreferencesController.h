#pragma once

#include "MediaFolder.h"
#include "ThemePreference.h"

#include <QObject>
#include <QPointer>
#include <QString>
#include <QUrl>
#include <QtQml/qqmlregistration.h>

class QSettings;

namespace fourclip {

class OnAirWatch;
class SleepInhibitor;
class SystemColorScheme;

// Configurações › Geral: preferências deste computador (não vão no preset). Pasta padrão de
// mídia, confirmar antes de fechar com algo no ar, impedir o repouso do computador e o tema
// (em `theme`). O idioma
// fica no LanguageController e "abrir ao iniciar" no PresetsController.
class AppPreferencesController : public QObject
{
    Q_OBJECT
    QML_ELEMENT
    QML_UNCREATABLE("Criado pelo App")

    // A pasta que vale agora (a escolhida ou, se ela sumiu, a do sistema).
    Q_PROPERTY(QString mediaFolder READ mediaFolder NOTIFY mediaFolderChanged)
    Q_PROPERTY(QUrl mediaFolderUrl READ mediaFolderUrl NOTIFY mediaFolderChanged)
    // Para mostrar ("~/Movies").
    Q_PROPERTY(QString mediaFolderLabel READ mediaFolderLabel NOTIFY mediaFolderChanged)
    // A escolhida não dá mais para usar e os seletores abrem na do sistema; unreadable: ela
    // existe, mas sem permissão (o aviso é outro).
    Q_PROPERTY(bool mediaFolderMissing READ mediaFolderMissing NOTIFY mediaFolderChanged)
    Q_PROPERTY(bool mediaFolderUnreadable READ mediaFolderUnreadable NOTIFY mediaFolderChanged)
    // GB livres no disco da pasta; -1 se não dá para ler.
    Q_PROPERTY(int freeSpaceGb READ freeSpaceGb NOTIFY mediaFolderChanged)
    Q_PROPERTY(bool confirmClose READ confirmClose WRITE setConfirmClose NOTIFY confirmCloseChanged)
    Q_PROPERTY(bool preventSleep READ preventSleep WRITE setPreventSleep NOTIFY preventSleepChanged)
    // Fechar a janela principal precisa de confirmação: opção ligada, algo no ar e o operador
    // ainda não confirmou. Muda ao vivo: o diálogo aberto fecha se nada mais está no ar.
    Q_PROPERTY(bool closeNeedsConfirmation READ closeNeedsConfirmation NOTIFY closeNeedsConfirmationChanged)
    Q_PROPERTY(fourclip::ThemePreference *theme READ theme CONSTANT)

public:
    // Motivo que o macOS mostra para quem procura quem impede o repouso (pmset -g assertions).
    static constexpr const char *SleepReason = "4clip aberto: evita o repouso";

    struct Services
    {
        QSettings *settings = nullptr;
        SleepInhibitor *sleep = nullptr;
        const OnAirWatch *onAir = nullptr;
        QString defaultMediaFolder; // a do sistema (MediaFolder::systemDefault no app)
        SystemColorScheme *colorScheme = nullptr; // o tema "Do sistema" segue este
    };

    explicit AppPreferencesController(const Services &services, QObject *parent = nullptr);

    QString mediaFolder() const { return m_snapshot.path; }
    QUrl mediaFolderUrl() const { return QUrl::fromLocalFile(m_snapshot.path); }
    QString mediaFolderLabel() const { return m_snapshot.label; }
    bool mediaFolderMissing() const { return m_snapshot.missing; }
    bool mediaFolderUnreadable() const { return m_snapshot.unreadable; }
    int freeSpaceGb() const { return m_snapshot.freeGb; }
    bool confirmClose() const { return m_confirmClose; }
    void setConfirmClose(bool on);
    bool preventSleep() const { return m_preventSleep; }
    void setPreventSleep(bool on);

    // URL de pasta (FolderDialog). Pasta que não existe é ignorada.
    Q_INVOKABLE void chooseMediaFolder(const QUrl &folder);
    // Relê a pasta (pode ter sumido ou voltado) e o espaço livre: ao abrir a página.
    Q_INVOKABLE void refreshMediaFolder();
    // Onde um seletor de arquivo abre: a pasta do arquivo atual, ou a de mídia se o campo está
    // vazio ou a pasta do arquivo não existe mais. A pasta de mídia é conferida na hora (o disco
    // pode ter saído ou voltado desde a última vez que a página Geral abriu).
    Q_INVOKABLE QUrl startFolderFor(const QString &file) const;

    ThemePreference *theme() const { return m_theme; }

    bool closeNeedsConfirmation() const;
    // O operador confirmou: o próximo fechamento passa direto.
    Q_INVOKABLE void allowClose();

signals:
    void mediaFolderChanged();
    void confirmCloseChanged();
    void preventSleepChanged();
    void closeNeedsConfirmationChanged();

private:
    struct Snapshot
    {
        QString path;
        QString label;
        bool missing = false;
        bool unreadable = false;
        int freeGb = -1;
        bool operator==(const Snapshot &) const = default;
    };

    Snapshot readFolder() const;
    void applySleep();
    void refreshCloseConfirmation();

    QPointer<QSettings> m_settings;
    SleepInhibitor *m_sleep = nullptr;
    const OnAirWatch *m_onAir = nullptr;
    MediaFolder m_folder;
    ThemePreference *m_theme = nullptr;
    Snapshot m_snapshot;
    bool m_confirmClose = true;
    bool m_preventSleep = true;
    bool m_closeAllowed = false;
    bool m_closeNeedsConfirmation = false;
};

} // namespace fourclip
