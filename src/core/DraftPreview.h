#pragma once

#include "Input.h"

#include <QList>
#include <QString>

namespace fourclip {

// Regras da prévia do diálogo "Adicionar input": o que dá para mostrar de um rascunho e o
// que o motor recebe. Domínio puro (o DraftPreviewController aplica o debounce e fala com o motor).
namespace DraftPreview {

enum class Status {
    Empty,       // nada escolhido ainda (sem câmera, sem arquivo, sem texto)
    Ready,       // dá para criar a fonte da prévia (plugin: perguntar a ele)
    Problem,     // escolhido, mas não abre (arquivo inexistente, tipo não suportado)
    Unsupported, // tipo sem prévia ao vivo (tipos ainda indisponíveis, plugin sem tipo)
};

struct Check
{
    Status status = Status::Empty;
    QString problem; // em Problem: o aviso para o operador
};

// Que tipo de quadro a prévia mostra (muda o cabeçalho, como nos mockups Add*.dc.html):
enum class Feed {
    Capture,   // câmera, tela, rede: "PREVIEW AO VIVO", "Recebendo" ou "Sem sinal"
    File,      // imagem, vídeo: "PREVIEW", "Só aqui, não vai ao ar"
    Generated, // título, lista, slides, plugin: "PREVIEW AO VIVO"
};

Feed feedOf(InputKind::Value kind);

// Input do projeto que já captura o mesmo aparelho do rascunho (câmera) ou já escuta na mesma
// porta (SRT listener), ou NoInput. A prévia
// mostra esse input em vez de abrir uma segunda sessão no aparelho: placas de captura e outras
// câmeras de acesso exclusivo podem falhar ou reconfigurar a câmera que está no ar.
InputId sharedCapture(const Input &draft, const QList<Input> &inputs);

// O nome do input não conta: a prévia aparece antes de o operador digitar um.
Check check(const Input &draft);

// O que o motor recebe: só a fonte (sem id, nome do operador, abas, camadas nem gatilhos) e mudo.
Input sourceOf(const Input &draft);

// O que o motor recebe de um rascunho de plugin: o quadro que o plugin desenhou para ele
// (PluginHost::setDraftFrame), como imagem de ponta a ponta (fit "fill", o mesmo LayerFit::Fill do
// input de plugin no ar): o quadro do plugin já é 16:9.
Input frameSource(const QString &imageFile);

// Mesma fonte: trocar nome, aba ou "mandar para o preview" não recria a prévia (a câmera não pisca).
bool sameSource(const Input &a, const Input &b);

} // namespace DraftPreview
} // namespace fourclip
