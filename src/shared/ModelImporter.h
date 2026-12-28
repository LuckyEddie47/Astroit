// SPDX-FileCopyrightText: 2026 Ed Lee
// SPDX-License-Identifier: GPL-3.0-only

#ifndef MODELIMPORTER_H
#define MODELIMPORTER_H

#include <QString>
#include <QStringList>

namespace Astroit {

// Copies a glTF 2.0 model (.glb or .gltf) into the app's own folder, with the texture and
// data files it refers to, so the scene doesn't depend on where the original is kept.
class ModelImporter
{
public:
    // Returns the copy's path relative to modelsDir ("camera/camera.gltf"), or an empty string
    // with errorMessage set, leaving nothing behind. An earlier import isn't overwritten.
    static QString import(const QString& sourceFile, const QString& modelsDir, QString& errorMessage);

    // The files a model refers to, relative to it. False if it can't be used.
    static bool readReferences(const QString& sourceFile, QStringList& files, QString& errorMessage);
};

} // namespace Astroit

#endif // MODELIMPORTER_H
