#pragma once

#include "InputId.h"
#include "Passage.h"

#include <QString>
#include <QVariantMap>

namespace fourclip::biblia {

class BibleStore;
class LoadedVersions;
class ReadingHub;

// As ações da Bíblia que pedem parâmetros (Actions::Open, QueueAdd, QueueRemove, QueueMove,
// Verse), vindas da API do 4clip por FourclipPlugin::runActionWith. Só traduzem os parâmetros (texto)
// para o que o ReadingHub já faz.
//
// `reference` passa pelo ReferenceParser ("Sl 23.1-3", "Jo 3:16", "Salmos 23") e a faixa é
// encaixada (PassageRules::snap). `version` é o id ou a sigla de uma versão baixada, sem
// diferenciar maiúsculas; sem ela, a da leitura atual e, sem leitura, a primeira baixada. A
// versão precisa estar em memória para entender a referência: se ainda não está, a carga é
// pedida e a ação responde false (dá certo na próxima). `input`, quando vem, tem que ser Bíblia.
class BibleCommands
{
public:
    BibleCommands(ReadingHub *hub, LoadedVersions *versions, const BibleStore *store);

    // false: ação desconhecida, parâmetro inválido, referência não entendida, versão não
    // baixada, posição da fila que não existe, nenhum input Bíblia.
    bool run(const QString &actionId, InputId input, const QVariantMap &params);
    // Se a ação é uma destas (as outras ignoram parâmetros e vão ao ReadingHub).
    static bool handles(const QString &actionId);
    // Inválida se não entendeu ou se a versão não está em memória.
    Passage passageOf(const QString &reference, const QString &version);
    // Id da versão baixada pedida (id ou sigla); vazio se não há.
    QString versionIdOf(const QString &wanted) const;

private:
    bool acceptsInput(InputId input) const;

    ReadingHub *m_hub = nullptr;
    LoadedVersions *m_versions = nullptr;
    const BibleStore *m_store = nullptr;
};

} // namespace fourclip::biblia
