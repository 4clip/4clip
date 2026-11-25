pragma ComponentBehavior: Bound

import QtQuick
import QtQuick.Layouts
import FourclipUi

// Versão, livro, capítulo e faixa (mockup AddBible), sobre o BiblePicker. O último item da versão,
// "Baixar outra versão…", abre aqui mesmo a lista de versões do Meu Hinário. As regras (trocar de
// livro vai ao capítulo 1 e à faixa 1–1, faixa encaixada) são do BiblePicker.
ColumnLayout {
    id: root

    required property var picker
    required property var versions
    property bool showDownloads: false
    readonly property var versionChoices: root.versions.installed
        .map(v => ({ id: v.id, name: qsTr("%1 · %2").arg(v.abbreviation).arg(v.name) }))
        .concat([{ id: "", name: qsTr("Baixar outra versão…") }])

    spacing: 10

    component FieldLabel: Text {
        color: Theme.textSecondary
        font.family: Theme.sans
        font.pixelSize: 12
        font.weight: Font.DemiBold
    }

    // Número digitado: aplica ao sair do campo e volta a seguir o seletor (que pode encaixar).
    component VerseField: TTextField {
        id: field
        required property int value
        signal chosen(int number)
        Layout.preferredWidth: 72
        mono: true
        text: String(field.value)
        validator: IntValidator { bottom: 1; top: 999 }
        onEditingFinished: {
            field.chosen(parseInt(field.text, 10) || 1)
            field.text = Qt.binding(() => String(field.value))
        }
    }

    GridLayout {
        Layout.fillWidth: true
        columns: 5
        columnSpacing: 8
        rowSpacing: 4

        FieldLabel { text: qsTr("Versão") }
        FieldLabel { text: qsTr("Livro") }
        FieldLabel { text: qsTr("Capítulo") }
        FieldLabel { text: qsTr("Do vers.") }
        FieldLabel { text: qsTr("Até o") }

        TComboBox {
            id: versionBox
            Layout.fillWidth: true
            Layout.preferredWidth: 2
            model: root.versionChoices
            currentIndex: count > 0 ? indexOfValue(root.picker.versionId) : -1
            Accessible.name: qsTr("Versão")
            onActivated: index => {
                const id = valueAt(index)
                if (id.length > 0)
                    root.picker.versionId = id
                else
                    root.showDownloads = !root.showDownloads
                versionBox.currentIndex = Qt.binding(() => versionBox.count > 0 ? versionBox.indexOfValue(root.picker.versionId) : -1)
            }
        }
        TComboBox {
            Layout.fillWidth: true
            Layout.preferredWidth: 2
            model: root.picker.books
            valueRole: "code"
            currentIndex: count > 0 ? indexOfValue(root.picker.bookCode) : -1
            Accessible.name: qsTr("Livro")
            onActivated: index => root.picker.bookCode = valueAt(index)
        }
        TComboBox {
            Layout.preferredWidth: 88
            model: root.picker.chapters.map(n => ({ id: n, name: String(n) }))
            currentIndex: count > 0 ? indexOfValue(root.picker.chapter) : -1
            Accessible.name: qsTr("Capítulo")
            onActivated: index => root.picker.chapter = valueAt(index)
        }
        VerseField {
            value: root.picker.start
            Accessible.name: qsTr("Do versículo")
            onChosen: number => root.picker.start = number
        }
        VerseField {
            value: root.picker.end
            Accessible.name: qsTr("Até o versículo")
            onChosen: number => root.picker.end = number
        }
    }

    VersionDownloadsCard {
        Layout.fillWidth: true
        visible: root.showDownloads
        versions: root.versions
    }

    RowLayout {
        Layout.fillWidth: true
        spacing: 8

        FieldLabel {
            Layout.fillWidth: true
            text: root.picker.loading ? qsTr("Carregando a Bíblia…")
                : root.picker.bookName.length === 0 ? ""
                : root.picker.verseCount === 1 ? qsTr("%1 %2 · 1 versículo").arg(root.picker.bookName).arg(root.picker.chapter)
                : qsTr("%1 %2 · %3 versículos").arg(root.picker.bookName).arg(root.picker.chapter).arg(root.picker.verseCount)
            font.capitalization: Font.AllUppercase
            font.letterSpacing: 1.0
            elide: Text.ElideRight
        }
        Text {
            visible: root.picker.valid
            text: qsTr("Seleção: %1").arg(root.picker.reference)
            color: Theme.accentText
            font.family: Theme.sans
            font.pixelSize: 12
            font.weight: Font.DemiBold
        }
    }
}
