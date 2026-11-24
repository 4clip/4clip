#pragma once

#include <QByteArray>
#include <QCoreApplication>
#include <QHash>
#include <QImage>
#include <QObject>
#include <QPointer>
#include <QTimer>

#include <array>
#include <functional>

namespace airo {

class InputModel;
class ThumbnailHost;

// Quadros JPEG para GET /api/v1/snapshot (app Airo Remoto: program e preview 2–5 vezes por
// segundo, miniaturas da grade a cada ~2 s). Não renderiza nada: usa as miniaturas que o motor
// já faz para a grade (ThumbnailHost, 320×180 na libobs) e guarda a mais recente de cada alvo.
// O HTTP responde do cache, na hora. Ao motor só vão os alvos que alguém pediu nos últimos
// InterestMs; quando ninguém mais pede, o alvo sai (o motor para de desenhá-lo, se nenhuma
// view da tela usa) e o quadro guardado é esquecido, para nunca servir imagem velha.
// Program e preview ficam pedidos sem parar enquanto há interesse (a tela já os desenha). Um
// input só é pedido quando o quadro guardado tem mais de InputRefreshMs: o motor desenha um
// quadro e o input sai de novo, em vez de desenhar cada input pedido 10 vezes por segundo.
// O JPEG de cada alvo é feito uma vez por quadro e por degrau de largura (Widths), para que
// larguras diferentes não forcem uma codificação nova a cada pedido.
class ApiSnapshots : public QObject
{
    Q_OBJECT

public:
    static constexpr int DefaultWidth = 480;
    // Degraus de largura: o w pedido sobe para o próximo (acima do último, o último).
    static constexpr std::array<int, 4> Widths = {160, 320, 480, 640};
    static constexpr int JpegQuality = 70;
    static constexpr int InterestMs = 5000;
    static constexpr int InputRefreshMs = 1000;
    static constexpr int PruneIntervalMs = 1000;

    using Clock = std::function<qint64()>; // ms, monotônico

    struct Parts
    {
        ThumbnailHost *thumbnails = nullptr;
        const InputModel *inputs = nullptr;
        Clock clock; // vazio: o relógio do sistema
    };

    // O alvo pedido pela URL, já validado.
    struct Request
    {
        enum class Problem { None, BadRequest, NotFound };
        int key = 0; // chave da miniatura (ProgramThumbnailKey, PreviewThumbnailKey ou o id)
        int width = DefaultWidth;
        Problem problem = Problem::None;
        QString error; // traduzido
    };

    struct Snapshot
    {
        enum class Status {
            Ready,      // jpeg preenchido
            Pending,    // alvo pedido ao motor, ainda sem quadro: tente de novo logo
            Unavailable // este motor não gera imagens (motor simulado)
        };
        Status status = Status::Pending;
        QByteArray jpeg;
    };

    explicit ApiSnapshots(Parts parts, QObject *parent = nullptr);

    // target=program|preview ou input=<número da grade, nome ou id:N>; w = largura positiva
    // (padrão DefaultWidth, levada ao degrau de Widths; a altura sai em 16:9).
    Request parse(const QString &target, const QString &input, const QString &width) const;
    // O JPEG mais recente do alvo; renova o interesse nele.
    Snapshot take(int key, int width);
    // Chaves pedidas ao motor agora (para testes).
    QList<int> requestedKeys() const { return m_published; }
    // Quantos JPEGs foram codificados desde a criação (para testes).
    int encodedCount() const { return m_encoded; }
    // Esquece os alvos que ninguém pediu nos últimos InterestMs (o timer chama; público para testes).
    void prune();

private:
    struct Frame
    {
        QImage image;
        qint64 receivedAtMs = 0;
        QHash<int, QByteArray> jpegByWidth; // feitos a partir desta imagem
    };

    void receive(int key, const QImage &image);
    void publishKeys();
    QList<int> wantedKeys() const;
    bool needsFrame(int key) const;
    void renewInterest(int key);
    QByteArray jpegOf(Frame &frame, int width);
    static int widthStep(int width);
    qint64 now() const;
    Request inputRequest(const QString &input, int width) const;

    Parts m_parts;
    QPointer<ThumbnailHost> m_thumbnails;
    QHash<int, qint64> m_interest; // chave → última vez que alguém pediu
    QHash<int, Frame> m_frames;
    QList<int> m_published; // o que foi pedido ao motor por último
    int m_encoded = 0;
    QTimer m_pruneTimer;
};

} // namespace airo
