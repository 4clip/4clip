#pragma once

#include <QObject>

namespace exemplo {

// O controlador do exemplo: fica no processo do plugin e chega ao 4clip como réplica
// (PluginHost::registerController). O QML do pacote (qml/) lê `count` e chama reset().
class CounterController : public QObject
{
    Q_OBJECT
    Q_PROPERTY(int count READ count NOTIFY countChanged)

public:
    explicit CounterController(QObject *parent = nullptr);

    int count() const { return m_count; }
    void increment();
    // Volta a zero (botão "Zerar" da página de configuração do pacote).
    Q_INVOKABLE void reset();

signals:
    void countChanged();

private:
    void setCount(int count);

    int m_count = 0;
};

} // namespace exemplo
