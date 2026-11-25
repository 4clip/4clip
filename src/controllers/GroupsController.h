#pragma once

#include "Project.h"

#include <QColor>
#include <QObject>
#include <QVariantList>
#include <QtQml/qqmlregistration.h>

namespace fourclip {

class GroupModel;
class InputModel;

// Abas de inputs (Configurações › Abas): criar, renomear, trocar cor, reordenar, apagar e
// escolher quais inputs ficam em cada aba. A aba "Todos" não é uma aba de verdade (é a
// ausência de filtro) e não passa por aqui. Apagar uma aba não apaga inputs.
class GroupsController : public QObject
{
    Q_OBJECT
    QML_ELEMENT
    QML_UNCREATABLE("Criado pelo App")

    // Cores oferecidas na tela: [{name, color}].
    Q_PROPERTY(QVariantList palette READ palette NOTIFY paletteChanged)

public:
    GroupsController(GroupModel *groups, InputModel *inputs, QObject *parent = nullptr);

    QVariantList palette() const;

    // Cria "Nova aba" (ou "Nova aba 2"...) com a próxima cor da paleta; devolve a chave.
    Q_INVOKABLE QString create();
    // Nome vazio (só espaços) é recusado: a aba fica com o nome anterior. false se recusou.
    Q_INVOKABLE bool rename(const QString &key, const QString &label);
    Q_INVOKABLE bool setColor(const QString &key, const QColor &color);
    // delta -1 sobe, +1 desce.
    Q_INVOKABLE bool move(const QString &key, int delta);
    // Tira a aba e a chave dela de todos os inputs.
    Q_INVOKABLE bool remove(const QString &key);
    Q_INVOKABLE bool setMember(const QString &key, int inputId, bool member);
    Q_INVOKABLE bool isMember(const QString &key, int inputId) const;
    // Cores das abas em que o input está, na ordem das abas (os pontinhos da tela).
    Q_INVOKABLE QVariantList colorsOf(int inputId) const;

    void retranslate() { emit paletteChanged(); }

signals:
    void paletteChanged();
    void removed(const QString &key);
    // Pertencer a uma aba mudou (a tela relê isMember/colorsOf).
    void membershipChanged();

private:
    QString uniqueKey() const;
    QString uniqueLabel() const;
    QColor nextColor() const;

    GroupModel *m_groups = nullptr;
    InputModel *m_inputs = nullptr;
};

} // namespace fourclip
