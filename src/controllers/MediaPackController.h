#pragma once

#include "MediaCopier.h"
#include "MediaPackPlan.h"
#include "PresetsController.h"
#include "Project.h"

#include <QObject>
#include <QPointer>
#include <QString>
#include <QVariantMap>
#include <QtQml/qqmlregistration.h>

#include <functional>

namespace fourclip {

class MediaPackJob;

// "Empacotar mídias junto" do diálogo Salvar preset: conta o que vai ser copiado, confere o
// espaço livre antes, copia fora da thread da interface (MediaPackJob) com progresso e
// cancelar, e só no fim grava o .4clip, com as mídias em caminhos relativos a ele
// (PresetsController::saveAsPacked). O salvamento automático nunca passa por aqui.
class MediaPackController : public QObject
{
    Q_OBJECT
    QML_ELEMENT
    QML_UNCREATABLE("Criado pelo App")

    Q_PROPERTY(bool busy READ busy NOTIFY busyChanged)
    // 0 a 1, da cópia em andamento.
    Q_PROPERTY(double progress READ progress NOTIFY progressChanged)

public:
    // Bytes livres no disco da pasta (que pode ainda não existir).
    using FreeSpace = std::function<qint64(const QString &folder)>;

    struct Parts
    {
        PresetsController *presets = nullptr;
        std::function<Project()> snapshot;
        FreeSpace freeBytes; // vazio: QStorageInfo
    };

    explicit MediaPackController(Parts parts, QObject *parent = nullptr);
    ~MediaPackController() override;

    bool busy() const { return m_job != nullptr; }
    double progress() const { return m_progress; }

    // Para o texto do diálogo: {files, missing, size, free, enoughSpace, folderName}.
    // size e free já formatados ("2,4 GB"); files e missing são contagens.
    Q_INVOKABLE QVariantMap info(const QString &presetPath) const;
    // Começa a copiar e, no fim, salva como `path` com as partes escolhidas (nomes de
    // PresetParts). false se recusou (já copiando, sem espaço).
    Q_INVOKABLE bool saveAs(const QString &path, const QString &name, const QString &description,
                            const QStringList &parts);
    Q_INVOKABLE void cancel();

    static qint64 storageFreeBytes(const QString &folder);

signals:
    void busyChanged();
    void progressChanged();
    void failed(const QString &message);
    // A cópia acabou: saved = o .4clip foi gravado (false ao cancelar ou falhar).
    void finished(bool saved);

private:
    void start(const MediaPackPlan &plan);
    void setProgress(double progress);
    void onFinished(MediaCopier::Result result, const QString &error, const QHash<QString, QString> &targets);

    PresetsController *m_presets = nullptr;
    std::function<Project()> m_snapshot;
    FreeSpace m_freeBytes;
    QPointer<MediaPackJob> m_job;
    PresetSaveTarget m_target;
    double m_progress = 0.0;
};

} // namespace fourclip
