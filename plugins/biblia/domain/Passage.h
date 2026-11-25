#pragma once

#include <QString>
#include <QVariantMap>

namespace fourclip::biblia {

// Um trecho da Bíblia: versão, livro, capítulo e faixa de versículos (start–end, inclusive).
// É o que vai para a fila e para o estado do input; o texto vem do pacote baixado.
struct Passage
{
    QString version; // id da versão ("porbrbsl")
    QString book;    // código USFM ("PSA")
    int chapter = 0;
    int start = 0;
    int end = 0;

    bool isValid() const;
    // {version, book, chapter, start, end}
    QVariantMap toMap() const;
    // Mapa sem as chaves ou com valores errados devolve uma passagem inválida (isValid() false).
    static Passage fromMap(const QVariantMap &map);

    bool operator==(const Passage &) const = default;
};

} // namespace fourclip::biblia
