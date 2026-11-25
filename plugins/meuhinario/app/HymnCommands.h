#pragma once

#include "InputId.h"
#include "LibraryStore.h"

#include <QString>
#include <QVariantMap>

namespace fourclip::meuhinario {

class PresentationHub;

// As ações do Meu Hinário que pedem parâmetros (Actions::Stanza, Open, QueueAdd, QueueRemove,
// QueueMove), vindas da API do 4clip por FourclipPlugin::runActionWith. Só traduzem os parâmetros
// (texto) para o que o hub e o cache já fazem: ir à estrofe N, apresentar um hino, pôr na fila,
// tirar da fila (o hino atual não sai), mudar a ordem da fila.
//
// Agem na apresentação do `input` pedido; sem input, na principal (a da janela Hinário e do
// state da API), para o app ver mudar o que ele mostra. O hino é procurado pelo número no
// cache deste computador (hinários offline e hinos já abertos ou na fila), sem internet: uma ação da API responde na hora. `hymnal` é o id, o nome ou o
// título do hinário (sem diferenciar maiúsculas); sem ele, vale o hinário do hino atual e, se o
// número não existe nele, o primeiro hinário (na ordem do repertório) que tem esse número.
class HymnCommands
{
public:
    HymnCommands(PresentationHub *hub, const LibraryStore *store);

    // false: ação desconhecida, parâmetro inválido, hino, estrofe ou posição da fila que não
    // existe, nenhum input Hinário no preset.
    bool run(const QString &actionId, InputId input, const QVariantMap &params);
    // Se a ação é uma destas (as outras ignoram parâmetros e vão ao PresentationHub).
    static bool handles(const QString &actionId);
    // Id do hino no cache; 0 se não achou.
    int findHymn(const QString &number, const QString &hymnal) const;

private:
    bool goToStanza(InputId input, const QString &value);
    bool open(InputId input, const QVariantMap &params);
    bool enqueue(InputId input, const QVariantMap &params);
    InputId targetOf(InputId input) const;
    QString presentationOf(InputId input) const;

    PresentationHub *m_hub = nullptr;
    const LibraryStore *m_store = nullptr;
};

} // namespace fourclip::meuhinario
