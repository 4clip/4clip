import QtQuick
import QtQuick.Layouts

// Faixas de aviso sob a barra superior: falha do motor, aviso curto e assinatura.
ColumnLayout {
    id: banners

    signal licenseDetailsRequested

    visible: error.wanted || notice.wanted || license.wanted
    spacing: 8

    ErrorBanner { id: error; Layout.fillWidth: true }
    NoticeBanner { id: notice; Layout.fillWidth: true }
    LicenseBanner {
        id: license
        Layout.fillWidth: true
        onDetailsRequested: banners.licenseDetailsRequested()
    }
}
