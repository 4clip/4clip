#pragma once

#include <QObject>
#include <QString>
#include <QVariantList>
#include <QVariantMap>
#include <QtQml/qqmlregistration.h>

namespace fourclip::biblia {

// Regras do rascunho do "Adicionar input › Bíblia" (BibleForm.qml), que grava em settings.state:
//  - a fila a acrescentar (`queueAdd`): passagens sem o versículo da prévia, sem repetir (a mesma
//    versão, livro, capítulo e faixa, comparadas como Passage), cada uma com o rótulo da tela;
//  - a versão inicial do seletor: a do primeiro versículo já escolhido, se ainda baixada; senão
//    a primeira baixada.
// Só calcula: devolve a lista nova e o QML grava.
class QueueDraft : public QObject
{
    Q_OBJECT
    QML_ELEMENT

public:
    using QObject::QObject;

    // `pending` com `passage` no fim, com `label`; igual se ela é inválida ou já está lá.
    Q_INVOKABLE QVariantList added(const QVariantList &pending, const QVariantMap &passage, const QString &label) const;
    // `pending` sem o item `index`; igual se o índice não existe.
    Q_INVOKABLE QVariantList removed(const QVariantList &pending, int index) const;
    // `installed`: [{id, ...}] (VersionsPanel::installed); `chosen`: a versão do firstPassage.
    Q_INVOKABLE QString initialVersion(const QVariantList &installed, const QString &chosen) const;
};

} // namespace fourclip::biblia
