#pragma once

#include "ScreenList.h"

#include <QPointer>

class QScreen;
class QWindow;

namespace fourclip {

// Os monitores que o Qt conhece (QGuiApplication::screens), avisando quando mudam.
//
// `primary` é o monitor da janela principal do 4clip (onde está o operador), não o monitor
// principal do sistema: com o projetor marcado como principal no macOS, a saída automática
// não pode abrir em tela cheia por cima do operador. A janela principal é a primeira janela
// com moldura que recebe o foco (as saídas em tela cheia não têm moldura); até lá, vale o
// monitor principal do sistema.
class QtScreenList final : public ScreenList
{
    Q_OBJECT

public:
    explicit QtScreenList(QObject *parent = nullptr);

    QList<ScreenInfo> screens() const override;

private:
    void watch(QScreen *screen);
    void adoptMainWindow(QWindow *focused);
    const QScreen *operatorScreen() const;

    QPointer<QWindow> m_mainWindow;
};

} // namespace fourclip
