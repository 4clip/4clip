#pragma once

#include <QByteArray>
#include <QObject>
#include <QProcessEnvironment>
#include <QString>

class QProcess;

namespace fourclip {

// O processo de um plugin: ambiente mínimo, sem shell, pasta da versão instalada como diretório
// de trabalho. O endereço do canal e o token vão só pela entrada padrão (nunca por argumento ou
// variável de ambiente, que outros processos do usuário conseguem ler); a porta do servidor
// local, que não é segredo, vai no ambiente (FOURCLIP_PLUGIN_PORT). Só terminate() e o destrutor
// bloqueiam, e por pouco tempo.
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
    // Ao sair do 4clip: mata o processo e espera pouco (como terminate()).
    ~PluginProcess() override;

    void start(const Launch &launch);
    void kill();
    // Mata e espera o processo sair (pouco): para apagar os arquivos dele logo em seguida. No
    // Windows, o executável de um processo vivo não pode ser apagado.
    void terminate();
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

} // namespace fourclip
