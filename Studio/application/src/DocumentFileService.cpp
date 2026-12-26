#include "gokturk/application/DocumentFileService.hpp"

#include <QDir>
#include <QFile>
#include <QFileDevice>
#include <QFileInfo>
#include <QSaveFile>

namespace Gokturk::Application
{
    DocumentLoadResult DocumentFileService::loadText(
        const QString& path)
    {
        QFile file(path);

        if (!file.open(QIODevice::ReadOnly))
            return { false, {}, file.errorString() };

        const QByteArray data = file.readAll();

        if (file.error() != QFileDevice::NoError)
            return { false, {}, file.errorString() };

        return {
            true,
            QString::fromUtf8(data),
            {}
        };
    }

    DocumentSaveResult DocumentFileService::saveText(
        const QString& path,
        const QString& contents)
    {
        QSaveFile file(path);

        if (!file.open(QIODevice::WriteOnly))
            return { false, file.errorString() };

        const QByteArray data = contents.toUtf8();

        if (file.write(data) != data.size())
        {
            const QString error = file.errorString();
            file.cancelWriting();

            return { false, error };
        }

        if (!file.commit())
            return { false, file.errorString() };

        return { true, {} };
    }

    QString DocumentFileService::normalizedPath(
        const QString& path)
    {
        if (path.isEmpty())
            return {};

        const QFileInfo info(path);

        QString result = info.canonicalFilePath();

        if (result.isEmpty())
            result = info.absoluteFilePath();

        return QDir::cleanPath(result);
    }

    bool DocumentFileService::samePath(
        const QString& first,
        const QString& second)
    {
        if (first.isEmpty() || second.isEmpty())
            return false;

        return normalizedPath(first).compare(
            normalizedPath(second),
            Qt::CaseInsensitive) == 0;
    }
}