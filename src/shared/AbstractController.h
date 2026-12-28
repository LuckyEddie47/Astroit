// SPDX-FileCopyrightText: 2026 Ed Lee
// SPDX-License-Identifier: GPL-3.0-only

#ifndef ABSTRACTCONTROLLER_H
#define ABSTRACTCONTROLLER_H

#include <QObject>
#include <QString>
#include <functional>
#include "Types.h"

namespace ObservatoryMonitor {

// Callback type for command responses
// Parameters: command, response, success, errorCode
using ResponseCallback = std::function<void(const QString&, const QString&, bool, int)>;

// Controller status enumeration
enum class ControllerStatus {
    Disconnected,
    Connecting,
    Connected,
    Error
};

// Whether the device itself is up, from the retained "online"/"offline" message the
// MQTT plugin keeps on <prefix>/status (its will sets "offline" if it drops).
// Unknown: no status received yet, the monitor's own broker connection is down, or the
// device doesn't publish one.
enum class DeviceState {
    Unknown,
    Online,
    Offline
};

inline QString deviceStateToString(DeviceState state)
{
    switch (state) {
    case DeviceState::Online:  return "Online";
    case DeviceState::Offline: return "Offline";
    default:                   return "Unknown";
    }
}

class AbstractController : public QObject
{
    Q_OBJECT

public:
    explicit AbstractController(const QString& name, const QString& type, QObject* parent = nullptr)
        : QObject(parent), m_name(name), m_type(type) {}
    virtual ~AbstractController() = default;

    QString name() const { return m_name; }
    QString type() const { return m_type; }
    virtual ControllerStatus status() const = 0;
    virtual DeviceState deviceState() const { return DeviceState::Unknown; }

    virtual void connect() = 0;
    virtual void disconnect() = 0;

    virtual void sendCommand(const QString& command, ResponseCallback callback) = 0;

signals:
    void statusChanged(ControllerStatus status);
    void deviceStateChanged(DeviceState state);
    void dataUpdated(const QString& command, const QString& value);
    void errorOccurred(const QString& error);

protected:
    QString m_name;
    QString m_type;
};

} // namespace ObservatoryMonitor

#endif // ABSTRACTCONTROLLER_H
