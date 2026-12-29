// SPDX-FileCopyrightText: 2026 Ed Lee
// SPDX-License-Identifier: GPL-3.0-only

#include <QtTest>
#include "ModelImporter.h"
#include <QtEndian>
#include <QSignalSpy>
#include "LayoutConfig.h"
#include "CapabilityRegistry.h"

using namespace Astroit;

class TestLayout : public QObject
{
    Q_OBJECT

private slots:
    void testReading_data();
    void testReading();
    void testReadingRange();
    void testWidgetSizeAndScale();
    void testSidebar();
    void testPartController();
    void testLayoutWithoutSidebar();
    void testBackgrounds();
    void testReset();
    void testFailedSaveKeepsOldFile();
    void testImportModel();
    void testImportModelFailures_data();
    void testImportModelFailures();
    void testReadyMadeScenes();
    void testUserParts();
    void testUserScenes();
    void testSaveScene();
    void testRenameAndTrashScene();
    void testLoadSceneKeepsWidgetsAndUndoes();
    void testPartAppearanceSaveAndLoad();
    void testUnusablePartValues();
    void testRenameAndRemoveKeepMountedParts();
    void testOlderCapabilitiesGainNewProperties();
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
    QVERIFY(!layout.modelExists(qmlDir.filePath("Dome.qml")));    // code: only from the known folders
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

void TestLayout::testPartAppearanceSaveAndLoad()
{
    QTemporaryDir dir;
    const QString file = dir.filePath("layout.yaml");
    QString error;
    LayoutConfig saved;
    saved.clear();
    saved.addSceneNode({{"id", "flap"}, {"model", "Box.qml"},
                        {"rotation", QVector3D(0, 90, 0)}, {"size", QVector3D(0.5f, 0.03f, 1)},
                        {"pivot", QVector3D(-0.5f, 0, 0)}, {"modelRotation", QVector3D(0, 0, 90)}, {"color", "#336699"}, {"encloses", true},
                        {"motion", QVariantMap{{"type", "rotation"}, {"axis", QVector3D(0, 0, 1)},
                                               {"property", "Observatory.ShutterPosition"},
                                               {"mapping", QVariantMap{{"type", "linear"}, {"in_max", 100}, {"out_max", 45}}}}}});
    saved.addSceneNode({{"id", "plain"}, {"model", "Box.qml"}});
    QVERIFY2(saved.saveToFile(file, error), qPrintable(error));

    LayoutConfig loaded;
    QVERIFY2(loaded.loadFromFile(file, error), qPrintable(error));
    QCOMPARE(loaded.sceneNodes().size(), 2);
    const SceneNodeConfig flap = loaded.sceneNodes().at(0);
    QCOMPARE(flap.rotation, QVector3D(0, 90, 0));
    QCOMPARE(flap.size, QVector3D(0.5f, 0.03f, 1));
    QCOMPARE(flap.pivot, QVector3D(-0.5f, 0, 0));
    QCOMPARE(flap.modelRotation, QVector3D(0, 0, 90));
    QCOMPARE(loaded.sceneNodesVariant().at(0).toMap()["modelRotation"].value<QVector3D>(), QVector3D(0, 0, 90));
    QCOMPARE(flap.color, QString("#336699"));
    QVERIFY(flap.encloses);
    QCOMPARE(flap.motion.mapping.outMax, 45.0);
    // a part saved before these existed looks as it did
    const SceneNodeConfig plain = loaded.sceneNodes().at(1);
    QCOMPARE(plain.size, QVector3D(1, 1, 1));
    QVERIFY(plain.rotation.isNull() && plain.pivot.isNull() && plain.modelRotation.isNull() && plain.color.isEmpty() && !plain.encloses);

    CapabilityRegistry caps;
    loaded.setModelSearchPaths({QStringLiteral(SOURCE_QML_DIR)});
    QVERIFY2(loaded.validate(&caps, error), qPrintable(error));
}

void TestLayout::testUnusablePartValues()
{
    LayoutConfig layout;
    layout.clear();
    layout.addSceneNode({{"id", "a"}, {"size", QVector3D(0, -2, 1)}, {"color", "not a colour"}});
    const SceneNodeConfig a = layout.sceneNodes().at(0);
    QVERIFY(a.size.x() > 0 && a.size.y() > 0);
    QCOMPARE(a.size.z(), 1.0f);
    QVERIFY(a.color.isEmpty());

    layout.updateSceneNode("a", {{"color", "#336699"}});
    layout.updateSceneNode("a", {{"color", "#33#336699"}});
    QCOMPARE(layout.sceneNodes().at(0).color, QString("#336699"));
    layout.updateSceneNode("a", {{"color", ""}});
    QVERIFY(layout.sceneNodes().at(0).color.isEmpty());
}

void TestLayout::testRenameAndRemoveKeepMountedParts()
{
    LayoutConfig layout;
    layout.clear();
    layout.addSceneNode({{"id", "building"}});
    layout.addSceneNode({{"id", "top"}, {"parent", "building"}});
    layout.addSceneNode({{"id", "flap"}, {"parent", "top"}});

    QVERIFY(!layout.renameSceneNode("top", "flap"));   // taken
    QVERIFY(!layout.renameSceneNode("top", "  "));
    QVERIFY(layout.renameSceneNode("top", "turret"));
    QCOMPARE(layout.sceneNodes().at(2).parentId, QString("turret"));

    layout.removeSceneNode("turret");
    QCOMPARE(layout.sceneNodes().size(), 2);
    QCOMPARE(layout.sceneNodes().at(1).parentId, QString("building"));
}

void TestLayout::testOlderCapabilitiesGainNewProperties()
{
    QTemporaryDir dir;
    QFile file(dir.filePath("capabilities.yaml"));
    QVERIFY(file.open(QIODevice::WriteOnly));
    file.write("capabilities:\n  Observatory:\n    - {name: Azimuth, command: \":GZ#\", description: Mine}\n  Custom:\n    - {name: Thing}\n");
    file.close();

    CapabilityRegistry caps;
    QString error;
    QVERIFY2(caps.loadFromFile(file.fileName(), error), qPrintable(error));
    QVERIFY(caps.getPropertyNames("Observatory").contains("ShutterPosition"));
    QCOMPARE(caps.getProperty("Observatory", "Azimuth").value("description").toString(), QString("Mine"));
    QCOMPARE(caps.getPropertyNames("Custom"), QStringList{"Thing"});
}

void TestLayout::testReadyMadeScenes()
{
    CapabilityRegistry caps;
    LayoutConfig layout;
    layout.setModelSearchPaths({QStringLiteral(SOURCE_QML_DIR)});
    const QString dir = QStringLiteral(SOURCE_QML_DIR "/../scenes");
    const QVariantList scenes = layout.readyMadeScenes(dir);
    // every file is listed, none skipped as unreadable, plus the default
    QCOMPARE(scenes.size(), QDir(dir).entryList({"*.yaml"}).size() + 1);
    QVERIFY(scenes.size() >= 3);
    for (const QVariant& scene : scenes) {
        const QVariantMap map = scene.toMap();
        QVERIFY(!map["name"].toString().isEmpty());
        QVERIFY2(layout.loadScene(map["file"].toString()), qPrintable(map["name"].toString()));
        QString error;
        QVERIFY2(layout.validate(&caps, error), qPrintable(map["name"].toString() + ": " + error));
    }
}

static void writeFile(const QString& path, const QByteArray& content)
{
    QVERIFY(QDir().mkpath(QFileInfo(path).path()));
    QFile file(path);
    QVERIFY(file.open(QIODevice::WriteOnly));
    file.write(content);
}

void TestLayout::testSaveScene()
{
    QTemporaryDir config;
    const QString dir = config.filePath("scenes");
    LayoutConfig layout;
    layout.clear();
    QVERIFY(layout.saveScene(dir, "Empty", "").contains("error"));
    layout.addSceneNode({{"id", "roof"}, {"model", "parts/Roof.qml"}, {"modelRotation", QVector3D(0, 0, 90)}});
    layout.addSceneNode({{"id", "a"}, {"model", "models/cam/cam.gltf"}, {"parent", "roof"}});
    layout.addSceneNode({{"id", "b"}, {"model", "models/cam/cam.gltf"}});
    layout.addSceneNode({{"id", "c"}, {"model", "Box.qml"}});
    QVERIFY(layout.saveScene(dir, "  ", "").contains("error"));

    const QString name = QString::fromUtf8("../Ed's \"hütte\": 1/2");
    const QVariantMap saved = layout.saveScene(dir, name, "first");
    QVERIFY2(!saved.contains("error"), qPrintable(saved["error"].toString()));
    QCOMPARE(QFileInfo(saved["file"].toString()).absolutePath(), QFileInfo(dir).absoluteFilePath());
    QCOMPARE(saved["needs"].toStringList(), QStringList({"parts/Roof.qml", "models/cam/"}));
    QCOMPARE(layout.scenesIn(dir).size(), 1);
    QCOMPARE(layout.scenesIn(dir).at(0).toMap()["name"].toString(), name);

    LayoutConfig loaded;
    QVERIFY(loaded.loadScene(saved["file"].toString()));
    QCOMPARE(loaded.sceneNodesVariant(), layout.sceneNodesVariant());

    // the same name: only when told to, and then in the same file
    QVERIFY(layout.saveScene(dir, name.toUpper(), "second").contains("error"));
    QCOMPARE(layout.scenesIn(dir).at(0).toMap()["description"].toString(), QString("first"));
    QCOMPARE(layout.saveScene(dir, name, "second", true)["file"], saved["file"]);
    QCOMPARE(layout.scenesIn(dir).size(), 1);
    QCOMPARE(layout.scenesIn(dir).at(0).toMap()["description"].toString(), QString("second"));

    // a file that can't be read is left alone
    writeFile(dir + "/Shed.yaml", "name: [broken");
    QCOMPARE(QFileInfo(layout.saveScene(dir, "Shed", "", true)["file"].toString()).fileName(), QString("Shed 2.yaml"));
    QFile broken(dir + "/Shed.yaml");
    QVERIFY(broken.open(QIODevice::ReadOnly));
    QCOMPARE(broken.readAll(), QByteArray("name: [broken"));
}

void TestLayout::testRenameAndTrashScene()
{
    QTemporaryDir config;
    const QString dir = config.filePath("scenes");
    auto read = [&](const QString& name) {
        QFile file(dir + "/" + name);
        return file.open(QIODevice::ReadOnly) ? file.readAll() : QByteArray("missing");
    };
    const QByteArray parts = "scene:\n  - {model: Box.qml, id: hut} # name: not this\n";
    writeFile(dir + "/a.yaml", "# mine\nname: Old # was New\ndescription: d\n" + parts);
    writeFile(dir + "/b.yaml", "name: Other\n" + parts);
    writeFile(dir + "/c.yaml", parts); // no name of its own
    writeFile(dir + "/d.yaml", "name: >\n  Long\n  name\n" + parts);
    LayoutConfig layout;

    QVERIFY(!layout.renameScene(dir + "/a.yaml", " ").isEmpty());
    QVERIFY(!layout.renameScene(dir + "/a.yaml", "other").isEmpty()); // taken
    QVERIFY(!layout.renameScene(dir + "/none.yaml", "x").isEmpty());
    QVERIFY(read("a.yaml").contains("name: Old"));

    // only the name changes, and the file's name with it
    QCOMPARE(layout.renameScene(dir + "/a.yaml", "My \"hut\" \\1"), QString());
    QCOMPARE(read("a.yaml"), QByteArray("missing"));
    QCOMPARE(read("My -hut- -1.yaml"), "# mine\nname: \"My \\\"hut\\\" \\\\1\"\ndescription: d\n" + parts);
    QCOMPARE(layout.renameScene(dir + "/b.yaml", "OTHER"), QString()); // its own name, in capitals
    QCOMPARE(read("OTHER.yaml"), "name: \"OTHER\"\n" + parts);
    QCOMPARE(layout.renameScene(dir + "/c.yaml", "Named"), QString());
    QCOMPARE(read("Named.yaml"), "name: \"Named\"\n" + parts);
    QCOMPARE(layout.renameScene(dir + "/d.yaml", "Short"), QString());

    QStringList names;
    for (const QVariant& scene : layout.scenesIn(dir)) {
        QVERIFY(!scene.toMap().contains("error"));
        names << scene.toMap()["name"].toString();
        QVERIFY(layout.loadScene(scene.toMap()["file"].toString()));
        QCOMPARE(layout.sceneNodes().at(0).id, QString("hut"));
    }
    names.sort();
    QCOMPARE(names, QStringList({"My \"hut\" \\1", "Named", "OTHER", "Short"}));

    QVERIFY(!layout.trashScene(dir + "/none.yaml").isEmpty());
}

void TestLayout::testLoadSceneKeepsWidgetsAndUndoes()
{
    LayoutConfig layout;
    layout.clear();
    layout.addWidget({{"id", "mine"}, {"type", "Numeric"}});
    layout.addSceneNode({{"id", "my part"}, {"model", "Box.qml"}});

    QVERIFY(!layout.loadScene("/no/such/file.yaml"));
    QCOMPARE(layout.sceneNodes().size(), 1);
    QVERIFY(!layout.canUndoScene());

    QVERIFY(layout.loadScene(QString()));
    QCOMPARE(layout.sceneNodes().size(), LayoutConfig().sceneNodes().size());
    QCOMPARE(layout.widgets().size(), 1);
    // trying another one doesn't lose the original
    QVERIFY(layout.loadScene(QStringLiteral(SOURCE_QML_DIR "/../scenes/roll-off-roof.yaml")));
    layout.undoLoadScene();
    QVERIFY(layout.canUndoScene());
    layout.undoLoadScene();
    QVERIFY(!layout.canUndoScene());
    QCOMPARE(layout.sceneNodes().size(), 1);
    QCOMPARE(layout.sceneNodes().at(0).id, QString("my part"));
}

void TestLayout::testUserParts()
{
    QTemporaryDir qmlDir, config;
    writeFile(qmlDir.filePath("Box.qml"), "x");
    writeFile(config.filePath("parts/My roof.qml"), "x");
    writeFile(config.filePath("parts/readme.txt"), "x");
    writeFile(config.filePath("parts/inner/Deep.qml"), "x");
    writeFile(config.filePath("models/a/a.glb"), "x");
    LayoutConfig layout;
    layout.setModelSearchPaths({qmlDir.path(), config.path()});

    const QVariantList parts = layout.partsIn(config.filePath("parts"));
    QCOMPARE(parts.size(), 1);
    QCOMPARE(parts.at(0).toMap()["name"].toString(), QString("My roof"));
    const QString model = parts.at(0).toMap()["model"].toString();
    QCOMPARE(model, QString("parts/My roof.qml"));
    QCOMPARE(layout.partUrl(model), QUrl::fromLocalFile(config.filePath(model)));
    QVERIFY(layout.modelExists(model));
    QCOMPARE(layout.partUrl("Box"), QUrl::fromLocalFile(qmlDir.filePath("Box.qml")));
    QVERIFY(layout.modelExists("models/a/a.glb"));
    QVERIFY(layout.partsIn(config.filePath("none")).isEmpty());

    // a scene can't have code loaded from anywhere else
    const QStringList elsewhere{"parts/../Box.qml", "../Box.qml", "parts/inner/Deep.qml", "http://localhost/Box.qml", "http://localhost/Box",
                                "file://" + qmlDir.filePath("Box.qml"), qmlDir.filePath("Box.qml"), "qrc:/Box.qml", "parts/None.qml"};
    for (const QString& path : elsewhere) {
        QVERIFY2(layout.partUrl(path).isEmpty(), qPrintable(path));
        QVERIFY2(!layout.modelExists(path), qPrintable(path));
    }
}

void TestLayout::testUserScenes()
{
    QTemporaryDir dir;
    writeFile(dir.filePath("a.yaml"), "name: Mine\ndescription: At home\nscene:\n  - {model: Box.qml, id: hut}\n");
    writeFile(dir.filePath("b.yml"), "scene:\n  - {model: Box.qml, id: hut}\n");
    writeFile(dir.filePath("c.yaml"), "name: [broken");
    writeFile(dir.filePath("d.yaml"), "name: No parts\n");
    writeFile(dir.filePath("e.yaml"), "just text");
    writeFile(dir.filePath("f.yaml"), "name: Bad\nscene:\n  - {model: Box.qml, id: hut, offset: [1, x]}\n");
    LayoutConfig layout;
    const QVariantList scenes = layout.scenesIn(dir.path());
    QCOMPARE(scenes.size(), 6);
    QCOMPARE(scenes.at(0).toMap()["name"].toString(), QString("Mine"));
    QCOMPARE(scenes.at(0).toMap()["description"].toString(), QString("At home"));
    QCOMPARE(scenes.at(1).toMap()["name"].toString(), QString("b")); // named after its file
    for (int i = 0; i < 6; ++i) {
        const QVariantMap scene = scenes.at(i).toMap();
        QCOMPARE(scene["error"].toString().isEmpty(), i < 2);
        QCOMPARE(layout.loadScene(scene["file"].toString()), i < 2);
    }
    QCOMPARE(layout.sceneNodes().size(), 1);
    QVERIFY(layout.scenesIn(dir.filePath("none")).isEmpty());
}

static QByteArray glb(const QByteArray& json)
{
    auto number = [](quint32 n) { n = qToLittleEndian(n); return QByteArray(reinterpret_cast<char*>(&n), 4); };
    return "glTF" + number(2) + number(20 + json.size()) + number(json.size()) + "JSON" + json;
}

void TestLayout::testImportModel()
{
    QTemporaryDir dir;
    const QString models = dir.filePath("config/models");
    writeFile(dir.filePath("in/my camera.gltf"), R"({"asset":{"version":"2.0"},
        "buffers":[{"uri":"a.bin"},{"uri":"data:application/octet-stream;base64,AAAA"}],
        "images":[{"uri":"tex/red%20paint.png"},{"bufferView":0}]})");
    writeFile(dir.filePath("in/a.bin"), "bin");
    writeFile(dir.filePath("in/tex/red paint.png"), "png");
    writeFile(dir.filePath("in/unrelated.txt"), "not copied");
    writeFile(dir.filePath("in/one.glb"), glb(R"({"asset":{"version":"2.0"}})"));

    QString error;
    QCOMPARE(ModelImporter::import(dir.filePath("in/my camera.gltf"), models, error), QString("my camera/my camera.gltf"));
    QVERIFY(QFile::exists(models + "/my camera/a.bin"));
    QVERIFY(QFile::exists(models + "/my camera/tex/red paint.png"));
    QVERIFY(!QFile::exists(models + "/my camera/unrelated.txt"));
    QCOMPARE(ModelImporter::import(dir.filePath("in/my camera.gltf"), models, error), QString("my camera 2/my camera.gltf"));
    QCOMPARE(ModelImporter::import(dir.filePath("in/one.glb"), models, error), QString("one/one.glb"));

    LayoutConfig layout;
    layout.setModelSearchPaths({dir.filePath("config")});
    QCOMPARE(layout.modelUrl("models/one/one.glb"), QUrl::fromLocalFile(models + "/one/one.glb"));
    QVERIFY(layout.modelExists("models/one/one.glb"));
    QVERIFY(layout.modelUrl("models/gone.glb").isEmpty());
}

void TestLayout::testImportModelFailures_data()
{
    QTest::addColumn<QString>("name");
    QTest::addColumn<QByteArray>("content");
    QTest::newRow("not glTF") << "a.gltf" << QByteArray("hello");
    QTest::newRow("truncated glb") << "a.glb" << glb(R"({"asset":{"version":"2.0"}})").left(30);
    QTest::newRow("version 1") << "a.gltf" << QByteArray(R"({"asset":{"version":"1.0"}})");
    QTest::newRow("other type") << "a.obj" << QByteArray("v 0 0 0");
    QTest::newRow("missing file") << "a.gltf" << QByteArray(R"({"asset":{"version":"2.0"},"buffers":[{"uri":"gone.bin"}]})");
    QTest::newRow("outside folder") << "a.gltf" << QByteArray(R"({"asset":{"version":"2.0"},"buffers":[{"uri":"x/../../secret"}]})");
    QTest::newRow("encoded outside") << "a.gltf" << QByteArray(R"({"asset":{"version":"2.0"},"buffers":[{"uri":"%2e%2e/secret"}]})");
    QTest::newRow("absolute") << "a.glb" << glb(R"({"asset":{"version":"2.0"},"images":[{"uri":"/etc/hostname"}]})");
    QTest::newRow("web address") << "a.gltf" << QByteArray(R"({"asset":{"version":"2.0"},"images":[{"uri":"https://example.com/a.png"}]})");
}

void TestLayout::testImportModelFailures()
{
    QFETCH(QString, name);
    QFETCH(QByteArray, content);
    QTemporaryDir dir;
    writeFile(dir.filePath("secret"), "x");
    writeFile(dir.filePath("in/" + name), content);
    QString error;
    QVERIFY(ModelImporter::import(dir.filePath("in/" + name), dir.filePath("models"), error).isEmpty());
    QVERIFY(!error.isEmpty());
    // nothing left behind
    QVERIFY(QDir(dir.filePath("models")).entryList(QDir::AllEntries | QDir::Hidden | QDir::NoDotAndDotDot).isEmpty());
}

void TestLayout::testFailedSaveKeepsOldFile()
{
    QTemporaryDir dir;
    const QString path = dir.filePath("sub/layout.yaml");
    writeFile(path, "old");
    const QFile::Permissions usual = QFile::permissions(dir.filePath("sub"));
    QVERIFY(QFile::setPermissions(path, QFile::ReadOwner));
    QVERIFY(QFile::setPermissions(dir.filePath("sub"), QFile::ReadOwner | QFile::ExeOwner));
    QString error;
    const bool saved = LayoutConfig().saveToFile(path, error);
    QFile::setPermissions(dir.filePath("sub"), usual);
    if (saved) QSKIP("running with rights that ignore file permissions");
    QVERIFY(!error.isEmpty());
    QFile file(path);
    QVERIFY(file.open(QIODevice::ReadOnly));
    QCOMPARE(file.readAll(), QByteArray("old"));
}

void TestLayout::testReset()
{
    LayoutConfig layout;
    layout.clear();
    layout.addSceneNode({{"id", "mine"}, {"model", "gone.qml"}});
    layout.setBackgroundColor("#123456");
    CapabilityRegistry caps;
    QString error;
    layout.setModelSearchPaths({QStringLiteral(SOURCE_QML_DIR)});
    QVERIFY(!layout.validate(&caps, error));

    QSignalSpy scene(&layout, &LayoutConfig::sceneNodesChanged), widgets(&layout, &LayoutConfig::widgetsChanged);
    layout.reset();
    QCOMPARE(scene.count(), 1);
    QCOMPARE(widgets.count(), 1);
    QCOMPARE(layout.sceneNodes().size(), LayoutConfig().sceneNodes().size());
    QCOMPARE(layout.widgets().size(), LayoutConfig().widgets().size());
    QCOMPARE(layout.backgroundColor(), LayoutConfig().backgroundColor());
    QVERIFY(layout.validate(&caps, error));
    QVERIFY(layout.isValid());

    layout.undoLoadScene();
    QCOMPARE(layout.sceneNodes().at(0).id, QString("mine"));
}

void TestLayout::testReading_data()
{
    QTest::addColumn<QString>("type");
    QTest::addColumn<QString>("name");
    QTest::addColumn<QVariant>("value");
    QTest::addColumn<QString>("full");
    QTest::addColumn<QString>("compact");
    const QString o = "Observatory", t = "Telescope";
    QTest::newRow("azimuth") << o << "Azimuth" << QVariant(306.64) << "306.64°" << "306.6°";
    QTest::newRow("RA") << t << "RA" << QVariant(16 + 14 / 60.0 + 48 / 3600.0) << "16h 14m 48s" << "16h 15m";
    QTest::newRow("RA carries") << t << "RA" << QVariant(5.99999) << "06h 00m 00s" << "06h 00m";
    QTest::newRow("RA wraps") << t << "RA" << QVariant(23.99999) << "00h 00m 00s" << "00h 00m";
    QTest::newRow("Dec") << t << "Dec" << QVariant(43 + 59 / 60.0 + 5 / 3600.0) << "+43° 59′ 05″" << "+43° 59′";
    QTest::newRow("Dec just south") << t << "Dec" << QVariant(-0.5) << "-00° 30′ 00″" << "-00° 30′";
    QTest::newRow("percent") << o << "ShutterPosition" << QVariant(45.0) << "45%" << "45%";
    QTest::newRow("state") << o << "Shutter" << QVariant("Opening") << "Opening" << "Opening";
    QTest::newRow("nothing yet") << o << "Azimuth" << QVariant() << "—" << "—";
    QTest::newRow("raw reply") << o << "Other" << QVariant("12#") << "12" << "12";
    QTest::newRow("no property") << "" << "" << QVariant(3.14159) << "3.14" << "3.1";
}

void TestLayout::testReading()
{
    QFETCH(QString, type);
    QFETCH(QString, name);
    QFETCH(QVariant, value);
    QFETCH(QString, full);
    QFETCH(QString, compact);
    const CapabilityRegistry caps;
    QCOMPARE(caps.reading(type, name, value).value("text").toString(), full);
    QCOMPARE(caps.reading(type, name, value, true).value("text").toString(), compact);
}

void TestLayout::testReadingRange()
{
    const CapabilityRegistry caps;
    auto range = [&](const char* type, const char* name) {
        const QVariantMap r = caps.reading(type, name, 1.0);
        return QString("%1 %2 %3").arg(r["min"].toDouble()).arg(r["max"].toDouble()).arg(r["wraps"].toBool());
    };
    QCOMPARE(range("Telescope", "Azimuth"), QString("0 360 1"));
    QCOMPARE(range("Telescope", "RA"), QString("0 24 1"));
    QCOMPARE(range("Telescope", "Altitude"), QString("-90 90 0"));
    QCOMPARE(range("Telescope", "Dec"), QString("-90 90 0"));
    QCOMPARE(range("Observatory", "ShutterPosition"), QString("0 100 0"));
}

void TestLayout::testWidgetSizeAndScale()
{
    QTemporaryDir dir;
    const QString path = dir.filePath("layout.yaml");
    QString error;
    LayoutConfig saved;
    saved.clear();
    saved.addWidget({{"id", "a"}, {"type", "Analog"}, {"width", 300}, {"height", 250}, {"min", "0"}, {"max", 90}});
    saved.addWidget({{"id", "b"}, {"type", "Analog"}});
    QVERIFY(saved.saveToFile(path, error));

    LayoutConfig loaded;
    QVERIFY2(loaded.loadFromFile(path, error), qPrintable(error));
    const QVariantMap a = loaded.widgetsVariant().at(0).toMap(), b = loaded.widgetsVariant().at(1).toMap();
    QCOMPARE(a["width"].toDouble(), 300.0);
    QCOMPARE(a["height"].toDouble(), 250.0);
    QCOMPARE(a["min"].toDouble(), 0.0);
    QCOMPARE(a["max"].toDouble(), 90.0);
    QCOMPARE(b["width"].toDouble(), 0.0);
    QVERIFY(!b.contains("min") && !b.contains("max"));

    // emptying a field goes back to automatic; nonsense does too
    loaded.updateWidget("a", {{"min", QVariant::fromValue(nullptr)}, {"max", "x"}});
    QVERIFY(!loaded.widgetsVariant().at(0).toMap().contains("min"));
    QVERIFY(!loaded.widgetsVariant().at(0).toMap().contains("max"));
}

static QStringList ids(const QList<WidgetConfig>& widgets)
{
    QStringList list;
    for (const auto& w : widgets) list << w.id;
    return list;
}

void TestLayout::testPartController()
{
    QTemporaryDir dir;
    const QString path = dir.filePath("layout.yaml");
    QString error;
    LayoutConfig layout;
    layout.clear();
    layout.addSceneNode({{"id", "pier"}, {"model", "Pier.qml"}, {"controller", "Telescope"}});
    layout.addSceneNode({{"id", "wall"}, {"model", "Box.qml"}});
    QVERIFY(layout.saveToFile(path, error));
    LayoutConfig loaded;
    QVERIFY2(loaded.loadFromFile(path, error), qPrintable(error));
    QCOMPARE(loaded.sceneNodes().at(0).controller, QString("Telescope"));
    QCOMPARE(loaded.sceneNodesVariant().at(0).toMap()["controller"].toString(), QString("Telescope"));
    QVERIFY(loaded.sceneNodes().at(1).controller.isEmpty());
    loaded.updateSceneNode("pier", {{"controller", ""}});
    QVERIFY(loaded.sceneNodes().at(0).controller.isEmpty());
}

void TestLayout::testSidebar()
{
    QTemporaryDir dir;
    const QString path = dir.filePath("layout.yaml");
    QString error;
    CapabilityRegistry caps;
    LayoutConfig layout;
    const QStringList usual = ids(layout.sidebar());
    QVERIFY(usual.size() > 1);
    QVERIFY2(layout.validate(&caps, error) || error.contains("model"), qPrintable(error));

    layout.clear();
    layout.addSidebarWidget({{"id", "a"}, {"type", "Values"}, {"properties", QStringList{"Telescope.RA", "Observatory.Shutter"}}});
    layout.addSidebarWidget({{"id", "b"}, {"type", "Numeric"}, {"background", "#102030"}, {"color", "red"}});
    layout.addWidget({{"id", "c"}, {"type", "Numeric"}});
    layout.moveSidebarWidget("b", -1);
    layout.moveSidebarWidget("b", -1); // already at the top
    QCOMPARE(ids(layout.sidebar()), QStringList({"b", "a"}));

    QSignalSpy sidebar(&layout, &LayoutConfig::sidebarChanged), dashboard(&layout, &LayoutConfig::widgetsChanged);
    layout.updateWidget("b", {{"label", "B"}, {"color", "not a colour"}});
    QCOMPARE(sidebar.count(), 1);
    QCOMPARE(dashboard.count(), 0);
    QCOMPARE(layout.sidebar().at(0).color, QString("red"));

    QVERIFY(layout.saveToFile(path, error));
    LayoutConfig loaded;
    QVERIFY2(loaded.loadFromFile(path, error), qPrintable(error));
    QCOMPARE(ids(loaded.sidebar()), QStringList({"b", "a"}));
    QCOMPARE(ids(loaded.widgets()), QStringList({"c"}));
    QCOMPARE(loaded.sidebar().at(0).background, QString("#102030"));
    QCOMPARE(loaded.sidebar().at(1).properties, QStringList({"Telescope.RA", "Observatory.Shutter"}));

    // an emptied sidebar stays empty
    loaded.removeWidget("a");
    loaded.removeWidget("b");
    QVERIFY(loaded.saveToFile(path, error));
    QVERIFY(layout.loadFromFile(path, error));
    QVERIFY(layout.sidebar().isEmpty());
    layout.resetSidebar();
    QCOMPARE(ids(layout.sidebar()), usual);

    layout.addSidebarWidget({{"id", "bad"}, {"type", "Values"}, {"properties", QStringList{"Telescope.Nothing"}}});
    QVERIFY(!layout.validate(&caps, error));
    QVERIFY2(error.contains("Telescope.Nothing"), qPrintable(error));
}

void TestLayout::testLayoutWithoutSidebar()
{
    QTemporaryDir dir;
    QFile file(dir.filePath("layout.yaml"));
    QVERIFY(file.open(QIODevice::WriteOnly));
    file.write("background_color: transparent\nwidgets:\n  - {type: Numeric, id: mine, x: 5, y: 6}\n");
    file.close();
    QString error;
    LayoutConfig layout;
    layout.clear();
    QVERIFY2(layout.loadFromFile(file.fileName(), error), qPrintable(error));
    QCOMPARE(ids(layout.widgets()), QStringList({"mine"}));
    QCOMPARE(ids(layout.sidebar()), ids(LayoutConfig().sidebar()));
    QCOMPARE(layout.backgroundFill(), QString("fill"));
    QVERIFY(layout.snapToGrid());
}

void TestLayout::testBackgrounds()
{
    QTemporaryDir dir;
    const QString path = dir.filePath("layout.yaml");
    QString error;
    LayoutConfig layout;
    layout.setBackgroundColor("#123456");
    layout.setBackgroundColor("nonsense");
    QCOMPARE(layout.backgroundColor(), QString("#123456"));
    layout.setSidebarColor("navy");
    layout.setBackgroundFill("tile");
    layout.setBackgroundFill("nonsense");
    layout.setBackgroundSource("backgrounds/sky.png");
    layout.setSnapToGrid(false);
    QVERIFY(layout.saveToFile(path, error));

    LayoutConfig loaded;
    loaded.setModelSearchPaths({dir.path()});
    QVERIFY(loaded.loadFromFile(path, error));
    QCOMPARE(loaded.backgroundColor(), QString("#123456"));
    QCOMPARE(loaded.sidebarColor(), QString("navy"));
    QCOMPARE(loaded.backgroundFill(), QString("tile"));
    QVERIFY(!loaded.snapToGrid());

    QVERIFY(QDir(dir.path()).mkdir("backgrounds"));
    QFile image(dir.filePath("backgrounds/sky.png"));
    QVERIFY(image.open(QIODevice::WriteOnly));
    QCOMPARE(loaded.imageUrl(loaded.backgroundSource()), QUrl::fromLocalFile(image.fileName()));
    QCOMPARE(loaded.imageUrl("file:///a/b.png"), QUrl("file:///a/b.png")); // as typed in older versions
    QVERIFY(loaded.imageUrl("").isEmpty());

    loaded.setBackgroundColor(""); // back to the usual one
    QCOMPARE(loaded.backgroundColor(), QString("transparent"));
}

QTEST_MAIN(TestLayout)
#include "test_layout.moc"
