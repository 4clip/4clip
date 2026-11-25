#pragma once

#include "OutputRouting.h"

#include <QList>
#include <QObject>

namespace fourclip {

// Monitores ligados ao computador. Interface para os controladores serem testados sem
// monitores de verdade (QtScreenList no app, uma lista fixa nos testes).
class ScreenList : public QObject
{
    Q_OBJECT

public:
    using QObject::QObject;
    ~ScreenList() override = default;

    // Na mesma ordem de Qt.application.screens no QML.
    virtual QList<ScreenInfo> screens() const = 0;

signals:
    // Monitor ligado, desligado ou mudou de resolução.
    void changed();
};

} // namespace fourclip
