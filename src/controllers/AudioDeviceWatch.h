#pragma once

#include <QList>
#include <QSet>
#include <QString>
#include <QStringList>

namespace airo {

// Quais saídas de áudio usadas pelas configurações (monitoramento, buses, fones) estão faltando
// no computador. Não há aviso do sistema quando uma interface USB sai ou volta: quem usa confere
// de tempos em tempos e recebe só o que mudou desde a última conferência.
class AudioDeviceWatch
{
public:
    struct Change
    {
        QString device;
        bool available = false; // false: sumiu agora; true: voltou
    };

    // `used`: dispositivos que as configurações usam; `present`: os que o computador tem agora.
    // Um dispositivo que deixou de ser usado sai da conta sem aviso.
    QList<Change> update(const QStringList &used, const QStringList &present);
    bool isMissing(const QString &device) const { return m_missing.contains(device); }
    bool anyMissing() const { return !m_missing.isEmpty(); }

private:
    QSet<QString> m_missing;
};

} // namespace airo
