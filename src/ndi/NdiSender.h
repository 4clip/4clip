#pragma once

#include "NdiAbi.h"

#include <QByteArray>
#include <QString>

#include <memory>

namespace fourclip {

// Uma fonte NDI na rede (RAII de NDIlib_send_create / NDIlib_send_destroy). O nome passado é só
// o do sender ("4clip 3"); o NDI acrescenta o nome do computador ("ESTUDIO (4clip 3)"). O NDI não
// cronometra nada (clock_video e clock_audio desligados): quem marca o ritmo é a libobs, e o
// envio acontece na thread do NdiSendWorker.
class NdiSender
{
public:
    // nullptr se o NDI recusar criar a fonte.
    static std::unique_ptr<NdiSender> create(const ndi::NdiApi &api, const QString &name);
    ~NdiSender();

    NdiSender(const NdiSender &) = delete;
    NdiSender &operator=(const NdiSender &) = delete;

    // Síncronos: o quadro pode ser reaproveitado assim que voltam.
    void sendVideo(const ndi::VideoFrameV2 &frame) const;
    void sendAudio(const ndi::AudioFrameV3 &frame) const;
    // Receptores ligados agora (sem esperar).
    int receivers() const;
    QString name() const { return QString::fromUtf8(m_name); }
    // O nome completo que o NDI anuncia ("ESTUDIO (4clip 3)"); vazio se o runtime não diz.
    QString networkName() const;

private:
    NdiSender(const ndi::NdiApi &api, QByteArray name);

    const ndi::NdiApi &m_api;
    QByteArray m_name; // o NDI guarda o ponteiro: vive enquanto o sender viver
    ndi::SendInstance m_instance = nullptr;
};

} // namespace fourclip
