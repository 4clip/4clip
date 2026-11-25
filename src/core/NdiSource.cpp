#include "NdiSource.h"

#include <QCoreApplication>

namespace fourclip {

namespace {

// Q_DECLARE_TR_FUNCTIONS fixa o contexto: o lupdate grava o mesmo que o Text::tr() procura.
struct Text
{
    Q_DECLARE_TR_FUNCTIONS(NdiSource)
};

const QString NameKey = QStringLiteral("ndiName");
const QString BandwidthKey = QStringLiteral("bandwidth");
const QString ReceiveAudioKey = QStringLiteral("receiveAudio");
const QString TallyKey = QStringLiteral("tally");

const QString High = QStringLiteral("high");
const QString Low = QStringLiteral("low");

} // namespace

NdiSource NdiSource::fromSettings(const QVariantMap &settings)
{
    NdiSource source;
    source.ndiName = settings.value(NameKey).toString().trimmed();
    source.bandwidth = settings.value(BandwidthKey).toString() == Low ? Bandwidth::Low : Bandwidth::High;
    source.receiveAudio = settings.value(ReceiveAudioKey, true).toBool();
    source.tally = settings.value(TallyKey, true).toBool();
    return source;
}

QVariantMap NdiSource::toSettings() const
{
    return {
        {NameKey, ndiName},
        {BandwidthKey, bandwidth == Bandwidth::Low ? Low : High},
        {ReceiveAudioKey, receiveAudio},
        {TallyKey, tally},
    };
}

QString NdiSource::problem() const
{
    if (ndiName.trimmed().isEmpty())
        return Text::tr("Escolha uma fonte NDI na lista.");
    return {};
}

} // namespace fourclip
