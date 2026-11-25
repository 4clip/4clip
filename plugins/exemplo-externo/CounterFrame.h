#pragma once

#include <QString>

namespace exemplo {

// Desenha o quadro do contador: uma imagem 16:9 de uma cor que muda a cada número.
class CounterFrame
{
public:
    static constexpr int Width = 1280;
    static constexpr int Height = 720;

    explicit CounterFrame(QString folder);

    // Grava o quadro do número e devolve o arquivo (vazio se não gravou). Alterna entre dois
    // nomes para o 4clip perceber que o quadro mudou.
    QString write(int count) const;

private:
    QString m_folder;
};

} // namespace exemplo
