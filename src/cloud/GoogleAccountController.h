#pragma once

#include "DriveFolders.h"

#include <QObject>
#include <QPointer>
#include <QVariantList>
#include <QtQml/qqmlregistration.h>

namespace fourclip {

class DriveAuth;

// A conta do Google na tela ("Contas conectadas" e a pasta do Drive): conectar, desconectar,
// listar e criar pastas. As regras do OAuth ficam no DriveAuth; aqui só o que a tela lê e chama.
class GoogleAccountController : public QObject
{
    Q_OBJECT
    QML_ELEMENT
    QML_UNCREATABLE("Criado pelo App")
    // Esta versão do 4clip tem client ID do Google (sem ele, a opção aparece desligada).
    Q_PROPERTY(bool available READ available CONSTANT)
    // Por que não está disponível (traduzido; muda com o idioma).
    Q_PROPERTY(QString unavailableReason READ unavailableReason NOTIFY textsChanged)
    Q_PROPERTY(bool connected READ connected NOTIFY connectedChanged)
    // O navegador está aberto na tela de consentimento, esperando a resposta.
    Q_PROPERTY(bool connecting READ connecting NOTIFY connectingChanged)
    // [{id, name}] das pastas que o 4clip criou no Drive (escopo drive.file).
    Q_PROPERTY(QVariantList folders READ folders NOTIFY foldersChanged)
    Q_PROPERTY(bool loadingFolders READ loadingFolders NOTIFY loadingFoldersChanged)

public:
    GoogleAccountController(DriveAuth *auth, DriveFolders *folders, QObject *parent = nullptr);

    bool available() const;
    QString unavailableReason() const;
    bool connected() const;
    bool connecting() const;
    QVariantList folders() const;
    bool loadingFolders() const { return m_loadingFolders; }

    Q_INVOKABLE void connectAccount();
    Q_INVOKABLE void cancelConnect();
    Q_INVOKABLE void disconnectAccount();
    // Busca as pastas de novo; a lista chega por foldersChanged (ou failed).
    Q_INVOKABLE void refreshFolders();
    // Cria a pasta na raiz do Drive; criada, vem por folderCreated (e entra na lista).
    Q_INVOKABLE void createFolder(const QString &name);
    void retranslate() { emit textsChanged(); }

signals:
    void connectedChanged();
    void connectingChanged();
    void foldersChanged();
    void loadingFoldersChanged();
    void textsChanged();
    void folderCreated(const QString &id, const QString &name);
    void failed(const QString &message);

private:
    void setFolders(const QList<DriveFolder> &folders);
    void setLoadingFolders(bool loading);

    QPointer<DriveAuth> m_auth;
    QPointer<DriveFolders> m_drive;
    QList<DriveFolder> m_folders;
    bool m_loadingFolders = false;
};

} // namespace fourclip
