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

bool LayoutConfig::modelExists(const QString& model) const
{
    if (model.isEmpty() || model.startsWith('#')) return true;           // built-in primitive
    return !findModel(model).isEmpty();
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
    setDefaultWidgets();
    setDefaultScene();
}

void LayoutConfig::reset()
{
    m_replacedScenes.append(m_sceneNodes);
    setDefaults();
    emit backgroundSourceChanged();
    emit backgroundColorChanged();
    emit widgetsChanged();
    emit sceneNodesChanged();
}

void LayoutConfig::setBackgroundSource(const QString& source)
{
    if (m_backgroundSource != source) {
        m_backgroundSource = source;
        emit backgroundSourceChanged();
    }
}

void LayoutConfig::setBackgroundColor(const QString& color)
{
    if (m_backgroundColor != color) {
        m_backgroundColor = color;
        emit backgroundColorChanged();
    }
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
    if (config.contains("color")) {
        // a mistyped colour leaves the part as it was
        const QString color = config["color"].toString();
        if (color.isEmpty() || QColor::isValidColorName(color)) s.color = color;
    }
    if (config.contains("encloses")) s.encloses = config["encloses"].toBool();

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

QVariantList LayoutConfig::widgetsVariant() const
{
    QVariantList list;
    for (const auto& w : m_widgets) {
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
        map["color"] = s.color;
        map["encloses"] = s.encloses;
        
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

void LayoutConfig::addWidget(const QVariantMap& config)
{
    WidgetConfig w;
    w.id = config["id"].toString();
    applyWidgetConfig(w, config);
    m_widgets.append(w);
    emit widgetsChanged();
}

void LayoutConfig::removeWidget(const QString& id)
{
    for (int i = 0; i < m_widgets.size(); ++i) {
        if (m_widgets[i].id == id) {
            m_widgets.removeAt(i);
            emit widgetsChanged();
            return;
        }
    }
}

void LayoutConfig::updateWidget(const QString& id, const QVariantMap& config)
{
    for (auto& widget : m_widgets) {
        if (widget.id == id) {
            applyWidgetConfig(widget, config);
            emit widgetsChanged();
            return;
        }
    }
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
        if (sNode["color"]) s.color = usableColor(QString::fromStdString(sNode["color"].as<std::string>()));
        if (sNode["encloses"]) s.encloses = sNode["encloses"].as<bool>();
        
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
    const QFileInfoList files = QDir(dir).entryInfoList({"*.yaml"}, QDir::Files, QDir::Name);
    for (const QFileInfo& info : files) {
        try {
            const YAML::Node scene = readSceneFile(info.filePath());
            scenes << QVariantMap{{"name", QString::fromStdString(scene["name"].as<std::string>())},
                                  {"description", QString::fromStdString(scene["description"].as<std::string>(""))},
                                  {"file", info.filePath()}};
        } catch (const std::exception& e) {
            qWarning() << "Skipping scene" << info.filePath() << e.what();
        }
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
    m_sceneNodes.clear();
    emit widgetsChanged();
    emit sceneNodesChanged();
}

bool LayoutConfig::loadFromFile(const QString& filePath, QString& errorMessage)
{
    try {
        YAML::Node config = YAML::LoadFile(filePath.toStdString());
        
        if (config["background_source"]) m_backgroundSource = QString::fromStdString(config["background_source"].as<std::string>());
        else m_backgroundSource = "";

        if (config["background_color"]) m_backgroundColor = QString::fromStdString(config["background_color"].as<std::string>());
        else m_backgroundColor = "transparent";

        emit backgroundSourceChanged();
        emit backgroundColorChanged();

        m_widgets.clear();
        if (config["widgets"] && config["widgets"].IsSequence() && config["widgets"].size() > 0) {
            for (const auto& wNode : config["widgets"]) {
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
                w.mapping = parseMapping(wNode["mapping"]);
                m_widgets.append(w);
            }
        } else {
            setDefaultWidgets();
        }
        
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

bool LayoutConfig::saveToFile(const QString& filePath, QString& errorMessage)
{
    try {
        YAML::Emitter out;
        out.SetFloatPrecision(6); // 0.9, not 0.899999976
        out << YAML::BeginMap;
        
        out << YAML::Key << "background_source" << YAML::Value << m_backgroundSource.toStdString();
        out << YAML::Key << "background_color" << YAML::Value << m_backgroundColor.toStdString();

        out << YAML::Key << "widgets" << YAML::Value << YAML::BeginSeq;
        for (const auto& w : m_widgets) {
            out << YAML::BeginMap;
            out << YAML::Key << "type" << YAML::Value << w.type.toStdString();
            out << YAML::Key << "id" << YAML::Value << w.id.toStdString();
            out << YAML::Key << "label" << YAML::Value << w.label.toStdString();
            out << YAML::Key << "x" << YAML::Value << w.x;
            out << YAML::Key << "y" << YAML::Value << w.y;
            if (w.width > 0) out << YAML::Key << "width" << YAML::Value << w.width;
            if (w.height > 0) out << YAML::Key << "height" << YAML::Value << w.height;
            if (!qIsNaN(w.min)) out << YAML::Key << "min" << YAML::Value << w.min;
            if (!qIsNaN(w.max)) out << YAML::Key << "max" << YAML::Value << w.max;
            out << YAML::Key << "property" << YAML::Value << w.propertyLink.toStdString();
            emitMapping(out, w.mapping);
            out << YAML::EndMap;
        }
        out << YAML::EndSeq;
        
        out << YAML::Key << "scene" << YAML::Value << YAML::BeginSeq;
        for (const auto& s : m_sceneNodes) {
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
            if (!s.color.isEmpty()) out << YAML::Key << "color" << YAML::Value << YAML::DoubleQuoted << s.color.toStdString();
            if (s.encloses) out << YAML::Key << "encloses" << YAML::Value << true;
            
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
        out << YAML::EndMap;

        QSaveFile file(filePath);
        if (!file.open(QIODevice::WriteOnly | QIODevice::Text) || file.write(out.c_str()) < 0 || !file.commit()) {
            errorMessage = file.errorString();
            return false;
        }
        return true;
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
    for (const auto& w : m_widgets) {
        if (widgetIds.contains(w.id)) {
            return fail(QString("Duplicate widget ID: %1").arg(w.id));
        }
        widgetIds.insert(w.id);

        if (caps && !w.propertyLink.isEmpty() && !validProps.contains(w.propertyLink)) {
            return fail(QString("Widget '%1' references non-existent property: %2").arg(w.id, w.propertyLink));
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
