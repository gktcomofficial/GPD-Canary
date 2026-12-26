#pragma once

#include <QTreeView>

class QPainter;
class QModelIndex;
class QRect;

namespace Gokturk::Explorer::View
{
    class ExplorerTreeView final : public QTreeView
    {
    public:
        explicit ExplorerTreeView(QWidget* parent = nullptr);

    protected:
        void drawBranches(
            QPainter* painter,
            const QRect& rect,
            const QModelIndex& index
        ) const override;
    };
}