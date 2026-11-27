#pragma once

#include "MeuHinarioTypes.h"

#include <QObject>
#include <QString>
#include <QVariantList>

#include <optional>

namespace fourclip::meuhinario {

// As estrofes do primeiro hino do rascunho do "Adicionar input", para o formulário (lista
// "Hino 15 · ESTROFES") e as setas sob a prévia (HymnalDraftControls.qml). Quem escolhe a estrofe
// é o rascunho (state.firstVerse); esta classe só descreve o hino e a estrofe que a prévia
// mostra (HymnDraftPreview::show). Sem primeiro hino, tudo vazio e as setas sem vizinho. Os
// textos são traduzidos na leitura: retranslate() só avisa o QML.
class HymnDraftStanzas : public QObject
{
    Q_OBJECT
    // [{verse, tag, chorus, preview, current}], como HymnBrowser::stanzasOf mais a atual
    Q_PROPERTY(QVariantList stanzas READ stanzas NOTIFY changed)
    Q_PROPERTY(QString hymnTitle READ hymnTitle NOTIFY changed)     // "Hino 15 · ESTROFES"
    Q_PROPERTY(QString position READ position NOTIFY changed)       // "2ª estrofe de 4 · com coro"
    Q_PROPERTY(int previousVerse READ previousVerse NOTIFY changed) // -1: não há
    Q_PROPERTY(int nextVerse READ nextVerse NOTIFY changed)         // -1: não há
    // A primeira estrofe, para Reiniciar; -1: sem hino ou já está nela.
    Q_PROPERTY(int firstVerse READ firstVerse NOTIFY changed)

public:
    explicit HymnDraftStanzas(QObject *parent = nullptr);

    QVariantList stanzas() const;
    QString hymnTitle() const;
    QString position() const;
    int previousVerse() const { return neighbour(-1); }
    int nextVerse() const { return neighbour(+1); }
    int firstVerse() const;

    // O hino e a estrofe (Presentation::verse) que a prévia mostra; nullopt: nenhum.
    void show(const std::optional<Hymn> &hymn, int verse);
    void clear() { show(std::nullopt, 0); }
    // O idioma mudou: os textos são relidos.
    void retranslate();

signals:
    void changed(); // só quando o hino ou a estrofe mudam (ou o idioma)

private:
    int neighbour(int delta) const;

    std::optional<Hymn> m_hymn;
    int m_verse = 0;
};

} // namespace fourclip::meuhinario
