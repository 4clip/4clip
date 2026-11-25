#pragma once

#include "QrCode.h"

#include <QImage>
#include <QQuickPaintedItem>
#include <QtQml/qqmlregistration.h>

#include <optional>

namespace fourclip {

// Desenha um QR code (QrCode) no QML: preto sobre branco nos dois temas (leitores de QR não
// leem o invertido), com a zona de silêncio de 4 módulos e módulos de tamanho inteiro, centrado
// no item. O item inteiro fica branco; texto que não cabe (ou vazio) não desenha nada.
class QrCodeView : public QQuickPaintedItem
{
    Q_OBJECT
    QML_ELEMENT

    Q_PROPERTY(QString text READ text WRITE setText NOTIFY textChanged)
    // Há um código desenhado (texto não vazio e que cabe na versão 10).
    Q_PROPERTY(bool valid READ valid NOTIFY textChanged)

public:
    explicit QrCodeView(QQuickItem *parent = nullptr);

    QString text() const { return m_text; }
    void setText(const QString &text);
    bool valid() const { return m_code.has_value(); }

    void paint(QPainter *painter) override;

    // O símbolo com a zona de silêncio, `modulePixels` pixels por módulo (também para testes).
    static QImage render(const QrCode &code, int modulePixels);

signals:
    void textChanged();

private:
    QString m_text;
    std::optional<QrCode> m_code;
};

} // namespace fourclip
