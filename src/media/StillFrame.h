#pragma once

#include <QHash>
#include <QImage>
#include <QMutex>
#include <QSet>
#include <QSize>
#include <QString>
#include <QStringList>

#include <memory>
#include <optional>

namespace fourclip {

// A imagem parada que uma fonte de vídeo mostra (ObsFrameSource), trocada de qualquer thread e
// entregue a quem desenha por takePending (na thread de vídeo, que só sobe a textura). Duas
// origens: um quadro em memória (show, o desenho de um plugin) ou um arquivo lido em segundo
// plano (load, a página de Slides, a imagem da Lista), com as próximas lidas antes.
// O pedido mais novo vence: um arquivo que termina de ler depois de outro pedido fica só no
// cache. As imagens saem como ImageDecode as prepara (ARGB32 premultiplicado, até `bounds`).
// Sem libobs, para testar sozinha.
class StillFrame : public std::enable_shared_from_this<StillFrame>
{
public:
    // Leituras em segundo plano guardam uma referência fraca: a fonte pode sumir no meio.
    static std::shared_ptr<StillFrame> create(QSize bounds = {});

    // Imagem nula: nada (transparente).
    void show(const QImage &image);
    // Arquivo já no cache: a troca fica pendente na hora e devolve true. Senão, lê em segundo
    // plano e devolve false (a imagem anterior continua até a nova chegar). `upcoming`: os
    // arquivos que vêm a seguir (próxima página, anterior), lidos antes; o cache fica só com
    // eles e o pedido.
    bool load(const QString &file, const QStringList &upcoming = {});
    // Lê aqui mesmo, bloqueando quem chama: para a fonte refeita no ar não piscar vazia.
    void loadNow(const QString &file, const QStringList &upcoming = {});

    // A troca pendente desde a última chamada; nullopt se nada mudou.
    std::optional<QImage> takePending();
    bool isCached(const QString &file) const;

    // Testes: espera todas as leituras em segundo plano.
    static void waitForReads();

private:
    explicit StillFrame(QSize bounds);

    enum class Urgency { Now, Later };

    bool want(const QString &file, const QStringList &upcoming);
    void readAhead();
    void startRead(const QString &file, Urgency urgency);
    void finishRead(const QString &file, const QImage &image);
    void trimCache();

    const QSize m_bounds;
    mutable QMutex m_lock;
    QString m_wanted; // arquivo do load mais novo; vazio depois de um show
    std::optional<QImage> m_pending;
    QHash<QString, QImage> m_cache;
    QSet<QString> m_reading;
    QStringList m_upcoming; // os próximos do último load
};

} // namespace fourclip
