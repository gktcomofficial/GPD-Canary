#include "gokturk/explorer/ProjectExplorer.hpp"

#include <QFileSystemModel>
#include <QLabel>
#include <QTreeView>
#include <QVBoxLayout>
#include <QDir>
#include <QSizePolicy>
#include <QPainter>
#include <QPaintEvent>
#include <QLinearGradient>
#include <QRadialGradient>
#include <QRectF>

namespace Gokturk::Explorer
{
    ProjectExplorer::ProjectExplorer(QWidget* parent)
        : QWidget(parent)
    {
        initializeUi();
        connectSignals();
    }

    ProjectExplorer::~ProjectExplorer() = default;

    void ProjectExplorer::paintEvent(QPaintEvent*)
    {
        QPainter painter(this);
        painter.setRenderHint(QPainter::Antialiasing, true);

        const QRectF panelRect = QRectF(rect()).adjusted(
            0.5, 0.5, -0.5, -0.5
        );

        painter.setPen(QPen(QColor(255, 255, 255, 20), 1.0));
        painter.setBrush(QColor(36, 36, 38, 175));
        painter.drawRoundedRect(panelRect, 10.0, 10.0);
    }
    void ProjectExplorer::initializeUi()
    {
        auto* layout = new QVBoxLayout(this);
        layout->setContentsMargins(8, 0, 8, 8);
        layout->setSpacing(0);

        setAutoFillBackground(false);
        setObjectName(QStringLiteral("projectExplorer"));
        setFixedWidth(210);
        setSizePolicy(QSizePolicy::Fixed, QSizePolicy::Expanding);
        setAutoFillBackground(false);
        setAttribute(Qt::WA_NoSystemBackground, true);
        setAttribute(Qt::WA_TranslucentBackground, true);m_fileSystemModel = new QFileSystemModel(this);
        m_fileSystemModel->setFilter(
            QDir::AllEntries |
            QDir::NoDotAndDotDot |
            QDir::Hidden
        );

        m_treeView = new QTreeView(this);
        m_treeView->setModel(m_fileSystemModel);

        m_treeView->setAutoFillBackground(false);
        m_treeView->setAttribute(Qt::WA_NoSystemBackground);

        m_treeView->viewport()->setAutoFillBackground(false);
        m_treeView->viewport()->setAttribute(Qt::WA_NoSystemBackground);
        m_treeView->setHeaderHidden(true);
        m_treeView->setAnimated(true);
        m_treeView->setIndentation(16);
        m_treeView->setUniformRowHeights(true);
        m_treeView->setSortingEnabled(true);
        m_treeView->sortByColumn(0, Qt::AscendingOrder);

        m_treeView->setStyleSheet(QStringLiteral(R"(
            QTreeView {
                background-color: transparent;
                color: #F5F5F7;
                border: 1px solid rgba(255, 255, 255, 32);
                border-radius: 10px;
                outline: none;
                padding: 0px 3px 0px 3px;
                font-size: 12px;
                selection-background: transparent;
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
                background-color: rgba(255, 255, 255, 14);
            }

            QTreeView::item:selected {
                background-color: rgba(209, 209, 214, 42);
                color: #F5F5F7;
            }

            QTreeView::branch {
                background: transparent;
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
        )"));

        for (int column = 1; column < m_fileSystemModel->columnCount(); ++column)
        {
            m_treeView->hideColumn(column);
        }
        layout->addWidget(m_treeView, 1);
    }

    void ProjectExplorer::connectSignals()
    {
        connect(
            m_treeView,
            &QTreeView::doubleClicked,
            this,
            [this](const QModelIndex& index)
            {
                if (!index.isValid() || m_fileSystemModel->isDir(index))
                {
                    return;
                }

                emit fileActivated(m_fileSystemModel->filePath(index));
            }
        );
    }

    void ProjectExplorer::setRootPath(const QString& path)
    {
        const QString normalizedPath = QDir::cleanPath(path);

        if (normalizedPath.isEmpty())
        {
            return;
        }

        const QModelIndex rootIndex =
            m_fileSystemModel->setRootPath(normalizedPath);

        if (!rootIndex.isValid())
        {
            m_rootPath.clear();
            m_treeView->setRootIndex(QModelIndex());
            return;
        }

        m_rootPath = normalizedPath;
        m_treeView->setRootIndex(rootIndex);
    }

    QString ProjectExplorer::rootPath() const
    {
        return m_rootPath;
    }
}
