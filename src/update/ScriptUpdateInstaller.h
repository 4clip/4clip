#pragma once

#include "UpdateInstaller.h"

#include <QString>
#include <QStringList>

#include <memory>

namespace fourclip {

// O que trocar e com que auxiliar, em cada sistema (SystemUpdateInstaller.cpp).
struct UpdateInstallPlan
{
    UpdateInstaller::Block block = UpdateInstaller::Block::NotPackaged;
    QString target;         // o 4clip.app, a pasta do 4clip.exe ou o arquivo .AppImage
    QString scriptResource; // :/update/install-<sistema>.<sh|ps1>
    QString program;        // /bin/sh ou powershell.exe
    QStringList programArguments; // antes do script
};

// Instala por um script auxiliar (resources/update/): copia o script para a pasta de trabalho e o
// inicia desligado do 4clip com <pid> <pacote> <destino> <1|0: abrir depois> <log>.
class ScriptUpdateInstaller : public UpdateInstaller
{
public:
    ScriptUpdateInstaller(UpdateInstallPlan plan, QString workFolder);

    Block block() const override { return m_plan.block; }
    bool start(const QString &packagePath, AfterInstall after) override;

    // O argumento completo, para os testes conferirem sem iniciar nada.
    QStringList arguments(const QString &scriptPath, const QString &packagePath, AfterInstall after) const;

private:
    QString copyScript() const;

    UpdateInstallPlan m_plan;
    QString m_workFolder;
};

// O plano deste sistema e desta cópia do 4clip.
UpdateInstallPlan systemUpdateInstallPlan();
std::unique_ptr<UpdateInstaller> makeSystemUpdateInstaller(const QString &workFolder);

} // namespace fourclip
