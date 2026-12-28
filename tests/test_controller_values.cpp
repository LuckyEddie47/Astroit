// SPDX-FileCopyrightText: 2026 Ed Lee
// SPDX-License-Identifier: GPL-3.0-only

#include <QtTest>
#include "CapabilityRegistry.h"
#include "ControllerManager.h"
#include "ControllerProxy.h"

using namespace Astroit;

// ControllerProxy::values, the named values the sidebar, dashboard and 3D scene all read
class TestControllerValues : public QObject
{
    Q_OBJECT

private slots:
    void parsesRepliesIntoNamedValues();
    void absentUntilReceived();
    void keepsLastValueOnBadReply();
    void shutterKeepsPositionWhenStopped();
    void ignoresOtherControllers();
    void notifiesOnlyOnChange();
    void keepsUnknownCommandReplies();
    void everyDefaultCapabilityGetsAValue();
};

void TestControllerValues::parsesRepliesIntoNamedValues()
{
    ControllerManager manager;
    ControllerProxy dome("Observatory", &manager);
    ControllerProxy mount("Telescope", &manager);

    emit manager.controllerDataUpdated("Observatory", ":DZ#", "306.640");
    emit manager.controllerDataUpdated("Observatory", ":RS#", "i,CLOSED");
    emit manager.controllerDataUpdated("Telescope", ":GZ#", "100*30:00");
    emit manager.controllerDataUpdated("Telescope", ":GA#", "+60*30:00");
    emit manager.controllerDataUpdated("Telescope", ":GR#", "16:30:00");
    emit manager.controllerDataUpdated("Telescope", ":GD#", "-00*30:00");
    emit manager.controllerDataUpdated("Telescope", ":Gm#", "E");

    QCOMPARE(dome.values().value("Azimuth"), QVariant(306.64));
    QCOMPARE(dome.values().value("Shutter"), QVariant("Closed"));
    QCOMPARE(mount.values().value("Azimuth"), QVariant(100.5));
    QCOMPARE(mount.values().value("Altitude"), QVariant(60.5));
    QCOMPARE(mount.values().value("RA"), QVariant(16.5));
    QCOMPARE(mount.values().value("Dec"), QVariant(-0.5));
    QCOMPARE(mount.values().value("PierSide"), QVariant("East"));

    // the individual properties read the same values
    QCOMPARE(mount.azimuth(), 100.5);
    QCOMPARE(dome.shutterStatus(), QString("Closed"));
}

void TestControllerValues::absentUntilReceived()
{
    ControllerManager manager;
    ControllerProxy mount("Telescope", &manager);
    QVERIFY(mount.values().isEmpty());
    QCOMPARE(mount.shutterStatus(), QString("Unknown"));

    // a real zero counts as received
    emit manager.controllerDataUpdated("Telescope", ":GZ#", "000*00:00");
    QCOMPARE(mount.values().value("Azimuth"), QVariant(0.0));
    QVERIFY(!mount.values().contains("Altitude"));
}

void TestControllerValues::keepsLastValueOnBadReply()
{
    ControllerManager manager;
    ControllerProxy mount("Telescope", &manager);
    emit manager.controllerDataUpdated("Telescope", ":GA#", "garbage");
    QVERIFY(!mount.values().contains("Altitude"));

    emit manager.controllerDataUpdated("Telescope", ":GA#", "+45*00:00");
    emit manager.controllerDataUpdated("Telescope", ":GA#", "");
    QCOMPARE(mount.altitude(), 45.0);
}

void TestControllerValues::shutterKeepsPositionWhenStopped()
{
    ControllerManager manager;
    ControllerProxy dome("Observatory", &manager);
    emit manager.controllerDataUpdated("Observatory", ":RS#", "i,No Error");
    QVERIFY(!dome.values().contains("ShutterPosition"));

    emit manager.controllerDataUpdated("Observatory", ":RS#", "o,Travel: 40%");
    emit manager.controllerDataUpdated("Observatory", ":RS#", "i,Error: Open over time");
    QCOMPARE(dome.values().value("ShutterPosition"), QVariant(40.0));
    QCOMPARE(dome.shutterStatus(), QString("Error"));
}

void TestControllerValues::ignoresOtherControllers()
{
    ControllerManager manager;
    ControllerProxy mount("Telescope", &manager);
    emit manager.controllerDataUpdated("Observatory", ":DZ#", "10.0");
    QVERIFY(mount.values().isEmpty());
}

void TestControllerValues::notifiesOnlyOnChange()
{
    ControllerManager manager;
    ControllerProxy mount("Telescope", &manager);
    QSignalSpy values(&mount, &ControllerProxy::valuesChanged);
    QSignalSpy azimuth(&mount, &ControllerProxy::azimuthChanged);
    emit manager.controllerDataUpdated("Telescope", ":GZ#", "010*00:00");
    emit manager.controllerDataUpdated("Telescope", ":GZ#", "010*00:00");
    QCOMPARE(values.count(), 1);
    QCOMPARE(azimuth.count(), 1);
}

void TestControllerValues::keepsUnknownCommandReplies()
{
    ControllerManager manager;
    ControllerProxy mount("Telescope", &manager);
    emit manager.controllerDataUpdated("Telescope", ":GT#", "60.1");
    QCOMPARE(mount.values().value(":GT#"), QVariant("60.1"));
}

// A property offered in the editors must be one its command's reply fills in
void TestControllerValues::everyDefaultCapabilityGetsAValue()
{
    ControllerManager manager;
    CapabilityRegistry caps;
    for (const QString& type : {QString("Observatory"), QString("Telescope")}) {
        ControllerProxy proxy(type, &manager);
        for (const PropertyDefinition& prop : caps.getProperties(type)) {
            // valid for every command: an angle, and the numeric code for a closed shutter
            emit manager.controllerDataUpdated(type, prop.command, "1");
            QVERIFY2(proxy.values().contains(prop.name), qPrintable(type + "." + prop.name));
        }
    }
    // the OCS is polled with :DZ#, not :GZ#
    QCOMPARE(caps.getProperty("Observatory", "Azimuth").value("command").toString(), QString(":DZ#"));
}

QTEST_MAIN(TestControllerValues)
#include "test_controller_values.moc"
