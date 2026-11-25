#pragma once

#include <QCoreApplication>
#include <QString>

#include <optional>

namespace fourclip {

// Aviso da Programação quando um item não foi ao ar porque o plugin recusou o pedido. Guarda o
// item recusado (rótulo e input) e traduz na leitura: com o aviso aberto, trocar o idioma troca
// o texto (quem expõe avisa o QML no retranslate).
class RundownProblem
{
    Q_DECLARE_TR_FUNCTIONS(fourclip::RundownProblem)

public:
    // false: o mesmo aviso já estava (não avisa de novo).
    bool show(const QString &label, const QString &inputName);
    // false: não havia aviso.
    bool clear();
    bool isEmpty() const { return !m_refused; }
    QString text() const;

private:
    struct Refused
    {
        QString label;
        QString inputName;

        bool operator==(const Refused &) const = default;
    };

    std::optional<Refused> m_refused;
};

} // namespace fourclip
