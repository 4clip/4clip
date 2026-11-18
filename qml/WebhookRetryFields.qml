import QtQuick
import QtQuick.Layouts

// "Se a entrega falhar" do diálogo Novo webhook: tentativas, intervalo, tempo limite e a pausa
// automática depois de 3 falhas seguidas.
FormSection {
    id: section

    required property WebhookDraftState form

    readonly property var choices: App.webhooks.choices

    title: qsTr("Se a entrega falhar")

    // O padrão primeiro, como no mockup; os valores vêm do domínio (Webhook).
    function defaultFirst(values, preferred) {
        return [preferred].concat(values.filter(value => value !== preferred))
    }

    // 1 tentativa é "sem repetir", não um plural: as outras opções são sempre mais de uma.
    function retryName(count) {
        if (count === 1)
            return qsTr("1 tentativa (sem repetir)")
        return count === choices.defaultRetries ? qsTr("%1 tentativas (recomendado)").arg(count)
                                                : qsTr("%1 tentativas").arg(count)
    }

    function seconds(values) {
        return values.map(value => qsTr("%1 s").arg(value)).join(", ")
    }

    RowLayout {
        Layout.fillWidth: true
        spacing: 12

        FormField {
            Layout.fillWidth: true
            Layout.preferredWidth: 1
            label: qsTr("Tentativas")

            TComboBox {
                Layout.fillWidth: true
                implicitHeight: 38
                model: section.defaultFirst(section.choices.retries, section.choices.defaultRetries)
                       .map(value => ({ id: value, name: section.retryName(value) }))
                currentIndex: count > 0 ? indexOfValue(section.form.value("retries", section.choices.defaultRetries)) : -1
                Accessible.name: qsTr("Tentativas")
                onActivated: index => section.form.set("retries", valueAt(index))
            }
        }
        FormField {
            Layout.fillWidth: true
            Layout.preferredWidth: 1
            label: qsTr("Intervalo entre tentativas")

            TComboBox {
                Layout.fillWidth: true
                implicitHeight: 38
                model: [{ id: "growing", name: qsTr("Crescente: %1").arg(section.seconds(section.choices.growingDelays)) },
                        { id: "fixed", name: qsTr("Fixo: %1").arg(section.seconds([section.choices.fixedDelay])) }]
                currentIndex: count > 0 ? indexOfValue(section.form.value("backoff", "growing")) : -1
                Accessible.name: qsTr("Intervalo entre tentativas")
                onActivated: index => section.form.set("backoff", valueAt(index))
            }
        }
        FormField {
            Layout.fillWidth: true
            Layout.preferredWidth: 1
            label: qsTr("Tempo limite por envio")

            TComboBox {
                Layout.fillWidth: true
                implicitHeight: 38
                model: section.defaultFirst(section.choices.timeouts, section.choices.defaultTimeout)
                       .map(value => ({ id: value, name: qsTr("%1 segundos").arg(value) }))
                currentIndex: count > 0 ? indexOfValue(section.form.value("timeoutSeconds", section.choices.defaultTimeout)) : -1
                Accessible.name: qsTr("Tempo limite por envio")
                onActivated: index => section.form.set("timeoutSeconds", valueAt(index))
            }
        }
    }

    TSwitchRow {
        Layout.fillWidth: true
        title: qsTr("Pausar após %1 falhas seguidas").arg(App.webhooks.autoPauseFailures)
        info: qsTr("Evita que um servidor fora do ar atrase a transmissão. O envio nunca trava o vídeo.")
        checked: section.form.value("autoPause", true)
        onToggled: on => section.form.set("autoPause", on)
    }
}
