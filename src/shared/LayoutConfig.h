// SPDX-FileCopyrightText: 2026 Ed Lee
// SPDX-License-Identifier: GPL-3.0-only

#ifndef LAYOUTCONFIG_H
#define LAYOUTCONFIG_H

#include <QString>
#include <QStringList>
#include <QList>
#include <QVector3D>
#include <QObject>
#include <QtNumeric>
#include <QUrl>
#include "ValueMappingEngine.h"

namespace Astroit {

struct WidgetConfig {
    QString type;
    QString id;
    QString label;
    double x = 0;
    double y = 0;
    double width = 0;     // 0: the usual size for its type
    double height = 0;
    double min = qQNaN(); // ends of a gauge's scale; NaN: the property's usual range
    double max = qQNaN();
    QString propertyLink; // e.g. "Telescope.Azimuth"
    QStringList properties;   // for "Values", which lists several
    QString background;       // colour; empty for the theme's, "transparent" for no frame either
    QString color;            // of the needle, bar or text; empty for the usual
    MappingDefinition mapping;
};

struct SceneNodeConfig {
    QString model;
    QString id;
    QString parentId;
    QVector3D offset;             // where the part's hinge point goes, from the parent's
    QVector3D rotation;           // fixed angle, degrees; motion is relative to it
    QVector3D size{1, 1, 1};      // scale of the model along its own axes
    // The point of the model that sits at offset and that it turns about, in the model's own
    // units before size is applied: for the basic shapes, -0.5 to 0.5 is edge to edge
    QVector3D pivot;
    QVector3D modelRotation;      // turns only the model, about its hinge point, once sized
    QString color;                // "#RRGGBB" or a name; empty for the model's own
    // Highlighted along with this controller, for a part with no live data of its own; empty:
    // the controller that moves it, or what it is mounted on
    QString controller;
    bool encloses = false;        // see-through when the parts inside it need to be seen
    
    struct Motion {
        QString type = "none"; // or "rotation", "linear"
        QVector3D axis{0, 1, 0};
        QString propertyLink;
        MappingDefinition mapping;
    } motion;
};

class CapabilityRegistry;

class LayoutConfig : public QObject
{
    Q_OBJECT
    Q_PROPERTY(QVariantList widgets READ widgetsVariant NOTIFY widgetsChanged)
    // Shown beside the scene and the Dashboard, from top to bottom; x and y aren't used
    Q_PROPERTY(QVariantList sidebar READ sidebarVariant NOTIFY sidebarChanged)
    Q_PROPERTY(QVariantList sceneNodes READ sceneNodesVariant NOTIFY sceneNodesChanged)
    Q_PROPERTY(bool canUndoScene READ canUndoScene NOTIFY sceneNodesChanged)
    Q_PROPERTY(QString backgroundSource READ backgroundSource WRITE setBackgroundSource NOTIFY backgroundSourceChanged)
    // "fill" (cropped to cover it all), "fit", "stretch", "tile" or "center"
    Q_PROPERTY(QString backgroundFill READ backgroundFill WRITE setBackgroundFill NOTIFY backgroundFillChanged)
    Q_PROPERTY(QString backgroundColor READ backgroundColor WRITE setBackgroundColor NOTIFY backgroundColorChanged)
    Q_PROPERTY(QString sidebarColor READ sidebarColor WRITE setSidebarColor NOTIFY sidebarColorChanged)
    // Widgets dragged in the editor line up with its grid
    Q_PROPERTY(bool snapToGrid READ snapToGrid WRITE setSnapToGrid NOTIFY snapToGridChanged)
    Q_PROPERTY(bool isValid READ isValid NOTIFY validationChanged)
    Q_PROPERTY(QString validationError READ validationError NOTIFY validationChanged)
    
public:
    explicit LayoutConfig(QObject* parent = nullptr);
    
    bool loadFromFile(const QString& filePath, QString& errorMessage);
    // Replaces the file only once all of it is written; on failure the old one stays
    bool saveToFile(const QString& filePath, QString& errorMessage);
    bool validate(const CapabilityRegistry* caps, QString& errorMessage);

    // Where the scene looks for a node's model: the folder the QML is loaded from, since
    // SceneNode.qml resolves "Dome.qml" relative to itself. A folder may be a resource
    // path (":/..."). Default: the QML module's resources, kModelResourceDir.
    static const QString kModelResourceDir;
    void setModelSearchPaths(const QStringList& dirs) { m_modelSearchPaths = dirs; }
    QStringList modelSearchPaths() const { return m_modelSearchPaths; }
    // "#Cube" style primitives always exist; "qrc:/..." and absolute paths are checked
    // as given; anything else is looked up in the search folders
    bool modelExists(const QString& model) const;
    // Where to load a model file from, by the same rules; empty if it doesn't exist
    Q_INVOKABLE QUrl modelUrl(const QString& model) const;

    // The user's own part types, in this folder beside layout.yaml; "parts/<file>.qml" as a model
    static const QString kPartsFolder;
    // Where to load a part type (QML) from; empty if there is none. It can only be a built-in one
    // or one in kPartsFolder: QML is program code, and a scene from someone else must not be able
    // to run it from anywhere else, such as a web address.
    Q_INVOKABLE QUrl partUrl(const QString& model) const;
    // The part types in dir, for the editor: name and model
    Q_INVOKABLE QVariantList partsIn(const QString& dir) const;
    
    void setDefaults();
    // setDefaults for a layout already on show: updates it, and undoLoadScene can bring the
    // scene back (not the widgets)
    void reset();
    void setDefaultWidgets();
    void setDefaultSidebar();
    Q_INVOKABLE void resetSidebar();
    void setDefaultScene();

    QString backgroundSource() const { return m_backgroundSource; }
    void setBackgroundSource(const QString& source);

    QString backgroundColor() const { return m_backgroundColor; }
    void setBackgroundColor(const QString& color);

    QString backgroundFill() const { return m_backgroundFill; }
    void setBackgroundFill(const QString& fill);

    // empty for the theme's
    QString sidebarColor() const { return m_sidebarColor; }
    void setSidebarColor(const QString& color);

    bool snapToGrid() const { return m_snapToGrid; }
    void setSnapToGrid(bool snap);

    // Where to load a background image from: a file in the config folder, an absolute path or
    // a URL. Empty if there is none.
    Q_INVOKABLE QUrl imageUrl(const QString& source) const;

    bool isValid() const { return m_isValid; }
    QString validationError() const { return m_validationError; }

    QList<WidgetConfig> widgets() const { return m_widgets; }
    QVariantList widgetsVariant() const;
    QList<WidgetConfig> sidebar() const { return m_sidebar; }
    QVariantList sidebarVariant() const;
    
    QList<SceneNodeConfig> sceneNodes() const { return m_sceneNodes; }
    QVariantList sceneNodesVariant() const;
    
    // Widgets of the Dashboard and the sidebar alike, by id
    Q_INVOKABLE void addWidget(const QVariantMap& config);
    Q_INVOKABLE void addSidebarWidget(const QVariantMap& config);
    // Up (-1) or down (1) the sidebar
    Q_INVOKABLE void moveSidebarWidget(const QString& id, int step);
    Q_INVOKABLE void removeWidget(const QString& id);
    Q_INVOKABLE void updateWidget(const QString& id, const QVariantMap& config);

    Q_INVOKABLE void addSceneNode(const QVariantMap& config);
    Q_INVOKABLE void removeSceneNode(const QString& id);
    // Changes a node's id, and its children's link to it. False if newId is empty or taken.
    Q_INVOKABLE bool renameSceneNode(const QString& id, const QString& newId);
    Q_INVOKABLE void updateSceneNode(const QString& id, const QVariantMap& config);
    Q_INVOKABLE void clear();

    // Ready-made scenes: the default dome, then the *.yaml files in dir. Each entry has name,
    // description and file, which is what loadScene takes; it is empty for the default.
    static const QString kSceneResourceDir;
    Q_INVOKABLE QVariantList readyMadeScenes(const QString& dir = kSceneResourceDir) const;
    // The same for the files in dir alone. One that can't be used has error too, saying why.
    Q_INVOKABLE QVariantList scenesIn(const QString& dir) const;
    // Saves the scene to dir as a ready-made one. Returns file, and needs: the user's own models
    // and parts it uses, relative to the config folder, to share along with it. Or error; there is
    // one if dir has a scene of that name already, unless replace is set.
    Q_INVOKABLE QVariantMap saveScene(const QString& dir, const QString& name, const QString& description, bool replace = false) const;
    // Change a saved scene's file, as listed by scenesIn. Return why not, or an empty string.
    Q_INVOKABLE QString renameScene(const QString& file, const QString& name) const;
    Q_INVOKABLE QString trashScene(const QString& file) const; // to the desktop's wastebasket
    // Replaces the scene, but not the widgets. On failure returns false and changes nothing.
    Q_INVOKABLE bool loadScene(const QString& file);
    // Goes back to the scene that loadScene replaced; again for the one before that, so trying
    // several ready-made scenes does not lose the user's own
    bool canUndoScene() const { return !m_replacedScenes.isEmpty(); }
    Q_INVOKABLE void undoLoadScene();

signals:
    void widgetsChanged();
    void sceneNodesChanged();
    void backgroundSourceChanged();
    void backgroundColorChanged();
    void backgroundFillChanged();
    void sidebarChanged();
    void sidebarColorChanged();
    void snapToGridChanged();
    void validationChanged();

private:
    QString sceneNamed(const QString& dir, const QString& name) const;
    QString findModel(const QString& model) const;
    void emitSettingsChanged();
    WidgetConfig* findWidget(const QString& id, bool& inSidebar);

    QList<WidgetConfig> m_widgets;
    QList<WidgetConfig> m_sidebar;
    QList<SceneNodeConfig> m_sceneNodes;
    QList<QList<SceneNodeConfig>> m_replacedScenes;
    QString m_backgroundSource;
    QString m_backgroundColor;
    QString m_backgroundFill = "fill";
    QString m_sidebarColor;
    bool m_snapToGrid = true;
    bool m_isValid = true;
    QString m_validationError;
    QStringList m_modelSearchPaths{kModelResourceDir};
};

} // namespace Astroit

#endif // LAYOUTCONFIG_H
