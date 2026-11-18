#pragma once

#include "PresetHistory.h"
#include "Project.h"

#include <QObject>
#include <QString>
#include <QTimer>
#include <QUrl>
#include <QVariantList>
#include <QtQml/qqmlregistration.h>

#include <functional>

namespace take {

// Presets (.take): salvar, abrir, recentes, modelos, abrir ao iniciar e salvamento
// automático. Não conhece modelos nem motor: recebe três funções do App para ler o
// projeto atual, abrir um projeto e trocar o nome dele (sem recarregar o motor).
class PresetsController : public QObject
{
    Q_OBJECT
    QML_ELEMENT
    QML_UNCREATABLE("Criado pelo App")

    // Caminho do preset aberto; vazio enquanto ele nunca foi salvo.
    Q_PROPERTY(QString currentPath READ currentPath NOTIFY currentPathChanged)
    // [{path, name, description, inputs, format, when, folder, missing, autoOpen}]
    Q_PROPERTY(QVariantList recent READ recent NOTIFY recentChanged)
    // [{key, name, description, tags}]
    Q_PROPERTY(QVariantList templates READ templates NOTIFY templatesChanged)
    Q_PROPERTY(bool autosave READ autosave WRITE setAutosave NOTIFY autosaveChanged)
    Q_PROPERTY(QString defaultFolder READ defaultFolder CONSTANT)
    // Configurações › Geral, "Abrir último preset ao iniciar": {on, path, name, missingName}.
    // Ligado, é o preset marcado para abrir ao iniciar; desligado, o que seria marcado (o aberto
    // agora ou o mais recente). path vazio: nenhum preset salvo ainda. missingName: o marcado
    // não existe mais (movido ou apagado no Finder) e nada abre ao iniciar.
    Q_PROPERTY(QVariantMap startupPreset READ startupPreset NOTIFY startupPresetChanged)

public:
    static constexpr int AutosaveIntervalMs = 5 * 60 * 1000;

    struct Hooks
    {
        std::function<Project()> snapshot;
        std::function<void(const Project &)> open;
        std::function<void(const QString &name, const QString &description)> rename;
    };

    PresetsController(PresetHistory history, Hooks hooks, QObject *parent = nullptr);

    QString currentPath() const { return m_currentPath; }
    QVariantList recent() const;
    QVariantList templates() const;
    bool autosave() const { return m_history.autosave(); }
    void setAutosave(bool on);
    QString defaultFolder() const;

    // Abre o preset marcado para abrir ao iniciar. false se não há (ou não abriu).
    bool openAtStartup();

    // Salva no arquivo atual; false se o preset ainda não tem arquivo (use saveAs).
    Q_INVOKABLE bool save();
    Q_INVOKABLE bool saveAs(const QString &path, const QString &name, const QString &description);
    Q_INVOKABLE bool openPreset(const QString &path);
    Q_INVOKABLE void newFromTemplate(const QString &key);
    Q_INVOKABLE void setAutoOpen(const QString &path, bool on);
    QVariantMap startupPreset() const;
    // Liga: marca o preset aberto agora (ou o mais recente) para abrir ao iniciar. Desliga:
    // nenhum abre. É a mesma marca do "Abrir ao iniciar" da tela de presets.
    Q_INVOKABLE void setOpenLastAtStartup(bool on);
    Q_INVOKABLE void forget(const QString &path);
    // [{inputName, file}] dos arquivos que o preset usa e não existem mais.
    Q_INVOKABLE QVariantList missingFiles(const QString &path) const;
    // Caminho livre para salvar um preset com esse nome dentro da pasta.
    Q_INVOKABLE QString suggestedPath(const QString &folder, const QString &name) const;
    Q_INVOKABLE bool exists(const QString &path) const;
    // Caminho local a partir da URL de um FileDialog/FolderDialog.
    Q_INVOKABLE QString localPath(const QUrl &url) const;

    void retranslate() { emit templatesChanged(); }

signals:
    void currentPathChanged();
    void recentChanged();
    void templatesChanged();
    void autosaveChanged();
    void startupPresetChanged();
    // Falha que o operador precisa ver (arquivo que não abre, disco sem permissão).
    void failed(const QString &message);
    // `automatic`: salvo pelo salvamento automático (não pelo operador).
    void saved(const QString &path, bool automatic);
    // Um preset (.take) foi aberto. Modelos e o projeto inicial não contam.
    void opened(const QString &path);

private:
    enum class SaveOrigin { Operator, Autosave };

    bool write(const QString &path, const Project &project, SaveOrigin origin = SaveOrigin::Operator);
    void setCurrentPath(const QString &path);
    void autosaveNow();
    QString lastPresetPath() const;
    QString validAutoOpen() const;
    static QString presetName(const QString &path);

    PresetHistory m_history;
    Hooks m_hooks;
    QString m_currentPath;
    QTimer m_autosaveTimer;
};

} // namespace take
