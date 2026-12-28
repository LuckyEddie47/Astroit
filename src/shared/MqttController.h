// SPDX-FileCopyrightText: 2026 Ed Lee
// SPDX-License-Identifier: GPL-3.0-only

#ifndef MQTTCONTROLLER_H
#define MQTTCONTROLLER_H

#include "AbstractController.h"
#include "MqttClient.h"
#include "ControllerPoller.h"
#include "Config.h"

namespace ObservatoryMonitor {

class MqttController : public AbstractController
{
    Q_OBJECT

public:
    MqttController(const ControllerConfig& config, const BrokerConfig& broker, 
                   double timeout, int reconnectInterval, QObject* parent = nullptr);
    ~MqttController() override;

    ControllerStatus status() const override { return m_status; }
    DeviceState deviceState() const override { return m_deviceState; }

    // A <prefix>/status payload: "online" -> Online, "offline" -> Offline (any case),
    // anything else, including an empty (cleared) message, -> Unknown
    static DeviceState parseDeviceState(const QString& payload);

    void connect() override;
    void disconnect() override;

    void sendCommand(const QString& command, ResponseCallback callback) override;

    void updateConfig(const BrokerConfig& broker, double timeout, int reconnectInterval);

    void startPolling(int fastPollMs, int slowPollMs);
    void stopPolling();

    // Accessors for polling data
    CachedValue getCachedValue(const QString& command) const;
    QHash<QString, CachedValue> getAllCachedValues() const;

private slots:
    void onMqttConnected();
    void onMqttDisconnected();
    void onMqttError(const QString& error);
    void onDataUpdated(const QString& command, const QString& value);
    void onDeviceStatusReceived(const QString& payload);
    void onStatusWaitTimeout();

private:
    void updateStatus(ControllerStatus status);
    void updateDeviceState(DeviceState state);
    // after each (re)connect, hold polling until the device's retained status says whether
    // anything will answer, or until kStatusWaitMs passes without one
    void waitForDeviceStatus();

    MqttClient* m_mqttClient;
    ControllerPoller* m_poller;
    QTimer* m_statusWaitTimer;
    static constexpr int kStatusWaitMs = 1500;
    ControllerStatus m_status;
    DeviceState m_deviceState;
};

} // namespace ObservatoryMonitor

#endif // MQTTCONTROLLER_H
