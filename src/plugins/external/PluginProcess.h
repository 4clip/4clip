#pragma once

#include <QByteArray>
#include <QObject>
#include <QProcessEnvironment>
#include <QString>

class QProcess;

namespace take {

// O processo de um plugin: ambiente mínimo, sem shell, pasta da versão instalada como diretório
// de trabalho. O endereço do canal e o token vão só pela entrada padrão (nunca por argumento ou
// variável de ambiente, que outros processos do usuário conseguem ler); a porta do servidor
// local, que não é segredo, vai no ambiente (TAKE_PLUGIN_PORT). Nada aqui bloqueia.
class PluginProcess : public QObject
{
    Q_OBJECT

public:
    struct Launch
    {
        QString executable;
        QString workingDirectory;
        QString pluginId;
        QString storagePath;
        QString serverName;
        QByteArray token;
        int localServerPort = 0; // porta reservada (permissão "localServer"); 0: nenhuma
    };

    explicit PluginProcess(QObject *parent = nullptr);
    // Ao sair do Take: mata o processo e espera pouco (único lugar que espera).
    ~PluginProcess() override;

    void start(const Launch &launch);
    void kill();
    bool isRunning() const;

    static QProcessEnvironment environmentFor(const Launch &launch);

signals:
    // Saída do processo (stdout e stderr juntos), em pedaços.
    void output(const QByteArray &chunk);
    void finished(int exitCode);
    void failedToStart(const QString &reason);

private:
    void sendInvite();

    QProcess *m_process = nullptr;
    QByteArray m_invite;
};

} // namespace take
