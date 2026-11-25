#pragma once

#include "PresetHistory.h"
#include "Project.h"

#include <QHash>
#include <QObject>
#include <QPointer>
#include <QString>
#include <QStringList>
#include <QTimer>
#include <QUrl>
#include <QVariantList>
#include <QtQml/qqmlregistration.h>

#include <functional>

namespace fourclip {

class TrainingMode;

// "Salvar como": arquivo, nome, descrição e as partes opcionais escolhidas no diálogo. As partes
// só passam a valer para o preset aberto (e os próximos salvamentos) se o arquivo foi gravado.
struct PresetSaveTarget
{
    QString path;
    QString name;
    QString description;
    PresetParts parts;
};

// Presets (.4clip): salvar, abrir, recentes, modelos, abrir ao iniciar e salvamento
// automático. Não conhece modelos nem motor: recebe funções do App para ler o projeto
// atual, abrir um projeto, trocar o nome dele (sem recarregar o motor) e saber se um plugin
// está ativo (as vagas de plugin dos modelos).
class PresetsController : public QObject
{
    Q_OBJECT
    QML_ELEMENT
    QML_UNCREATABLE("Criado pelo App")

    // Caminho do preset aberto; vazio enquanto ele nunca foi salvo.
    Q_PROPERTY(QString currentPath READ currentPath NOTIFY currentPathChanged)
    // [{path, name, description, inputs, format, when, folder, missing, autoOpen}]
    Q_PROPERTY(QVariantList recent READ recent NOTIFY recentChanged)
    // [{key, name, description, tags, section}]; section: "basic", "event" ou "example"
    Q_PROPERTY(QVariantList templates READ templates NOTIFY templatesChanged)
    Q_PROPERTY(bool autosave READ autosave WRITE setAutosave NOTIFY autosaveChanged)
    Q_PROPERTY(QString defaultFolder READ defaultFolder CONSTANT)
    // Configurações › Geral, "Abrir último preset ao iniciar": {on, path, name, missingName}.
    // Ligado, é o preset marcado para abrir ao iniciar; desligado, o que seria marcado (o aberto
    // agora ou o mais recente). path vazio: nenhum preset salvo ainda. missingName: o marcado
    // não existe mais (movido ou apagado no Finder) e nada abre ao iniciar.
    Q_PROPERTY(QVariantMap startupPreset READ startupPreset NOTIFY startupPresetChanged)
    // Partes opcionais que o preset aberto guarda (PresetParts::names: "streaming", "shortcuts",
    // "outputs"). Vêm do .4clip ao abrir (modelo novo: todas) e valem para todo salvamento dele,
    // o automático incluso. Só mudam com um "Salvar como" que gravou (saveAs com as partes) ou
    // com includePart; um salvamento que falha, é recusado ou cancelado não mexe nelas.
    Q_PROPERTY(QStringList parts READ parts NOTIFY partsChanged)

public:
    static constexpr int AutosaveIntervalMs = 5 * 60 * 1000;

    struct Hooks
    {
        std::function<Project()> snapshot;
        std::function<void(const Project &)> open;
        std::function<void(const QString &name, const QString &description)> rename;
        // O plugin está ativo? Decide as vagas de plugin dos modelos (TemplatePluginSlots).
        // Vazio: nenhum plugin, o modelo abre só com os substitutos do core.
        std::function<bool(const QString &pluginId)> pluginActive;
    };

    PresetsController(PresetHistory history, Hooks hooks, QObject *parent = nullptr);

    QString currentPath() const { return m_currentPath; }
    QVariantList recent() const;
    QVariantList templates() const;
    bool autosave() const { return m_history.autosave(); }
    void setAutosave(bool on);
    QString defaultFolder() const;
    QStringList parts() const { return m_parts.names(); }
    // "Incluir no preset" das telas Transmissão, Atalhos e Saídas: a parte passa a ir no
    // preset aberto a partir do próximo salvamento (o automático incluso).
    Q_INVOKABLE void includePart(const QString &name);

    // Abre o preset marcado para abrir ao iniciar. false se não há (ou não abriu).
    bool openAtStartup();

    // Chamado no "Salvar como" antes de copiar o projeto: o que no projeto aberto não pode ser
    // dividido entre o preset antigo e o novo (as chaves das senhas no cofre) ganha cópia própria.
    void setBeforeSaveAs(std::function<void()> beforeSaveAs) { m_beforeSaveAs = std::move(beforeSaveAs); }
    // Modo treino (tour): o preset de treino não vai para arquivo nenhum. Salvar e "Salvar como"
    // recusam (aviso pelo `refused` do modo) e o salvamento automático fica parado.
    void setTrainingMode(TrainingMode *training);

    // Salva no arquivo atual; false se o preset ainda não tem arquivo (use saveAs).
    Q_INVOKABLE bool save();
    // Salvar como, com as partes do preset aberto.
    bool saveAs(const QString &path, const QString &name, const QString &description);
    // Salvar como do diálogo, com as partes escolhidas nele (nomes de PresetParts).
    Q_INVOKABLE bool saveAs(const QString &path, const QString &name, const QString &description,
                            const QStringList &parts);
    // Salvar como, com as mídias já copiadas (MediaPackController): `packed` leva cada caminho
    // original ao empacotado. Vale também para os próximos salvamentos (o automático incluso)
    // neste mesmo arquivo, até abrir outro: eles guardam os caminhos empacotados sem copiar
    // nada. Um "Salvar como" para outro arquivo grava os caminhos originais.
    bool saveAsPacked(const PresetSaveTarget &target, const QHash<QString, QString> &packed);
    Q_INVOKABLE bool openPreset(const QString &path);
    Q_INVOKABLE void newFromTemplate(const QString &key);
    // Abre um projeto montado fora daqui (o de treino do tour) ou devolve o que estava aberto
    // antes dele, com o arquivo dele (vazio: sem arquivo, sem salvamento automático). Não
    // mexe nos recentes nem emite `opened`: não é o operador abrindo um preset.
    void reopen(const Project &project, const QString &path);
    Q_INVOKABLE void setAutoOpen(const QString &path, bool on);
    QVariantMap startupPreset() const;
    // Liga: marca o preset aberto agora (ou o mais recente) para abrir ao iniciar. Desliga:
    // nenhum abre. É a mesma marca do "Abrir ao iniciar" da tela de presets.
    Q_INVOKABLE void setOpenLastAtStartup(bool on);
    Q_INVOKABLE void forget(const QString &path);
    // [{inputName, number, file, fileName, folder}] dos arquivos que o preset usa e não existem
    // mais. number: posição do input na grade (1 = primeiro).
    Q_INVOKABLE QVariantList missingFiles(const QString &path) const;
    // Caminho livre para salvar um preset com esse nome dentro da pasta.
    Q_INVOKABLE QString suggestedPath(const QString &folder, const QString &name) const;
    Q_INVOKABLE bool exists(const QString &path) const;
    // Caminho local a partir da URL de um FileDialog/FolderDialog.
    Q_INVOKABLE QString localPath(const QUrl &url) const;

    void retranslate() { emit templatesChanged(); }
    // Um .4clip dos recentes mudou no disco (Localizar…): a lista e os selos são relidos.
    void refresh() { emit recentChanged(); }

signals:
    void currentPathChanged();
    void recentChanged();
    void templatesChanged();
    void autosaveChanged();
    void startupPresetChanged();
    void partsChanged();
    // Falha que o operador precisa ver (arquivo que não abre, disco sem permissão).
    void failed(const QString &message);
    // `automatic`: salvo pelo salvamento automático (não pelo operador).
    void saved(const QString &path, bool automatic);
    // Um preset (.4clip) foi aberto. Modelos e o projeto inicial não contam.
    void opened(const QString &path);
    // O operador vai trocar o projeto aberto (abrir um preset ou começar de um modelo), antes
    // de o projeto novo entrar e de qualquer ouvinte de `opened`. `reopen` não conta.
    void aboutToReplace();

private:
    enum class SaveOrigin { Operator, Autosave };

    bool saveTo(const PresetSaveTarget &target);
    // O projeto aberto com as partes deste preset (o snapshot do App não as conhece).
    Project snapshot() const;
    bool write(const QString &path, const Project &project, SaveOrigin origin = SaveOrigin::Operator);
    void setCurrentPath(const QString &path);
    void setPresetParts(const PresetParts &parts);
    void forgetPacked();
    void autosaveNow();
    QString lastPresetPath() const;
    QString validAutoOpen() const;
    static QString presetName(const QString &path);

    PresetHistory m_history;
    Hooks m_hooks;
    std::function<void()> m_beforeSaveAs;
    QPointer<TrainingMode> m_training;
    QString m_currentPath;
    PresetParts m_parts;
    QTimer m_autosaveTimer;
    // Caminho original → empacotado, só para gravar em m_packedPath (o .4clip empacotado).
    QHash<QString, QString> m_packed;
    QString m_packedPath;
};

} // namespace fourclip
