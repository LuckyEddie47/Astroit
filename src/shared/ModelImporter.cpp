// SPDX-FileCopyrightText: 2026 Ed Lee
// SPDX-License-Identifier: GPL-3.0-only

#include "ModelImporter.h"

#include <QCoreApplication>
#include <QDir>
#include <QFile>
#include <QFileInfo>
#include <QJsonArray>
#include <QJsonDocument>
#include <QJsonObject>
#include <QTemporaryDir>
#include <QUrl>
#include <QtEndian>

namespace Astroit {

static QString text(const char* message)
{
    return QCoreApplication::translate("ModelImporter", message);
}

// The JSON part of a model: all of a .gltf, or the first chunk of a .glb
static QByteArray readJson(QFile& file)
{
    const QByteArray start = file.peek(20);
    if (!start.startsWith("glTF")) return file.readAll();
    if (start.size() < 20 || start.mid(16, 4) != "JSON") return {};
    const quint32 length = qFromLittleEndian<quint32>(start.constData() + 12);
    if (length > file.size() - 20) return {};
    file.skip(20);
    return file.read(length);
}

bool ModelImporter::readReferences(const QString& sourceFile, QStringList& files, QString& errorMessage)
{
    files.clear();
    QFile file(sourceFile);
    if (!file.open(QIODevice::ReadOnly)) {
        errorMessage = file.errorString();
        return false;
    }
    const QJsonObject model = QJsonDocument::fromJson(readJson(file)).object();
    const QString version = model["asset"].toObject()["version"].toString();
    if (version.isEmpty()) {
        errorMessage = text("This is not a glTF model.");
        return false;
    }
    if (!version.startsWith("2.")) {
        errorMessage = text("This is a glTF %1 model; only version 2 is supported.").arg(version);
        return false;
    }

    for (const char* list : {"buffers", "images"}) {
        for (const QJsonValue& entry : model[QLatin1String(list)].toArray()) {
            const QString uri = entry.toObject()["uri"].toString();
            if (uri.isEmpty() || uri.startsWith("data:")) continue; // inside the model itself
            const QString path = QDir::cleanPath(QUrl::fromPercentEncoding(uri.toUtf8()));
            // The copy keeps the same relative paths, so they must stay in the model's folder
            if (uri.contains("://") || QDir::isAbsolutePath(path) || path == ".." || path.startsWith("../")) {
                errorMessage = text("The model uses a file outside its own folder: %1\n"
                                    "Exporting it as a single .glb file avoids this.").arg(uri);
                return false;
            }
            if (!files.contains(path)) files << path;
        }
    }
    return true;
}

QString ModelImporter::import(const QString& sourceFile, const QString& modelsDir, QString& errorMessage)
{
    const QFileInfo source(sourceFile);
    const QString suffix = source.suffix().toLower();
    if (suffix != "glb" && suffix != "gltf") {
        errorMessage = text("Only .glb and .gltf models can be imported.");
        return {};
    }
    QStringList files;
    if (!readReferences(sourceFile, files, errorMessage)) return {};
    files.prepend(source.fileName());

    QDir models(modelsDir);
    if (!models.mkpath(".")) {
        errorMessage = text("Can't create the folder %1").arg(modelsDir);
        return {};
    }
    // Copied under a temporary name, which is removed again if anything fails
    QTemporaryDir copy(models.filePath(".import-XXXXXX"));
    if (!copy.isValid()) {
        errorMessage = copy.errorString();
        return {};
    }
    for (const QString& name : files) {
        const QString target = copy.filePath(name);
        QFile file(source.dir().filePath(name));
        if (!QDir().mkpath(QFileInfo(target).path()) || !file.copy(target)) {
            errorMessage = text("Can't copy %1: %2").arg(name, file.errorString());
            return {};
        }
    }

    const QString base = source.completeBaseName();
    QString folder = base;
    for (int n = 2; models.exists(folder); ++n) folder = QString("%1 %2").arg(base).arg(n);
    if (!models.rename(copy.path(), folder)) {
        errorMessage = text("Can't create the folder %1").arg(models.filePath(folder));
        return {};
    }
    copy.setAutoRemove(false);
    return folder + "/" + source.fileName();
}

} // namespace Astroit
