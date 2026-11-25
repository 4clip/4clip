import QtQuick
import QtQuick.Layouts

// "Empacotar mídias junto" do diálogo Salvar preset (mockup PresetSave): quantos arquivos,
// o tamanho e o espaço livre no disco de destino, ou o que o preset guarda com ele desligado.
// Arquivos faltando não entram na cópia e aparecem como aviso embaixo.
ColumnLayout {
    id: root

    // App.mediaPack.info(caminho do .4clip): {files, missing, size, free, enoughSpace, folderName}
    property var pack: ({})
    property bool checked: false
    signal toggled(bool on)

    readonly property int files: pack.files || 0
    readonly property int missing: pack.missing || 0
    readonly property bool lacksSpace: checked && files > 0 && !pack.enoughSpace

    spacing: 6

    TSwitchRow {
        Layout.fillWidth: true
        title: qsTr("Empacotar mídias junto")
        info: qsTr("Copia vídeos e imagens para a pasta do preset. Bom para levar o evento num pendrive ou para outro computador.")
        checked: root.checked
        statusMono: true
        statusIsWarning: root.lacksSpace
        statusColor: root.lacksSpace ? Theme.warning : (root.checked && root.files > 0 ? Theme.accentTextStrong : Theme.textSecondary)
        status: root.summary()
        onToggled: on => root.toggled(on)
    }

    Text {
        Layout.fillWidth: true
        Layout.leftMargin: 12
        visible: root.checked && root.missing > 0
        text: root.missing === 1 ? qsTr("1 arquivo faltando fica de fora da cópia.")
                                 : qsTr("%1 arquivos faltando ficam de fora da cópia.").arg(root.missing)
        color: Theme.warning
        font.family: Theme.sans
        font.pixelSize: 12
        wrapMode: Text.WordWrap
    }

    function summary() {
        if (files === 0)
            return qsTr("Este preset não usa vídeos, imagens nem PDFs para empacotar.")
        if (lacksSpace)
            return qsTr("Sem espaço: cerca de %1 de mídias e só %2 livres no disco.").arg(pack.size).arg(pack.free)
        if (checked)
            return files === 1 ? qsTr("1 arquivo · cerca de %1 · %2 livres no disco").arg(pack.size).arg(pack.free)
                               : qsTr("%1 arquivos · cerca de %2 · %3 livres no disco").arg(files).arg(pack.size).arg(pack.free)
        return files === 1 ? qsTr("Desligado: o preset guarda só o caminho de 1 arquivo (cerca de %1).").arg(pack.size)
                           : qsTr("Desligado: o preset guarda só o caminho dos %1 arquivos (cerca de %2).").arg(files).arg(pack.size)
    }
}
