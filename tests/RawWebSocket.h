#pragma once

#include <QByteArray>
#include <QDeadlineTimer>
#include <QHostAddress>
#include <QList>
#include <QString>
#include <QTcpSocket>
#include <QTest>

#include <functional>

namespace fourclip::test {

// Cliente WebSocket "na mão" sobre QTcpSocket: faz o que um QWebSocket nunca faz (ignorar o
// close e os pings, anunciar um frame gigante) para testar as defesas do servidor. Tudo pelo
// laço de eventos: o servidor roda na mesma thread.
class RawWebSocket
{
public:
    static constexpr int TimeoutMs = 5000;

    struct Frame
    {
        int opcode = 0;
        QByteArray payload;
    };

    static constexpr int TextOpcode = 0x1;
    static constexpr int CloseOpcode = 0x8;

    bool open(quint16 port)
    {
        m_socket.connectToHost(QHostAddress::LocalHost, port);
        m_socket.write("GET / HTTP/1.1\r\nHost: 127.0.0.1\r\nUpgrade: websocket\r\nConnection: Upgrade\r\n"
                       "Sec-WebSocket-Key: dGhlIHNhbXBsZSBub25jZQ==\r\nSec-WebSocket-Version: 13\r\n\r\n");
        if (!waitFor([this] { return m_buffer.contains("\r\n\r\n"); }))
            return false;
        const qsizetype end = m_buffer.indexOf("\r\n\r\n") + 4;
        const bool upgraded = m_buffer.left(end).contains(" 101 ");
        m_buffer.remove(0, end);
        return upgraded;
    }

    // Frame de cliente (mascarado, com máscara zero) com o tamanho anunciado no cabeçalho.
    void sendFrame(int opcode, const QByteArray &payload, quint64 announced)
    {
        QByteArray frame;
        frame.append(char(0x80 | opcode));
        if (announced < 126) {
            frame.append(char(0x80 | announced));
        } else if (announced <= 0xFFFF) { // o protocolo exige o menor formato de tamanho
            frame.append(char(0x80 | 126));
            frame.append(char(announced >> 8));
            frame.append(char(announced & 0xFF));
        } else {
            frame.append(char(0x80 | 127));
            for (int shift = 56; shift >= 0; shift -= 8)
                frame.append(char((announced >> shift) & 0xFF));
        }
        frame.append(QByteArray(4, '\0'));
        m_socket.write(frame + payload);
    }

    void sendText(const QByteArray &text) { sendFrame(TextOpcode, text, quint64(text.size())); }

    // Espera um frame com este opcode (os outros, como pings, são ignorados: não responde).
    Frame waitFrame(int opcode)
    {
        Frame found;
        waitFor([&] {
            for (const Frame &frame : takeFrames()) {
                if (frame.opcode == opcode && found.opcode == 0)
                    found = frame;
            }
            return found.opcode != 0;
        });
        return found;
    }

    bool waitDisconnected()
    {
        return waitFor([this] { return m_socket.state() == QAbstractSocket::UnconnectedState; });
    }

    bool hello(const QString &token)
    {
        sendText(QStringLiteral(R"({"type":"hello","token":"%1","client":"Bruto"})").arg(token).toUtf8());
        return waitFrame(TextOpcode).payload.contains("\"ok\":true");
    }

private:
    bool waitFor(const std::function<bool()> &done)
    {
        QDeadlineTimer deadline(TimeoutMs);
        while (!done() && !deadline.hasExpired()) {
            QTest::qWait(5);
            m_buffer += m_socket.readAll();
        }
        return done();
    }

    QList<Frame> takeFrames()
    {
        QList<Frame> frames;
        while (m_buffer.size() >= 2) {
            const int opcode = quint8(m_buffer.at(0)) & 0x0F;
            quint64 length = quint8(m_buffer.at(1)) & 0x7F;
            qsizetype offset = 2;
            const int extra = length == 126 ? 2 : length == 127 ? 8 : 0;
            if (m_buffer.size() < offset + extra)
                break;
            if (extra > 0) {
                length = 0;
                for (int i = 0; i < extra; ++i)
                    length = (length << 8) | quint8(m_buffer.at(offset + i));
                offset += extra;
            }
            if (quint64(m_buffer.size() - offset) < length)
                break;
            frames.append({opcode, m_buffer.mid(offset, qsizetype(length))});
            m_buffer.remove(0, offset + qsizetype(length));
        }
        return frames;
    }

    QTcpSocket m_socket;
    QByteArray m_buffer;
};

inline int closeCodeOf(const RawWebSocket::Frame &frame)
{
    if (frame.payload.size() < 2)
        return -1;
    return (quint8(frame.payload.at(0)) << 8) | quint8(frame.payload.at(1));
}

} // namespace fourclip::test
