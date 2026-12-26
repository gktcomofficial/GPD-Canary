#pragma once

#include <QString>

namespace Gokturk::Application
{
    struct DocumentLoadResult final
    {
        bool success{ false };
        QString contents;
        QString error;
    };

    struct DocumentSaveResult final
    {
        bool success{ false };
        QString error;
    };

    class DocumentFileService final
    {
    public:
        [[nodiscard]] static DocumentLoadResult loadText(
            const QString& path);

        [[nodiscard]] static DocumentSaveResult saveText(
            const QString& path,
            const QString& contents);

        [[nodiscard]] static QString normalizedPath(
            const QString& path);

        [[nodiscard]] static bool samePath(
            const QString& first,
            const QString& second);
    };
}