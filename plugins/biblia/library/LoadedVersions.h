#pragma once

#include "BiblePackage.h"
#include "VerseSearch.h"

#include <QHash>
#include <QObject>
#include <QString>

#include <memory>

namespace fourclip::biblia {

class BibleStore;

// Uma versão pronta para uso: o pacote em memória e o índice da busca por palavra.
struct LoadedVersion
{
    BiblePackage package;
    VerseSearch search;
};

// Versões carregadas em memória. Ler o pacote (alguns MB), conferir o sha256, validar e montar o
// índice da busca custa: load() faz tudo isso com QtConcurrent::run, fora da thread da
// interface, e avisa por loaded() ou failed() na thread de quem chamou. Uma carga por id; o
// resultado de uma carga esquecida (forget, ex. versão removida ou atualizada) é descartado.
// O store não pertence a esta classe e vive mais que ela.
class LoadedVersions : public QObject
{
    Q_OBJECT

public:
    explicit LoadedVersions(BibleStore *store, QObject *parent = nullptr);

    // nullptr enquanto a versão não foi carregada.
    std::shared_ptr<const LoadedVersion> get(const QString &id) const { return m_versions.value(id); }
    bool isLoading(const QString &id) const { return m_loading.contains(id); }
    // Carrega se ainda não está carregada nem carregando. Versão não instalada: failed().
    void load(const QString &id);
    void forget(const QString &id);

signals:
    void loaded(const QString &id);
    void failed(const QString &id);

private:
    void finish(const QString &id, quint64 ticket, const std::shared_ptr<const LoadedVersion> &version);

    BibleStore *m_store = nullptr;
    QHash<QString, std::shared_ptr<const LoadedVersion>> m_versions;
    QHash<QString, quint64> m_loading; // id → ticket da carga em andamento
    quint64 m_nextTicket = 0;
};

} // namespace fourclip::biblia
