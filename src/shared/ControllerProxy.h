// SPDX-FileCopyrightText: 2026 Ed Lee
// SPDX-License-Identifier: GPL-3.0-only

#ifndef CONTROLLERPROXY_H
#define CONTROLLERPROXY_H

#include <QObject>
#include <QString>
#include <QVariant>
#include <QVariantMap>
#include <QDateTime>
#include "ControllerManager.h"

namespace Astroit {

class ControllerProxy : public QObject
{
    Q_OBJECT
    Q_PROPERTY(QString name READ name CONSTANT)
    Q_PROPERTY(double azimuth READ azimuth NOTIFY azimuthChanged)
    Q_PROPERTY(double altitude READ altitude NOTIFY altitudeChanged)
    Q_PROPERTY(double ra READ ra NOTIFY raChanged)
    Q_PROPERTY(double dec READ dec NOTIFY decChanged)
    Q_PROPERTY(QString status READ status NOTIFY statusChanged)
    Q_PROPERTY(QString deviceState READ deviceState NOTIFY deviceStateChanged)
    // true while the values aren't being updated: the device reports offline, the broker
    // connection is down or (re)connecting, or the controller is disabled
    Q_PROPERTY(bool stale READ stale NOTIFY staleChanged)
    // time of the last reply received from the device; invalid if none yet
    Q_PROPERTY(QDateTime lastUpdate READ lastUpdate NOTIFY lastUpdateChanged)
    Q_PROPERTY(QString shutterStatus READ shutterStatus NOTIFY shutterStatusChanged)
    Q_PROPERTY(QString sideOfPier READ sideOfPier NOTIFY sideOfPierChanged)
    // The controller's parsed values by property name, as used in "<Controller>.<Property>"
    // links: Azimuth, Altitude, RA, Dec, ShutterPosition (numbers), Shutter, PierSide (text). This is the one
    // source for the sidebar, the dashboard widgets and the 3D scene. A property is absent until
    // a valid reply for it arrives, and is kept across disconnects as the last known value.
    // Replies to any other command are stored as received, under the command itself (":XX#").
    Q_PROPERTY(QVariantMap values READ values NOTIFY valuesChanged)

public:
    explicit ControllerProxy(const QString& name, ControllerManager* manager, QObject* parent = nullptr);

    QString name() const { return m_name; }
    double azimuth() const { return m_values.value("Azimuth", 0.0).toDouble(); }
    double altitude() const { return m_values.value("Altitude", 0.0).toDouble(); }
    double ra() const { return m_values.value("RA", 0.0).toDouble(); }
    double dec() const { return m_values.value("Dec", 0.0).toDouble(); }
    QString status() const;
    QString deviceState() const;
    bool stale() const { return m_stale; }
    QDateTime lastUpdate() const { return m_lastUpdate; }
    QString shutterStatus() const { return m_values.value("Shutter", "Unknown").toString(); }
    QString sideOfPier() const { return m_values.value("PierSide", "Unknown").toString(); }
    QVariantMap values() const { return m_values; }

    // LX200 reply parsers (public and static so they can be unit tested)
    // Accepts DD.DDD, sDD*MM, sDD*MM'SS, sDD*MM:SS, HH:MM:SS and HH:MM.T; 0.0 if unparseable,
    // with *ok (if given) set to false
    static double parseDegrees(const QString& value, bool* ok = nullptr);
    // :RS# reply, e.g. "i,CLOSED#" or "2#" -> "Open", "Closed", "Opening", ... or "Unknown"
    static QString parseShutterStatus(const QString& value);
    // :RS# reply -> how far open, 0 (closed) to 100 (open), or -1 if the reply doesn't say
    static double parseShutterPosition(const QString& value);
    // :Gm# reply "E#", "W#" or "N#" -> "East", "West", "None" or "Unknown"
    static QString parsePierSide(const QString& value);

signals:
    void azimuthChanged();
    void altitudeChanged();
    void raChanged();
    void decChanged();
    void statusChanged();
    void deviceStateChanged();
    void staleChanged();
    void lastUpdateChanged();
    void shutterStatusChanged();
    void sideOfPierChanged();
    void valuesChanged();

private slots:
    void onDataUpdated(const QString& controllerName, const QString& command, const QString& value);
    void onStatusChanged(const QString& name, ControllerStatus status);

private:
    void updateStale();
    // Stores a value; returns true (and emits valuesChanged) if it's new or different
    bool setValue(const QString& name, const QVariant& value);

    QString m_name;
    ControllerManager* m_manager;
    
    QVariantMap m_values;
    bool m_stale;
    QDateTime m_lastUpdate;
};

} // namespace Astroit

#endif // CONTROLLERPROXY_H
