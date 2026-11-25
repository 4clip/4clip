#include "ErrorTexts.h"

#include <QCoreApplication>

namespace fourclip::biblia::ErrorTexts {

namespace {

// Contexto explícito (QT_TRANSLATE_NOOP): o lupdate grava o mesmo que o translate procura.
QString translated(const char *text)
{
    return QCoreApplication::translate("Biblia", text);
}

} // namespace

QString of(BibleError error)
{
    switch (error) {
    case BibleError::None:
        return {};
    case BibleError::Network:
        return translated(QT_TRANSLATE_NOOP("Biblia", "Sem internet. Tente de novo quando o 4clip se conectar."));
    case BibleError::NotFound:
        return translated(QT_TRANSLATE_NOOP("Biblia", "Esta versão não está mais disponível no Meu Hinário."));
    case BibleError::Throttled:
        return translated(QT_TRANSLATE_NOOP("Biblia", "Muitos downloads seguidos. Espere um minuto e tente de novo."));
    case BibleError::Server:
        return translated(QT_TRANSLATE_NOOP("Biblia", "O Meu Hinário não respondeu agora. Tente de novo em instantes."));
    case BibleError::TooLarge:
        return translated(QT_TRANSLATE_NOOP("Biblia", "O pacote desta versão é grande demais (mais de 30 MB)."));
    case BibleError::ChecksumMismatch:
        return translated(QT_TRANSLATE_NOOP("Biblia",
            "O download chegou com defeito (conferência do conteúdo falhou). Tente de novo."));
    case BibleError::InvalidPackage:
        return translated(QT_TRANSLATE_NOOP("Biblia", "O pacote desta versão não está no formato esperado."));
    case BibleError::Storage:
        return translated(QT_TRANSLATE_NOOP("Biblia", "Não foi possível gravar a versão neste computador."));
    }
    return {};
}

} // namespace fourclip::biblia::ErrorTexts
