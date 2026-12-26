#pragma once

#include "ExplorerApi.hpp"

#include <QWidget>
#include <QString>

namespace Gokturk::Explorer::Model
{
    class ExplorerFileSystemModel;
}

namespace Gokturk::Explorer::View
{
    class ExplorerTreeView;
}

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

        Model::ExplorerFileSystemModel* m_fileSystemModel{ nullptr };
        View::ExplorerTreeView* m_treeView{ nullptr };

        QString m_rootPath;
    };
}