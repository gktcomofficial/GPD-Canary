#include "ExplorerFileSystemModel.hpp"

#include <QDir>

namespace Gokturk::Explorer::Model
{
    ExplorerFileSystemModel::ExplorerFileSystemModel(QObject* parent)
        : QFileSystemModel(parent)
    {
        setFilter(
            QDir::AllEntries |
            QDir::NoDotAndDotDot |
            QDir::Hidden
        );
    }
}