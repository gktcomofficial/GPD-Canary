#include "ExplorerTreeView.hpp"

#include "ExplorerStyle.hpp"

#include <QColor>
#include <QPainter>
#include <QPen>
#include <QPoint>

namespace Gokturk::Explorer::View
{
    ExplorerTreeView::ExplorerTreeView(QWidget* parent)
        : QTreeView(parent)
    {
        setHeaderHidden(true);
        setAnimated(false);
        setIndentation(16);
        setUniformRowHeights(true);
        setSortingEnabled(true);
        setAutoFillBackground(false);

        setAttribute(Qt::WA_NoSystemBackground, true);

        viewport()->setAutoFillBackground(false);
        viewport()->setAttribute(Qt::WA_NoSystemBackground, true);

        setStyleSheet(Style::treeViewStyleSheet());

        sortByColumn(0, Qt::AscendingOrder);
    }

    void ExplorerTreeView::drawBranches(
        QPainter* painter,
        const QRect& rect,
        const QModelIndex& index
    ) const
    {
        painter->save();

        // Dal alanını her durumda opak çiz.
        painter->fillRect(rect, QColor(36, 36, 38));

        if (!model() || !model()->hasChildren(index))
        {
            painter->restore();
            return;
        }

        const QPoint center = rect.center();

        painter->setRenderHint(QPainter::Antialiasing, true);
        painter->setPen(QPen(
            QColor(154, 154, 160),
            1.6,
            Qt::SolidLine,
            Qt::RoundCap,
            Qt::RoundJoin
        ));

        if (isExpanded(index))
        {
            painter->drawLine(
                QPoint(center.x() - 3, center.y() - 1),
                QPoint(center.x(), center.y() + 2)
            );

            painter->drawLine(
                QPoint(center.x(), center.y() + 2),
                QPoint(center.x() + 3, center.y() - 1)
            );
        }
        else
        {
            painter->drawLine(
                QPoint(center.x() - 1, center.y() - 3),
                QPoint(center.x() + 2, center.y())
            );

            painter->drawLine(
                QPoint(center.x() + 2, center.y()),
                QPoint(center.x() - 1, center.y() + 3)
            );
        }

        painter->restore();
    }
}