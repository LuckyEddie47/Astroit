// SPDX-FileCopyrightText: 2026 Ed Lee
// SPDX-License-Identifier: GPL-3.0-only

#include <QtTest>
#include "MqttController.h"
#include "ControllerManager.h"

using namespace ObservatoryMonitor;

// Device online/offline state from the MQTT plugin's <prefix>/status topic
class TestDeviceState : public QObject
{
    Q_OBJECT

private slots:
    void parseDeviceState_data();
    void parseDeviceState();
    void isReachable_data();
    void isReachable();
};

void TestDeviceState::parseDeviceState_data()
{
    QTest::addColumn<QString>("payload");
    QTest::addColumn<int>("expected");

    // what the plugin publishes (retained "online", will "offline")
    QTest::newRow("online")        << "online"    << int(DeviceState::Online);
    QTest::newRow("offline")       << "offline"   << int(DeviceState::Offline);
    QTest::newRow("upper case")    << "ONLINE"    << int(DeviceState::Online);
    QTest::newRow("whitespace")    << " offline\n" << int(DeviceState::Offline);
    // a cleared retained message, or anything else
    QTest::newRow("empty")         << ""          << int(DeviceState::Unknown);
    QTest::newRow("other text")    << "rebooting" << int(DeviceState::Unknown);
    QTest::newRow("prefix only")   << "on"        << int(DeviceState::Unknown);
}

void TestDeviceState::parseDeviceState()
{
    QFETCH(QString, payload);
    QFETCH(int, expected);
    QCOMPARE(int(MqttController::parseDeviceState(payload)), expected);
}

void TestDeviceState::isReachable_data()
{
    QTest::addColumn<bool>("enabled");
    QTest::addColumn<int>("status");
    QTest::addColumn<int>("deviceState");
    QTest::addColumn<bool>("expected");

    QTest::newRow("connected, online")          << true  << int(ControllerStatus::Connected)    << int(DeviceState::Online)  << true;
    QTest::newRow("connected, no status")       << true  << int(ControllerStatus::Connected)    << int(DeviceState::Unknown) << true;
    QTest::newRow("connected, device offline")  << true  << int(ControllerStatus::Connected)    << int(DeviceState::Offline) << false;
    QTest::newRow("broker disconnected")        << true  << int(ControllerStatus::Disconnected) << int(DeviceState::Unknown) << false;
    QTest::newRow("connecting")                 << true  << int(ControllerStatus::Connecting)   << int(DeviceState::Unknown) << false;
    QTest::newRow("error")                      << true  << int(ControllerStatus::Error)        << int(DeviceState::Unknown) << false;
    QTest::newRow("disabled")                   << false << int(ControllerStatus::Connected)    << int(DeviceState::Online)  << false;
}

void TestDeviceState::isReachable()
{
    QFETCH(bool, enabled);
    QFETCH(int, status);
    QFETCH(int, deviceState);
    QFETCH(bool, expected);

    ControllerInfo info;
    info.enabled = enabled;
    info.status = ControllerStatus(status);
    info.deviceState = DeviceState(deviceState);
    QCOMPARE(info.isReachable(), expected);
}

QTEST_MAIN(TestDeviceState)
#include "test_device_state.moc"
