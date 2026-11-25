#include "CloudMessage.h"

#include <QCoreApplication>
#include <QJsonArray>
#include <QJsonObject>

#include <utility>

namespace fourclip {

namespace {

const QString ContextKey = QStringLiteral("context");
const QString SourceKey = QStringLiteral("source");
const QString ArgsKey = QStringLiteral("args");

} // namespace

CloudMessage CloudMessage::of(const char *context, const char *source, QStringList args)
{
    return {QString::fromLatin1(context), QString::fromUtf8(source), std::move(args)};
}

QString CloudMessage::text() const
{
    // Sem contexto: texto de uma fila antiga, já pronto.
    QString text = context.isEmpty()
        ? source
        : QCoreApplication::translate(context.toLatin1().constData(), source.toUtf8().constData());
    // Numa passada só: um valor com "%2" (caminho, resposta do servidor) não vira marcador.
    switch (args.size()) {
    case 0: return text;
    case 1: return text.arg(args.at(0));
    case 2: return text.arg(args.at(0), args.at(1));
    default: return text.arg(args.at(0), args.at(1), args.at(2));
    }
}

QJsonValue CloudMessage::toJson() const
{
    if (isEmpty())
        return QString();
    return QJsonObject {{ContextKey, context}, {SourceKey, source}, {ArgsKey, QJsonArray::fromStringList(args)}};
}

CloudMessage CloudMessage::fromJson(const QJsonValue &json)
{
    if (json.isString())
        return {{}, json.toString(), {}};
    const QJsonObject object = json.toObject();
    QStringList args;
    for (const QJsonValue &arg : object.value(ArgsKey).toArray())
        args.append(arg.toString());
    return {object.value(ContextKey).toString(), object.value(SourceKey).toString(), args};
}

} // namespace fourclip
