#pragma once

#include <QJsonValue>
#include <QString>
#include <QStringList>

namespace fourclip {

// Texto para o operador guardado sem traduzir: contexto e texto-fonte do tr() mais os valores
// do .arg(). A fila em disco e a tela guardam isto; o texto sai no idioma atual só na hora de
// mostrar (text()), então trocar o idioma ou reabrir o 4clip em outro idioma retraduz.
// Quem cria marca o texto com QT_TRANSLATE_NOOP("Contexto", "...") para o lupdate achá-lo.
struct CloudMessage
{
    QString context;
    QString source; // texto-fonte (português), com %1, %2…
    QStringList args; // até 3 valores, trocados numa passada só

    static CloudMessage of(const char *context, const char *source, QStringList args = {});

    bool isEmpty() const { return source.isEmpty(); }
    QString text() const;

    bool operator==(const CloudMessage &) const = default;

    // {context, source, args}. Aceita também o texto solto das filas antigas.
    QJsonValue toJson() const;
    static CloudMessage fromJson(const QJsonValue &json);
};

} // namespace fourclip
