#include "WindowPlacement.h"

#include <QFile>
#include <QTemporaryDir>
#include <QTest>

#include <memory>

using namespace take::meuhinario;

namespace {

const QRect Monitor(0, 0, 1920, 1080);
const QRect Fallback(100, 100, 1120, 700);

} // namespace

// A janela Hinário volta onde estava, a não ser que o lugar salvo já não sirva: fora das telas
// ligadas, menor que o mínimo ou com o arquivo estragado.
class TestWindowPlacement : public QObject
{
    Q_OBJECT

private slots:
    void init()
    {
        QVERIFY(m_dir.isValid());
        m_path = m_dir.filePath(QStringLiteral("window.json"));
        QFile::remove(m_path);
    }

    void savedRectIsRestored()
    {
        const QRect saved(300, 200, 1000, 640);
        placement().save(saved);
        QCOMPARE(placement().restore(Fallback), saved);
    }

    void rectOutsideAnyScreenFallsBack()
    {
        // Estava num segundo monitor, à direita, que foi desligado.
        placement().save(QRect(2200, 100, 1000, 640));
        QCOMPARE(placement().restore(Fallback), Fallback);
    }

    void tooSmallFallsBack()
    {
        placement().save(QRect(100, 100, WindowPlacement::MinimumSize.width() - 1, 640));
        QCOMPARE(placement().restore(Fallback), Fallback);
    }

    void corruptFileFallsBack()
    {
        QFile file(m_path);
        QVERIFY(file.open(QIODevice::WriteOnly));
        file.write("{ not json");
        file.close();
        QCOMPARE(placement().restore(Fallback), Fallback);
    }

private:
    WindowPlacement &placement()
    {
        m_placement = std::make_unique<WindowPlacement>(m_path, [] { return QList<QRect>{Monitor}; });
        return *m_placement;
    }

    QTemporaryDir m_dir;
    QString m_path;
    std::unique_ptr<WindowPlacement> m_placement;
};

QTEST_MAIN(TestWindowPlacement)
#include "tst_mh_windowplacement.moc"
