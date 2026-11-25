import QtQuick
import QtQuick.Layouts

import FourclipUi

// Regras do envio para a nuvem (deste computador): nunca atrapalhar a transmissão, o que mais
// sobe além do program, o limite de banda e quando apagar a cópia local.
SettingsCard {
    id: card

    readonly property CloudSettingsController cloud: App.cloudSettings
    readonly property var settings: cloud.settings

    title: qsTr("Regras de envio")
    description: qsTr("A transmissão vem primeiro: o envio nunca disputa a internet com ela.")

    TSwitchRow {
        Layout.fillWidth: true
        color: Theme.panel
        title: qsTr("Enviar só quando a transmissão parar")
        status: card.settings.onlyWhenNotStreaming === true
                ? qsTr("Recomendado. Com a transmissão no ar, o envio espera.")
                : qsTr("Envia durante a transmissão. Use um limite de banda abaixo.")
        statusIsWarning: card.settings.onlyWhenNotStreaming !== true && card.settings.bandwidthKbps === 0
        checked: card.settings.onlyWhenNotStreaming === true
        onToggled: on => card.cloud.update({ onlyWhenNotStreaming: on })
    }

    TSwitchRow {
        Layout.fillWidth: true
        color: Theme.panel
        title: qsTr("Enviar também os arquivos ISO")
        info: qsTr("Os arquivos do MultiCorder sobem depois que ele para. Ocupam bem mais espaço que o program.")
        checked: card.settings.uploadIso === true
        onToggled: on => card.cloud.update({ uploadIso: on })
    }

    TSwitchRow {
        Layout.fillWidth: true
        color: Theme.panel
        title: qsTr("Enviar também os replays salvos")
        checked: card.settings.uploadReplay === true
        onToggled: on => card.cloud.update({ uploadReplay: on })
    }

    CloudBandwidthField {
        Layout.fillWidth: true
        cloud: card.cloud
    }

    CloudLocalCleanupField {
        Layout.fillWidth: true
        cloud: card.cloud
    }
}
