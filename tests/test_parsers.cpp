// SPDX-FileCopyrightText: 2026 Ed Lee
// SPDX-License-Identifier: GPL-3.0-only

#include <QtTest>
#include "ControllerProxy.h"
#include "MqttClient.h"

using namespace Astroit;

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
    void parseShutterPosition_data();
    void parseShutterPosition();
    void parsePierSide_data();
    void parsePierSide();
    void parseEcho_data();
    void parseEcho();
    void shutterStatusFromEcho();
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
    // the rest of the OCS firmware's replies (Roof.command.cpp, Strings_en.h)
    QTest::newRow("OCS moving open")   << "o,Travel: 45%#" << "Opening";
    QTest::newRow("OCS moving closed") << "c,Travel: 45%#" << "Closing";
    QTest::newRow("OCS just started")  << "o,CLOSED#"      << "Opening";
    QTest::newRow("OCS part way")      << "i,No Error#"    << "Stopped";
    QTest::newRow("OCS waiting")       << "i,Waiting for mount to park#"      << "Stopped";
    QTest::newRow("OCS warning")       << "i,Warning: Already open#"          << "Stopped";
    QTest::newRow("OCS open fault")    << "i,Error: Open over time#"          << "Error";
    QTest::newRow("OCS unsafe")        << "i,Error: Open while unsafe#"       << "Error";
    QTest::newRow("OCS limit fault")   << "i,Error: Closed/opened limit sw on#" << "Error";
}

void TestParsers::parseShutterStatus()
{
    QFETCH(QString, reply);
    QFETCH(QString, expected);
    QCOMPARE(ControllerProxy::parseShutterStatus(reply), expected);
}

void TestParsers::parseShutterPosition_data()
{
    QTest::addColumn<QString>("reply");
    QTest::addColumn<double>("expected");

    QTest::newRow("closed")         << "i,CLOSED#"      << 0.0;
    QTest::newRow("open")           << "i,OPEN#"        << 100.0;
    QTest::newRow("opening")        << "o,Travel: 30%#" << 30.0;
    QTest::newRow("closing")        << "c,Travel: 30%#" << 70.0;   // 30% of the way to closed
    QTest::newRow("over 100%")      << "o,Travel: 108%#" << 100.0; // time based, can overrun
    QTest::newRow("below 0%")       << "c,Travel: -3%#" << 100.0;
    QTest::newRow("just started")   << "o,CLOSED#"      << -1.0;
    QTest::newRow("part way")       << "i,No Error#"    << -1.0;
    QTest::newRow("fault")          << "i,Error: Open over time#" << -1.0;
}

void TestParsers::parseShutterPosition()
{
    QFETCH(QString, reply);
    QFETCH(double, expected);
    QCOMPARE(ControllerProxy::parseShutterPosition(reply), expected);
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

void TestParsers::parseEcho_data()
{
    QTest::addColumn<QString>("message");
    QTest::addColumn<bool>("hasReply");
    QTest::addColumn<QString>("command");
    QTest::addColumn<QString>("reply");

    QTest::newRow("dome azimuth (real)")
        << "Received: :DZ#, Response: 307.770#, Source: MQTT" << true << ":DZ#" << "307.770";
    QTest::newRow("roof status with comma (real)")
        << "Received: :RS#, Response: i,CLOSED#, Source: MQTT" << true << ":RS#" << "i,CLOSED";
    QTest::newRow("declination (real)")
        << "Received: :GD#, Response: +43*59:05#, Source: MQTT" << true << ":GD#" << "+43*59:05";
    QTest::newRow("command with comma")
        << "Received: :SUX1,V0#, Response: 1, Source: MQTT" << true << ":SUX1,V0#" << "1";
    QTest::newRow("empty reply")
        << "Received: :XX#, Response: , Source: MQTT" << true << ":XX#" << "";
    // the plugin's echo messages that carry no reply
    QTest::newRow("command from another channel")
        << "Received: :GR#, Source: OTHER" << false << "" << "";
    QTest::newRow("rejected")
        << "Rejected: :GR#xx, Response: 0, Source: MQTT (too long)" << false << "" << "";
    QTest::newRow("ignored retained")
        << "Ignored: :GR#, Source: MQTT (retained, not run)" << false << "" << "";
    QTest::newRow("not an echo")
        << "online" << false << "" << "";
}

void TestParsers::parseEcho()
{
    QFETCH(QString, message);
    QFETCH(bool, hasReply);
    QFETCH(QString, command);
    QFETCH(QString, reply);

    QString gotCommand, gotReply;
    QCOMPARE(MqttClient::parseEcho(message, gotCommand, gotReply), hasReply);
    if (hasReply) {
        QCOMPARE(gotCommand, command);
        QCOMPARE(gotReply, reply);
    }
}

// The whole path for the OCS roof: echo message -> reply -> shutter status
void TestParsers::shutterStatusFromEcho()
{
    QString command, reply;
    QVERIFY(MqttClient::parseEcho("Received: :RS#, Response: i,CLOSED#, Source: MQTT", command, reply));
    QCOMPARE(ControllerProxy::parseShutterStatus(reply), QString("Closed"));
    QVERIFY(MqttClient::parseEcho("Received: :RS#, Response: i,OPEN#, Source: MQTT", command, reply));
    QCOMPARE(ControllerProxy::parseShutterStatus(reply), QString("Open"));
}

QTEST_MAIN(TestParsers)
#include "test_parsers.moc"
