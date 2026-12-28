// SPDX-FileCopyrightText: 2026 Ed Lee
// SPDX-License-Identifier: GPL-3.0-only

#include "ControllerProxy.h"
#include <QRegularExpression>

namespace ObservatoryMonitor {

ControllerProxy::ControllerProxy(const QString& name, ControllerManager* manager, QObject* parent)
    : QObject(parent)
    , m_name(name)
    , m_manager(manager)
    , m_azimuth(0.0)
    , m_altitude(0.0)
    , m_ra(0.0)
    , m_dec(0.0)
    , m_shutterStatus("Unknown")
    , m_sideOfPier("Unknown")
    , m_stale(true)
{
    if (m_manager) {
        connect(m_manager, &ControllerManager::controllerDataUpdated,
                this, &ControllerProxy::onDataUpdated);
        connect(m_manager, &ControllerManager::controllerStatusChanged,
                this, &ControllerProxy::onStatusChanged);
        connect(m_manager, &ControllerManager::controllerDeviceStateChanged,
                this, [this](const QString& name, DeviceState) {
            if (name != m_name) return;
            emit deviceStateChanged();
            updateStale();
        });
        connect(m_manager, &ControllerManager::controllerEnabledChanged,
                this, [this](const QString& name, bool) {
            if (name == m_name) updateStale();
        });
        m_stale = !m_manager->isControllerReachable(m_name);
    }
}

QVariant ControllerProxy::getProperty(const QString& name) const
{
    return m_properties.value(name);
}

QString ControllerProxy::status() const
{
    if (!m_manager) return "Unknown";
    ControllerStatus s = m_manager->getControllerStatus(m_name);
    switch (s) {
        case ControllerStatus::Disconnected: return "Disconnected";
        case ControllerStatus::Connecting:   return "Connecting";
        case ControllerStatus::Connected:    return "Connected";
        case ControllerStatus::Error:        return "Error";
        default:                             return "Unknown";
    }
}

QString ControllerProxy::deviceState() const
{
    return deviceStateToString(m_manager ? m_manager->getControllerDeviceState(m_name) : DeviceState::Unknown);
}

void ControllerProxy::onDataUpdated(const QString& controllerName, const QString& command, const QString& value)
{
    if (controllerName != m_name) return;

    m_lastUpdate = QDateTime::currentDateTime();
    emit lastUpdateChanged();

    if (!m_receivedCommands.contains(command)) {
        m_receivedCommands << command;
        emit receivedCommandsChanged();
    }

    // Update generic property map
    if (m_properties.value(command) != value) {
        m_properties[command] = value;
        emit propertyChanged(command, value);
    }

    if (command == ":DZ#" || command == ":GZ#") {
        double val = parseDegrees(value);
        if (val != m_azimuth) {
            m_azimuth = val;
            emit azimuthChanged();
        }
    } else if (command == ":GA#") {
        double val = parseDegrees(value);
        if (val != m_altitude) {
            m_altitude = val;
            emit altitudeChanged();
        }
    } else if (command == ":GR#") {
        // RA is usually in HH:MM:SS format
        // For now just store as a double if it's numeric, or we'll need a better parser
        double val = parseDegrees(value);
        if (val != m_ra) {
            m_ra = val;
            emit raChanged();
        }
    } else if (command == ":GD#") {
        double val = parseDegrees(value);
        if (val != m_dec) {
            m_dec = val;
            emit decChanged();
        }
    } else if (command == ":RS#") {
        QString status = parseShutterStatus(value);
        if (status != m_shutterStatus) {
            m_shutterStatus = status;
            emit shutterStatusChanged();
        }
    } else if (command == ":Gm#") {
        // :Gm# is side of pier; :GS# is sidereal time, not pier side
        QString side = parsePierSide(value);
        if (side != m_sideOfPier) {
            m_sideOfPier = side;
            emit sideOfPierChanged();
        }
    }
}

void ControllerProxy::onStatusChanged(const QString& name, ControllerStatus status)
{
    if (name == m_name) {
        emit statusChanged();
        updateStale();
    }
}

void ControllerProxy::updateStale()
{
    bool stale = !m_manager || !m_manager->isControllerReachable(m_name);
    if (stale != m_stale) {
        m_stale = stale;
        emit staleChanged();
    }
}

double ControllerProxy::parseDegrees(const QString& value)
{
    // Basic parser for LX200 formats: 
    // sDD*MM'SS# or DD.DDDD# or HH:MM:SS#
    
    // Strip trailing #
    QString clean = value;
    if (clean.endsWith('#')) clean.chop(1);
    
    // Try simple numeric first
    bool ok;
    double d = clean.toDouble(&ok);
    if (ok) return d;
    
    // Sexagesimal: sDD*MM, sDD*MM'SS, sDD*MM:SS (OnStepX high precision), HH:MM:SS, HH:MM.T,
    // with optional decimal seconds. The sign is taken from the text so "-00*30:00" stays negative.
    static const QRegularExpression re(
        "^([-+]?)(\\d+)[*°:](\\d+(?:\\.\\d+)?)(?:['’:](\\d+(?:\\.\\d+)?))?[\"”]?$");
    QRegularExpressionMatch match = re.match(clean.trimmed());
    if (match.hasMatch()) {
        double sign = match.captured(1) == "-" ? -1.0 : 1.0;
        double whole = match.captured(2).toDouble();
        double min = match.captured(3).toDouble();
        double sec = match.captured(4).isEmpty() ? 0.0 : match.captured(4).toDouble();
        return sign * (whole + min / 60.0 + sec / 3600.0);
    }

    return 0.0;
}

QString ControllerProxy::parseShutterStatus(const QString& value)
{
    // OCS replies like "i,CLOSED#"; numeric codes are also accepted.
    // Check the -ING states first: "OPENING" contains "OPEN".
    QString val = value.toUpper();
    if (val.startsWith('2') || val.contains("OPENING")) return "Opening";
    if (val.startsWith('3') || val.contains("CLOSING")) return "Closing";
    if (val.startsWith('0') || val.contains("OPEN")) return "Open";
    if (val.startsWith('1') || val.contains("CLOSED")) return "Closed";
    if (val.startsWith('4') || val.contains("STOPPED")) return "Stopped";
    if (val.startsWith('5') || val.contains("ERROR")) return "Error";
    return "Unknown";
}

QString ControllerProxy::parsePierSide(const QString& value)
{
    // :Gm# replies with a single letter: E, W or N (no pier side, e.g. at home)
    QString val = value.trimmed().toUpper();
    if (val.startsWith('E')) return "East";
    if (val.startsWith('W')) return "West";
    if (val.startsWith('N')) return "None";
    return "Unknown";
}

} // namespace ObservatoryMonitor
