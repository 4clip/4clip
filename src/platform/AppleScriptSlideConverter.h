#pragma once

#include "SlideConverter.h"

#include <QStringList>

namespace fourclip {

// Conversão pelo Keynote ou pelo PowerPoint do Mac, com AppleScript (osascript): abre a
// apresentação, exporta PDF, fecha sem salvar e, se o programa não estava aberto, fecha ele
// também. Na primeira vez o macOS pede ao operador para o 4clip controlar o programa
// (NSAppleEventsUsageDescription no Info.plist).
class AppleScriptSlideConverter final : public SlideConverter
{
public:
    struct Program
    {
        QString name;
        QString bundle; // caminho do .app
        QStringList suffixes; // tipos que ele abre
        QStringList script; // linhas; recebe (original, pdf) em argv
    };

    explicit AppleScriptSlideConverter(Program program);

    static std::unique_ptr<SlideConverter> keynote();
    static std::unique_ptr<SlideConverter> powerPoint();

    QString name() const override { return m_program.name; }
    bool canOpen(const QString &source) const override;
    Result convert(const Job &job) const override;

private:
    Program m_program;
};

} // namespace fourclip
