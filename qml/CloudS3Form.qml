import QtQuick
import QtQuick.Layouts

import FourclipUi

// Destino S3 e compatíveis (AWS, Backblaze B2, Cloudflare R2, Wasabi, MinIO): servidor, balde,
// região, prefixo, chave de acesso e segredo. Cada campo vale ao terminar a edição; o segredo
// vai direto para o cofre do sistema (CloudSecretField) e nunca volta para a tela.
ColumnLayout {
    id: form

    required property CloudSettingsController cloud
    readonly property var s3: cloud.settings.s3 || ({})

    spacing: 12

    function set(field, value) {
        const fields = {}
        fields[field] = value
        cloud.update({ s3: fields })
    }

    FormField {
        Layout.fillWidth: true
        label: qsTr("Endereço do servidor")
        info: qsTr("Deixe vazio para a AWS (usa a região). Para Backblaze B2, Cloudflare R2, Wasabi ou MinIO, cole o endereço S3 que o serviço mostra.")

        TTextField {
            Layout.fillWidth: true
            mono: true
            text: form.s3.endpoint || ""
            placeholderText: "https://s3.us-east-005.backblazeb2.com"
            Accessible.name: qsTr("Endereço do servidor")
            onEditingFinished: form.set("endpoint", text.trim())
        }
    }

    RowLayout {
        Layout.fillWidth: true
        spacing: 12

        FormField {
            Layout.fillWidth: true
            Layout.preferredWidth: 3
            label: qsTr("Balde (bucket)")
            TTextField {
                Layout.fillWidth: true
                mono: true
                text: form.s3.bucket || ""
                placeholderText: qsTr("gravacoes-igreja")
                Accessible.name: qsTr("Balde (bucket)")
                onEditingFinished: form.set("bucket", text.trim())
            }
        }
        FormField {
            Layout.fillWidth: true
            Layout.preferredWidth: 2
            label: qsTr("Região")
            info: qsTr("Vazio usa us-east-1. No Cloudflare R2, use auto.")
            TTextField {
                Layout.fillWidth: true
                mono: true
                text: form.s3.region || ""
                placeholderText: "us-east-1"
                Accessible.name: qsTr("Região")
                onEditingFinished: form.set("region", text.trim())
            }
        }
    }

    FormField {
        Layout.fillWidth: true
        label: qsTr("Pasta no balde (prefixo)")
        info: qsTr("{preset} vira o nome do preset e {data} a data da gravação (aaaa-mm-dd). O nome do arquivo vem depois.")

        TTextField {
            Layout.fillWidth: true
            mono: true
            text: form.s3.prefix || ""
            placeholderText: "{preset}/{data}"
            Accessible.name: qsTr("Pasta no balde (prefixo)")
            onEditingFinished: form.set("prefix", text.trim())
        }
    }

    FormField {
        Layout.fillWidth: true
        label: qsTr("Chave de acesso")
        TTextField {
            Layout.fillWidth: true
            mono: true
            text: form.s3.accessKey || ""
            Accessible.name: qsTr("Chave de acesso")
            onEditingFinished: form.set("accessKey", text.trim())
        }
    }

    CloudSecretField {
        Layout.fillWidth: true
        cloud: form.cloud
    }

    FormField {
        Layout.fillWidth: true
        label: qsTr("Endereço do balde")
        info: qsTr("Automático serve para quase todos. MinIO e alguns serviços pedem o balde no caminho.")

        TComboBox {
            Layout.fillWidth: true
            model: [{ id: "auto", name: qsTr("Automático") },
                    { id: "path", name: qsTr("No caminho (servidor/balde/arquivo)") },
                    { id: "virtual", name: qsTr("No nome do servidor (balde.servidor/arquivo)") }]
            currentIndex: count > 0 ? indexOfValue(form.s3.addressing || "auto") : -1
            Accessible.name: qsTr("Endereço do balde")
            onActivated: form.set("addressing", currentValue)
        }
    }
}
