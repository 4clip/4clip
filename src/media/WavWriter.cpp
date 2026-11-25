#include "WavWriter.h"

#include "RecordingSettings.h"

#include <QCoreApplication>

#include <algorithm>
#include <cmath>

namespace fourclip {

namespace {

static_assert(WavWriter::BitsPerSample == RecordingSettings::WavBitsPerSample);
static_assert(WavWriter::Channels == RecordingSettings::WavChannels);

// Q_DECLARE_TR_FUNCTIONS fixa o contexto: o lupdate grava o mesmo que o Text::tr() procura.
struct Text
{
    Q_DECLARE_TR_FUNCTIONS(WavWriter)
};

constexpr float FullScale = 8388607.0f; // 2^23 - 1
constexpr quint16 PcmFormat = 1;
constexpr quint32 FormatChunkBytes = 16;
constexpr qint64 RiffSizeOffset = 4;
constexpr qint64 DataSizeOffset = 40;
constexpr quint64 SilenceBlockFrames = 4096;

void putLe16(QByteArray &bytes, quint16 value)
{
    bytes.append(char(value & 0xFF));
    bytes.append(char((value >> 8) & 0xFF));
}

void putLe32(QByteArray &bytes, quint32 value)
{
    for (int shift = 0; shift < 32; shift += 8)
        bytes.append(char((value >> shift) & 0xFF));
}

void putSample(char *out, float value)
{
    const auto sample = qint32(std::lrintf(std::clamp(value, -1.0f, 1.0f) * FullScale));
    out[0] = char(sample & 0xFF);
    out[1] = char((sample >> 8) & 0xFF);
    out[2] = char((sample >> 16) & 0xFF);
}

} // namespace

WavWriter::WavWriter(quint64 maxDataBytes)
    : m_maxDataBytes(maxDataBytes)
{
}

WavWriter::~WavWriter()
{
    close();
}

bool WavWriter::open(const QString &path, int sampleRate)
{
    close();
    m_dataBytes = 0;
    m_error.clear();
    m_file.setFileName(path);
    if (!m_file.open(QIODevice::WriteOnly | QIODevice::Truncate))
        return fail(Text::tr("não foi possível criar o arquivo (%1)").arg(m_file.errorString()));
    return writeHeader(sampleRate);
}

bool WavWriter::writeHeader(int sampleRate)
{
    QByteArray header;
    header.reserve(HeaderBytes);
    header.append("RIFF", 4);
    putLe32(header, quint32(HeaderBytes - 8));
    header.append("WAVEfmt ", 8);
    putLe32(header, FormatChunkBytes);
    putLe16(header, PcmFormat);
    putLe16(header, quint16(Channels));
    putLe32(header, quint32(sampleRate));
    putLe32(header, quint32(sampleRate) * BytesPerFrame);
    putLe16(header, quint16(BytesPerFrame));
    putLe16(header, quint16(BitsPerSample));
    header.append("data", 4);
    putLe32(header, 0);
    return writeData(header);
}

bool WavWriter::append(const float *interleaved, int frames)
{
    if (!isOpen() || frames <= 0)
        return isOpen();
    const quint64 fitting = framesThatFit(quint64(frames));
    QByteArray bytes(qsizetype(fitting * BytesPerFrame), Qt::Uninitialized);
    for (quint64 i = 0; i < fitting * Channels; ++i)
        putSample(bytes.data() + i * 3, interleaved[i]);
    if (!writeData(bytes))
        return false;
    m_dataBytes += quint64(bytes.size());
    if (fitting < quint64(frames))
        return fail(Text::tr("o WAV chegou ao limite de 4 GB"));
    return true;
}

bool WavWriter::appendSilence(quint64 frames)
{
    if (!isOpen())
        return false;
    const quint64 fitting = framesThatFit(frames);
    const QByteArray block(qsizetype(SilenceBlockFrames * BytesPerFrame), '\0');
    for (quint64 left = fitting; left > 0;) {
        const quint64 count = std::min(left, SilenceBlockFrames);
        if (!writeData(block.first(qsizetype(count * BytesPerFrame))))
            return false;
        m_dataBytes += count * BytesPerFrame;
        left -= count;
    }
    if (fitting < frames)
        return fail(Text::tr("o WAV chegou ao limite de 4 GB"));
    return true;
}

bool WavWriter::updateHeader()
{
    if (!isOpen())
        return false;
    QByteArray riffSize;
    putLe32(riffSize, quint32(m_dataBytes + HeaderBytes - 8));
    QByteArray dataSize;
    putLe32(dataSize, quint32(m_dataBytes));
    const qint64 end = m_file.pos();
    const bool ok = m_file.seek(RiffSizeOffset) && m_file.write(riffSize) == riffSize.size()
                    && m_file.seek(DataSizeOffset) && m_file.write(dataSize) == dataSize.size() && m_file.seek(end)
                    && m_file.flush();
    return ok || fail(Text::tr("não foi possível gravar no disco (%1)").arg(m_file.errorString()));
}

void WavWriter::close()
{
    if (!isOpen())
        return;
    updateHeader();
    m_file.close();
}

bool WavWriter::writeData(const QByteArray &bytes)
{
    if (m_file.write(bytes) == bytes.size())
        return true;
    return fail(Text::tr("não foi possível gravar no disco (%1)").arg(m_file.errorString()));
}

bool WavWriter::fail(const QString &reason)
{
    m_error = reason;
    return false;
}

quint64 WavWriter::framesThatFit(quint64 frames) const
{
    const quint64 room = m_dataBytes >= m_maxDataBytes ? 0 : (m_maxDataBytes - m_dataBytes) / BytesPerFrame;
    return std::min(frames, room);
}

} // namespace fourclip
