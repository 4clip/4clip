pragma ComponentBehavior: Bound

import QtQuick
import QtQuick.Layouts

// Coluna de fatos da página de um plugin da loja: compatibilidade, desenvolvedor, pacote e versões.
ColumnLayout {
    id: facts

    property var details: ({})

    spacing: 10

    PluginStoreFact {
        Layout.fillWidth: true
        title: qsTr("Compatibilidade")
        // Sem fourclipMin a loja não disse: a linha some em vez de inventar uma versão.
        lines: (facts.details.fourclipMin ? [qsTr("4clip %1 ou mais novo").arg(facts.details.fourclipMin)] : [])
               .concat([(facts.details.platforms ?? []).join(" · ")], facts.details.requirements ?? [])
    }
    PluginStoreFact {
        Layout.fillWidth: true
        title: qsTr("Desenvolvedor")
        lines: [facts.details.verified ? qsTr("%1 (verificado)").arg(facts.details.publisher ?? "")
                                       : (facts.details.publisher ?? ""),
                facts.details.publisherSite ?? ""]
    }
    PluginStoreFact {
        Layout.fillWidth: true
        title: qsTr("Pacote")
        lines: [qsTr("Assinado pela loja. O 4clip confere antes de instalar.")]
    }

    Text {
        text: qsTr("Versões")
        color: Theme.text
        font.family: Theme.sans
        font.pixelSize: 14
        font.weight: Font.DemiBold
    }

    Repeater {
        model: facts.details.versions ?? []

        ColumnLayout {
            id: version
            required property var modelData
            Layout.fillWidth: true
            spacing: 2

            Text {
                Layout.fillWidth: true
                text: version.modelData.recalled
                      ? qsTr("%1 · %2 · recolhida").arg(version.modelData.version).arg(facts.dateText(version.modelData.releasedAt))
                      : qsTr("%1 · %2").arg(version.modelData.version).arg(facts.dateText(version.modelData.releasedAt))
                color: version.modelData.recalled ? Theme.dangerText : Theme.textSecondary
                font.family: Theme.mono
                font.pixelSize: 12
            }
            Text {
                Layout.fillWidth: true
                visible: version.modelData.notes.length > 0
                text: version.modelData.notes
                color: Theme.textTertiary
                font.family: Theme.sans
                font.pixelSize: 12
                wrapMode: Text.WordWrap
            }
        }
    }

    function dateText(date: var): string {
        return date ? date.toLocaleDateString(Qt.locale(), Locale.ShortFormat) : ""
    }
}
