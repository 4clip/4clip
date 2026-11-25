#pragma once

#include "BibleTypes.h"
#include "LoadedVersions.h"
#include "Passage.h"

#include <QList>
#include <QString>

#include <memory>

namespace fourclip::biblia {

class BibleStore;

// Texto e nomes de uma passagem a partir das versões carregadas (e, para a sigla de uma versão
// que ainda não carregou, da lista gravada em disco). Só lê: não carrega nem baixa nada. Classe
// de valor; versões e store não pertencem a ela e vivem mais que ela.
class PassageText
{
public:
    PassageText(const LoadedVersions *versions, const BibleStore *store);

    // nullptr enquanto a versão não está em memória.
    std::shared_ptr<const LoadedVersion> version(const QString &id) const;
    bool isInstalled(const QString &id) const;

    // Registros da passagem (PassageRules::select); vazio se a versão não carregou ou se a faixa
    // não existe nela.
    QList<Verse> verses(const Passage &passage) const;
    // Quantos registros com texto a passagem tem; 0 se não carregou.
    int verseCount(const Passage &passage) const;

    // Nome do livro no pacote; sem a versão carregada, o código ("PSA").
    QString bookName(const Passage &passage) const;
    // Sigla da versão ("BT"); sem a versão carregada, a da lista de versões ou o próprio id.
    QString abbreviation(const QString &versionId) const;
    // "Salmos 23:1–6"
    QString reference(const Passage &passage) const;
    // "Sl 23:1–6"
    QString compact(const Passage &passage) const;

private:
    const LoadedVersions *m_versions = nullptr;
    const BibleStore *m_store = nullptr;
};

} // namespace fourclip::biblia
