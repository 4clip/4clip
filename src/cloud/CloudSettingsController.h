#pragma once

#include "BandwidthLimiter.h"
#include "CloudSettings.h"
#include "DriveAuth.h"
#include "DriveDestination.h"
#include "DriveFolders.h"
#include "S3Destination.h"

#include <QObject>
#include <QVariantMap>
#include <QtQml/qqmlregistration.h>

class QNetworkAccessManager;
class QSettings;

namespace fourclip {

class CloudClock;
class GoogleAccountController;
class SecretStore;

// Opções do envio para a nuvem deste computador (App.cloudSettings). Guarda as opções
// (QSettings) e o segredo do S3 (cofre do sistema) e as aplica aos destinos que monta: S3,
// Google Drive com a conta do Google, e o limite de banda que os dois seguem. Para a tela, o
// que falta em cada destino e o "Testar conexão". A fila e o que sobe ficam no
// CloudUploadController.
class CloudSettingsController : public QObject
{
    Q_OBJECT
    QML_ELEMENT
    QML_UNCREATABLE("Criado pelo App")
    Q_MOC_INCLUDE("GoogleAccountController.h")

    // Campos de CloudSettings::toMap (sem o segredo).
    Q_PROPERTY(QVariantMap settings READ settingsMap NOTIFY settingsChanged)
    Q_PROPERTY(bool hasS3Secret READ hasS3Secret NOTIFY secretChanged)
    // {"s3": "...", "drive": "..."}: o que falta em cada destino (traduzido); vazio quando pronto.
    Q_PROPERTY(QVariantMap destinationProblems READ destinationProblems NOTIFY destinationProblemsChanged)
    // Testar conexão em andamento; a resposta chega por connectionTested.
    Q_PROPERTY(bool testing READ testing NOTIFY testingChanged)
    Q_PROPERTY(fourclip::GoogleAccountController *google READ google CONSTANT)

public:
    struct Dependencies
    {
        QSettings *settings = nullptr;
        SecretStore *secrets = nullptr;
        QNetworkAccessManager *network = nullptr;
        CloudClock *clock = nullptr;
        S3Destination::Options s3Options {};
        // Google Drive: identidade do app (build/ambiente), endereços e o navegador (injetáveis).
        GoogleAppCredentials googleApp = GoogleAppCredentials::fromBuild();
        GoogleEndpoints google = GoogleEndpoints::production();
        DriveAuth::OpenBrowser openBrowser {};
        DriveDestination::Options driveOptions {};
    };

    explicit CloudSettingsController(const Dependencies &dependencies, QObject *parent = nullptr);

    const CloudSettings &settings() const { return m_settings; }
    QVariantMap settingsMap() const { return m_settings.toMap(); }
    // Grava (menos o segredo) e aplica na hora.
    void setSettings(const CloudSettings &settings);
    bool hasS3Secret() const { return !m_settings.s3.secretKey.isEmpty(); }
    QVariantMap destinationProblems() const;
    bool testing() const { return m_testing; }
    GoogleAccountController *google() const { return m_google; }

    // Os provedores, para o envio (não é dono).
    QList<CloudDestination *> destinations();
    // O destino pedido pelo preset (vazio: o deste computador; "none": nenhum), se está pronto
    // para enviar; vazio se não.
    QString readyDestination(const QString &requested) const;
    // O destino `id` tem o que precisa para enviar agora.
    bool isDestinationReady(const QString &id) const { return problemOf(id).isEmpty(); }
    void retranslate();

    // Troca os campos presentes em `fields` (os de CloudSettings::toMap).
    Q_INVOKABLE void update(const QVariantMap &fields);
    // Guarda o segredo do S3 no cofre do sistema (vazio apaga). false se o cofre recusou.
    Q_INVOKABLE bool saveS3Secret(const QString &secret);
    // Pasta do Drive escolhida (e o Drive passa a ser o destino).
    Q_INVOKABLE void chooseDriveFolder(const QString &id, const QString &name);
    // Confere o destino escolhido; a resposta chega por connectionTested.
    Q_INVOKABLE void testConnection();

signals:
    void settingsChanged();
    void secretChanged();
    void destinationProblemsChanged();
    // Mudou algo do destino (escolha, servidor, balde, segredo, pasta): o último teste não vale.
    void destinationChanged();
    void testingChanged();
    void connectionTested(bool ok, const QString &message);

private:
    CloudMessage problemOf(const QString &id) const;
    QList<CloudMessage> problems() const;
    void applySettings();
    void refreshProblems();
    void setTesting(bool testing);

    CloudSettingsStore m_store;
    CloudSettings m_settings;
    BandwidthLimiter m_limiter;
    S3Destination m_s3;
    DriveAuth m_googleAccount;
    DriveDestination m_drive;
    DriveFolders m_driveFolders;
    GoogleAccountController *m_google = nullptr;
    QList<CloudMessage> m_problems; // de cada destino, na ordem de DestinationIds
    bool m_testing = false;
};

} // namespace fourclip
