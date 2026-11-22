import QtQuick

// Os nomes das cores de um tema (DarkPalette, LightPalette): as duas paletas têm os mesmos
// nomes, só os valores mudam. As telas nunca leem a paleta: leem Theme.<token>.
QtObject {
    required property color window
    required property color panel
    required property color panelBorder
    required property color card
    required property color cardBorder
    required property color field
    required property color fieldBorder
    required property color button
    required property color frame
    required property color audioThumb
    required property color scrim
    required property color scrimStrong
    required property color hoverTint
    required property color text
    required property color textSecondary
    required property color textTertiary
    required property color textButton
    required property color strongText
    required property color textOnPrimary
    required property color textOnStrong
    required property color accent
    required property color accentText
    required property color accentTextStrong
    required property color selected
    required property color selectedText
    required property color primary
    required property color switchOff
    required property color switchKnob
    required property color sliderHandle
    required property color chipActive
    required property color chipActiveText
    required property color swatchRing
    required property color program
    required property color programLabel
    required property color preview
    required property color previewLabel
    required property color liveText
    required property color quickPlayFill
    required property color quickPlayBorder
    required property color success
    required property color successBg
    required property color successBorder
    required property color warning
    required property color warningText
    required property color warningBg
    required property color warningBorder
    required property color neutralDot
    required property color dangerBg
    required property color dangerBorder
    required property color dangerText
    required property color levelGood
    required property color levelBad
    required property color tbarHandleActive
    required property color faderHandle
    required property color faderHandlePressed
    required property color faderHandleBorder
    required property color faderGrip
}
