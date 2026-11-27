#pragma once

#include <QList>
#include <QObject>
#include <QPointer>
#include <QString>
#include <QUrl>
#include <QVariantMap>
#include <QtQml/qqmlregistration.h>

namespace fourclip {

class InputsController;
struct DroppedFiles;

// Arquivos arrastados do Finder (ou do Explorer) para a grade de inputs: um input por arquivo,
// com o tipo pela extensão (DroppedFiles), o nome do arquivo e os padrões do "Adicionar input"
// (InputsController::newDraft e add, os mesmos do diálogo). O QML só passa as URLs soltas.
class FileDropController : public QObject
{
    Q_OBJECT
    QML_ELEMENT
    QML_UNCREATABLE("Criado pelo App")

public:
    explicit FileDropController(InputsController *library, QObject *parent = nullptr);

    // Para a grade mostrar durante o arraste: {accepted, skipped} (quantidades).
    Q_INVOKABLE QVariantMap preview(const QList<QUrl> &urls) const;
    // Cria os inputs, na ordem do arraste, na aba `group` (vazio = nenhuma). Devolve os ids
    // criados; o que ficou de fora sai em `notice`.
    Q_INVOKABLE QList<int> addFiles(const QList<QUrl> &urls, const QString &group);

signals:
    // "Ficaram de fora (tipo não suportado): notas.txt, pasta" para a faixa de aviso.
    void notice(const QString &message);

private:
    static DroppedFiles resolve(const QList<QUrl> &urls);
    QVariantMap draftFor(const QString &path, int kind, const QString &group) const;
    void reportSkipped(const QStringList &skipped, const QStringList &failed);

    QPointer<InputsController> m_library;
};

} // namespace fourclip
