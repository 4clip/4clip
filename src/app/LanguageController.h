#pragma once

#include <QObject>
#include <QPointer>
#include <QString>
#include <QStringList>
#include <QVariantList>
#include <QtQml/qqmlregistration.h>

#include <memory>

class QQmlEngine;
class QSettings;
class QTranslator;

namespace fourclip {

// Idioma da interface. O texto-fonte é português do Brasil; os demais idiomas são os
// arquivos fourclip_<código>.qm embutidos no app (qt_add_translations) que tenham tradução.
//
// Trocar o idioma vale na hora: instala o tradutor, avisa o QML (retranslate) e emite
// changed() para quem expõe texto traduzido pelo C++. A escolha fica guardada.
class LanguageController : public QObject
{
    Q_OBJECT
    QML_ELEMENT
    QML_UNCREATABLE("Criado pelo App")

    // [{code, name}]; code vazio = "igual ao sistema".
    Q_PROPERTY(QVariantList available READ available NOTIFY changed)
    // Escolha do operador (vazio = sistema).
    Q_PROPERTY(QString current READ current NOTIFY changed)
    // Idioma realmente em uso, ex.: "pt_BR".
    Q_PROPERTY(QString effective READ effective NOTIFY changed)

public:
    static constexpr const char *SourceLanguage = "pt_BR";

    // translationsDir: onde procurar fourclip_*.qm. settings: onde guardar a escolha
    // (nullptr = QSettings padrão do app). Os dois existem para os testes.
    explicit LanguageController(QString translationsDir = QStringLiteral(":/i18n"), QSettings *settings = nullptr,
                                QObject *parent = nullptr);
    ~LanguageController() override;

    // O motor QML a ser retraduzido quando o idioma mudar.
    void attach(QQmlEngine *engine);
    // Aplica a escolha guardada (ou o idioma do sistema). Chamar antes de carregar o QML.
    void applySaved();

    QVariantList available() const;
    QString current() const { return m_choice; }
    QString effective() const { return m_effective; }
    QStringList installedCodes() const { return m_codes; }

    // Código da lista `available` (vazio = sistema). Devolve false se não existe.
    Q_INVOKABLE bool setLanguage(const QString &code);

signals:
    void changed();

private:
    QStringList discover() const;
    QString resolve(const QString &choice) const;
    void install(const QString &code);
    void removeTranslators();
    static QString nativeName(const QString &code);

    QString m_dir;
    QSettings *m_settings = nullptr;
    std::unique_ptr<QSettings> m_ownSettings;
    QStringList m_codes; // idiomas disponíveis, com o de origem primeiro
    QString m_choice;
    QString m_effective;
    std::unique_ptr<QTranslator> m_appTranslator;
    std::unique_ptr<QTranslator> m_qtTranslator;
    std::unique_ptr<QTranslator> m_menuTranslator; // "Ajustes…" no menu do macOS
    QPointer<QQmlEngine> m_engine;
};

} // namespace fourclip
