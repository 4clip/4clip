import QtQuick

// A aba do input "Contador de exemplo" no painel de propriedades (InputType::tabQml). Recebe
// `form`, `inputId` e `controller`; a contagem é a mesma para todos os inputs do exemplo.
ContadorPainel {
    property var form
    property int inputId: -1
}
