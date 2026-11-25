#pragma once

#include <QString>
#include <QStringList>

namespace fourclip {

// Últimas linhas que o processo do plugin escreveu (stdout e stderr juntos), para a tela de
// plugins. Buffer circular: as mais antigas saem; linhas longas são cortadas.
class PluginLog
{
public:
    static constexpr qsizetype MaxLines = 200;
    static constexpr qsizetype MaxLineLength = 500;

    // Acrescenta um bloco de saída do processo; pedaço sem quebra no fim espera o resto.
    void append(const QByteArray &output);
    // Fecha o pedaço pendente (o processo terminou).
    void flush();
    QStringList lines() const { return m_lines; }

private:
    void addLine(const QByteArray &line);

    QStringList m_lines;
    QByteArray m_pending;
};

} // namespace fourclip
