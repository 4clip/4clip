#pragma once

#include <QString>
#include <QTranslator>

namespace fourclip {

// Troca o texto que o Qt põe no item de Preferências do menu "4clip" do macOS. Com o papel
// PreferencesRole o Qt ignora o texto do item e usa "Preferences..." (contextos QMenuBar e
// MAC_APPLICATION_MENU), que a tradução dele vira "Preferências..."; o 4clip chama de "Ajustes…".
// Fica à frente dos outros tradutores e só responde a essa frase.
class AppMenuTranslator : public QTranslator
{
public:
    explicit AppMenuTranslator(QString preferencesText, QObject *parent = nullptr);

    QString translate(const char *context, const char *sourceText, const char *disambiguation = nullptr,
                      int n = -1) const override;
    bool isEmpty() const override { return false; }

private:
    QString m_preferencesText;
};

} // namespace fourclip
