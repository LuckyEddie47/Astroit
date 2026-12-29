# Adding your own parts, observatories and interface

Most changes need no files: use **Edit Scene** and **Edit Dashboard** in Astroit, and
**Import 3D model** for glTF models. This page covers what you add as files.

Everything goes in Astroit's settings folder, `~/.config/astroit/`:

| Folder | Holds | Where it appears |
|---|---|---|
| `scenes/` | Ready-made observatories (`.yaml`) | **Ready-made observatories...** in the scene editor |
| `parts/` | Your own part types (`.qml`) | The end of the **Add Part** list |
| `models/` | Models you imported | Filled in by **Import 3D model** |
| `backgrounds/` | Images you chose | Filled in by the Dashboard editor |

Astroit creates `scenes/` and `parts/` when it starts, and looks in them each time you open
the scene editor. Restart it after changing a part that is already in use.

## Ready-made observatories

To make one from your own scene, choose **Save as ready-made...** in the scene editor. It joins
the **Ready-made observatories...** list, and Astroit tells you which file to send to share it.

**Rename or delete yours...**, at the end of that list, manages the ones you saved. Deleting moves
the file to the wastebasket.

The file is a name, a description and a list of parts, so you can also write one by hand:

```yaml
name: "Garden shed"
description: "A small building with a fixed roof"
scene:
  - model: Box.qml
    id: walls
    parent: ""
    offset: [0, -0.1, 0]
    size: [1.2, 0.6, 1.2]
    color: "#a8622a"
```

If its parts use `models/...` or `parts/...`, whoever you send it to needs those too,
in the same folders (all of `models/<name>/` for a model). A part whose file is missing is shown as a red cube. Astroit's own examples are in
[`resources/scenes`](../resources/scenes).

## Part types

**Only use parts from people you trust.** A part is program code, and can do whatever
Astroit can. An observatory file can't bring code with it: it can only use built-in parts and
those already in your `parts/` folder.

A part is a QML file whose outermost item is a Qt Quick 3D `Node`. Save this as
`parts/Weather mast.qml`:

```qml
import QtQuick
import QtQuick3D
import Astroit.Shapes

Node {
    id: mast

    // Astroit sets each of these that your part has
    property string nodeId: ""         // needed for clicking on the part
    property string partColor: ""      // the Colour setting; empty for your own
    property bool highlighted: false   // selected, or its controller was clicked
    property bool seeThrough: false    // parts inside this one should show
    property bool alert: false         // the shutter that moves it has a fault
    property var controller: null      // what moves the part, if anything does

    Cylinder {
        nodeId: mast.nodeId
        partColor: mast.partColor
        highlighted: mast.highlighted
        scale: Qt.vector3d(0.04, 1, 0.04)
    }

    // turns by itself
    Box {
        nodeId: mast.nodeId
        partColor: "#d04030"
        highlighted: mast.highlighted
        y: 0.5
        scale: Qt.vector3d(0.4, 0.05, 0.05)
        NumberAnimation on eulerRotation.y { from: 0; to: 360; duration: 4000; loops: Animation.Infinite }
    }
}
```

`import Astroit.Shapes` gives you the built-in shapes: `Box`, `Cylinder`, `Sphere`, `Prism`,
`CornerPrism` and `Walls`, each 1 unit across. In your own `Model`s, set
`pickable: true` and `objectName: nodeId` so that they can be clicked.

Live values come from `controller.values`, for example `controller.values.Azimuth`. A value is
missing until the controller has sent it. `Dome.qml` in
[`resources/qml`](../resources/qml) is a full example that shows its own moving shutter.

If a part can't be loaded, a red cube takes its place. Select it to see why.

### Changing a built-in part

Built-in parts can't be edited in place, but you can copy one into `parts/` under a new name and
change the copy. `Dome.qml`, `Pier.qml`, `MountAzimuth.qml` and `Tube.qml` also need the
[`meshes`](../resources/qml/meshes) folder beside them. For the dome:

```bash
cp resources/qml/Dome.qml ~/.config/astroit/parts/"My dome.qml"
cp -r resources/qml/meshes ~/.config/astroit/parts/
```

In a copy of a basic shape, such as `Walls.qml`, add `import Astroit.Shapes`, and copy
`shapes.js` too if the shape uses it. Then choose your part from the **Add Part** list, as the
scene goes on using the built-in one until you replace it.

## Editing the files

| To change | Edit | With |
|---|---|---|
| Your current scene, Dashboard and sidebar | `layout.yaml` | A text editor |
| A saved observatory | `scenes/<name>.yaml` | A text editor |
| How a part of your own looks and moves | `parts/<name>.qml` | A text editor or Qt Creator |
| The shape of an imported model | `models/<name>/` | Blender: import it, change it, and export it as glTF over the same file |

Close Astroit before editing `layout.yaml`: it writes that file when you leave an editor, and
would replace your changes. For the other files, restart Astroit to see a change to something
already in the scene. A saved observatory is a separate copy, so editing it changes your scene
only when you choose it from the list again.

If Astroit can't read `layout.yaml`, it says so and shows the default layout, but leaves your
file as it is for you to correct.

## Replacing the whole interface

Copy `resources/qml` from the version of Astroit you are running, change the copy, and start
Astroit with it:

```bash
./Astroit-0.1.0-x86_64.AppImage --qml-dir ~/my-astroit-interface
```

The folder must hold `main.qml`. As with parts, this is program code. Updates to Astroit don't
change your copy, so it may need updating to match a newer version. Without `--qml-dir`,
Astroit uses its own interface.
