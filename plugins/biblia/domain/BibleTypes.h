#pragma once

#include <QList>
#include <QString>

// Tipos de valor da Bíblia, no formato do pacote do Meu Hinário (GET /api/v1/bible/versions e
// .../package). Sem QObject e sem rede: usados pelo domínio, pela biblioteca e pelos testes.
namespace fourclip::biblia {

// Uma versão da Bíblia como aparece na lista do servidor. Licença e atribuição ficam de fora de
// propósito (pedido do usuário: não aparecem no 4clip).
struct VersionInfo
{
    QString id; // "porbrbsl": só [a-z0-9-]
    QString name;
    QString abbreviation; // "BPM"
    QString language;
    QString revision;
    bool partial = false; // coverage == "partial"
    QString checksum;     // o da lista do servidor; muda quando a versão é reimportada

    bool operator==(const VersionInfo &) const = default;
};

// Um registro de versículo. `end` > `number` quando a fonte junta versículos (28–29). Registro
// com texto vazio existe na fonte, mas não vira tela.
struct Verse
{
    int number = 0;
    int end = 0;
    QString text;

    bool isBlank() const { return text.trimmed().isEmpty(); }
    bool contains(int verse) const { return verse >= number && verse <= end; }
    // "16" ou "28–29".
    QString label() const
    {
        return number == end ? QString::number(number)
                             : QStringLiteral("%1–%2").arg(QString::number(number), QString::number(end));
    }

    bool operator==(const Verse &) const = default;
};

struct Book
{
    QString code; // código USFM: "PSA", "JHN", "1CO"
    QString name; // "Salmos"
    QList<int> chapters; // números dos capítulos, em ordem crescente

    bool operator==(const Book &) const = default;
};

} // namespace fourclip::biblia
