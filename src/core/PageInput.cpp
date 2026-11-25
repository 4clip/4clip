#include "PageInput.h"

#include <QHash>

#include <algorithm>

namespace fourclip {
namespace PageInput {

namespace {

// Teclas sem caractere próprio (os valores são os "virtual keys" do Windows, VK_*).
const QHash<int, int> &namedKeys()
{
    static const QHash<int, int> keys{
        {Qt::Key_Backspace, 0x08}, {Qt::Key_Tab, 0x09},      {Qt::Key_Backtab, 0x09},  {Qt::Key_Return, 0x0D},
        {Qt::Key_Enter, 0x0D},     {Qt::Key_Shift, 0x10},    {Qt::Key_Control, 0x11}, {Qt::Key_Meta, 0x11},
        {Qt::Key_Alt, 0x12},       {Qt::Key_Escape, 0x1B},   {Qt::Key_Space, 0x20},   {Qt::Key_PageUp, 0x21},
        {Qt::Key_PageDown, 0x22},  {Qt::Key_End, 0x23},      {Qt::Key_Home, 0x24},    {Qt::Key_Left, 0x25},
        {Qt::Key_Up, 0x26},        {Qt::Key_Right, 0x27},    {Qt::Key_Down, 0x28},    {Qt::Key_Insert, 0x2D},
        {Qt::Key_Delete, 0x2E},    {Qt::Key_F1, 0x70},       {Qt::Key_F2, 0x71},      {Qt::Key_F3, 0x72},
        {Qt::Key_F4, 0x73},        {Qt::Key_F5, 0x74},       {Qt::Key_F6, 0x75},      {Qt::Key_F7, 0x76},
        {Qt::Key_F8, 0x77},        {Qt::Key_F9, 0x78},       {Qt::Key_F10, 0x79},     {Qt::Key_F11, 0x7A},
        {Qt::Key_F12, 0x7B},
    };
    return keys;
}

} // namespace

std::optional<QPointF> framePoint(QPointF itemPoint, QSizeF itemSize, double frameAspect)
{
    if (itemSize.width() <= 0 || itemSize.height() <= 0 || frameAspect <= 0)
        return std::nullopt;
    const double frameWidth = std::min(itemSize.width(), itemSize.height() * frameAspect);
    const double frameHeight = frameWidth / frameAspect;
    const double x = (itemPoint.x() - (itemSize.width() - frameWidth) / 2) / frameWidth;
    const double y = (itemPoint.y() - (itemSize.height() - frameHeight) / 2) / frameHeight;
    return QPointF(x, y);
}

bool insideFrame(QPointF framePoint)
{
    return framePoint == clampToFrame(framePoint);
}

QPointF clampToFrame(QPointF framePoint)
{
    return {std::clamp(framePoint.x(), 0.0, 1.0), std::clamp(framePoint.y(), 0.0, 1.0)};
}

bool isPageButton(Qt::MouseButton button)
{
    return button == Qt::LeftButton || button == Qt::MiddleButton || button == Qt::RightButton;
}

int domKeyCode(int qtKey)
{
    if ((qtKey >= Qt::Key_A && qtKey <= Qt::Key_Z) || (qtKey >= Qt::Key_0 && qtKey <= Qt::Key_9))
        return qtKey; // o Qt::Key dessas teclas já é o caractere maiúsculo, como o VK
    return namedKeys().value(qtKey, 0);
}

} // namespace PageInput
} // namespace fourclip
