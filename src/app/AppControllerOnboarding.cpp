#include "AppController.h"

#include "CameraCatalog.h"
#include "ExternalOutputController.h"
#include "InputsController.h"
#include "LanguageController.h"
#include "MultiCorderController.h"
#include "OnAirWatch.h"
#include "OnboardingController.h"
#include "OutputController.h"
#include "PresetsController.h"
#include "ReplayController.h"
#include "TourCameras.h"
#include "TourController.h"
#include "TourProgress.h"
#include "TourRehearsal.h"
#include "TrainingMode.h"
#include "TrainingSession.h"
#include "WebhookController.h"

namespace fourclip {

// Boas-vindas e tour do primeiro evento. O modo treino do tour chega a cada saída que poderia
// levar algo ao público (gravar, transmitir, MultiCorder, replay, telão e saídas externas), aos
// presets (o de treino não é salvo) e aos webhooks: cada um recusa ligar enquanto ele durar.
// Chega por setter, não pelo construtor: o modo é opcional (sem ele nada é bloqueado, como nos
// testes de cada controlador) e os controladores nascem na lista de inicialização do App, antes
// desta etapa.
void AppController::createTrainingMode()
{
    m_training = new TrainingMode(this);
    m_output->setTrainingMode(m_training);
    m_multiCorder->setTrainingMode(m_training);
    m_replay->setTrainingMode(m_training);
    m_externalOutputs->setTrainingMode(m_training);
    m_webhooks->setTrainingMode(m_training);
    m_presets->setTrainingMode(m_training);
    // Toda recusa do treino é um aviso (esperado), não um erro.
    connect(m_training, &TrainingMode::refused, this, &AppController::showNotice);
}

void AppController::createOnboarding()
{
    createTrainingMode();
    m_onboarding = new OnboardingController(m_settings, this);
    auto *session = new TrainingSession({m_presets,
                                         m_training,
                                         [this] { return currentProject(); },
                                         [this] { return m_onAir->onAir(); },
                                         [this](const QString &name, const QString &description) {
                                             renameProject(name, description);
                                         }},
                                        this);
    connect(session, &TrainingSession::refused, this, &AppController::showNotice);
    connect(m_language, &LanguageController::changed, session, &TrainingSession::retranslate);
    // A lista guardada (CameraCatalog): antes da primeira leitura chegar, conta como ligada.
    const CameraCatalog *catalog = m_inputLibrary->cameras();
    auto *cameras = new TourCameras([catalog] { return !catalog->scanned() || !catalog->list().isEmpty(); }, this);
    auto *progress = new TourProgress({m_inputs, m_switcher, m_overlays, cameras}, this);
    m_tour = new TourController({session, progress, cameras}, this);
    // A leitura chega depois de o tour começar ou de o diálogo abrir: o tour confere de novo.
    connect(catalog, &CameraCatalog::changed, m_tour, &TourController::refreshCameras);
    m_tour->setRehearsal(new TourRehearsal({m_inputLibrary, m_switcher, m_overlays, m_inputs, cameras}, this));
    connect(m_tour, &TourController::completed, m_onboarding, &OnboardingController::markTourCompleted);
    // Trocar de preset no meio do tour (tela de presets, modelo, link fourclip://) encerra o treino
    // antes de o projeto novo entrar: o preset.loaded dele chega aos webhooks.
    connect(m_presets, &PresetsController::aboutToReplace, m_tour, &TourController::abandon);
}

} // namespace fourclip
