#pragma once

#include "BibleTypes.h"

#include <QString>

namespace fourclip::biblia {

// Abreviações em português do Brasil dos livros da Bíblia, pelo código USFM do pacote ("PSA" →
// "Sl", "JOB" → "Jó", "JHN" → "Jo"). É uma tabela de dados, sem regra: livros adicionais sem
// abreviação conhecida (ex. "4MA") usam o próprio nome.
namespace BookNames {

// Abreviação do código; vazio se a tabela não conhece o código.
QString abbreviationOf(const QString &code);
// Abreviação do livro; sem entrada na tabela, o nome do livro.
QString abbreviation(const Book &book);

} // namespace BookNames

} // namespace fourclip::biblia
