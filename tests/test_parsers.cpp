#include <QtTest>
#include "ControllerProxy.h"

using namespace ObservatoryMonitor;

// Replies marked "real" were captured from the OnStepX mount (OnStepG11) and the
// OCS controller (Triangulum) on 2026-12-27.
class TestParsers : public QObject
{
    Q_OBJECT

private slots:
    void parseDegrees_data();
    void parseDegrees();
    void parseShutterStatus_data();
    void parseShutterStatus();
    void parsePierSide_data();
    void parsePierSide();
};

void TestParsers::parseDegrees_data()
{
    QTest::addColumn<QString>("reply");
    QTest::addColumn<double>("expected");

    // real replies
    QTest::newRow("GZ high precision (real)") << "356*55:14#" << 356.0 + 55.0/60 + 14.0/3600;
    QTest::newRow("GA high precision (real)") << "+05*31:28#" << 5.0 + 31.0/60 + 28.0/3600;
    QTest::newRow("GD high precision (real)") << "+43*59:05#" << 43.0 + 59.0/60 + 5.0/3600;
    QTest::newRow("GR HH:MM:SS (real)")      << "16:14:48#"  << 16.0 + 14.0/60 + 48.0/3600;
    QTest::newRow("DZ decimal (real)")       << "307.770#"   << 307.77;

    // other LX200 formats
    QTest::newRow("apostrophe seconds")      << "-12*30'15#" << -(12.0 + 30.0/60 + 15.0/3600);
    QTest::newRow("low precision DD*MM")     << "+12*30#"    << 12.5;
    QTest::newRow("low precision HH:MM.T")   << "14:30.5#"   << 14.0 + 30.5/60;
    QTest::newRow("decimal seconds")         << "+05*31:28.5#" << 5.0 + 31.0/60 + 28.5/3600;
    QTest::newRow("negative below one deg")  << "-00*30:00#" << -0.5;
    QTest::newRow("no trailing hash")        << "356*55:14"  << 356.0 + 55.0/60 + 14.0/3600;

    // unparseable
    QTest::newRow("garbage")                 << "abc#"       << 0.0;
    QTest::newRow("empty")                   << ""           << 0.0;
}

void TestParsers::parseDegrees()
{
    QFETCH(QString, reply);
    QFETCH(double, expected);
    // QCOMPARE can't fuzzy-compare against exactly 0.0, so compare within 1e-9
    QVERIFY2(qAbs(ControllerProxy::parseDegrees(reply) - expected) < 1e-9,
             qPrintable(QString("got %1").arg(ControllerProxy::parseDegrees(reply), 0, 'f', 9)));
}

void TestParsers::parseShutterStatus_data()
{
    QTest::addColumn<QString>("reply");
    QTest::addColumn<QString>("expected");

    QTest::newRow("OCS closed (real)") << "i,CLOSED#"  << "Closed";
    QTest::newRow("OCS open")          << "i,OPEN#"    << "Open";
    QTest::newRow("OCS opening")       << "i,OPENING#" << "Opening";  // contains "OPEN"
    QTest::newRow("OCS closing")       << "i,CLOSING#" << "Closing";
    QTest::newRow("simulator open")    << "OPEN#"      << "Open";
    QTest::newRow("numeric opening")   << "2#"         << "Opening";
    QTest::newRow("numeric closed")    << "1#"         << "Closed";
    QTest::newRow("unknown")           << "i,MOVING#"  << "Unknown";
}

void TestParsers::parseShutterStatus()
{
    QFETCH(QString, reply);
    QFETCH(QString, expected);
    QCOMPARE(ControllerProxy::parseShutterStatus(reply), expected);
}

void TestParsers::parsePierSide_data()
{
    QTest::addColumn<QString>("reply");
    QTest::addColumn<QString>("expected");

    QTest::newRow("east")    << "E#" << "East";
    QTest::newRow("west")    << "W#" << "West";
    QTest::newRow("none")    << "N#" << "None";
    QTest::newRow("unknown") << "?#" << "Unknown";
    // sidereal time (the old, wrong :GS# command) must not read as a pier side
    QTest::newRow("sidereal time is not a side") << "03:57:41#" << "Unknown";
}

void TestParsers::parsePierSide()
{
    QFETCH(QString, reply);
    QFETCH(QString, expected);
    QCOMPARE(ControllerProxy::parsePierSide(reply), expected);
}

QTEST_MAIN(TestParsers)
#include "test_parsers.moc"
