// SPDX-FileCopyrightText: 2026 Ed Lee
// SPDX-License-Identifier: GPL-3.0-only

#ifndef APPLICATION_H
#define APPLICATION_H

#include <QObject>
#include <QGuiApplication>
#include <QQmlApplicationEngine>
#include "Config.h"
#include "CapabilityRegistry.h"
#include "LayoutConfig.h"
#include "ControllerManager.h"
#include "ControllerListModel.h"
#include "ControllerProxy.h"

namespace Astroit {

class Application : public QObject
{
    Q_OBJECT
    Q_PROPERTY(QString systemStatus READ systemStatus NOTIFY systemStatusChanged)
    Q_PROPERTY(QString theme READ theme WRITE setTheme NOTIFY themeChanged)
    // the theme setting resolved to dark or light: "System" follows the desktop's colour scheme
    Q_PROPERTY(bool darkTheme READ darkTheme NOTIFY themeChanged)
    Q_PROPERTY(bool showGauges READ showGauges WRITE setShowGauges NOTIFY showGaugesChanged)
    Q_PROPERTY(bool show3DView READ show3DView WRITE setShow3DView NOTIFY show3DViewChanged)
    Q_PROPERTY(bool showDashboard READ showDashboard WRITE setShowDashboard NOTIFY showDashboardChanged)
    Q_PROPERTY(bool editorMode READ editorMode WRITE setEditorMode NOTIFY editorModeChanged)
    Q_PROPERTY(int sceneEditorWidth READ sceneEditorWidth WRITE setSceneEditorWidth NOTIFY sceneEditorWidthChanged)
    // Shown at startup if layout.yaml couldn't be read; empty otherwise
    Q_PROPERTY(QString layoutProblem READ layoutProblem CONSTANT)
    // The user's own part types (*.qml) and ready-made observatories (*.yaml)
    Q_PROPERTY(QString partsDir READ partsDir CONSTANT)
    Q_PROPERTY(QString scenesDir READ scenesDir CONSTANT)
    Q_PROPERTY(int sidebarWidth READ sidebarWidth WRITE setSidebarWidth NOTIFY sidebarWidthChanged)
    Q_PROPERTY(QString sidebarPosition READ sidebarPosition WRITE setSidebarPosition NOTIFY sidebarPositionChanged)

    // MQTT Broker Properties
    Q_PROPERTY(QString mqttHost READ mqttHost WRITE setMqttHost NOTIFY mqttHostChanged)
    Q_PROPERTY(int mqttPort READ mqttPort WRITE setMqttPort NOTIFY mqttPortChanged)
    Q_PROPERTY(QString mqttUsername READ mqttUsername WRITE setMqttUsername NOTIFY mqttUsernameChanged)
    Q_PROPERTY(QString mqttPassword READ mqttPassword WRITE setMqttPassword NOTIFY mqttPasswordChanged)
    Q_PROPERTY(double mqttTimeout READ mqttTimeout WRITE setMqttTimeout NOTIFY mqttTimeoutChanged)
    Q_PROPERTY(int reconnectInterval READ reconnectInterval WRITE setReconnectInterval NOTIFY reconnectIntervalChanged)

public:
    explicit Application(int& argc, char** argv);
    ~Application();

    int exec();

    Q_INVOKABLE Astroit::ControllerProxy* getController(const QString& name);
    Q_INVOKABLE void saveConfig();
    Q_INVOKABLE void saveLayout();
    // Replaces the scene and the Dashboard with the defaults, and saves
    Q_INVOKABLE void resetLayout();
    // Copies a glTF model into the config folder's "models". Returns name and model, for a
    // scene node, or error.
    Q_INVOKABLE QVariantMap importModel(const QUrl& file);
    // Copies an image into the config folder's "backgrounds", so it doesn't depend on where
    // the original is kept. Returns source, for LayoutConfig::backgroundSource, or error.
    Q_INVOKABLE QVariantMap importBackground(const QUrl& file);

    QString systemStatus() const;

    QString theme() const { return m_config.gui().theme; }
    void setTheme(const QString& theme);
    bool darkTheme() const;

    bool showGauges() const { return m_config.gui().showGauges; }
    void setShowGauges(bool show);

    bool show3DView() const { return m_config.gui().show3DView; }
    void setShow3DView(bool show);

    bool showDashboard() const { return m_showDashboard; }
    void setShowDashboard(bool show);

    bool editorMode() const { return m_editorMode; }
    void setEditorMode(bool mode);

    QString layoutProblem() const { return m_layoutProblem; }

    QString partsDir() const { return m_configDir + "/" + LayoutConfig::kPartsFolder; }
    QString scenesDir() const { return m_configDir + "/scenes"; }

    int sidebarWidth() const { return m_config.gui().sidebarWidth; }
    void setSidebarWidth(int width);
    int sceneEditorWidth() const { return m_config.gui().sceneEditorWidth; }
    void setSceneEditorWidth(int width);
    // Main window position and size (when not maximized) to reopen with, moved onto a screen
    // that exists; zero width if none was saved
    Q_INVOKABLE QRect savedWindow() const;
    Q_INVOKABLE bool savedWindowMaximized() const { return m_config.gui().windowMaximized; }
    // Remembers them in config.yaml, if they changed
    Q_INVOKABLE void saveWindow(const QRect& window, bool maximized);

    QString sidebarPosition() const { return m_config.gui().sidebarPosition; }
    void setSidebarPosition(const QString& position);

    // MQTT Broker Getters/Setters
    QString mqttHost() const { return m_config.broker().host; }
    void setMqttHost(const QString& host);

    int mqttPort() const { return m_config.broker().port; }
    void setMqttPort(int port);

    QString mqttUsername() const { return m_config.broker().username; }
    void setMqttUsername(const QString& username);

    QString mqttPassword() const { return m_config.broker().password; }
    void setMqttPassword(const QString& password);

    double mqttTimeout() const { return m_config.mqttTimeout(); }
    void setMqttTimeout(double timeout);

    int reconnectInterval() const { return m_config.reconnectInterval(); }
    void setReconnectInterval(int interval);

signals:
    void systemStatusChanged();
    void themeChanged();
    void showGaugesChanged();
    void show3DViewChanged();
    void showDashboardChanged();
    void editorModeChanged();
    void layoutNotSaved(const QString& reason);
    void sidebarWidthChanged();
    void sceneEditorWidthChanged();
    void sidebarPositionChanged();
    void mqttHostChanged();
    void mqttPortChanged();
    void mqttUsernameChanged();
    void mqttPasswordChanged();
    void mqttTimeoutChanged();
    void reconnectIntervalChanged();

private:
    bool initialize();
    bool parseArguments();
    bool setupPaths();
    bool loadConfiguration();
    bool setupLogger();
    void setupControllers();
    void setupQml();
    void updateBrokerConfig();

    QGuiApplication m_app;
    
    QString m_configDir;
    QString m_qmlDir;          // folder of the interface; empty for the compiled-in one
    bool m_customQml = false;  // chosen with --qml-dir
    QString m_migratedFrom;   // settings folder copied from on first run after the rename, if any
    QString m_configPath;
    QString m_layoutPath;
    QString m_layoutProblem;
    QString m_capsPath;
    QString m_logDir;
    
    Config m_config;
    CapabilityRegistry m_capabilities;
    LayoutConfig m_layout;
    ValueMappingEngine m_valueMappingEngine;
    ControllerManager m_controllerManager;
    ControllerListModel* m_controllerListModel;
    QHash<QString, ControllerProxy*> m_proxies;
    bool m_showDashboard = false;
    bool m_editorMode = false;

    // Keep last: members are destroyed in reverse order, and the QML must go before the
    // objects it uses (layout, capabilities, value mapping, ...)
    QQmlApplicationEngine m_engine;
};

} // namespace Astroit

#endif // APPLICATION_H
