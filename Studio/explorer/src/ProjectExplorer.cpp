#include "ProjectExplorer.hpp"

#include "ExplorerFileSystemModel.hpp"
#include "ExplorerTreeView.hpp"

#include <QDir>
#include <QFileInfo>
#include <QVBoxLayout>
#include <QSizePolicy>
#include <QPainter>
#include <QPaintEvent>
#include <QColor>
#include <QPen>
#include <QRectF>
#include <QModelIndex>

namespace Gokturk::Explorer
{
    ProjectExplorer::ProjectExplorer(QWidget* parent)
        : QWidget(parent)
    {
        initializeUi();
        connectSignals();
    }

    ProjectExplorer::~ProjectExplorer() = default;

    void ProjectExplorer::initializeUi()
    {
        auto* layout = new QVBoxLayout(this);

        layout->setContentsMargins(8, 0, 8, 8);
        layout->setSpacing(0);

        setObjectName(QStringLiteral("projectExplorer"));
        setFixedWidth(210);

        setSizePolicy(
            QSizePolicy::Fixed,
            QSizePolicy::Expanding
        );

        setAutoFillBackground(false);
        setAttribute(Qt::WA_NoSystemBackground, true);
        setAttribute(Qt::WA_TranslucentBackground, true);

        m_fileSystemModel =
            new Model::ExplorerFileSystemModel(this);

        m_treeView =
            new View::ExplorerTreeView(this);

        m_treeView->setModel(m_fileSystemModel);

        for (
            int column = 1;
            column < m_fileSystemModel->columnCount();
            ++column
        )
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
                if (
                    !index.isValid() ||
                    m_fileSystemModel->isDir(index)
                )
                {
                    return;
                }

                emit fileActivated(
                    m_fileSystemModel->filePath(index)
                );
            }
        );
    }

    void ProjectExplorer::paintEvent(QPaintEvent*)
    {
        QPainter painter(this);

        painter.setRenderHint(QPainter::Antialiasing, true);

        const QRectF panelRect =
            QRectF(rect()).adjusted(
                0.5,
                0.5,
                -0.5,
                -0.5
            );

        painter.setPen(
            QPen(QColor(255, 255, 255, 20), 1.0)
        );

        painter.setBrush(
            QColor(36, 36, 38, 175)
        );

        painter.drawRoundedRect(
            panelRect,
            10.0,
            10.0
        );
    }

    void ProjectExplorer::setRootPath(const QString& path)
    {
        if (path.trimmed().isEmpty())
        {
            m_rootPath.clear();
            m_treeView->setRootIndex(QModelIndex());
            m_fileSystemModel->setRootPath(QString());
            return;
        }

        const QString normalizedPath =
            QDir::cleanPath(
                QFileInfo(path).absoluteFilePath()
            );

        const QFileInfo pathInfo(normalizedPath);

        if (!pathInfo.exists() || !pathInfo.isDir())
        {
            m_rootPath.clear();
            m_treeView->setRootIndex(QModelIndex());
            m_fileSystemModel->setRootPath(QString());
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