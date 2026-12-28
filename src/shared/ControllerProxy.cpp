// SPDX-FileCopyrightText: 2026 Ed Lee
// SPDX-License-Identifier: GPL-3.0-only

#include "ControllerProxy.h"
#include <QRegularExpression>

namespace Astroit {

ControllerProxy::ControllerProxy(const QString& name, ControllerManager* manager, QObject* parent)
    : QObject(parent)
    , m_name(name)
    , m_manager(manager)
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

bool ControllerProxy::setValue(const QString& name, const QVariant& value)
{
    auto it = m_values.constFind(name);
    if (it != m_values.constEnd() && *it == value) return false;
    m_values.insert(name, value);
    emit valuesChanged();
    return true;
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

    // An angle that can't be parsed is ignored: the last known value stays
    auto setAngle = [&](const char* name, void (ControllerProxy::*changed)()) {
        bool ok = false;
        double degrees = parseDegrees(value, &ok);
        if (ok && setValue(name, degrees)) emit (this->*changed)();
    };

    if (command == ":DZ#" || command == ":GZ#") {  // dome (OCS) / mount (OnStepX) azimuth
        setAngle("Azimuth", &ControllerProxy::azimuthChanged);
    } else if (command == ":GA#") {
        setAngle("Altitude", &ControllerProxy::altitudeChanged);
    } else if (command == ":GR#") {
        setAngle("RA", &ControllerProxy::raChanged);  // hours
    } else if (command == ":GD#") {
        setAngle("Dec", &ControllerProxy::decChanged);
    } else if (command == ":RS#") {
        // the position first, so it's current when the status change is seen; it stays at the
        // last known one if the reply doesn't say (stopped part way, or an error)
        double position = parseShutterPosition(value);
        if (position >= 0.0) setValue("ShutterPosition", position);
        if (setValue("Shutter", parseShutterStatus(value))) emit shutterStatusChanged();
    } else if (command == ":Gm#") {
        // :Gm# is side of pier; :GS# is sidereal time, not pier side
        if (setValue("PierSide", parsePierSide(value))) emit sideOfPierChanged();
    } else {
        setValue(command, value);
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

double ControllerProxy::parseDegrees(const QString& value, bool* ok)
{
    if (ok) *ok = true;

    // Basic parser for LX200 formats: 
    // sDD*MM'SS# or DD.DDDD# or HH:MM:SS#
    
    // Strip trailing #
    QString clean = value;
    if (clean.endsWith('#')) clean.chop(1);
    
    // Try simple numeric first
    bool numeric;
    double d = clean.toDouble(&numeric);
    if (numeric) return d;
    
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

    if (ok) *ok = false;
    return 0.0;
}

QString ControllerProxy::parseShutterStatus(const QString& value)
{
    QString val = value.trimmed().toUpper();
    if (val.endsWith('#')) val.chop(1);

    // OCS (Roof.command.cpp): "<o|c|i>,<text>" for opening, closing or idle. The text is OPEN
    // or CLOSED at a limit switch, otherwise a message: "Travel: 45%", "No Error",
    // "Error: Open over time"... so only the whole words OPEN and CLOSED are positions.
    if (val.startsWith("O,")) return "Opening";
    if (val.startsWith("C,")) return "Closing";
    const bool idle = val.startsWith("I,");
    if (idle) val.remove(0, 2);

    // Plain words and numeric codes are also accepted
    if (val == "OPEN" || val == "0") return "Open";
    if (val == "CLOSED" || val == "1") return "Closed";
    if (val == "OPENING" || val == "2") return "Opening";
    if (val == "CLOSING" || val == "3") return "Closing";
    if (val == "STOPPED" || val == "4") return "Stopped";
    if (val.startsWith("ERROR") || val == "5") return "Error";
    // idle between the limits, without an error
    if (idle && (val == "NO ERROR" || val.startsWith("WARNING") || val.startsWith("WAITING"))) return "Stopped";
    return "Unknown";
}

double ControllerProxy::parseShutterPosition(const QString& value)
{
    const QString status = parseShutterStatus(value);
    if (status == "Open") return 100.0;
    if (status == "Closed") return 0.0;
    if (status != "Opening" && status != "Closing") return -1.0;

    // Progress of the move in hand: 100% is open when opening, closed when closing
    static const QRegularExpression re("TRAVEL:\\s*(-?\\d+)%", QRegularExpression::CaseInsensitiveOption);
    const QRegularExpressionMatch match = re.match(value);
    if (!match.hasMatch()) return -1.0;
    const double progress = qBound(0.0, match.captured(1).toDouble(), 100.0);
    return status == "Opening" ? progress : 100.0 - progress;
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

} // namespace Astroit
