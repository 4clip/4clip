#pragma once

#include "Engine.h"
#include "RecordingSettings.h"

#include <QDateTime>
#include <QObject>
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
    // {available, freeGigabytes, totalGigabytes, hours, volume}; hours = horas de gravação que
    // cabem. available = false quando a pasta não existe e não dá para criá-la (ex.: disco
    // externo desconectado); aí os números não valem.
    Q_PROPERTY(QVariantMap disk READ disk NOTIFY changed)
    // [{name, path}] das últimas gravações na pasta.
    Q_PROPERTY(QVariantList recent READ recent NOTIFY changed)

public:
    using Clock = std::function<QDateTime()>;
    static constexpr int RecentCount = 3;

    // `presetName` dá o nome do preset aberto ({preset}); `clock` a hora (testes fixam).
    RecordingController(std::function<QString()> presetName, Clock clock = {}, QObject *parent = nullptr);

    void reset(const RecordingSettings &settings);
    const RecordingSettings &settings() const { return m_settings; }

    QVariantMap settingsMap() const { return m_settings.toMap(); }
    QString folder() const;
    QString example() const;
    bool proResOnlyMov() const { return m_settings.codec() == RecordingSettings::Codec::ProRes; }
    double gigabytesPerHour() const { return m_settings.gigabytesPerHour(); }
    QVariantMap disk() const;
    QVariantList recent() const;

    // Troca os campos presentes em `fields` (os de RecordingSettings::toMap).
    Q_INVOKABLE void update(const QVariantMap &fields);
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

signals:
    void changed();
    void failed(const QString &message);

private:
    QString freePath(const QString &folder, const QString &fileName) const;

    std::function<QString()> m_presetName;
    Clock m_clock;
    RecordingSettings m_settings;
};

} // namespace take
