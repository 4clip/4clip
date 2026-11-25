#pragma once

#include "TransportAliases.h"
#include "LibraryTypes.h"

#include <QList>
#include <QString>

#include <optional>

namespace fourclip::meuhinario {

// Biblioteca local do Meu Hinário em disco, em JSON legível, dentro de `rootDir`:
//
//   account.json         id, nome e e-mail da conta (o token NUNCA vem para cá)
//   settings.json        configurações de apresentação
//   images/<id>.<ext>    imagem de fundo de cada configuração
//   hymnals.json         lista de hinários + flag offline de cada um
//   hymnals/<id>.json    pacote completo dos hinários offline
//   hymns.json           hinos avulsos (abertos, da fila, favoritos)
//
// É a única classe que conhece esse formato; a API pública é maior que o ideal (~20 métodos)
// porque cada arquivo tem seu par ler/gravar, mas o motivo para mudar é um só: o layout do cache.
// Leituras vão sempre ao disco (sem cópia em memória), então o que se lê é o que está gravado.
// Quem guarda uma cópia (a busca da API) confere revision() para saber se o cache mudou.
class LibraryStore
{
public:
    explicit LibraryStore(QString rootDir);

    QString rootDir() const { return m_root; }

    std::optional<Account> account() const;
    bool saveAccount(const Account &account);

    // Configurações com backgroundImageFile preenchido quando a imagem está no cache.
    QList<PresentationSetting> settings() const;
    // Troca a lista; as que sumiram ficam marcadas como removidas, com imagem, até sair da conta.
    // Apaga a imagem das que continuam na conta mas ficaram sem fundo.
    bool saveSettings(const QList<PresentationSetting> &fresh);
    QString imageFile(int settingId) const;
    bool saveImage(int settingId, const BackgroundImage &image);

    QList<Hymnal> hymnals() const;
    // Troca a lista mantendo a flag offline; hinário que sumiu perde a flag e o pacote.
    bool saveHymnals(const QList<Hymnal> &hymnals);
    // Desligar apaga o pacote. Só vale para hinários da lista.
    bool setOffline(int hymnalId, bool on);
    bool isOffline(int hymnalId) const;
    QList<int> offlineHymnalIds() const;
    std::optional<HymnalPackage> package(int hymnalId) const;
    // Só grava pacote de hinário marcado offline.
    bool savePackage(const HymnalPackage &package);

    QList<Hymn> looseHymns() const;
    bool upsertHymn(const Hymn &hymn);
    bool removeHymn(int hymnId);

    // Hinos dos pacotes offline + avulsos, sem repetir id (fica a versão mais recente).
    QList<Hymn> allHymns() const;
    std::optional<Hymn> hymn(int hymnId) const;
    QList<Hymn> hymnsOf(int hymnalId) const;

    // Muda a cada gravação feita por este store (hinários, pacotes, hinos avulsos, clear()).
    quint64 revision() const { return m_revision; }

    qint64 diskUsageBytes() const;
    // Apaga tudo o que o store criou (ao sair da conta). Outros arquivos da pasta ficam.
    bool clear();

private:
    struct HymnalEntry
    {
        Hymnal hymnal;
        bool offline = false;
    };

    QList<HymnalEntry> hymnalEntries() const;
    bool saveHymnalEntries(const QList<HymnalEntry> &entries);
    bool saveLooseHymns(const QList<Hymn> &hymns);
    void removeImages(int settingId);
    void removePackage(int hymnalId);
    JsonFile file(const QString &name) const;
    JsonFile packageFile(int hymnalId) const;
    QString imagesDir() const;

    QString m_root;
    quint64 m_revision = 0;
};

} // namespace fourclip::meuhinario
