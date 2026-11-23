#pragma once

#include "BibleSamples.h"
#include "BibleStore.h"
#include "FakeHost.h"
#include "LoadedVersions.h"
#include "ReadingHub.h"

#include <QSignalSpy>

#include <memory>

// Montagem comum dos testes do app/ da Bíblia: FakeHost com inputs "bible", o pacote mini
// instalado na pasta do host (sem rede), as versões em memória e o ReadingHub.
namespace take::biblia::test {

inline const QString Mini = QStringLiteral("mini");

inline Passage psalm23(int start = 1, int end = 6)
{
    return {Mini, QStringLiteral("PSA"), 23, start, end};
}

inline Passage john3(int start = 16, int end = 18)
{
    return {Mini, QStringLiteral("JHN"), 3, start, end};
}

// Telas de uma passagem do pacote mini (dividir ligado; um versículo por tela ou juntando).
inline QList<BibleScreen> screensOf(const Passage &passage, bool oneVerse = true)
{
    QList<Verse> verses;
    for (const Verse &verse : samples::miniPackage().chapter(passage.book, passage.chapter)) {
        if (verse.number >= passage.start && verse.end <= passage.end)
            verses.append(verse);
    }
    return BibleSlides::create(verses, true, oneVerse);
}

inline QString verseText(const QString &book, int chapter, int number)
{
    for (const Verse &verse : samples::miniPackage().chapter(book, chapter)) {
        if (verse.number == number)
            return verse.text;
    }
    return {};
}

struct HubFixture
{
    plugincommon::test::FakeHost host;
    std::unique_ptr<BibleStore> store;
    std::unique_ptr<LoadedVersions> versions;
    std::unique_ptr<ReadingHub> hub;

    HubFixture()
    {
        host.inputType = QStringLiteral("bible");
        store = std::make_unique<BibleStore>(host.storagePath() + QStringLiteral("/library"));
        versions = std::make_unique<LoadedVersions>(store.get());
        hub = std::make_unique<ReadingHub>(&host, versions.get(), store.get(),
            host.storagePath() + QStringLiteral("/frames"));
    }

    bool installMini()
    {
        const QByteArray bytes = samples::miniBytes();
        const DownloadedPackage package{bytes, PackageReader::read(bytes).value_or(BiblePackage()),
            QString::fromLatin1(samples::sha256Hex(bytes)), QString()};
        return store->install(package, QStringLiteral("sum-1"));
    }

    // Instala e espera a versão mini ficar em memória.
    bool loadMini()
    {
        if (!installMini())
            return false;
        QSignalSpy loaded(versions.get(), &LoadedVersions::loaded);
        versions->load(Mini);
        return versions->get(Mini) || loaded.wait();
    }

    // Inputs Bíblia na grade (ids 1..count), já sincronizados.
    void addInputs(int count)
    {
        for (InputId id = 1; id <= count; ++id)
            host.addInput(id);
        hub->syncInputs();
    }

    QVariantMap readingSavedIn(InputId input) const
    {
        for (const plugin::InputRef &ref : host.refs) {
            if (ref.id == input)
                return ref.state.value(QStringLiteral("reading")).toMap();
        }
        return {};
    }
};

} // namespace take::biblia::test
