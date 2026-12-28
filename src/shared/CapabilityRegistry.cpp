// SPDX-FileCopyrightText: 2026 Ed Lee
// SPDX-License-Identifier: GPL-3.0-only

#include "CapabilityRegistry.h"
#include <yaml-cpp/yaml.h>
#include <QFile>
#include <QDebug>
#include <QVariant>

namespace Astroit {

CapabilityRegistry::CapabilityRegistry(QObject* parent)
    : QObject(parent)
{
    setDefaults();
}

void CapabilityRegistry::registerProperties(const QString& controllerType, const QList<PropertyDefinition>& properties)
{
    m_capabilities[controllerType] = properties;
    emit capabilitiesChanged();
}

QList<PropertyDefinition> CapabilityRegistry::getProperties(const QString& controllerType) const
{
    return m_capabilities.value(controllerType);
}

QStringList CapabilityRegistry::getPropertyNames(const QString& controllerType) const
{
    QStringList names;
    for (const auto& prop : m_capabilities.value(controllerType)) {
        names << prop.name;
    }
    return names;
}

QStringList CapabilityRegistry::allPropertyLinks() const
{
    QStringList links;
    for (auto it = m_capabilities.begin(); it != m_capabilities.end(); ++it) {
        for (const auto& prop : it.value()) {
            links << it.key() + "." + prop.name;
        }
    }
    links.sort();
    return links;
}

QVariantMap CapabilityRegistry::getProperty(const QString& controllerType, const QString& propertyName) const
{
    for (const auto& prop : m_capabilities.value(controllerType)) {
        if (prop.name == propertyName) {
            QVariantMap map;
            map["name"] = prop.name;
            map["command"] = prop.command;
            map["description"] = prop.description;
            map["unit"] = prop.unit;
            map["type"] = prop.type;
            return map;
        }
    }
    return QVariantMap();
}

// e.g. 16.2466 -> "16h 14m 48s", 43.985 -> "+43° 59′ 06″"; compact leaves out the seconds
static QString sexagesimal(double value, bool hours, bool compact)
{
    const int perUnit = compact ? 60 : 3600;
    qint64 total = qRound64(qAbs(value) * perUnit); // rounded first, so 59.9s becomes the next minute
    if (hours) total %= 24 * perUnit;
    const QString sign = hours ? (value < 0 && total ? "-" : "") : (value < 0 && total ? "-" : "+");
    auto two = [](qint64 n) { return QString("%1").arg(n, 2, 10, QChar('0')); };
    const qint64 minutes = compact ? total : total / 60;
    QString text = sign + two(minutes / 60) + (hours ? "h " : "° ") + two(minutes % 60) + (hours ? "m" : "′");
    if (!compact) text += " " + two(total % 60) + (hours ? "s" : "″");
    return text;
}

QVariantMap CapabilityRegistry::reading(const QString& controllerType, const QString& propertyName,
                                        const QVariant& value, bool compact) const
{
    const QString unit = getProperty(controllerType, propertyName).value("unit").toString();

    QVariantMap result{{"value", QVariant::fromValue(nullptr)}, {"min", 0.0}, {"max", 1.0}, {"wraps", false}};
    auto range = [&result](double min, double max, bool wraps = false) {
        result["min"] = min;
        result["max"] = max;
        result["wraps"] = wraps;
    };
    if (unit == "hrs") range(0, 24, true);
    else if (unit == "%") range(0, 100);
    else if (unit == "deg" && (propertyName == "Altitude" || propertyName == "Dec")) range(-90, 90);
    else if (unit == "deg") range(0, 360, true);

    bool isNumber = false;
    double number = value.toDouble(&isNumber);
    if (value.typeId() == QMetaType::Bool) isNumber = false;
    if (value.typeId() == QMetaType::QString && unit.isEmpty()) isNumber = false; // a code, not a quantity
    if (!value.isValid() || value.isNull()) {
        result["text"] = QStringLiteral("—");
    } else if (!isNumber) {
        QString text = value.toString();
        if (text.endsWith('#')) text.chop(1); // a reply shown as received
        result["text"] = text;
    } else {
        result["value"] = number;
        const int decimals = compact ? 1 : 2;
        if (unit == "hrs") result["text"] = sexagesimal(number, true, compact);
        else if (unit == "deg" && propertyName == "Dec") result["text"] = sexagesimal(number, false, compact);
        else if (unit == "deg") result["text"] = QString::number(number, 'f', decimals) + "°";
        else if (unit == "%") result["text"] = QString::number(number, 'f', 0) + "%";
        else result["text"] = QString::number(number, 'f', decimals) + (unit.isEmpty() ? QString() : " " + unit);
    }
    return result;
}

void CapabilityRegistry::setDefaults()
{
    m_capabilities.clear();

    // Observatory defaults
    QList<PropertyDefinition> obsProps;
    obsProps << PropertyDefinition{"Azimuth", ":DZ#", "Dome Azimuth", "deg", "numeric"};
    obsProps << PropertyDefinition{"Altitude", ":GA#", "Dome Altitude", "deg", "numeric"};
    obsProps << PropertyDefinition{"Shutter", ":RS#", "Shutter Status", "", "binary"};
    obsProps << PropertyDefinition{"ShutterPosition", ":RS#", "Shutter Position (0 closed, 100 open)", "%", "numeric"};
    m_capabilities["Observatory"] = obsProps;

    // Telescope defaults
    QList<PropertyDefinition> telProps;
    telProps << PropertyDefinition{"Azimuth", ":GZ#", "Mount Azimuth", "deg", "numeric"};
    telProps << PropertyDefinition{"Altitude", ":GA#", "Mount Altitude", "deg", "numeric"};
    telProps << PropertyDefinition{"RA", ":GR#", "Right Ascension", "hrs", "numeric"};
    telProps << PropertyDefinition{"Dec", ":GD#", "Declination", "deg", "numeric"};
    telProps << PropertyDefinition{"PierSide", ":Gm#", "Side of Pier", "", "binary"};
    m_capabilities["Telescope"] = telProps;
    
    emit capabilitiesChanged();
}

bool CapabilityRegistry::loadFromFile(const QString& filePath, QString& errorMessage)
{
    try {
        YAML::Node config = YAML::LoadFile(filePath.toStdString());
        if (!config["capabilities"]) return true;

        m_capabilities.clear();
        YAML::Node caps = config["capabilities"];
        
        for (auto it = caps.begin(); it != caps.end(); ++it) {
            QString type = QString::fromStdString(it->first.as<std::string>());
            YAML::Node props = it->second;
            QList<PropertyDefinition> propList;
            
            for (std::size_t i = 0; i < props.size(); ++i) {
                YAML::Node p = props[i];
                PropertyDefinition def;
                if (p["name"]) def.name = QString::fromStdString(p["name"].as<std::string>());
                if (p["command"]) def.command = QString::fromStdString(p["command"].as<std::string>());
                if (p["description"]) def.description = QString::fromStdString(p["description"].as<std::string>());
                if (p["unit"]) def.unit = QString::fromStdString(p["unit"].as<std::string>());
                if (p["type"]) def.type = QString::fromStdString(p["type"].as<std::string>());
                propList << def;
            }
            m_capabilities[type] = propList;
        }

        // A file saved by an older version lacks properties built in since; add those
        const CapabilityRegistry defaults;
        for (auto it = m_capabilities.begin(); it != m_capabilities.end(); ++it) {
            for (const PropertyDefinition& builtIn : defaults.getProperties(it.key())) {
                if (!getPropertyNames(it.key()).contains(builtIn.name)) it.value() << builtIn;
            }
        }
        emit capabilitiesChanged();
        return true;
    } catch (const std::exception& e) {
        errorMessage = QString::fromStdString(e.what());
        return false;
    }
}

bool CapabilityRegistry::saveToFile(const QString& filePath, QString& errorMessage)
{
    try {
        YAML::Emitter out;
        out << YAML::BeginMap;
        out << YAML::Key << "capabilities" << YAML::Value << YAML::BeginMap;
        
        for (auto it = m_capabilities.begin(); it != m_capabilities.end(); ++it) {
            out << YAML::Key << it.key().toStdString() << YAML::Value << YAML::BeginSeq;
            for (const auto& prop : it.value()) {
                out << YAML::BeginMap;
                out << YAML::Key << "name" << YAML::Value << prop.name.toStdString();
                out << YAML::Key << "command" << YAML::Value << prop.command.toStdString();
                if (!prop.description.isEmpty()) out << YAML::Key << "description" << YAML::Value << prop.description.toStdString();
                if (!prop.unit.isEmpty()) out << YAML::Key << "unit" << YAML::Value << prop.unit.toStdString();
                if (!prop.type.isEmpty()) out << YAML::Key << "type" << YAML::Value << prop.type.toStdString();
                out << YAML::EndMap;
            }
            out << YAML::EndSeq;
        }
        
        out << YAML::EndMap << YAML::EndMap;

        QFile file(filePath);
        if (!file.open(QIODevice::WriteOnly | QIODevice::Text)) {
            errorMessage = file.errorString();
            return false;
        }
        file.write(out.c_str());
        return true;
    } catch (const std::exception& e) {
        errorMessage = QString::fromStdString(e.what());
        return false;
    }
}

} // namespace Astroit
