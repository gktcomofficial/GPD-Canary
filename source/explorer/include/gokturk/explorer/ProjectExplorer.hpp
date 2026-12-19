#pragma once

#include "ExplorerApi.hpp"

#include <QWidget>
#include <QString>

class QFileSystemModel;
class QTreeView;
class QPaintEvent;


namespace Gokturk::Explorer
{
    class GOKTURKEXPLORER_API ProjectExplorer final : public QWidget
    {
        Q_OBJECT

    public:
        explicit ProjectExplorer(QWidget* parent = nullptr);
        ~ProjectExplorer() override;

        ProjectExplorer(const ProjectExplorer&) = delete;
        ProjectExplorer& operator=(const ProjectExplorer&) = delete;

        void setRootPath(const QString& path);
        [[nodiscard]] QString rootPath() const;

    signals:
        void fileActivated(const QString& filePath);

    protected:
        void paintEvent(QPaintEvent* event) override;

    private:
        void initializeUi();
        void connectSignals();

        QFileSystemModel* m_fileSystemModel{ nullptr };
        QTreeView* m_treeView{ nullptr };
        QString m_rootPath;
    };
}

