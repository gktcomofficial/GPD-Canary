#pragma once

#include <QMainWindow>
#include <QString>
#include <QFutureWatcher>

#include "gokturk/runtime/RuntimeEngine.hpp"
#include "ProjectExplorer.hpp"
#include "gokturk/editor/EditorWidget.hpp"

class QAction;
class QCloseEvent;
class QPlainTextEdit;
class QTabWidget;

namespace Gokturk::Profile
{
    class ProfilePanel;
}

namespace Gokturk::Application
{
    class MainWindow final : public QMainWindow
    {
        Q_OBJECT

    public:
        explicit MainWindow(QWidget* parent = nullptr);
        ~MainWindow() override;

    protected:
        void closeEvent(QCloseEvent* event) override;

    private:
        void initializeWindow();

        Gokturk::Editor::EditorWidget* currentEditor() const noexcept;
        QString currentFilePath() const;

        Gokturk::Editor::EditorWidget* createEditorTab(
            const QString& path = {},
            const QString& contents = {});

        void updateEditorTabTitle(
            Gokturk::Editor::EditorWidget* editor);

        bool openFile();
        bool saveFile();
        bool saveFileAs();
        bool saveEditor(
            Gokturk::Editor::EditorWidget* editor,
            bool forceSaveAs = false);

        bool maybeSaveEditor(
            Gokturk::Editor::EditorWidget* editor);

        bool maybeSaveAll();
        bool closeEditorTab(int index);

        void runCurrentFile();
        void handleRunFinished();

        void updateWindowTitle();
        void showOutputPanel(int tabIndex = 0);

        Gokturk::Runtime::RuntimeEngine m_runtimeEngine;

        Gokturk::Explorer::ProjectExplorer* m_projectExplorer{ nullptr };
        Gokturk::Profile::ProfilePanel* m_profilePanel{ nullptr };

        QFutureWatcher<Gokturk::Runtime::RuntimeResult>* m_runWatcher{ nullptr };

        QTabWidget* m_editorTabs{ nullptr };
        QTabWidget* m_outputTabs{ nullptr };

        QPlainTextEdit* m_outputView{ nullptr };
        QPlainTextEdit* m_errorView{ nullptr };

        QAction* m_runAction{ nullptr };
    };
}
