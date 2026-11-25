#include "MediaCopier.h"

#include <QCoreApplication>
#include <QDir>
#include <QFile>
#include <QFileInfo>

#include <filesystem>
#include <system_error>

namespace fourclip {
namespace MediaCopier {

namespace {

// Q_DECLARE_TR_FUNCTIONS fixa o contexto: o lupdate grava o mesmo que o Text::tr() procura.
struct Text
{
    Q_DECLARE_TR_FUNCTIONS(MediaCopier)
};

struct Copy
{
    const Progress &progress;
    qint64 total = 0;
    qint64 copied = 0;
    QString *error = nullptr;

    Result failed(const QString &message)
    {
        *error = message;
        return Result::Failed;
    }

    Result stream(QFile &from, QFile &to)
    {
        QByteArray chunk;
        while (!(chunk = from.read(ChunkBytes)).isEmpty()) {
            if (to.write(chunk) != chunk.size())
                return failed(Text::tr("Não foi possível gravar %1 (%2).").arg(to.fileName(), to.errorString()));
            copied += chunk.size();
            if (!progress(copied, total))
                return Result::Cancelled;
        }
        if (from.error() != QFileDevice::NoError)
            return failed(Text::tr("Não foi possível ler %1 (%2).").arg(from.fileName(), from.errorString()));
        return Result::Done;
    }

    Result file(const PackedFile &packed)
    {
        QFile from(packed.source);
        if (!from.open(QIODevice::ReadOnly))
            return failed(Text::tr("Não foi possível ler %1 (%2).").arg(packed.source, from.errorString()));
        QFile part(packed.target + QLatin1String(PartSuffix));
        if (!part.open(QIODevice::WriteOnly | QIODevice::Truncate))
            return failed(Text::tr("Não foi possível gravar %1 (%2).").arg(part.fileName(), part.errorString()));
        const Result result = stream(from, part);
        // Descarrega o buffer antes de pôr a data: o close() gravaria o resto e a data de agora.
        if (result == Result::Done && part.flush())
            part.setFileTime(QFileInfo(packed.source).lastModified(), QFileDevice::FileModificationTime);
        part.close();
        if (result != Result::Done) {
            part.remove();
            return result;
        }
        return finish(part, packed.target);
    }

    // Põe o arquivo inteiro no nome final numa troca só (rename substitui o antigo, se houver,
    // de forma atômica): nunca há um instante sem nenhum dos dois.
    Result finish(QFile &part, const QString &target)
    {
        std::error_code code;
        std::filesystem::rename(std::filesystem::path(part.fileName().toStdU16String()),
                                std::filesystem::path(target.toStdU16String()), code);
        if (code) {
            part.remove();
            return failed(
                Text::tr("Não foi possível gravar %1 (%2).").arg(target, QString::fromStdString(code.message())));
        }
        return Result::Done;
    }
};

} // namespace

Result copy(const MediaPackPlan &plan, const Progress &progress, QString *error)
{
    if (!QDir().mkpath(plan.folder)) {
        *error = Text::tr("Não foi possível criar a pasta %1.").arg(plan.folder);
        return Result::Failed;
    }
    Copy copy{progress, plan.bytesToCopy(), 0, error};
    for (const PackedFile &packed : plan.files) {
        if (packed.isUpToDate())
            continue;
        const Result result = copy.file(packed);
        if (result != Result::Done)
            return result;
    }
    return Result::Done;
}

} // namespace MediaCopier
} // namespace fourclip
