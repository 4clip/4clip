#pragma once

#include <QObject>

namespace take {

// Regra de quando o envio pode rodar: envio ligado e, com "enviar só quando a transmissão
// parar" (padrão), nenhuma transmissão no ar. Com a opção desligada envia durante a
// transmissão, dentro do limite de banda. Abre sozinho quando a transmissão para.
class UploadGate : public QObject
{
    Q_OBJECT

public:
    enum class Reason {
        None,      // aberto
        Disabled,  // envio para a nuvem desligado
        Streaming, // transmissão no ar e a opção pede para esperar
    };

    explicit UploadGate(QObject *parent = nullptr);

    bool isOpen() const { return reason() == Reason::None; }
    Reason reason() const;

    bool onlyWhenNotStreaming() const { return m_onlyWhenNotStreaming; }
    void setEnabled(bool enabled);
    void setStreaming(bool streaming);
    void setOnlyWhenNotStreaming(bool only);

signals:
    // Só quando reason() muda.
    void changed();

private:
    template <typename Apply>
    void change(Apply apply);

    bool m_enabled = false;
    bool m_streaming = false;
    bool m_onlyWhenNotStreaming = true;
};

} // namespace take
