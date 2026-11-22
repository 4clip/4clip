#pragma once

#include "EffectiveMix.h"
#include "Engine.h"
#include "RecordingSettings.h"

#include <QDateTime>
#include <QObject>
#include <QSet>
#include <QVariantList>
#include <QVariantMap>
#include <QtQml/qqmlregistration.h>

#include <functional>

namespace take {

// Gravação do program (Configurações › Gravação): formato, qualidade, pasta, nome do
// arquivo e divisão. Na hora de gravar, monta o RecordingTarget (pasta criada, nome livre).
class RecordingController : public QObject
{
    Q_OBJECT
    QML_ELEMENT
    QML_UNCREATABLE("Criado pelo App")

    // Campos de RecordingSettings::toMap (folder vazio = pasta padrão).
    Q_PROPERTY(QVariantMap settings READ settingsMap NOTIFY changed)
    Q_PROPERTY(QString folder READ folder NOTIFY changed)
    Q_PROPERTY(QString example READ example NOTIFY changed)
    Q_PROPERTY(bool proResOnlyMov READ proResOnlyMov NOTIFY changed)
    Q_PROPERTY(double gigabytesPerHour READ gigabytesPerHour NOTIFY changed)
    // MultiCorder: GB/h de cada input marcado com imagem, de um WAV (input só de áudio) e de
    // todos; program + MultiCorder. wavBitsPerSample: a profundidade do WAV, para o texto da lista.
    Q_PROPERTY(double isoGigabytesPerInput READ isoGigabytesPerInput NOTIFY changed)
    Q_PROPERTY(double wavGigabytesPerHour READ wavGigabytesPerHour CONSTANT)
    Q_PROPERTY(int wavBitsPerSample READ wavBitsPerSample CONSTANT)
    Q_PROPERTY(double isoGigabytesPerHour READ isoGigabytesPerHour NOTIFY changed)
    Q_PROPERTY(double totalGigabytesPerHour READ totalGigabytesPerHour NOTIFY changed)
    // {available, freeGigabytes, totalGigabytes, hours, level, volume}; hours = horas de
    // gravação (program + MultiCorder) que cabem; level: "low" (< 4 h), "some" (< 12 h) ou
    // "plenty". available = false quando a pasta não existe e não dá para criá-la (ex.: disco
    // externo desconectado); aí os números não valem.
    Q_PROPERTY(QVariantMap disk READ disk NOTIFY changed)
    // [{name, path}] das últimas gravações na pasta.
    Q_PROPERTY(QVariantList recent READ recent NOTIFY changed)
    // Mixagem que vai de fato para os arquivos: a escolhida (settings.audioMix) ou o Master, se o
    // bus escolhido está desligado.
    Q_PROPERTY(int audioMixEffective READ audioMixEffective NOTIFY changed)

public:
    using Clock = std::function<QDateTime()>;
    static constexpr int RecentCount = 3;

    // `presetName` dá o nome do preset aberto ({preset}); `clock` a hora (testes fixam).
    RecordingController(std::function<QString()> presetName, Clock clock = {}, QObject *parent = nullptr);
    // `effectiveMix` resolve a mixagem escolhida para a gravação (bus desligado: Master).
    RecordingController(std::function<QString()> presetName, Clock clock, EffectiveMix effectiveMix,
                        QObject *parent);

    void reset(const RecordingSettings &settings);
    const RecordingSettings &settings() const { return m_settings; }

    QVariantMap settingsMap() const { return m_settings.toMap(); }
    QString folder() const;
    QString example() const;
    bool proResOnlyMov() const { return m_settings.codec() == RecordingSettings::Codec::ProRes; }
    double gigabytesPerHour() const { return m_settings.gigabytesPerHour(); }
    double isoGigabytesPerInput() const { return m_settings.isoGigabytesPerInput(); }
    double wavGigabytesPerHour() const { return RecordingSettings::wavGigabytesPerHour(); }
    int wavBitsPerSample() const { return RecordingSettings::WavBitsPerSample; }
    double isoGigabytesPerHour() const { return m_settings.isoGigabytesPerHour(m_audioOnly); }
    double totalGigabytesPerHour() const { return m_settings.totalGigabytesPerHour(m_audioOnly); }
    // "low", "some" ou "plenty" para `hours` horas de gravação livres.
    static QString diskLevel(double hours);
    QVariantMap disk() const;
    QVariantList recent() const;
    int audioMixEffective() const { return resolveMix(m_effectiveMix, m_settings.audioMix); }

    // Troca os campos presentes em `fields` (os de RecordingSettings::toMap).
    Q_INVOKABLE void update(const QVariantMap &fields);
    void setMultiCorder(const MultiCorderSettings &multiCorder);
    // Inputs só de áudio agora (gravam WAV no MultiCorder): mudam as estimativas de disco. Dado
    // derivado dos inputs, que o MultiCorderController mantém; não vai ao preset.
    void setAudioOnlyInputs(const QSet<InputId> &inputs);
    // A pasta e o disco podem ter mudado fora do Take (gravação nova, disco cheio).
    Q_INVOKABLE void refresh() { emit changed(); }
    // Abre a pasta das gravações no Finder (criando-a, se faltar). false se não deu.
    Q_INVOKABLE bool openFolder();
    // A pasta existe ou pode ser criada.
    bool folderAvailable() const;
    static QString defaultFolder();

    // Destino da próxima gravação. Vazio (path) se a pasta não pode ser criada; o motivo
    // vai em `error`.
    RecordingTarget target(QString *error) const;
    // Caminho livre na pasta das gravações para um arquivo do padrão de nome (program, ISO ou
    // replay), com a hora de agora. Vazio se a pasta não pode ser criada (motivo em `error`).
    // `reserved`: caminhos já escolhidos para arquivos que o motor ainda vai criar (os ISOs de
    // uma mesma partida), tratados como ocupados.
    QString filePath(const RecordingSettings::FileNaming &naming, QString *error,
                     const QSet<QString> &reserved = {}) const;
    QString presetName() const { return m_presetName(); }
    // Codec e taxas dos arquivos ISO e do replay (o replay segue a gravação do program).
    OutputEncoding isoEncoding() const;
    OutputEncoding programEncoding() const;
    // Os buses mudaram: a mixagem efetiva da gravação (e do replay) pode ser outra.
    void mixesChanged() { emit changed(); }

signals:
    void changed();
    void failed(const QString &message);

private:
    // Escolhe o caminho e deixa em `naming` o {contador} usado.
    QString choosePath(RecordingSettings::FileNaming &naming, QString *error, const QSet<QString> &reserved) const;
    static QString freePath(const QString &folder, const QString &fileName, const QSet<QString> &reserved);
    QString countedPath(const QString &folder, RecordingSettings::FileNaming &naming, const QDateTime &when,
                        const QSet<QString> &reserved) const;

    std::function<QString()> m_presetName;
    Clock m_clock;
    EffectiveMix m_effectiveMix;
    RecordingSettings m_settings;
    QSet<InputId> m_audioOnly;
};

} // namespace take
