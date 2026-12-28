// SPDX-FileCopyrightText: 2026 Ed Lee
// SPDX-License-Identifier: GPL-3.0-only

#ifndef CONTROLLERPROXY_H
#define CONTROLLERPROXY_H

#include <QObject>
#include <QString>
#include <QVariant>
#include <QStringList>
#include <QDateTime>
#include "ControllerManager.h"

namespace ObservatoryMonitor {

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
    // commands that have had at least one reply, e.g. ":DZ#"; kept across disconnects, so the
    // UI can tell a last-known value from one that was never received
    Q_PROPERTY(QStringList receivedCommands READ receivedCommands NOTIFY receivedCommandsChanged)

public:
    explicit ControllerProxy(const QString& name, ControllerManager* manager, QObject* parent = nullptr);

    Q_INVOKABLE QVariant getProperty(const QString& name) const;
    QString name() const { return m_name; }
    double azimuth() const { return m_azimuth; }
    double altitude() const { return m_altitude; }
    double ra() const { return m_ra; }
    double dec() const { return m_dec; }
    QString status() const;
    QString deviceState() const;
    bool stale() const { return m_stale; }
    QDateTime lastUpdate() const { return m_lastUpdate; }
    QString shutterStatus() const { return m_shutterStatus; }
    QString sideOfPier() const { return m_sideOfPier; }
    QStringList receivedCommands() const { return m_receivedCommands; }

    // LX200 reply parsers (public and static so they can be unit tested)
    // Accepts DD.DDD, sDD*MM, sDD*MM'SS, sDD*MM:SS, HH:MM:SS and HH:MM.T; 0.0 if unparseable
    static double parseDegrees(const QString& value);
    // :RS# reply, e.g. "i,CLOSED#" or "2#" -> "Open", "Closed", "Opening", ... or "Unknown"
    static QString parseShutterStatus(const QString& value);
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
    void receivedCommandsChanged();
    void propertyChanged(const QString& name, const QVariant& value);

private slots:
    void onDataUpdated(const QString& controllerName, const QString& command, const QString& value);
    void onStatusChanged(const QString& name, ControllerStatus status);

private:
    void updateStale();

    QString m_name;
    ControllerManager* m_manager;
    
    double m_azimuth;
    double m_altitude;
    double m_ra;
    double m_dec;
    QString m_shutterStatus;
    QString m_sideOfPier;
    QHash<QString, QVariant> m_properties;
    bool m_stale;
    QDateTime m_lastUpdate;
    QStringList m_receivedCommands;
};

} // namespace ObservatoryMonitor

#endif // CONTROLLERPROXY_H
