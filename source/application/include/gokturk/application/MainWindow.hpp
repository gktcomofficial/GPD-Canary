#pragma once

#include <QMainWindow>

#include "gokturk/runtime/RuntimeEngine.hpp"
#include "gokturk/explorer/ProjectExplorer.hpp"
#include "gokturk/editor/EditorWidget.hpp"

class QWidget;

namespace Gokturk::Profile { class ProfilePanel; }

namespace Gokturk::Application
{
    class MainWindow final : public QMainWindow
    {
        Q_OBJECT

    public:
        explicit MainWindow(QWidget* parent = nullptr);
        ~MainWindow() override;

    private:
        void initializeWindow();

        Gokturk::Runtime::RuntimeEngine m_runtimeEngine;
        Gokturk::Explorer::ProjectExplorer* m_projectExplorer{ nullptr };
        Gokturk::Profile::ProfilePanel* m_profilePanel{ nullptr };
        Gokturk::Editor::EditorWidget* m_editorWidget{ nullptr };
    };
}