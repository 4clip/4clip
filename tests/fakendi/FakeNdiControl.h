#pragma once

#include "FakeNdiRecords.h"

#include <QByteArray>
#include <QLibrary>
#include <QList>
#include <QPair>
#include <QString>

#include <vector>

namespace fourclip::test {

// Configura e inspeciona o runtime falso do NDI (FakeNdiRuntime.cpp) pelas funções
// fourclip_fake_ndi_*. Abre a mesma biblioteca que o NdiRuntime abre (mesmo caminho: o dlopen devolve
// a imagem já carregada), então os dois veem o mesmo estado. Enquanto este objeto vive, a
// biblioteca fica carregada.
class FakeNdiControl
{
    // Definida antes do uso: o tipo de retorno é deduzido.
    template<typename Fn, typename... Args>
    auto call(const char *name, Args... args)
    {
        const auto function = reinterpret_cast<Fn>(m_library.resolve(name));
        Q_ASSERT(function);
        return function(args...);
    }

public:
    explicit FakeNdiControl(const QString &path)
        : m_library(path)
    {
        m_loaded = m_library.load();
    }

    bool loaded() const { return m_loaded; }
    void reset() { call<void (*)()>("fourclip_fake_ndi_reset"); }
    void setCpuSupported(bool supported) { call<void (*)(bool)>("fourclip_fake_ndi_set_cpu_supported", supported); }
    int initializeCalls() { return call<int (*)()>("fourclip_fake_ndi_initialize_calls"); }
    int destroyCalls() { return call<int (*)()>("fourclip_fake_ndi_destroy_calls"); }
    int sendersCreated() { return call<int (*)()>("fourclip_fake_ndi_senders_created"); }
    int sendersDestroyed() { return call<int (*)()>("fourclip_fake_ndi_senders_destroyed"); }
    // Envios de vídeo parados agora em holdVideo(true).
    int heldVideo() { return call<int (*)()>("fourclip_fake_ndi_held_video"); }
    void holdVideo(bool hold) { call<void (*)(bool)>("fourclip_fake_ndi_hold_video", hold); }

    QString lastSenderName()
    {
        constexpr int Capacity = 256;
        QByteArray name(Capacity, '\0');
        call<void (*)(char *, int)>("fourclip_fake_ndi_last_sender_name", name.data(), Capacity);
        return QString::fromUtf8(name.constData());
    }

    // As fontes "na rede" (nome completo, endereço): a busca devolve estas, e só um receiver de
    // uma delas recebe quadros.
    void setSources(const QList<QPair<QString, QString>> &sources)
    {
        QList<QByteArray> names;
        QList<QByteArray> addresses;
        for (const auto &[name, address] : sources) {
            names.append(name.toUtf8());
            addresses.append(address.toUtf8());
        }
        std::vector<const char *> namePointers;
        std::vector<const char *> addressPointers;
        for (qsizetype index = 0; index < names.size(); ++index) {
            namePointers.push_back(names.at(index).constData());
            addressPointers.push_back(addresses.at(index).constData());
        }
        call<void (*)(const char *const *, const char *const *, int)>(
            "fourclip_fake_ndi_set_sources", namePointers.data(), addressPointers.data(), int(names.size()));
    }
    int findersCreated() { return call<int (*)()>("fourclip_fake_ndi_finders_created"); }
    int findersDestroyed() { return call<int (*)()>("fourclip_fake_ndi_finders_destroyed"); }

    FakeNdiReceive receive()
    {
        FakeNdiReceive record;
        call<void (*)(FakeNdiReceive *)>("fourclip_fake_ndi_receive", &record);
        return record;
    }

    QString lastReceiverSource()
    {
        constexpr int Capacity = 256;
        QByteArray name(Capacity, '\0');
        call<void (*)(char *, int)>("fourclip_fake_ndi_last_receiver_source", name.data(), Capacity);
        return QString::fromUtf8(name.constData());
    }

    FakeNdiVideo lastVideo()
    {
        FakeNdiVideo video;
        call<void (*)(FakeNdiVideo *)>("fourclip_fake_ndi_last_video", &video);
        return video;
    }

    FakeNdiAudio lastAudio()
    {
        FakeNdiAudio audio;
        call<void (*)(FakeNdiAudio *)>("fourclip_fake_ndi_last_audio", &audio);
        return audio;
    }

private:
    QLibrary m_library;
    bool m_loaded = false;
};

} // namespace fourclip::test
