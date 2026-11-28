import QtQuick
import QtQuick.Layouts

// Estado da conversão da apresentação escolhida no formulário de Slides (mockup AddSlides):
// convertendo, com progresso indeterminado e "Cancelar conversão"; ou o erro, com "Tentar de
// novo". Some quando não há nada a mostrar.
ColumnLayout {
    id: status

    readonly property SlideConversionController conversion: App.slideConversion
    readonly property bool failed: conversion.error.length > 0

    visible: conversion.converting || failed
    spacing: 8

    RowLayout {
        visible: status.conversion.converting
        Layout.fillWidth: true
        spacing: 10

        Text {
            Layout.fillWidth: true
            text: status.conversion.program.length > 0
                  ? qsTr("Convertendo em PDF com o %1…").arg(status.conversion.program)
                  : qsTr("Convertendo em PDF…")
            color: Theme.textButton
            font.family: Theme.sans
            font.pixelSize: 12
            wrapMode: Text.WordWrap
        }
        TButton {
            implicitHeight: 36
            text: qsTr("Cancelar conversão")
            onClicked: status.conversion.cancel()
        }
    }

    IndeterminateBar {
        visible: status.conversion.converting
        Layout.fillWidth: true
        running: status.conversion.converting
        label: qsTr("Progresso da conversão")
    }

    RowLayout {
        visible: status.failed
        Layout.fillWidth: true
        spacing: 10

        Text {
            Layout.fillWidth: true
            text: status.conversion.error
            color: Theme.warning
            font.family: Theme.sans
            font.pixelSize: 12
            wrapMode: Text.WordWrap
        }
        TButton {
            implicitHeight: 36
            text: qsTr("Tentar de novo")
            onClicked: status.conversion.retry()
        }
    }
}
