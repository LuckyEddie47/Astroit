// SPDX-FileCopyrightText: 2026 Ed Lee
// SPDX-License-Identifier: GPL-3.0-only

#include <QtTest>
#include "LayoutConfig.h"
#include "CapabilityRegistry.h"

using namespace ObservatoryMonitor;

class TestLayout : public QObject
{
    Q_OBJECT

private slots:
    void testCircularDependency();
    void testDuplicateNodeIds();
    void testValidLayout();
    void testModelLookup();
    void testMissingModelFails();
};

void TestLayout::testCircularDependency()
{
    LayoutConfig layout;
    layout.clear();
    CapabilityRegistry caps;
    
    QVariantMap node1;
    node1["id"] = "node1";
    node1["model"] = "#Cube";
    node1["parent"] = "node2";
    
    QVariantMap node2;
    node2["id"] = "node2";
    node2["model"] = "#Cube";
    node2["parent"] = "node1";
    
    layout.addSceneNode(node1);
    layout.addSceneNode(node2);
    
    QString errorMessage;
    bool result = layout.validate(&caps, errorMessage);
    if (!result) qDebug() << "Validation error:" << errorMessage;
    QVERIFY(!result);
    QVERIFY(errorMessage.contains("Circular dependency"));
}

void TestLayout::testDuplicateNodeIds()
{
    LayoutConfig layout;
    layout.clear();
    CapabilityRegistry caps;
    
    QVariantMap node1;
    node1["id"] = "node1";
    node1["model"] = "#Cube";
    
    QVariantMap node2;
    node2["id"] = "node1"; // Duplicate
    node2["model"] = "#Cube";
    
    layout.addSceneNode(node1);
    layout.addSceneNode(node2);
    
    QString errorMessage;
    bool result = layout.validate(&caps, errorMessage);
    if (!result) qDebug() << "Validation error:" << errorMessage;
    QVERIFY(!result);
    QVERIFY(errorMessage.contains("Duplicate scene node ID"));
}

void TestLayout::testValidLayout()
{
    LayoutConfig layout;
    layout.clear();
    CapabilityRegistry caps;
    
    // Use a clean layout with one guaranteed valid node
    QVariantMap node;
    node["id"] = "valid_node";
    node["model"] = "#Cube";
    layout.addSceneNode(node);
    
    QString errorMessage;
    bool result = layout.validate(&caps, errorMessage);
    if (!result) qDebug() << "Validation error:" << errorMessage;
    QVERIFY(result);
}

// Models are looked up in the folder the QML is loaded from (setModelSearchPaths)
void TestLayout::testModelLookup()
{
    QTemporaryDir qmlDir;
    QVERIFY(qmlDir.isValid());
    QFile model(qmlDir.filePath("Dome.qml"));
    QVERIFY(model.open(QIODevice::WriteOnly));
    model.close();

    LayoutConfig layout;
    layout.setModelSearchPaths({qmlDir.path()});
    QVERIFY(layout.modelExists("Dome.qml"));
    QVERIFY(!layout.modelExists("Tube.qml"));
    QVERIFY(layout.modelExists("#Cube"));                         // primitive
    QVERIFY(layout.modelExists(qmlDir.filePath("Dome.qml")));     // absolute path
    QVERIFY(!layout.modelExists(qmlDir.filePath("Tube.qml")));
    // not relative to the working directory: the scene never loads models from there
    layout.setModelSearchPaths({});
    QVERIFY(!layout.modelExists("Dome.qml"));
}

void TestLayout::testMissingModelFails()
{
    QTemporaryDir qmlDir;
    QVERIFY(qmlDir.isValid());
    QFile model(qmlDir.filePath("Dome.qml"));
    QVERIFY(model.open(QIODevice::WriteOnly));
    model.close();

    LayoutConfig layout;
    layout.clear();
    layout.setModelSearchPaths({qmlDir.path()});
    CapabilityRegistry caps;
    QVariantMap node;
    node["id"] = "dome";
    node["model"] = "Dome.qml";
    layout.addSceneNode(node);

    QString errorMessage;
    QVERIFY2(layout.validate(&caps, errorMessage), qPrintable(errorMessage));

    QVariantMap missing;
    missing["id"] = "tube";
    missing["model"] = "Tube.qml";
    layout.addSceneNode(missing);
    QVERIFY(!layout.validate(&caps, errorMessage));
    QVERIFY(errorMessage.contains("Tube.qml"));
}

QTEST_MAIN(TestLayout)
#include "test_layout.moc"
