#include "ExplorerStyle.hpp"

namespace Gokturk::Explorer::Style
{
    QString treeViewStyleSheet()
    {
        return QStringLiteral(R"(
            QTreeView {
                background-color: transparent;
                color: #F5F5F7;
                border: 1px solid rgba(255, 255, 255, 32);
                border-radius: 10px;
                outline: none;
                padding: 0px 3px;
                font-size: 12px;
            }

            QTreeView::viewport {
                background: transparent;
            }

            QTreeView::item {
                min-height: 25px;
                padding: 3px 5px;
                border-radius: 4px;
                margin: 1px 4px;
            }

            QTreeView::item:hover {
                background-color: #303033;
            }

            QTreeView::item:selected {
                background-color: #2B2B2D;
                color: #F5F5F7;
            }

                       QTreeView::branch {
                background-color: #242426;
            }

            QScrollBar:vertical {
                background: transparent;
                width: 7px;
                margin: 2px;
            }

            QScrollBar::handle:vertical {
                background: rgba(152, 152, 157, 85);
                border-radius: 3px;
                min-height: 25px;
            }

            QScrollBar::handle:vertical:hover {
                background: rgba(209, 209, 214, 150);
            }

            QScrollBar::add-line:vertical,
            QScrollBar::sub-line:vertical {
                height: 0px;
            }

            QScrollBar::add-page:vertical,
            QScrollBar::sub-page:vertical {
                background: transparent;
            }
        )");
    }
}