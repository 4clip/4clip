import QtQuick
import QtQuick.Layouts

// Estado da conversão da apresentação escolhida no formulário de Slides (mockup AddSlides):
// convertendo, com "Cancelar conversão" e o progresso (slide a slide quando o programa conta,
// senão indeterminado); ou o erro, com "Tentar de novo". Some quando não há nada a mostrar.
ColumnLayout {
    id: status

    readonly property SlideConversionController conversion: App.slideConversion
    readonly property bool failed: conversion.error.length > 0
    readonly property bool counted: conversion.slidesTotal > 0

    visible: conversion.converting || failed
    spacing: 8

    RowLayout {
        visible: status.conversion.converting
        Layout.fillWidth: true
        spacing: 10

        Text {
            Layout.fillWidth: true
            text: status.counted
                  ? qsTr("Convertendo com o %1: %2 de %n slide(s)", "", status.conversion.slidesTotal)
                        .arg(status.conversion.program).arg(status.conversion.slidesDone)
                  : status.conversion.program.length > 0
                    ? qsTr("Convertendo com o %1…").arg(status.conversion.program)
                    : qsTr("Convertendo a apresentação…")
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
        visible: status.conversion.converting && !status.counted
        Layout.fillWidth: true
        running: status.conversion.converting && !status.counted
        label: qsTr("Progresso da conversão")
    }

    Rectangle {
        visible: status.conversion.converting && status.counted
        Layout.fillWidth: true
        implicitHeight: 6
        radius: 3
        color: Theme.field
        Accessible.role: Accessible.ProgressBar
        Accessible.name: qsTr("Progresso da conversão")

        Rectangle {
            width: parent.width * status.conversion.slidesDone / Math.max(1, status.conversion.slidesTotal)
            height: parent.height
            radius: parent.radius
            color: Theme.accent
        }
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
