#pragma once

#include "Engine.h"
#include "PlatformDevices.h"

#include <QFutureWatcher>
#include <QHash>
#include <QList>
#include <QStringList>

#include <functional>

namespace fourclip {

// Leitura das câmeras do sistema fora da thread da interface (QtConcurrent). No Windows, cada
// obs_get_source_properties("dshow_input") enumera o DirectShow inteiro (abre cada aparelho, lê
// os formatos, procura o áudio de cada placa) e leva centenas de ms com placas USB; o diálogo
// "Adicionar input" fazia isso várias vezes ao abrir e ao escolher uma câmera.
//
// Guarda as resoluções de cada câmera da última leitura: a fábrica (ao criar a câmera) e o
// Engine::cameraResolutions respondem daqui, sem enumerar de novo. Câmera que a leitura não viu
// (desligada, antes da primeira leitura) é perguntada ao sistema uma vez e guardada.
//
// Uma leitura por vez: pedido durante uma leitura vira outra logo depois, e só a mais nova é
// entregue. Chamar só na thread do Qt. O destrutor espera a leitura em andamento (ela usa a
// libobs): o dono o destrói antes do obs_shutdown.
class ObsCameraScan
{
public:
    using Done = std::function<void(const QList<DeviceInfo> &cameras)>;

    ObsCameraScan();
    ~ObsCameraScan();
    ObsCameraScan(const ObsCameraScan &) = delete;
    ObsCameraScan &operator=(const ObsCameraScan &) = delete;

    // `done` recebe a lista na thread do Qt, depois de scan voltar.
    void scan(Done done);
    // Ids de CameraResolution::known que `device` aceita. "default" (muda com o sistema) sempre
    // pergunta ao sistema.
    QStringList resolutionsOf(const QString &device);

private:
    void start();
    void finished();

    QFutureWatcher<QList<PlatformDevices::CameraInfo>> m_watcher;
    Done m_done;
    QHash<QString, QStringList> m_resolutions;
    bool m_again = false; // pedido chegou durante a leitura
};

} // namespace fourclip
