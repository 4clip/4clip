#include "TrainingProject.h"

#include "ProjectTemplates.h"

#include <QCoreApplication>

namespace fourclip {

Project makeTrainingProject()
{
    Project project = ProjectTemplates::create(QStringLiteral("empty"));
    project.name = trainingProjectName();
    project.description = trainingProjectDescription();
    project.recording.multiCorder.replayEnabled = false;
    for (ExternalOutput &output : project.outputs.outputs)
        output.active = false;
    return project;
}

QString trainingProjectName()
{
    return QCoreApplication::translate("TrainingProject", "Treino · primeiro evento");
}

QString trainingProjectDescription()
{
    return QCoreApplication::translate("TrainingProject", "Tour do primeiro evento: nada vai ao ar");
}

} // namespace fourclip
