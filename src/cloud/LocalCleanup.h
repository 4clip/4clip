#pragma once

#include <QDateTime>

namespace fourclip {

class UploadQueue;

// "Apagar a cópia local após N dias": só arquivos confirmados na nuvem, só com a opção
// ligada (padrão: nunca apagar), contando da confirmação. O arquivo que mudou de tamanho
// desde o envio (outro arquivo com o mesmo nome) fica.
class LocalCleanup
{
public:
    struct Rule
    {
        bool enabled = false;
        int days = 30;
    };

    explicit LocalCleanup(UploadQueue *queue);

    // Apaga o que já pode e marca na fila. Devolve quantos arquivos apagou.
    int run(const Rule &rule, const QDateTime &now);

private:
    UploadQueue *m_queue = nullptr;
};

} // namespace fourclip
