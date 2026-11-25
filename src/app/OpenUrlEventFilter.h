#pragma once

#include <QList>
#include <QObject>
#include <QUrl>

#include <functional>

namespace fourclip {

// Links `fourclip://` entregues pelo sistema: QFileOpenEvent no macOS; no Windows e no Linux, o
// argumento do processo e o LinkRelay (deliver). O link que abriu o 4clip pode chegar antes de a
// interface existir: os links ficam guardados até alguém passar a recebê-los (setHandler), e
// então saem na ordem em que chegaram.
class OpenUrlEventFilter : public QObject
{
    Q_OBJECT

public:
    static constexpr int MaxPending = 8;

    using Handler = std::function<void(const QUrl &)>;

    explicit OpenUrlEventFilter(QObject *parent = nullptr);

    void setHandler(Handler handler);
    // Entrega um link que chegou por outro caminho. Link inválido é ignorado.
    void deliver(const QUrl &url);

protected:
    bool eventFilter(QObject *watched, QEvent *event) override;

private:
    Handler m_handler;
    QList<QUrl> m_pending;
};

} // namespace fourclip
