#include "WindowPlacement.h"

#include <QFile>
#include <QTemporaryDir>
#include <QTest>

#include <memory>

using namespace fourclip::meuhinario;

namespace {

const QRect MainScreen(0, 0, 1920, 1080);
const QRect Projector(1920, 0, 1920, 1080); // segundo monitor, à direita: a saída do telão
const QSize DefaultSize(1120, 700);

} // namespace

// A janela Hinário abre na tela da janela principal: volta onde estava se o lugar salvo cai nela
// (e respeita o mínimo); senão, centrada nela. Nunca no monitor do telão.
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
        QCOMPARE(placement().restore(DefaultSize, MainScreen), saved);
    }

    void withoutSavedRectOpensCentered()
    {
        QCOMPARE(placement().restore(DefaultSize, MainScreen), QRect(400, 190, 1120, 700));
        // Tela deslocada (a principal à direita de outra) e menor que a janela.
        QCOMPARE(WindowPlacement::centered(DefaultSize, QRect(1920, 25, 1000, 600)), QRect(1920, 25, 1120, 700));
    }

    // Fechada no segundo monitor no ensaio; no evento ele é o telão em tela cheia.
    void rectOnAnotherScreenOpensOnTheMainScreen()
    {
        placement().save(QRect(Projector.x() + 200, 100, 1000, 640));
        QCOMPARE(placement().restore(DefaultSize, MainScreen), WindowPlacement::centered(DefaultSize, MainScreen));
    }

    void tooSmallFallsBack()
    {
        placement().save(QRect(100, 100, WindowPlacement::MinimumSize.width() - 1, 640));
        QCOMPARE(placement().restore(DefaultSize, MainScreen), WindowPlacement::centered(DefaultSize, MainScreen));
    }

    void corruptFileFallsBack()
    {
        QFile file(m_path);
        QVERIFY(file.open(QIODevice::WriteOnly));
        file.write("{ not json");
        file.close();
        QCOMPARE(placement().restore(DefaultSize, MainScreen), WindowPlacement::centered(DefaultSize, MainScreen));
    }

private:
    WindowPlacement &placement()
    {
        m_placement = std::make_unique<WindowPlacement>(m_path);
        return *m_placement;
    }

    QTemporaryDir m_dir;
    QString m_path;
    std::unique_ptr<WindowPlacement> m_placement;
};

QTEST_MAIN(TestWindowPlacement)
#include "tst_mh_windowplacement.moc"
