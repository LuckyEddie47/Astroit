// SPDX-FileCopyrightText: 2026 Ed Lee
// SPDX-License-Identifier: GPL-3.0-only

#include "Application.h"
#include "Logger.h"
#include "WindowGeometry.h"
#include <QImageReader>
#include <QScreen>
#include <QStandardPaths>
#include <QDir>
#include <QFile>
#include <QFileInfo>
#include <QTimer>
#include <QCommandLineParser>
#include <QStyleHints>
#include <QIcon>
#include <QQmlContext>
#include <QtQml>
#include <iostream>

#ifdef Q_OS_UNIX
#include <unistd.h>
#endif

#include "ModelImporter.h"

namespace {

// The interface of a development build: build/src/resources/qml, refreshed by each build (see
// CLAUDE.md, "QML loading"). An installed copy has none. Never looked for relative to the
// working directory, or the interface would depend on where Astroit was started.
QString buildQmlDirectory()
{
    const QDir dir(QCoreApplication::applicationDirPath() + "/../resources/qml");
    return dir.exists("main.qml") ? dir.absolutePath() : QString();
}

} // namespace

namespace Astroit {

Application::Application(int& argc, char** argv)
    : m_app(argc, argv)
    , m_controllerListModel(nullptr)
{
    QCoreApplication::setApplicationName("astroit");
    QCoreApplication::setApplicationVersion(ASTROIT_VERSION);
    // matches packaging/linux/astroit.desktop, so Wayland shells find the icon
    QGuiApplication::setDesktopFileName("astroit");
    const QIcon icon(":/icons/astroit.png");
    if (icon.isNull()) qWarning("Application icon :/icons/astroit.png not found");
    QGuiApplication::setWindowIcon(icon);
    // darkTheme follows the desktop while the theme is "System"
    connect(QGuiApplication::styleHints(), &QStyleHints::colorSchemeChanged, this, [this] {
        if (theme() == "System") emit themeChanged();
    });
}

Application::~Application()
{
    Logger::instance().shutdown();
}

int Application::exec()
{
    if (!initialize()) {
        return 1;
    }

    return m_app.exec();
}

ControllerProxy* Application::getController(const QString& name)
{
    if (m_proxies.contains(name)) {
        return m_proxies[name];
    }

    if (m_controllerManager.getControllerNames().contains(name)) {
        ControllerProxy* proxy = new ControllerProxy(name, &m_controllerManager, this);
        m_proxies[name] = proxy;
        return proxy;
    }

    return nullptr;
}

void Application::saveConfig()
{
    QString error;
    if (!m_config.saveToFile(m_configPath, error)) {
        Logger::instance().error("Failed to save configuration: " + error);
    } else {
        Logger::instance().info("Configuration saved successfully to " + m_configPath);
    }
}

void Application::resetLayout()
{
    m_layout.reset();
    saveLayout();
}

void Application::saveLayout()
{
    // Update the banner: editing may have put right what was wrong, or the opposite
    QString problem;
    if (!m_layout.validate(&m_capabilities, problem)) Logger::instance().warning("Layout validation failed: " + problem);

    // Never save over a layout that couldn't be read, even if it has been corrected since
    if (!m_layoutProblem.isEmpty() && QFile::exists(m_layoutPath)) {
        Logger::instance().warning("Layout not saved, to keep the unreadable file " + m_layoutPath);
        emit layoutNotSaved(tr("%1 couldn't be read when Astroit started, and it won't be replaced. Correct it and "
                               "restart Astroit, or move it elsewhere and save again.").arg(m_layoutPath));
        return;
    }
    QString error;
    if (!m_layout.saveToFile(m_layoutPath, error)) {
        Logger::instance().error("Failed to save layout: " + error);
        emit layoutNotSaved(error);
    } else {
        Logger::instance().info("Layout saved successfully to " + m_layoutPath);
    }
}

QVariantMap Application::importModel(const QUrl& file)
{
    QString error;
    const QString path = file.toLocalFile();
    const QString copy = ModelImporter::import(path, m_configDir + "/models", error);
    if (copy.isEmpty()) {
        Logger::instance().warning("Failed to import model " + path + ": " + error);
        return {{"error", error}};
    }
    Logger::instance().info("Imported model " + path + " as models/" + copy);
    return {{"name", QFileInfo(path).completeBaseName()}, {"model", "models/" + copy}};
}

QVariantMap Application::importBackground(const QUrl& file)
{
    const QString path = file.toLocalFile();
    auto failed = [&](const QString& reason) -> QVariantMap {
        Logger::instance().warning("Failed to import background " + path + ": " + reason);
        return {{"error", reason}};
    };
    QImageReader image(path);
    if (!image.canRead()) return failed(image.errorString());
    QDir folder(m_configDir + "/backgrounds");
    if (!folder.mkpath(".")) return failed(tr("Can't create the folder %1").arg(folder.path()));

    const QFileInfo source(path);
    QString name = source.fileName();
    // choosing one that was imported before uses it as it is
    if (source.absolutePath() != folder.absolutePath()) {
        for (int n = 2; folder.exists(name); ++n)
            name = QString("%1 %2.%3").arg(source.completeBaseName()).arg(n).arg(source.suffix());
        QFile original(path);
        if (!original.copy(folder.filePath(name))) return failed(original.errorString());
    }
    Logger::instance().info("Imported background " + path + " as backgrounds/" + name);
    return {{"source", "backgrounds/" + name}};
}

void Application::setTheme(const QString& theme)
{
    if (m_config.gui().theme != theme) {
        GuiConfig gui = m_config.gui();
        gui.theme = theme;
        m_config.setGui(gui);
        emit themeChanged();
    }
}

bool Application::darkTheme() const
{
    const QString t = theme();
    if (t == "Light") return false;
    if (t == "System") return QGuiApplication::styleHints()->colorScheme() == Qt::ColorScheme::Dark;
    return true;   // "Dark", the default
}

void Application::setShowGauges(bool show)
{
    if (m_config.gui().showGauges != show) {
        GuiConfig gui = m_config.gui();
        gui.showGauges = show;
        m_config.setGui(gui);
        emit showGaugesChanged();
    }
}

void Application::setShow3DView(bool show)
{
    if (m_config.gui().show3DView != show) {
        GuiConfig gui = m_config.gui();
        gui.show3DView = show;
        m_config.setGui(gui);
        emit show3DViewChanged();
    }
}

void Application::setShowDashboard(bool show)
{
    if (m_showDashboard != show) {
        m_showDashboard = show;
        emit showDashboardChanged();
    }
}

void Application::setEditorMode(bool mode)
{
    if (m_editorMode != mode) {
        m_editorMode = mode;
        emit editorModeChanged();
    }
}

void Application::setSidebarWidth(int width)
{
    if (m_config.gui().sidebarWidth != width) {
        GuiConfig gui = m_config.gui();
        gui.sidebarWidth = width;
        m_config.setGui(gui);
        emit sidebarWidthChanged();
    }
}

void Application::setSceneEditorWidth(int width)
{
    width = qBound(GuiConfig::kMinSceneEditorWidth, width, GuiConfig::kMaxSceneEditorWidth);
    if (m_config.gui().sceneEditorWidth != width) {
        GuiConfig gui = m_config.gui();
        gui.sceneEditorWidth = width;
        m_config.setGui(gui);
        emit sceneEditorWidthChanged();
    }
}

QRect Application::savedWindow() const
{
    QList<QRect> screens;
    for (const QScreen* screen : QGuiApplication::screens())  // primary first
        screens << screen->availableGeometry();
    const QRect window = restoredWindowGeometry(m_config.gui().window, screens);
    return window.isValid() ? window : QRect(0, 0, 0, 0);
}

void Application::saveWindow(const QRect& window, bool maximized)
{
    GuiConfig gui = m_config.gui();
    if (!window.isValid() || (gui.window == window && gui.windowMaximized == maximized)) return;
    gui.window = window;
    gui.windowMaximized = maximized;
    m_config.setGui(gui);
    saveConfig();
}

void Application::setSidebarPosition(const QString& position)
{
    if (m_config.gui().sidebarPosition != position) {
        GuiConfig gui = m_config.gui();
        gui.sidebarPosition = position;
        m_config.setGui(gui);
        emit sidebarPositionChanged();
    }
}

void Application::setMqttHost(const QString& host)
{
    if (m_config.broker().host != host) {
        BrokerConfig broker = m_config.broker();
        broker.host = host;
        m_config.setBroker(broker);
        emit mqttHostChanged();
        updateBrokerConfig();
    }
}

void Application::setMqttPort(int port)
{
    if (m_config.broker().port != port) {
        BrokerConfig broker = m_config.broker();
        broker.port = port;
        m_config.setBroker(broker);
        emit mqttPortChanged();
        updateBrokerConfig();
    }
}

void Application::setMqttUsername(const QString& username)
{
    if (m_config.broker().username != username) {
        BrokerConfig broker = m_config.broker();
        broker.username = username;
        m_config.setBroker(broker);
        emit mqttUsernameChanged();
        updateBrokerConfig();
    }
}

void Application::setMqttPassword(const QString& password)
{
    if (m_config.broker().password != password) {
        BrokerConfig broker = m_config.broker();
        broker.password = password;
        m_config.setBroker(broker);
        emit mqttPasswordChanged();
        updateBrokerConfig();
    }
}

void Application::setMqttTimeout(double timeout)
{
    if (m_config.mqttTimeout() != timeout) {
        m_config.setMqttTimeout(timeout);
        emit mqttTimeoutChanged();
        updateBrokerConfig();
    }
}

void Application::setReconnectInterval(int interval)
{
    if (m_config.reconnectInterval() != interval) {
        m_config.setReconnectInterval(interval);
        emit reconnectIntervalChanged();
        updateBrokerConfig();
    }
}

void Application::updateBrokerConfig()
{
    m_controllerManager.updateBrokerConfig(m_config.broker(), m_config.mqttTimeout(), m_config.reconnectInterval());
}

bool Application::parseArguments()
{
    QCommandLineParser parser;
    parser.setApplicationDescription(tr("Monitors observatory equipment over MQTT"));
    parser.addHelpOption();
    parser.addVersionOption();
    const QCommandLineOption qmlDir("qml-dir", tr("Use the interface in <folder>, a changed copy of Astroit's "
                                                  "resources/qml, instead of the built-in one."), "folder");
    parser.addOption(qmlDir);
    parser.process(m_app);

    if (!parser.isSet(qmlDir)) {
        m_qmlDir = buildQmlDirectory();
        return true;
    }
    const QDir dir(parser.value(qmlDir));
    if (parser.value(qmlDir).isEmpty() || !dir.exists("main.qml")) {
        std::cerr << "--qml-dir: there is no main.qml in \"" << parser.value(qmlDir).toStdString() << "\"" << std::endl;
        return false;
    }
    m_qmlDir = dir.absolutePath();
    m_customQml = true;
    return true;
}

bool Application::initialize()
{
    if (!parseArguments()) return false;

    qmlRegisterType<ControllerProxy>("Astroit", 1, 0, "ControllerProxy");
    qmlRegisterUncreatableType<CapabilityRegistry>("Astroit", 1, 0, "CapabilityRegistry", "Access through app.caps");
    qmlRegisterUncreatableType<LayoutConfig>("Astroit", 1, 0, "LayoutConfig", "Access through app.layout");
    qmlRegisterUncreatableType<ValueMappingEngine>("Astroit", 1, 0, "ValueMappingEngine", "Access through app.valueMappingEngine");

    if (!setupPaths()) return false;
    if (!loadConfiguration()) return false;
    if (!setupLogger()) return false;

    Logger::instance().info("=================================================");
    Logger::instance().info("Astroit starting...");
    Logger::instance().info(QString("Qt version: %1").arg(QT_VERSION_STR));
    Logger::instance().info("=================================================");
    if (!m_migratedFrom.isEmpty())
        Logger::instance().info(QString("Copied settings from %1 to %2 (the app was renamed from observatory-monitor)")
                                .arg(m_migratedFrom, m_configDir));

    setupControllers();
    setupQml();

    m_controllerManager.connectAll();
    m_controllerManager.startPolling(1000, 5000);
    
    return true;
}

bool Application::setupPaths()
{
    m_configDir = QStandardPaths::writableLocation(QStandardPaths::AppConfigLocation);
    m_configPath = m_configDir + "/config.yaml";
    m_layoutPath = m_configDir + "/layout.yaml";
    m_capsPath = m_configDir + "/capabilities.yaml";

#ifdef Q_OS_LINUX
    if (getuid() == 0) {
        m_logDir = "/var/log/astroit";
    } else {
        QDir varLogDir("/var/log/astroit");
        QFileInfo varLogInfo("/var/log/astroit");
        if (varLogDir.exists() && varLogInfo.isWritable()) {
            m_logDir = "/var/log/astroit";
        } else {
            m_logDir = QStandardPaths::writableLocation(QStandardPaths::AppDataLocation) + "/logs";
        }
    }
#else
    m_logDir = QStandardPaths::writableLocation(QStandardPaths::AppDataLocation) + "/logs";
#endif

    QDir dir;
    // The app was called observatory-monitor before it became Astroit. On the first run
    // after that, copy the old settings across; the old folder is left as it was.
    if (!dir.exists(m_configDir)) {
        const QString legacyDir = QFileInfo(m_configDir).dir().filePath("observatory-monitor");
        if (QFileInfo(legacyDir).isDir() && dir.mkpath(m_configDir)) {
            for (const QString& name : {"config.yaml", "layout.yaml", "capabilities.yaml"}) {
                const QString from = legacyDir + "/" + name;
                if (QFile::exists(from) && !QFile::copy(from, m_configDir + "/" + name))
                    std::cerr << "Failed to copy " << from.toStdString() << std::endl;
            }
            m_migratedFrom = legacyDir;
        }
    }
    if (!dir.exists(m_configDir)) {
        if (!dir.mkpath(m_configDir)) {
            std::cerr << "Failed to create config directory: " << m_configDir.toStdString() << std::endl;
            return false;
        }
    }

    // Where users put their own part types and ready-made observatories; made so they can be found
    for (const QString& name : {partsDir(), scenesDir()}) {
        if (!dir.mkpath(name)) std::cerr << "Failed to create folder: " << name.toStdString() << std::endl;
    }

    if (!dir.exists(m_logDir)) {
        if (!dir.mkpath(m_logDir)) {
            std::cerr << "Failed to create log directory: " << m_logDir.toStdString() << std::endl;
            return false;
        }
    }

    return true;
}

bool Application::loadConfiguration()
{
    QString errorMessage;
    QFile configFile(m_configPath);

    if (!configFile.exists()) {
        m_config.setDefaults();
        if (!m_config.saveToFile(m_configPath, errorMessage)) {
            std::cerr << "Failed to create default config file: " << errorMessage.toStdString() << std::endl;
            return false;
        }
    } else {
        if (!m_config.loadFromFile(m_configPath, errorMessage)) {
            std::cerr << "Failed to load config file: " << errorMessage.toStdString() << std::endl;
            return false;
        }
    }

    // Load capabilities
    if (!QFile::exists(m_capsPath)) {
        m_capabilities.setDefaults();
        m_capabilities.saveToFile(m_capsPath, errorMessage);
    } else {
        m_capabilities.loadFromFile(m_capsPath, errorMessage);
    }

    // Load layout; its models are checked where the scene will load them from
    // (the config folder holds imported ones, and the user's own parts)
    m_layout.setModelSearchPaths({m_qmlDir.isEmpty() ? LayoutConfig::kModelResourceDir : m_qmlDir, m_configDir});
    if (!QFile::exists(m_layoutPath)) {
        m_layout.setDefaults();
        m_layout.saveToFile(m_layoutPath, errorMessage);
    } else {
        if (!m_layout.loadFromFile(m_layoutPath, errorMessage)) {
            std::cerr << "Failed to load layout file: " << errorMessage.toStdString() << std::endl;
            // Don't return false, just use defaults. saveLayout won't replace the file.
            m_layout.setDefaults();
            m_layoutProblem = tr("Your layout file can't be read, so the default layout is shown:\n%1\n\n%2\n\n"
                                 "Astroit won't change this file, so changes you make to the layout can't be saved. "
                                 "Correct the file and restart Astroit, or move it elsewhere to start a new layout.")
                                  .arg(m_layoutPath, errorMessage);
        } else if (!m_layout.validate(&m_capabilities, errorMessage)) {
            Logger::instance().error("Layout validation failed: " + errorMessage);
            // We don't revert to defaults here so the user can see the error banner 
            // and fix the layout in the editor.
        }
    }

    if (!m_config.validate(errorMessage)) {
        std::cerr << "Configuration validation failed: " << errorMessage.toStdString() << std::endl;
        return false;
    }

    return true;
}

bool Application::setupLogger()
{
    if (!Logger::instance().initialize(m_logDir,
                                      m_config.logging().debugEnabled,
                                      true,
                                      m_config.logging().maxTotalSizeMB)) {
        std::cerr << "Failed to initialize logger" << std::endl;
        return false;
    }
    return true;
}

QString Application::systemStatus() const
{
    SystemStatus s = m_controllerManager.getSystemStatus();
    switch (s) {
        case SystemStatus::AllConnected: return "All Connected";
        case SystemStatus::PartiallyConnected: return "Partially Connected";
        case SystemStatus::Disconnected: return "Disconnected";
        default: return "Unknown";
    }
}

void Application::setupControllers()
{
    m_controllerManager.loadControllersFromConfig(m_config);
    m_controllerListModel = new ControllerListModel(&m_controllerManager, this);
    
    connect(&m_controllerManager, &ControllerManager::systemStatusChanged, this, [this](SystemStatus status) {
        QString statusStr;
        switch (status) {
            case SystemStatus::AllConnected: statusStr = "AllConnected"; break;
            case SystemStatus::PartiallyConnected: statusStr = "PartiallyConnected"; break;
            case SystemStatus::Disconnected: statusStr = "Disconnected"; break;
        }
        Logger::instance().info(QString("System Status Changed: %1").arg(statusStr));
        emit systemStatusChanged();
    });

    connect(&m_controllerManager, &ControllerManager::controllerStatusChanged, this, [](const QString& name, ControllerStatus status) {
        Logger::instance().info(QString("Controller '%1' status changed").arg(name));
    });

    connect(&m_controllerManager, &ControllerManager::controllerEnabledChanged, this, [this](const QString& name, bool enabled) {
        QList<ControllerConfig> ctrls = m_config.controllers();
        for (int i = 0; i < ctrls.size(); ++i) {
            if (ctrls[i].name == name) {
                ctrls[i].enabled = enabled;
                break;
            }
        }
        m_config.setControllers(ctrls);
        saveConfig();
    });

    connect(&m_controllerManager, &ControllerManager::controllerDataUpdated, this, [](const QString& name, const QString& command, const QString& value) {
        Logger::instance().debug(QString("[%1] %2 = %3").arg(name, command, value));
    });
}

void Application::setupQml()
{
    using namespace Qt::StringLiterals;
    // Ensure all context properties are set before any QML is loaded
    m_engine.rootContext()->setContextProperty("app", this);
    m_engine.rootContext()->setContextProperty("caps", &m_capabilities);
    m_engine.rootContext()->setContextProperty("layout", &m_layout); // m_layout is always constructed before QML loads
    m_engine.rootContext()->setContextProperty("valueMappingEngine", &m_valueMappingEngine);
    m_engine.rootContext()->setContextProperty("controllerModel", m_controllerListModel);
    
    // The basic shapes, for the user's own part types ("import Astroit.Shapes"). The Astroit
    // module can't provide them: its qmldir gives paths outside the module's folder.
    for (const char* shape : {"ShapePart", "Box", "Cylinder", "Sphere", "Prism", "CornerPrism", "Walls"})
        qmlRegisterType(m_layout.partUrl(shape), "Astroit.Shapes", 1, 0, shape);

    // Prioritize local paths to avoid QRC warnings during development
    QStringList urls;
    
    if (!m_qmlDir.isEmpty()) {
        urls.append(QUrl::fromLocalFile(m_qmlDir + "/main.qml").toString());
        m_engine.addImportPath(m_qmlDir);
        m_engine.addImportPath(m_qmlDir + "/widgets");
    }

    // Then the compiled-in copy, where qt_add_qml_module puts it. Not in place of an interface
    // the user asked for: that has to be put right, not hidden.
    if (!m_customQml) urls.append("qrc" + LayoutConfig::kModelResourceDir + "/main.qml");
    
    connect(&m_engine, &QQmlApplicationEngine::objectCreated,
        &m_app, [this](QObject *obj, const QUrl &objUrl) {
            if (!obj) {
                Logger::instance().error(QString("Failed to create QML object from %1").arg(objUrl.toString()));
                // If this was our last attempt and we still have no root objects, exit
            } else {
                Logger::instance().info(QString("Successfully loaded QML from %1").arg(objUrl.toString()));
            }
        }, Qt::QueuedConnection);
    
    // Try to load them one by one
    for (const QString& urlStr : urls) {
        Logger::instance().info(QString("Attempting to load QML from: %1").arg(urlStr));
        m_engine.load(QUrl(urlStr));
        if (!m_engine.rootObjects().isEmpty()) {
            break;
        }
    }
    
    // Final check
    QTimer::singleShot(100, [this]() {
        if (m_engine.rootObjects().isEmpty()) {
            Logger::instance().error("All QML load attempts failed. Exiting.");
            QCoreApplication::exit(-1);
        }
    });
}

} // namespace Astroit
