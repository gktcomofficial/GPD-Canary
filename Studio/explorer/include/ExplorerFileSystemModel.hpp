#pragma once

#include <QFileSystemModel>

namespace Gokturk::Explorer::Model
{
    class ExplorerFileSystemModel final : public QFileSystemModel
    {
    public:
        explicit ExplorerFileSystemModel(QObject* parent = nullptr);
    };
}