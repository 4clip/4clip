#include "PluginLog.h"

#include <QtTest>

using fourclip::PluginLog;

class TestPluginLog : public QObject
{
    Q_OBJECT

private slots:
    void splitsLinesAcrossChunks()
    {
        PluginLog log;
        log.append("primeira\nseg");
        QCOMPARE(log.lines(), QStringList{QStringLiteral("primeira")});
        log.append("unda\r\n");
        QCOMPARE(log.lines(), (QStringList{QStringLiteral("primeira"), QStringLiteral("segunda")}));
    }

    void flushKeepsUnfinishedLine()
    {
        PluginLog log;
        log.append("sem fim");
        log.flush();
        QCOMPARE(log.lines(), QStringList{QStringLiteral("sem fim")});
    }

    void keepsOnlyTheLastLines()
    {
        PluginLog log;
        for (int i = 0; i < PluginLog::MaxLines + 10; ++i)
            log.append(QByteArray::number(i) + '\n');
        QCOMPARE(log.lines().size(), PluginLog::MaxLines);
        QCOMPARE(log.lines().first(), QStringLiteral("10"));
    }

    void cutsLongLines()
    {
        PluginLog log;
        log.append(QByteArray(PluginLog::MaxLineLength * 2, 'x') + '\n');
        QCOMPARE(log.lines().first().size(), PluginLog::MaxLineLength);
    }
};

QTEST_GUILESS_MAIN(TestPluginLog)
#include "tst_ext_pluginlog.moc"
