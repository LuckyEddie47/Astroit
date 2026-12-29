// SPDX-FileCopyrightText: 2026 Ed Lee
// SPDX-License-Identifier: GPL-3.0-only

#include "LayoutConfig.h"
#include "CapabilityRegistry.h"
#include <yaml-cpp/yaml.h>
#include <QFile>
#include <QSet>
#include <QFileInfo>
#include <QDir>
#include <QDebug>
#include <QColor>
#include <QSaveFile>
#include <QRegularExpression>

namespace Astroit {

// qt_add_qml_module stores resources/qml/*.qml here (see the generated .qrc)
const QString LayoutConfig::kModelResourceDir = QStringLiteral(":/qt/qml/Astroit/resources/qml");

// A model's path on disk or in the resources (":/..."); empty if it doesn't exist
QString LayoutConfig::findModel(const QString& model) const
{
    QStringList candidates;
    if (model.startsWith("qrc:")) {
        candidates << model.mid(3);    // "qrc:/x" -> ":/x"
    } else if (model.startsWith(":/") || QDir::isAbsolutePath(model)) {
        candidates << model;
    } else {
        for (const QString& dir : m_modelSearchPaths) candidates << QDir(dir).filePath(model);
    }
    for (const QString& path : candidates) {
        if (QFile::exists(path)) return path;
    }
    return {};
}

const QString LayoutConfig::kPartsFolder = QStringLiteral("parts");

bool LayoutConfig::modelExists(const QString& model) const
{
    if (model.isEmpty() || model.startsWith('#')) return true;           // built-in primitive
    static const QRegularExpression data("\\.(glb|gltf|mesh)$", QRegularExpression::CaseInsensitiveOption);
    return data.match(model).hasMatch() ? !findModel(model).isEmpty() : !partUrl(model).isEmpty();
}

QUrl LayoutConfig::partUrl(const QString& model) const
{
    const QString file = model.endsWith(".qml") ? model : model + ".qml";
    const QString name = file.startsWith(kPartsFolder + "/") ? file.mid(kPartsFolder.size() + 1) : file;
    static const QRegularExpression folder("[/\\\\:]");
    if (name.contains(folder)) return {};
    return modelUrl(file);
}

QVariantList LayoutConfig::partsIn(const QString& dir) const
{
    QVariantList parts;
    for (const QFileInfo& info : QDir(dir).entryInfoList({"*.qml"}, QDir::Files, QDir::Name | QDir::IgnoreCase))
        parts << QVariantMap{{"name", info.completeBaseName()}, {"model", kPartsFolder + "/" + info.fileName()}};
    return parts;
}

QUrl LayoutConfig::modelUrl(const QString& model) const
{
    const QString path = findModel(model);
    if (path.startsWith(":/")) return QUrl("qrc" + path);
    return path.isEmpty() ? QUrl() : QUrl::fromLocalFile(QFileInfo(path).absoluteFilePath());
}

LayoutConfig::LayoutConfig(QObject* parent)
    : QObject(parent)
{
    setDefaults();
}

void LayoutConfig::setDefaults()
{
    m_backgroundSource = "";
    m_backgroundColor = "transparent";
    m_backgroundFill = "fill";
    m_sidebarColor = "";
    m_snapToGrid = true;
    setDefaultWidgets();
    setDefaultSidebar();
    setDefaultScene();
}

void LayoutConfig::reset()
{
    m_replacedScenes.append(m_sceneNodes);
    setDefaults();
    emitSettingsChanged();
    emit widgetsChanged();
    emit sidebarChanged();
    emit sceneNodesChanged();
}

void LayoutConfig::setBackgroundSource(const QString& source)
{
    if (m_backgroundSource != source) {
        m_backgroundSource = source;
        emit backgroundSourceChanged();
    }
}

// A mistyped colour changes nothing
static bool usableOrEmpty(const QString& color)
{
    return color.isEmpty() || QColor::isValidColorName(color);
}

void LayoutConfig::setBackgroundColor(const QString& color)
{
    const QString value = color.isEmpty() ? QStringLiteral("transparent") : color;
    if (m_backgroundColor != value && usableOrEmpty(value)) {
        m_backgroundColor = value;
        emit backgroundColorChanged();
    }
}

static const QStringList kBackgroundFills{"fill", "fit", "stretch", "tile", "center"};

void LayoutConfig::setBackgroundFill(const QString& fill)
{
    if (m_backgroundFill != fill && kBackgroundFills.contains(fill)) {
        m_backgroundFill = fill;
        emit backgroundFillChanged();
    }
}

void LayoutConfig::setSidebarColor(const QString& color)
{
    if (m_sidebarColor != color && usableOrEmpty(color)) {
        m_sidebarColor = color;
        emit sidebarColorChanged();
    }
}

void LayoutConfig::setSnapToGrid(bool snap)
{
    if (m_snapToGrid != snap) {
        m_snapToGrid = snap;
        emit snapToGridChanged();
    }
}

void LayoutConfig::emitSettingsChanged()
{
    emit backgroundSourceChanged();
    emit backgroundColorChanged();
    emit backgroundFillChanged();
    emit sidebarColorChanged();
    emit snapToGridChanged();
}

QUrl LayoutConfig::imageUrl(const QString& source) const
{
    if (source.isEmpty()) return {};
    if (source.contains("://") || source.startsWith("file:") || source.startsWith("qrc:")) return QUrl(source);
    const QUrl url = modelUrl(source); // looked up in the same folders
    // a missing file still gets a URL, so that loading it reports the problem
    return url.isEmpty() ? QUrl::fromLocalFile(source) : url;
}

void LayoutConfig::setDefaultSidebar()
{
    auto widget = [](const char* type, const char* id, const char* label, const char* property) {
        WidgetConfig w;
        w.type = type;
        w.id = id;
        w.label = label;
        w.propertyLink = property;
        return w;
    };
    WidgetConfig observatory = widget("Values", "sidebar_observatory", "Observatory", "");
    observatory.properties = {"Observatory.Azimuth", "Observatory.Shutter"};
    WidgetConfig telescope = widget("Values", "sidebar_telescope", "Telescope", "");
    telescope.properties = {"Telescope.Azimuth", "Telescope.Altitude", "Telescope.RA", "Telescope.Dec", "Telescope.PierSide"};
    WidgetConfig dome = widget("Analog", "sidebar_dome_azimuth", "Dome Azimuth", "Observatory.Azimuth");
    WidgetConfig mount = widget("Analog", "sidebar_mount_azimuth", "Mount Azimuth", "Telescope.Azimuth");
    mount.color = "blue";
    WidgetConfig altitude = widget("Level", "sidebar_altitude", "Altitude", "Telescope.Altitude");
    for (WidgetConfig* gauge : {&dome, &mount, &altitude}) gauge->background = "transparent";
    m_sidebar = {observatory, widget("Shutter", "sidebar_shutter", "Shutter Status", "Observatory.Shutter"),
                 telescope, dome, mount, altitude};
}

void LayoutConfig::resetSidebar()
{
    setDefaultSidebar();
    emit sidebarChanged();
}

void LayoutConfig::setDefaultWidgets()
{
    m_widgets.clear();
    
    WidgetConfig w1;
    w1.type = "Numeric";
    w1.id = "dome_az";
    w1.label = "Dome Azimuth";
    w1.x = 50;
    w1.y = 50;
    w1.propertyLink = "Observatory.Azimuth";
    m_widgets.append(w1);
    
    WidgetConfig w2;
    w2.type = "Numeric";
    w2.id = "mount_az";
    w2.label = "Mount Azimuth";
    w2.x = 200;
    w2.y = 50;
    w2.propertyLink = "Telescope.Azimuth";
    m_widgets.append(w2);
    
    WidgetConfig w3;
    w3.type = "Numeric";
    w3.id = "mount_alt";
    w3.label = "Mount Altitude";
    w3.x = 50;
    w3.y = 150;
    w3.propertyLink = "Telescope.Altitude";
    m_widgets.append(w3);
}

void LayoutConfig::setDefaultScene()
{
    m_sceneNodes.clear();

    // Default 3D Scene setup. The origin is where the telescope attaches to the mount,
    // so pier, mount and tube all have offset 0; the dome (radius 1) stands 0.4 below it.
    SceneNodeConfig dome;
    dome.id = "dome";
    dome.model = "Dome.qml";
    dome.offset = QVector3D(0, -0.4f, 0);
    dome.motion.type = "rotation";
    dome.motion.axis = QVector3D(0, 1, 0);
    dome.motion.propertyLink = "Observatory.Azimuth";
    dome.motion.mapping.type = "linear";
    dome.motion.mapping.inMin = 0;
    dome.motion.mapping.inMax = 360;
    dome.motion.mapping.outMin = 0;
    dome.motion.mapping.outMax = -360;
    m_sceneNodes.append(dome);

    SceneNodeConfig pier;
    pier.id = "pier";
    pier.model = "Pier.qml";
    pier.controller = "Telescope"; // it doesn't move, but belongs with the mount
    m_sceneNodes.append(pier);

    SceneNodeConfig mount;
    mount.id = "mount";
    mount.model = "MountAzimuth.qml";
    mount.motion.type = "rotation";
    mount.motion.axis = QVector3D(0, 1, 0);
    mount.motion.propertyLink = "Telescope.Azimuth";
    mount.motion.mapping.type = "linear";
    mount.motion.mapping.inMin = 0;
    mount.motion.mapping.inMax = 360;
    mount.motion.mapping.outMin = 0;
    mount.motion.mapping.outMax = -360;
    m_sceneNodes.append(mount);

    SceneNodeConfig tube;
    tube.id = "tube";
    tube.parentId = "mount";
    tube.model = "Tube.qml";
    tube.motion.type = "rotation";
    tube.motion.axis = QVector3D(1, 0, 0);
    tube.motion.propertyLink = "Telescope.Altitude";
    tube.motion.mapping.type = "linear";
    tube.motion.mapping.inMin = 0;
    tube.motion.mapping.inMax = 90;
    tube.motion.mapping.outMin = 0;
    tube.motion.mapping.outMax = -90;
    m_sceneNodes.append(tube);
}

// Zero or negative sizes would hide a part or turn it inside out
static QVector3D usableSize(const QVector3D& size)
{
    auto usable = [](float v) { return v >= 0.001f ? v : 0.001f; };
    return {usable(size.x()), usable(size.y()), usable(size.z())};
}

static QString usableColor(const QString& color)
{
    return QColor::isValidColorName(color) ? color : QString();
}

static QVector3D parseVector(const YAML::Node& node, const QVector3D& fallback)
{
    if (!node) return fallback;
    return {node[0].as<float>(), node[1].as<float>(), node[2].as<float>()};
}

// Applies the keys present in config, as given by QML, to a node
static void applyNodeConfig(SceneNodeConfig& s, const QVariantMap& config)
{
    if (config.contains("model")) s.model = config["model"].toString();
    if (config.contains("parent")) s.parentId = config["parent"].toString();
    if (config.contains("offset")) s.offset = config["offset"].value<QVector3D>();
    if (config.contains("rotation")) s.rotation = config["rotation"].value<QVector3D>();
    if (config.contains("size")) s.size = usableSize(config["size"].value<QVector3D>());
    if (config.contains("pivot")) s.pivot = config["pivot"].value<QVector3D>();
    if (config.contains("modelRotation")) s.modelRotation = config["modelRotation"].value<QVector3D>();
    if (config.contains("color")) {
        // a mistyped colour leaves the part as it was
        const QString color = config["color"].toString();
        if (color.isEmpty() || QColor::isValidColorName(color)) s.color = color;
    }
    if (config.contains("encloses")) s.encloses = config["encloses"].toBool();
    if (config.contains("controller")) s.controller = config["controller"].toString();

    if (config.contains("motion")) {
        QVariantMap m = config["motion"].toMap();
        if (m.contains("type")) s.motion.type = m["type"].toString();
        if (m.contains("axis")) s.motion.axis = m["axis"].value<QVector3D>();
        if (m.contains("property")) s.motion.propertyLink = m["property"].toString();

        if (m.contains("mapping")) {
            QVariantMap map = m["mapping"].toMap();
            if (map.contains("type")) s.motion.mapping.type = map["type"].toString();
            if (map.contains("in_min")) s.motion.mapping.inMin = map["in_min"].toDouble();
            if (map.contains("in_max")) s.motion.mapping.inMax = map["in_max"].toDouble();
            if (map.contains("out_min")) s.motion.mapping.outMin = map["out_min"].toDouble();
            if (map.contains("out_max")) s.motion.mapping.outMax = map["out_max"].toDouble();
        }
    }
}

static MappingDefinition parseMapping(const YAML::Node& node) {
    MappingDefinition m;
    if (!node) return m;
    if (node["type"]) m.type = QString::fromStdString(node["type"].as<std::string>());
    if (node["in_min"]) m.inMin = node["in_min"].as<double>();
    if (node["in_max"]) m.inMax = node["in_max"].as<double>();
    if (node["out_min"]) m.outMin = node["out_min"].as<double>();
    if (node["out_max"]) m.outMax = node["out_max"].as<double>();
    if (node["true_pattern"]) m.truePattern = QString::fromStdString(node["true_pattern"].as<std::string>());
    return m;
}

static void emitMapping(YAML::Emitter& out, const MappingDefinition& m) {
    if (m.type.isEmpty() || m.type == "none") return;
    out << YAML::Key << "mapping" << YAML::Value << YAML::BeginMap;
    out << YAML::Key << "type" << YAML::Value << m.type.toStdString();
    if (m.type == "linear") {
        out << YAML::Key << "in_min" << YAML::Value << m.inMin;
        out << YAML::Key << "in_max" << YAML::Value << m.inMax;
        out << YAML::Key << "out_min" << YAML::Value << m.outMin;
        out << YAML::Key << "out_max" << YAML::Value << m.outMax;
    } else if (m.type == "binary") {
        if (!m.truePattern.isEmpty()) out << YAML::Key << "true_pattern" << YAML::Value << m.truePattern.toStdString();
    }
    out << YAML::EndMap;
}

static QVariantList toVariant(const QList<WidgetConfig>& widgets)
{
    QVariantList list;
    for (const auto& w : widgets) {
        QVariantMap map;
        map["type"] = w.type;
        map["id"] = w.id;
        map["label"] = w.label;
        map["x"] = w.x;
        map["y"] = w.y;
        map["width"] = w.width;
        map["height"] = w.height;
        if (!qIsNaN(w.min)) map["min"] = w.min;
        if (!qIsNaN(w.max)) map["max"] = w.max;
        map["property"] = w.propertyLink;
        map["properties"] = w.properties;
        map["background"] = w.background;
        map["color"] = w.color;
        
        QVariantMap mapping;
        mapping["type"] = w.mapping.type;
        mapping["in_min"] = w.mapping.inMin;
        mapping["in_max"] = w.mapping.inMax;
        mapping["out_min"] = w.mapping.outMin;
        mapping["out_max"] = w.mapping.outMax;
        mapping["true_pattern"] = w.mapping.truePattern;
        map["mapping"] = mapping;
        
        list << map;
    }
    return list;
}

QVariantList LayoutConfig::widgetsVariant() const { return toVariant(m_widgets); }
QVariantList LayoutConfig::sidebarVariant() const { return toVariant(m_sidebar); }

QVariantList LayoutConfig::sceneNodesVariant() const
{
    QVariantList list;
    for (const auto& s : m_sceneNodes) {
        QVariantMap map;
        map["model"] = s.model;
        map["id"] = s.id;
        map["parent"] = s.parentId;
        map["offset"] = s.offset;
        map["rotation"] = s.rotation;
        map["size"] = s.size;
        map["pivot"] = s.pivot;
        map["modelRotation"] = s.modelRotation;
        map["color"] = s.color;
        map["encloses"] = s.encloses;
        map["controller"] = s.controller;
        
        QVariantMap motion;
        motion["type"] = s.motion.type;
        motion["axis"] = s.motion.axis;
        motion["property"] = s.motion.propertyLink;
        
        QVariantMap mapping;
        mapping["type"] = s.motion.mapping.type;
        mapping["in_min"] = s.motion.mapping.inMin;
        mapping["in_max"] = s.motion.mapping.inMax;
        mapping["out_min"] = s.motion.mapping.outMin;
        mapping["out_max"] = s.motion.mapping.outMax;
        mapping["true_pattern"] = s.motion.mapping.truePattern;
        motion["mapping"] = mapping;
        
        map["motion"] = motion;
        list << map;
    }
    return list;
}

// Applies the keys present in config, as given by QML, to a widget
static void applyWidgetConfig(WidgetConfig& w, const QVariantMap& config)
{
    auto number = [](const QVariant& value) { // NaN if empty or not a number
        bool ok = false;
        const double n = value.toDouble(&ok);
        return ok && !value.isNull() ? n : qQNaN();
    };
    if (config.contains("type")) w.type = config["type"].toString();
    if (config.contains("label")) w.label = config["label"].toString();
    if (config.contains("x")) w.x = config["x"].toDouble();
    if (config.contains("y")) w.y = config["y"].toDouble();
    if (config.contains("width")) w.width = qMax(0.0, config["width"].toDouble());
    if (config.contains("height")) w.height = qMax(0.0, config["height"].toDouble());
    if (config.contains("min")) w.min = number(config["min"]);
    if (config.contains("max")) w.max = number(config["max"]);
    if (config.contains("property")) w.propertyLink = config["property"].toString();
    if (config.contains("properties")) w.properties = config["properties"].toStringList();
    if (config.contains("background") && usableOrEmpty(config["background"].toString())) w.background = config["background"].toString();
    if (config.contains("color") && usableOrEmpty(config["color"].toString())) w.color = config["color"].toString();

    if (config.contains("mapping")) {
        const QVariantMap m = config["mapping"].toMap();
        if (m.contains("type")) w.mapping.type = m["type"].toString();
        if (m.contains("in_min")) w.mapping.inMin = m["in_min"].toDouble();
        if (m.contains("in_max")) w.mapping.inMax = m["in_max"].toDouble();
        if (m.contains("out_min")) w.mapping.outMin = m["out_min"].toDouble();
        if (m.contains("out_max")) w.mapping.outMax = m["out_max"].toDouble();
        if (m.contains("true_pattern")) w.mapping.truePattern = m["true_pattern"].toString();
    }
}

static WidgetConfig newWidget(const QVariantMap& config)
{
    WidgetConfig w;
    w.id = config["id"].toString();
    applyWidgetConfig(w, config);
    return w;
}

void LayoutConfig::addWidget(const QVariantMap& config)
{
    m_widgets.append(newWidget(config));
    emit widgetsChanged();
}

void LayoutConfig::addSidebarWidget(const QVariantMap& config)
{
    m_sidebar.append(newWidget(config));
    emit sidebarChanged();
}

void LayoutConfig::moveSidebarWidget(const QString& id, int step)
{
    for (int i = 0; i < m_sidebar.size(); ++i) {
        if (m_sidebar[i].id != id) continue;
        const int to = qBound(0, i + step, int(m_sidebar.size()) - 1);
        if (to != i) {
            m_sidebar.move(i, to);
            emit sidebarChanged();
        }
        return;
    }
}

WidgetConfig* LayoutConfig::findWidget(const QString& id, bool& inSidebar)
{
    for (QList<WidgetConfig>* list : {&m_widgets, &m_sidebar}) {
        for (WidgetConfig& widget : *list) {
            if (widget.id != id) continue;
            inSidebar = list == &m_sidebar;
            return &widget;
        }
    }
    return nullptr;
}

void LayoutConfig::removeWidget(const QString& id)
{
    bool inSidebar = false;
    WidgetConfig* widget = findWidget(id, inSidebar);
    if (!widget) return;
    QList<WidgetConfig>& list = inSidebar ? m_sidebar : m_widgets;
    list.removeAt(widget - list.data());
    if (inSidebar) emit sidebarChanged();
    else emit widgetsChanged();
}

void LayoutConfig::updateWidget(const QString& id, const QVariantMap& config)
{
    bool inSidebar = false;
    WidgetConfig* widget = findWidget(id, inSidebar);
    if (!widget) return;
    applyWidgetConfig(*widget, config);
    if (inSidebar) emit sidebarChanged();
    else emit widgetsChanged();
}

void LayoutConfig::addSceneNode(const QVariantMap& config)
{
    SceneNodeConfig s;
    s.id = config["id"].toString();
    applyNodeConfig(s, config);
    m_sceneNodes.append(s);
    emit sceneNodesChanged();
}

void LayoutConfig::removeSceneNode(const QString& id)
{
    for (int i = 0; i < m_sceneNodes.size(); ++i) {
        if (m_sceneNodes[i].id == id) {
            // what was mounted on it stays in the scene, on whatever it was mounted on itself
            const QString parentId = m_sceneNodes[i].parentId;
            m_sceneNodes.removeAt(i);
            for (auto& node : m_sceneNodes) {
                if (node.parentId == id) node.parentId = parentId;
            }
            emit sceneNodesChanged();
            return;
        }
    }
}

bool LayoutConfig::renameSceneNode(const QString& id, const QString& newId)
{
    const QString name = newId.trimmed();
    if (name.isEmpty()) return false;
    SceneNodeConfig* renamed = nullptr;
    for (auto& node : m_sceneNodes) {
        if (node.id == name) return false;
        if (node.id == id) renamed = &node;
    }
    if (!renamed) return false;
    renamed->id = name;
    for (auto& node : m_sceneNodes) {
        if (node.parentId == id) node.parentId = name;
    }
    emit sceneNodesChanged();
    return true;
}

void LayoutConfig::updateSceneNode(const QString& id, const QVariantMap& config)
{
    for (auto& node : m_sceneNodes) {
        if (node.id == id) {
            applyNodeConfig(node, config);
            emit sceneNodesChanged();
            return;
        }
    }
}

static QList<SceneNodeConfig> parseScene(const YAML::Node& scene)
{
    QList<SceneNodeConfig> nodes;
    for (const auto& sNode : scene) {
        SceneNodeConfig s;
        if (sNode["model"]) s.model = QString::fromStdString(sNode["model"].as<std::string>());
        if (sNode["id"]) s.id = QString::fromStdString(sNode["id"].as<std::string>());
        if (sNode["parent"]) s.parentId = QString::fromStdString(sNode["parent"].as<std::string>());
        if (sNode["offset"]) {
            s.offset = QVector3D(sNode["offset"][0].as<float>(), 
                                sNode["offset"][1].as<float>(), 
                                sNode["offset"][2].as<float>());
        }
        
        s.rotation = parseVector(sNode["rotation"], s.rotation);
        s.size = usableSize(parseVector(sNode["size"], s.size));
        s.pivot = parseVector(sNode["pivot"], s.pivot);
        s.modelRotation = parseVector(sNode["modelRotation"], s.modelRotation);
        if (sNode["color"]) s.color = usableColor(QString::fromStdString(sNode["color"].as<std::string>()));
        if (sNode["encloses"]) s.encloses = sNode["encloses"].as<bool>();
        if (sNode["controller"]) s.controller = QString::fromStdString(sNode["controller"].as<std::string>());
        
        if (sNode["motion"]) {
            YAML::Node mNode = sNode["motion"];
            if (mNode["type"]) s.motion.type = QString::fromStdString(mNode["type"].as<std::string>());
            if (mNode["axis"]) {
                s.motion.axis = QVector3D(mNode["axis"][0].as<float>(), 
                                         mNode["axis"][1].as<float>(), 
                                         mNode["axis"][2].as<float>());
            }
            if (mNode["property"]) s.motion.propertyLink = QString::fromStdString(mNode["property"].as<std::string>());
            s.motion.mapping = parseMapping(mNode["mapping"]);
        }
        nodes.append(s);
    }
    return nodes;
}

const QString LayoutConfig::kSceneResourceDir = QStringLiteral(":/scenes");

static YAML::Node readSceneFile(const QString& path)
{
    // through QFile, as yaml-cpp can't read Qt resources
    QFile file(path);
    if (!file.open(QIODevice::ReadOnly)) throw std::runtime_error(file.errorString().toStdString());
    return YAML::Load(file.readAll().toStdString());
}

QVariantList LayoutConfig::readyMadeScenes(const QString& dir) const
{
    QVariantList scenes{QVariantMap{{"name", tr("Dome")},
                                    {"description", tr("A round dome with a shutter")},
                                    {"file", QString()}}};
    return scenes + scenesIn(dir);
}

QVariantList LayoutConfig::scenesIn(const QString& dir) const
{
    QVariantList scenes;
    const QFileInfoList files = QDir(dir).entryInfoList({"*.yaml", "*.yml"}, QDir::Files, QDir::Name);
    for (const QFileInfo& info : files) {
        QVariantMap entry{{"name", info.completeBaseName()}, {"description", QString()}, {"file", info.filePath()}};
        try {
            const YAML::Node file = readSceneFile(info.filePath());
            const YAML::Node nodes = file.IsMap() ? file["scene"] : YAML::Node();
            if (!nodes.IsDefined() || !nodes.IsSequence() || parseScene(nodes).isEmpty())
                throw std::runtime_error(tr("It has no list of parts called \"scene\".").toStdString());
            entry["name"] = QString::fromStdString(file["name"].as<std::string>(info.completeBaseName().toStdString()));
            entry["description"] = QString::fromStdString(file["description"].as<std::string>(""));
        } catch (const std::exception& e) {
            entry["error"] = QString::fromStdString(e.what());
            qWarning() << "Unusable scene" << info.filePath() << e.what();
        }
        scenes << entry;
    }
    return scenes;
}

bool LayoutConfig::loadScene(const QString& file)
{
    QList<SceneNodeConfig> nodes;
    if (!file.isEmpty()) {
        try {
            nodes = parseScene(readSceneFile(file)["scene"]);
        } catch (const std::exception& e) {
            qWarning() << "Failed to load scene" << file << e.what();
        }
        if (nodes.isEmpty()) return false;
    }
    m_replacedScenes.append(m_sceneNodes);
    if (file.isEmpty()) {
        setDefaultScene();
    } else {
        m_sceneNodes = nodes;
    }
    emit sceneNodesChanged();
    return true;
}

void LayoutConfig::undoLoadScene()
{
    if (!canUndoScene()) return;
    m_sceneNodes = m_replacedScenes.takeLast();
    emit sceneNodesChanged();
}

void LayoutConfig::clear()
{
    m_widgets.clear();
    m_sidebar.clear();
    m_sceneNodes.clear();
    emit widgetsChanged();
    emit sidebarChanged();
    emit sceneNodesChanged();
}

static QList<WidgetConfig> parseWidgets(const YAML::Node& list)
{
    QList<WidgetConfig> widgets;
    for (const auto& wNode : list) {
        WidgetConfig w;
        if (wNode["type"]) w.type = QString::fromStdString(wNode["type"].as<std::string>());
        if (wNode["id"]) w.id = QString::fromStdString(wNode["id"].as<std::string>());
        if (wNode["label"]) w.label = QString::fromStdString(wNode["label"].as<std::string>());
        if (wNode["x"]) w.x = wNode["x"].as<double>();
        if (wNode["y"]) w.y = wNode["y"].as<double>();
        if (wNode["width"]) w.width = wNode["width"].as<double>();
        if (wNode["height"]) w.height = wNode["height"].as<double>();
        if (wNode["min"]) w.min = wNode["min"].as<double>();
        if (wNode["max"]) w.max = wNode["max"].as<double>();
        if (wNode["property"]) w.propertyLink = QString::fromStdString(wNode["property"].as<std::string>());
        for (const auto& property : wNode["properties"]) w.properties << QString::fromStdString(property.as<std::string>());
        if (wNode["background"]) w.background = usableColor(QString::fromStdString(wNode["background"].as<std::string>()));
        if (wNode["color"]) w.color = usableColor(QString::fromStdString(wNode["color"].as<std::string>()));
        w.mapping = parseMapping(wNode["mapping"]);
        widgets.append(w);
    }
    return widgets;
}

bool LayoutConfig::loadFromFile(const QString& filePath, QString& errorMessage)
{
    try {
        YAML::Node config = YAML::LoadFile(filePath.toStdString());
        
        if (config["background_source"]) m_backgroundSource = QString::fromStdString(config["background_source"].as<std::string>());
        else m_backgroundSource = "";

        const QString color = config["background_color"] ? usableColor(QString::fromStdString(config["background_color"].as<std::string>())) : QString();
        m_backgroundColor = color.isEmpty() ? QStringLiteral("transparent") : color;
        m_backgroundFill = QString::fromStdString(config["background_fill"].as<std::string>("fill"));
        if (!kBackgroundFills.contains(m_backgroundFill)) m_backgroundFill = "fill";
        m_sidebarColor = usableColor(QString::fromStdString(config["sidebar_color"].as<std::string>("")));
        m_snapToGrid = config["snap_to_grid"].as<bool>(true);
        emitSettingsChanged();

        m_widgets.clear();
        if (config["widgets"] && config["widgets"].IsSequence() && config["widgets"].size() > 0) {
            m_widgets = parseWidgets(config["widgets"]);
        } else {
            setDefaultWidgets();
        }
        // Missing in layouts from before the sidebar could be changed; an empty one is the user's choice
        if (config["sidebar"]) m_sidebar = parseWidgets(config["sidebar"]);
        else setDefaultSidebar();
        emit widgetsChanged();
        emit sidebarChanged();
        
        m_sceneNodes.clear();
        if (config["scene"] && config["scene"].IsSequence() && config["scene"].size() > 0) {
            m_sceneNodes = parseScene(config["scene"]);
        } else {
            // Re-inject defaults if scene is missing or empty
            setDefaultScene();
        }
        emit sceneNodesChanged();
        return true;
    } catch (const std::exception& e) {
        errorMessage = QString::fromStdString(e.what());
        return false;
    }
}

static void emitWidgets(YAML::Emitter& out, const char* key, const QList<WidgetConfig>& widgets)
{
    out << YAML::Key << key << YAML::Value << YAML::BeginSeq;
    for (const auto& w : widgets) {
        out << YAML::BeginMap;
        out << YAML::Key << "type" << YAML::Value << w.type.toStdString();
        out << YAML::Key << "id" << YAML::Value << w.id.toStdString();
        out << YAML::Key << "label" << YAML::Value << w.label.toStdString();
        if (w.x != 0) out << YAML::Key << "x" << YAML::Value << w.x;
        if (w.y != 0) out << YAML::Key << "y" << YAML::Value << w.y;
        if (w.width > 0) out << YAML::Key << "width" << YAML::Value << w.width;
        if (w.height > 0) out << YAML::Key << "height" << YAML::Value << w.height;
        if (!qIsNaN(w.min)) out << YAML::Key << "min" << YAML::Value << w.min;
        if (!qIsNaN(w.max)) out << YAML::Key << "max" << YAML::Value << w.max;
        out << YAML::Key << "property" << YAML::Value << w.propertyLink.toStdString();
        if (!w.properties.isEmpty()) {
            out << YAML::Key << "properties" << YAML::Value << YAML::Flow << YAML::BeginSeq;
            for (const QString& property : w.properties) out << property.toStdString();
            out << YAML::EndSeq;
        }
        if (!w.background.isEmpty()) out << YAML::Key << "background" << YAML::Value << YAML::DoubleQuoted << w.background.toStdString();
        if (!w.color.isEmpty()) out << YAML::Key << "color" << YAML::Value << YAML::DoubleQuoted << w.color.toStdString();
        emitMapping(out, w.mapping);
        out << YAML::EndMap;
    }
    out << YAML::EndSeq;
}

static void emitScene(YAML::Emitter& out, const QList<SceneNodeConfig>& nodes)
{
    out << YAML::Key << "scene" << YAML::Value << YAML::BeginSeq;
    for (const auto& s : nodes) {
        out << YAML::BeginMap;
        out << YAML::Key << "model" << YAML::Value << s.model.toStdString();
        out << YAML::Key << "id" << YAML::Value << s.id.toStdString();
        out << YAML::Key << "parent" << YAML::Value << s.parentId.toStdString();
        out << YAML::Key << "offset" << YAML::Flow << YAML::BeginSeq << s.offset.x() << s.offset.y() << s.offset.z() << YAML::EndSeq;
        
        // only what differs from a plain part, to keep the file readable
        auto emitVector = [&out](const char* key, const QVector3D& v) {
            out << YAML::Key << key << YAML::Flow << YAML::BeginSeq << v.x() << v.y() << v.z() << YAML::EndSeq;
        };
        if (!s.rotation.isNull()) emitVector("rotation", s.rotation);
        if (s.size != QVector3D(1, 1, 1)) emitVector("size", s.size);
        if (!s.pivot.isNull()) emitVector("pivot", s.pivot);
        if (!s.modelRotation.isNull()) emitVector("modelRotation", s.modelRotation);
        if (!s.color.isEmpty()) out << YAML::Key << "color" << YAML::Value << YAML::DoubleQuoted << s.color.toStdString();
        if (s.encloses) out << YAML::Key << "encloses" << YAML::Value << true;
        if (!s.controller.isEmpty()) out << YAML::Key << "controller" << YAML::Value << s.controller.toStdString();
        
        if (s.motion.type != "none" && !s.motion.type.isEmpty()) {
            out << YAML::Key << "motion" << YAML::Value << YAML::BeginMap;
            out << YAML::Key << "type" << YAML::Value << s.motion.type.toStdString();
            out << YAML::Key << "axis" << YAML::Flow << YAML::BeginSeq << s.motion.axis.x() << s.motion.axis.y() << s.motion.axis.z() << YAML::EndSeq;
            out << YAML::Key << "property" << YAML::Value << s.motion.propertyLink.toStdString();
            emitMapping(out, s.motion.mapping);
            out << YAML::EndMap;
        }
        out << YAML::EndMap;
    }
    out << YAML::EndSeq;
}

static bool writeYaml(const QString& path, const YAML::Emitter& out, QString& errorMessage)
{
    QSaveFile file(path);
    if (!file.open(QIODevice::WriteOnly | QIODevice::Text) || file.write(out.c_str()) < 0 || !file.commit()) {
        errorMessage = file.errorString();
        return false;
    }
    return true;
}

// The file in dir whose scene has this name, whatever the file itself is called; empty if none
QString LayoutConfig::sceneNamed(const QString& dir, const QString& name) const
{
    for (const QVariant& entry : scenesIn(dir)) {
        const QVariantMap scene = entry.toMap();
        if (!scene.contains("error") && scene["name"].toString().compare(name, Qt::CaseInsensitive) == 0)
            return scene["file"].toString();
    }
    return {};
}

// A file name made from a scene's name. Never that of another file, such as one that couldn't
// be read.
static QString freeSceneFile(const QDir& folder, const QString& name)
{
    static const QRegularExpression unsafe("[/\\\\:*?\"<>|\\x00-\\x1f]|^\\.+");
    const QString base = QString(name).replace(unsafe, "-").left(60).trimmed();
    QString file = base + ".yaml";
    for (int n = 2; folder.exists(file); ++n) file = QString("%1 %2.yaml").arg(base).arg(n);
    return file;
}

QString LayoutConfig::renameScene(const QString& path, const QString& newName) const
{
    const QString name = newName.trimmed();
    if (name.isEmpty()) return tr("It needs a name.");
    const QDir folder = QFileInfo(path).dir();
    const QString taken = sceneNamed(folder.path(), name);
    if (!taken.isEmpty() && QFileInfo(taken) != QFileInfo(path)) return tr("There is already one called %1.").arg(name);

    try {
        QFile file(path);
        if (!file.open(QIODevice::ReadOnly)) return file.errorString();
        const QByteArray original = file.readAll();
        file.close();
        const YAML::Node before = YAML::Load(original.toStdString());
        if (!before.IsMap()) return tr("The file can't be read.");
        YAML::Node wanted = YAML::Clone(before);
        wanted["name"] = name.toStdString();

        // Change just that line, to keep comments and spacing written by hand
        YAML::Emitter line;
        line << YAML::DoubleQuoted << name.toStdString();
        const QString entry = QStringLiteral("name: ") + QString::fromUtf8(line.c_str());
        QString text = QString::fromUtf8(original);
        static const QRegularExpression nameLine("^name:[^\\r\\n]*", QRegularExpression::MultilineOption);
        const QRegularExpressionMatch match = nameLine.match(text);
        if (match.hasMatch()) text.replace(match.capturedStart(), match.capturedLength(), entry);
        else text.prepend(entry + "\n");

        // Unless that changed the name and nothing else (it doesn't if the name is spread over
        // several lines, say), write it all afresh
        bool same = false;
        try {
            const YAML::Node after = YAML::Load(text.toStdString());
            same = after["name"].as<std::string>() == name.toStdString();
            for (const auto& item : before) {
                const std::string key = item.first.as<std::string>();
                if (key != "name") same = same && after[key] && YAML::Dump(after[key]) == YAML::Dump(item.second);
            }
        } catch (const YAML::Exception&) {
            same = false;
        }
        const QByteArray changed = same ? text.toUtf8() : QByteArray::fromStdString(YAML::Dump(wanted)) + "\n";

        QSaveFile out(path);
        if (!out.open(QIODevice::WriteOnly) || out.write(changed) < 0 || !out.commit()) return out.errorString();
    } catch (const std::exception& e) {
        return QString::fromStdString(e.what());
    }
    // The file is named to match, for sharing. It doesn't matter if this fails.
    const QString ownName = QFileInfo(path).fileName();
    if (freeSceneFile(QDir(folder.filePath("none")), name) != ownName)
        QFile::rename(path, folder.filePath(freeSceneFile(folder, name)));
    return {};
}

QString LayoutConfig::trashScene(const QString& path) const
{
    QFile file(path);
    return file.moveToTrash() ? QString() : file.errorString();
}

QVariantMap LayoutConfig::saveScene(const QString& dir, const QString& sceneName, const QString& description, bool replace) const
{
    const QString name = sceneName.trimmed();
    if (name.isEmpty()) return {{"error", tr("It needs a name.")}};
    if (m_sceneNodes.isEmpty()) return {{"error", tr("The scene has no parts.")}};
    const QDir folder(dir);
    if (!folder.mkpath(".")) return {{"error", tr("Can't create the folder %1").arg(dir)}};

    QString path = sceneNamed(dir, name);
    if (!path.isEmpty() && !replace) return {{"error", tr("There is already one called %1.").arg(name)}};
    if (path.isEmpty()) path = folder.filePath(freeSceneFile(folder, name));

    QString error;
    try {
        YAML::Emitter out;
        out.SetFloatPrecision(6);
        out << YAML::BeginMap;
        out << YAML::Key << "name" << YAML::Value << YAML::DoubleQuoted << name.toStdString();
        out << YAML::Key << "description" << YAML::Value << YAML::DoubleQuoted << description.trimmed().toStdString();
        emitScene(out, m_sceneNodes);
        out << YAML::EndMap;
        if (!writeYaml(path, out, error)) return {{"error", error}};
    } catch (const std::exception& e) {
        return {{"error", QString::fromStdString(e.what())}};
    }

    // An imported model is a folder of its own, "models/<name>/"
    QStringList needs;
    for (const SceneNodeConfig& s : m_sceneNodes) {
        QString need;
        if (s.model.startsWith("models/")) need = s.model.section('/', 0, 1, QString::SectionIncludeTrailingSep);
        else if (s.model.startsWith(kPartsFolder + "/")) need = s.model;
        if (!need.isEmpty() && !needs.contains(need)) needs << need;
    }
    return {{"file", path}, {"needs", needs}};
}

bool LayoutConfig::saveToFile(const QString& filePath, QString& errorMessage)
{
    try {
        YAML::Emitter out;
        out.SetFloatPrecision(6); // 0.9, not 0.899999976
        out << YAML::BeginMap;
        
        out << YAML::Key << "background_source" << YAML::Value << m_backgroundSource.toStdString();
        out << YAML::Key << "background_color" << YAML::Value << m_backgroundColor.toStdString();

        if (m_backgroundFill != "fill") out << YAML::Key << "background_fill" << YAML::Value << m_backgroundFill.toStdString();
        if (!m_sidebarColor.isEmpty()) out << YAML::Key << "sidebar_color" << YAML::Value << YAML::DoubleQuoted << m_sidebarColor.toStdString();
        if (!m_snapToGrid) out << YAML::Key << "snap_to_grid" << YAML::Value << false;

        emitWidgets(out, "widgets", m_widgets);
        emitWidgets(out, "sidebar", m_sidebar);
        
        emitScene(out, m_sceneNodes);
        out << YAML::EndMap;

        return writeYaml(filePath, out, errorMessage);
    } catch (const std::exception& e) {
        errorMessage = QString::fromStdString(e.what());
        return false;
    }
}

bool LayoutConfig::validate(const CapabilityRegistry* caps, QString& errorMessage)
{
    m_isValid = true;
    m_validationError = "";

    auto fail = [&](const QString& msg) {
        m_isValid = false;
        m_validationError = msg;
        errorMessage = msg;
        emit validationChanged();
        return false;
    };

    QStringList validProps;
    if (caps) {
        validProps = caps->allPropertyLinks();
    }

    // Check for duplicate widget IDs and valid properties
    QSet<QString> widgetIds;
    for (const auto& w : m_widgets + m_sidebar) {
        if (widgetIds.contains(w.id)) {
            return fail(QString("Duplicate widget ID: %1").arg(w.id));
        }
        widgetIds.insert(w.id);

        for (const QString& link : w.properties + QStringList{w.propertyLink}) {
            if (caps && !link.isEmpty() && !validProps.contains(link)) {
                return fail(QString("Widget '%1' references non-existent property: %2").arg(w.id, link));
            }
        }
    }

    // Check for duplicate scene node IDs, valid properties, and file existence
    QSet<QString> nodeIds;
    for (const auto& s : m_sceneNodes) {
        if (nodeIds.contains(s.id)) {
            return fail(QString("Duplicate scene node ID: %1").arg(s.id));
        }
        nodeIds.insert(s.id);

        if (caps && s.motion.type != "none" && !s.motion.propertyLink.isEmpty() && !validProps.contains(s.motion.propertyLink)) {
            return fail(QString("Scene node '%1' references non-existent property: %2").arg(s.id, s.motion.propertyLink));
        }

        // Validate model file existence (if not a primitive)
        if (!s.model.isEmpty() && !modelExists(s.model)) {
            return fail(QString("Scene node '%1' references missing model file: %2").arg(s.id, s.model));
        }
    }

    // Check for circular dependencies in scene nodes
    for (const auto& s : m_sceneNodes) {
        QString current = s.parentId;
        QSet<QString> visited;
        visited.insert(s.id);
        
        while (!current.isEmpty()) {
            if (visited.contains(current)) {
                return fail(QString("Circular dependency detected starting at node: %1").arg(s.id));
            }
            visited.insert(current);
            
            // Find parent node
            bool found = false;
            for (const auto& p : m_sceneNodes) {
                if (p.id == current) {
                    current = p.parentId;
                    found = true;
                    break;
                }
            }
            if (!found) break; // Parent not found is allowed (orphaned or global root)
        }
    }

    emit validationChanged();
    return true;
}

} // namespace Astroit
