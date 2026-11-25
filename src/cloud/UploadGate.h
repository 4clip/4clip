#pragma once

#include <QObject>

namespace fourclip {

// Regra de quando o envio pode rodar: envio ligado e, com "enviar só quando a transmissão
// parar" (padrão), nenhuma transmissão no ar. Com a opção desligada envia durante a
// transmissão, dentro do limite de banda. Abre sozinho quando a transmissão para. O operador
// também pode pausar tudo (até retomar ou fechar o 4clip).
class UploadGate : public QObject
{
    Q_OBJECT

public:
    enum class Reason {
        None,      // aberto
        Disabled,  // envio para a nuvem desligado
        Streaming, // transmissão no ar e a opção pede para esperar
        Paused,    // pausado pelo operador
    };

    explicit UploadGate(QObject *parent = nullptr);

    bool isOpen() const { return reason() == Reason::None; }
    Reason reason() const;

    bool onlyWhenNotStreaming() const { return m_onlyWhenNotStreaming; }
    void setEnabled(bool enabled);
    void setStreaming(bool streaming);
    void setOnlyWhenNotStreaming(bool only);
    bool isPaused() const { return m_paused; }
    void setPaused(bool paused);

signals:
    // Só quando reason() muda.
    void changed();

private:
    template <typename Apply>
    void change(Apply apply);

    bool m_enabled = false;
    bool m_streaming = false;
    bool m_onlyWhenNotStreaming = true;
    bool m_paused = false;
};

} // namespace fourclip
