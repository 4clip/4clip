#pragma once

#include "JsonFile.h"

#include <QString>
#include <QVariantMap>

namespace fourclip::placar {

// O último estado de cada jogo gravado neste computador (storagePath()/recovery.json), fora do
// preset: o preset só vai ao arquivo quando é salvo (o automático é a cada 5 min), e num jogo
// isso perderia gols numa queda. O hub grava a cada mudança do jogo; ao abrir um preset, a
// retomada (ResumeNotice) oferece o daqui quando ele é mais novo. Formato:
// {uid: {savedAt, game}}, até 10 jogos; os gravados há mais tempo saem. Gravação atômica.
class RecoveryStore
{
public:
    static constexpr int MaxGames = 10;
    static inline const QString FileName = QStringLiteral("recovery.json"); // em storagePath()

    explicit RecoveryStore(const QString &filePath);

    // Grava `game` (o `game` do estado do input, com `uid`) às `wallMs`. false: sem uid ou falha
    // ao gravar (o jogo continua; só a recuperação fica para a próxima mudança).
    bool save(const QVariantMap &game, qint64 wallMs);
    // O jogo gravado com esse uid; vazio se não há.
    QVariantMap find(const QString &uid) const;
    int size() const { return int(m_entries.size()); }

private:
    void dropOldest();

    plugincommon::JsonFile m_file;
    QVariantMap m_entries; // uid → {savedAt, game}, lido uma vez ao criar
};

} // namespace fourclip::placar
