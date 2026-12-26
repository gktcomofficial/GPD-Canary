#include "gokturk/application/MainWindow.hpp"
#include "gokturk/application/DocumentFileService.hpp"

#include "gokturk/menu/MenuApi.hpp"
#include "gokturk/profile/ProfilePanel.hpp"
#include "gokturk/editor/EditorWidget.hpp"

#include <QAction>
#include <QCloseEvent>
#include <QFileDialog>
#include <QFileInfo>
#include <QFutureWatcher>
#include <QGuiApplication>
#include <QHBoxLayout>
#include <QLabel>
#include <QMessageBox>
#include <QPlainTextEdit>
#include <QScreen>
#include <QSplitter>
#include <QStatusBar>
#include <QTabWidget>
#include <QTextDocument>
#include <QVBoxLayout>
#include <QWidget>

#include <QtConcurrent/QtConcurrentRun>

#include <utility>


namespace Gokturk::Application
{
    MainWindow::MainWindow(QWidget* parent)
        : QMainWindow(parent)
    {
        initializeWindow();

        Gokturk::Menu::installMenus(this);

        m_runWatcher =
            new QFutureWatcher<Gokturk::Runtime::RuntimeResult>(this);

        connect(
            m_runWatcher,
            &QFutureWatcher<Gokturk::Runtime::RuntimeResult>::finished,
            this,
            &MainWindow::handleRunFinished
        );

        if (QAction* action = findChild<QAction*>(
            QStringLiteral("file.open")))
        {
            connect(action, &QAction::triggered, this,
                [this] { openFile(); });
        }

        if (QAction* action = findChild<QAction*>(
            QStringLiteral("file.save")))
        {
            connect(action, &QAction::triggered, this,
                [this] { saveFile(); });
        }

        if (QAction* action = findChild<QAction*>(
            QStringLiteral("file.saveAs")))
        {
            connect(action, &QAction::triggered, this,
                [this] { saveFileAs(); });
        }

        if (QAction* action = findChild<QAction*>(
            QStringLiteral("file.new")))
        {
            connect(action, &QAction::triggered, this,
                [this] { createEditorTab(); });
        }

        m_runAction = findChild<QAction*>(
            QStringLiteral("run.start"));

        if (m_runAction)
        {
            connect(m_runAction, &QAction::triggered, this,
                [this] { runCurrentFile(); });
        }

        if (QAction* action = findChild<QAction*>(
            QStringLiteral("view.output")))
        {
            connect(action, &QAction::triggered, this,
                [this]
                {
                    m_outputTabs->setVisible(
                        !m_outputTabs->isVisible());
                });
        }

        updateWindowTitle();
    }

    MainWindow::~MainWindow()
    {
        if (m_runWatcher && m_runWatcher->isRunning())
            m_runWatcher->waitForFinished();

        m_runtimeEngine.shutdown();
    }

    void MainWindow::initializeWindow()
    {
        setWindowTitle(QStringLiteral("Göktürk Studio"));
        resize(1400, 700);
        setMinimumSize(800, 550);

        if (QScreen* screen = QGuiApplication::primaryScreen())
        {
            const QRect available = screen->availableGeometry();
            move(available.center() - rect().center());
        }

        statusBar()->showMessage(QStringLiteral("Hazır"));

        auto* centralWidget = new QWidget(this);
        centralWidget->setObjectName(QStringLiteral("centralWidget"));

        auto* mainLayout = new QHBoxLayout(centralWidget);
        mainLayout->setContentsMargins(0, 0, 0, 0);
        mainLayout->setSpacing(0);

        auto* splitter = new QSplitter(
            Qt::Horizontal,
            centralWidget);

        splitter->setChildrenCollapsible(false);

        // Proje gezgini

        auto* explorerContainer = new QWidget(splitter);
        explorerContainer->setMinimumWidth(194);
        explorerContainer->setMaximumWidth(230);
        explorerContainer->setObjectName(
            QStringLiteral("explorerContainer"));

        auto* explorerLayout = new QVBoxLayout(explorerContainer);
        explorerLayout->setContentsMargins(14, 10, 0, 0);
        explorerLayout->setSpacing(0);

        auto* explorerTitle = new QLabel(
            QStringLiteral("Proje Gezgini"),
            explorerContainer);

        explorerTitle->setObjectName(
            QStringLiteral("explorerTitle"));

        explorerTitle->setFixedSize(210, 36);
        explorerTitle->setAlignment(
            Qt::AlignVCenter | Qt::AlignLeft);

        explorerTitle->setContentsMargins(10, 0, 10, 0);

        explorerTitle->setStyleSheet(QStringLiteral(R"(
            QLabel#explorerTitle {
                background-color: rgba(36, 36, 38, 175);
                color: #F5F5F7;
                border: 1px solid rgba(255, 255, 255, 18);
                border-radius: 7px;
                font-size: 12px;
                font-weight: 600;
            }
        )"));

        explorerLayout->addWidget(explorerTitle);
        explorerLayout->addSpacing(6);

        m_projectExplorer =
            new Gokturk::Explorer::ProjectExplorer(
                explorerContainer);

        m_projectExplorer->setFixedWidth(210);
        explorerLayout->addWidget(m_projectExplorer, 1);
        explorerLayout->addSpacing(6);

        m_profilePanel =
            new Gokturk::Profile::ProfilePanel(
                explorerContainer);

        m_profilePanel->setFixedWidth(210);
        explorerLayout->addWidget(m_profilePanel);

        connect(
            m_profilePanel,
            &Gokturk::Profile::ProfilePanel::settingsRequested,
            this,
            [this]
            {
                statusBar()->showMessage(
                    QStringLiteral("Profil ayarları"),
                    3000);
            }
        );

        // Editör alanı

        auto* editorArea = new QWidget(splitter);
        editorArea->setObjectName(QStringLiteral("editorArea"));

        auto* editorAreaLayout = new QVBoxLayout(editorArea);
        editorAreaLayout->setContentsMargins(6, 10, 14, 10);
        editorAreaLayout->setSpacing(0);

        auto* editorWorkspace = new QWidget(editorArea);
        editorWorkspace->setObjectName(
            QStringLiteral("editorWorkspace"));

        auto* workspaceLayout = new QHBoxLayout(editorWorkspace);
        workspaceLayout->setContentsMargins(0, 0, 0, 0);
        workspaceLayout->setSpacing(0);

        auto* editorColumn = new QWidget(editorWorkspace);

        auto* editorColumnLayout =
            new QVBoxLayout(editorColumn);

        editorColumnLayout->setContentsMargins(0, 0, 0, 0);
        editorColumnLayout->setSpacing(5);

        // Çoklu belge sekmeleri

        m_editorTabs = new QTabWidget(editorColumn);
        m_editorTabs->setObjectName(
            QStringLiteral("editorTabs"));

        m_editorTabs->setDocumentMode(true);
        m_editorTabs->setTabsClosable(true);
        m_editorTabs->setMovable(true);
        m_editorTabs->setUsesScrollButtons(true);

        m_editorTabs->setStyleSheet(QStringLiteral(R"(
            QTabWidget::pane {
                border: none;
                background: transparent;
            }

            QTabBar {
                background: transparent;
                border: none;
            }

            QTabBar::base {
                border: none;
                background: transparent;
            }

            QTabBar::tab {
                background: #1E1E1E;
                color: #98989D;
                border: 1px solid rgba(255, 255, 255, 18);
                border-bottom: none;
                border-top-left-radius: 6px;
                border-top-right-radius: 6px;
                padding: 7px 14px;
                margin-right: 3px;
                font-size: 11px;
                min-width: 65px;
            }

            QTabBar::tab:selected {
                background: #292929;
                color: #F5F5F7;
                border-color: rgba(255, 255, 255, 45);
            }

            QTabBar::tab:hover:!selected {
                background: #242426;
                color: #D1D1D6;
            }

            QTabBar::close-button {
                subcontrol-position: right;
                margin-left: 6px;
            }
        )"));

        editorColumnLayout->addWidget(m_editorTabs, 1);

        connect(
            m_editorTabs,
            &QTabWidget::tabCloseRequested,
            this,
            &MainWindow::closeEditorTab
        );

        connect(
            m_editorTabs,
            &QTabWidget::currentChanged,
            this,
            [this](int)
            {
                updateWindowTitle();
            }
        );

        // Çıktı paneli

        m_outputTabs = new QTabWidget(editorColumn);
        m_outputTabs->setObjectName(
            QStringLiteral("outputTabs"));

        m_outputTabs->setFixedHeight(145);
        m_outputTabs->setDocumentMode(true);
        m_outputTabs->setVisible(false);

        auto createOutputView = [](QWidget* parent)
        {
            auto* view = new QPlainTextEdit(parent);
            view->setReadOnly(true);
            view->setLineWrapMode(QPlainTextEdit::NoWrap);

            view->setStyleSheet(QStringLiteral(R"(
                QPlainTextEdit {
                    background: transparent;
                    color: #D1D1D6;
                    border: none;
                    padding: 7px;
                    font-family: Consolas;
                    font-size: 12px;
                }
            )"));

            return view;
        };

        m_outputView = createOutputView(m_outputTabs);
        m_errorView = createOutputView(m_outputTabs);

        m_outputTabs->addTab(
            m_outputView,
            QStringLiteral("Çıktı"));

        m_outputTabs->addTab(
            m_errorView,
            QStringLiteral("Hata"));

        m_outputTabs->setStyleSheet(QStringLiteral(R"(
            QTabWidget::pane {
                border: none;
                background: transparent;
            }

            QTabBar::tab {
                background: transparent;
                color: #98989D;
                border: 1px solid rgba(255, 255, 255, 25);
                border-radius: 6px;
                padding: 4px 12px;
                margin-right: 5px;
                font-size: 11px;
            }

            QTabBar::tab:selected {
                color: #F5F5F7;
                background: rgba(209, 209, 214, 35);
                border-color: rgba(255, 255, 255, 55);
            }
        )"));

        editorColumnLayout->addWidget(m_outputTabs, 0);

        workspaceLayout->addWidget(editorColumn, 7);

        auto* aiAssistantArea = new QWidget(editorWorkspace);
        aiAssistantArea->setObjectName(
            QStringLiteral("aiAssistantArea"));

        workspaceLayout->addWidget(aiAssistantArea, 3);

        editorAreaLayout->addWidget(editorWorkspace, 1);

        splitter->addWidget(explorerContainer);
        splitter->addWidget(editorArea);
        splitter->setSizes({ 271, 1169 });

        mainLayout->addWidget(splitter);
        setCentralWidget(centralWidget);

        setStyleSheet(QStringLiteral(R"(
            QMainWindow {
                background-color: #151515;
                color: #F5F5F7;
            }

            QWidget#centralWidget {
                background-color: #151515;
            }

            QWidget#explorerContainer {
                background-color: #151515;
            }

            QWidget#editorWorkspace {
                background-color: transparent;
                border: none;
            }

            QWidget#aiAssistantArea {
                background-color: rgba(25, 25, 27, 100);

            }

            QWidget#editorArea {
                background-color: transparent;
            }

            QSplitter::handle {
                background: transparent;
                border: none;
                width: 0px;
            }

            QLabel {
                color: #98989D;
                font-size: 14px;
            }

            QPushButton {
                background-color: #D1D1D6;
                color: #151515;
                border: none;
                border-radius: 5px;
                padding: 9px 14px;
                font-weight: 600;
            }

            QPushButton:hover {
                background-color: #E5E5EA;
            }

            QStatusBar {
                background-color: #151515;
                color: #98989D;
                border-top: none;
            }
        )"));

        // Başlangıç sekmesi

        createEditorTab();
    }

    Gokturk::Editor::EditorWidget*
    MainWindow::currentEditor() const noexcept
    {
        if (!m_editorTabs)
            return nullptr;

        return qobject_cast<Gokturk::Editor::EditorWidget*>(
            m_editorTabs->currentWidget());
    }

    QString MainWindow::currentFilePath() const
    {
        auto* editor = currentEditor();

        if (!editor)
            return {};

        return editor->property("filePath").toString();
    }

    Gokturk::Editor::EditorWidget*
    MainWindow::createEditorTab(
        const QString& path,
        const QString& contents)
    {
        auto* editor =
            new Gokturk::Editor::EditorWidget(m_editorTabs);

        editor->setObjectName(
            QStringLiteral("documentEditor"));

        editor->setProperty("filePath", path);

        editor->textEditor()->setPlainText(contents);
        editor->textEditor()->document()->setModified(false);

        const QString title = path.isEmpty()
            ? QStringLiteral("Yeni Dosya")
            : QFileInfo(path).fileName();

        const int index = m_editorTabs->addTab(
            editor,
            title);

        m_editorTabs->setCurrentIndex(index);

        connect(
            editor->textEditor()->document(),
            &QTextDocument::modificationChanged,
            this,
            [this, editor](bool)
            {
                updateEditorTabTitle(editor);
                updateWindowTitle();
            }
        );

        updateEditorTabTitle(editor);
        updateWindowTitle();

        return editor;
    }

    void MainWindow::updateEditorTabTitle(
        Gokturk::Editor::EditorWidget* editor)
    {
        if (!editor || !m_editorTabs)
            return;

        const int index = m_editorTabs->indexOf(editor);

        if (index < 0)
            return;

        const QString path =
            editor->property("filePath").toString();

        QString title = path.isEmpty()
            ? QStringLiteral("Yeni Dosya")
            : QFileInfo(path).fileName();

        if (editor->textEditor()->document()->isModified())
            title += QStringLiteral(" *");

        m_editorTabs->setTabText(index, title);

        m_editorTabs->setTabToolTip(
            index,
            path.isEmpty() ? title : path);
    }

    bool MainWindow::openFile()
    {
        const QString path = QFileDialog::getOpenFileName(
            this,
            QStringLiteral("Dosya Aç"),
            QString(),
            QStringLiteral(
                "Python Dosyaları (*.py);;"
                "Tüm Dosyalar (*.*)"));

        if (path.isEmpty())
            return false;

        // Dosya zaten açıksa mevcut sekmeye geç.

        for (int i = 0; i < m_editorTabs->count(); ++i)
        {
            auto* editor =
                qobject_cast<Gokturk::Editor::EditorWidget*>(
                    m_editorTabs->widget(i));

            if (!editor)
                continue;

            const QString existingPath =
                editor->property("filePath").toString();

            if (DocumentFileService::samePath(existingPath, path))
            {
                m_editorTabs->setCurrentIndex(i);

                statusBar()->showMessage(
                    QStringLiteral("Dosya zaten açık."),
                    3000);

                return true;
            }
        }

        const auto loadResult =
            DocumentFileService::loadText(path);

        if (!loadResult.success)
        {
            QMessageBox::critical(
                this,
                QStringLiteral("Dosya Açma Hatası"),
                loadResult.error);

            return false;
        }

        const QString& contents = loadResult.contents;

        // Boş ve değiştirilmemiş başlangıç sekmesini yeniden kullan.

        auto* activeEditor = currentEditor();

        if (activeEditor &&
            activeEditor->property("filePath").toString().isEmpty() &&
            !activeEditor->textEditor()->document()->isModified() &&
            activeEditor->textEditor()->toPlainText().isEmpty())
        {
            activeEditor->setProperty("filePath", path);

            activeEditor->textEditor()->setPlainText(contents);
            activeEditor->textEditor()->document()->setModified(false);

            updateEditorTabTitle(activeEditor);
            updateWindowTitle();
        }
        else
        {
            createEditorTab(path, contents);
        }

        statusBar()->showMessage(
            QStringLiteral("Dosya açıldı: ") +
            QFileInfo(path).fileName(),
            3000);

        return true;
    }

    bool MainWindow::saveEditor(
        Gokturk::Editor::EditorWidget* editor,
        bool forceSaveAs)
    {
        if (!editor)
            return false;

        QString path =
            editor->property("filePath").toString();

        if (path.isEmpty() || forceSaveAs)
        {
            path = QFileDialog::getSaveFileName(
                this,
                QStringLiteral("Farklı Kaydet"),
                path,
                QStringLiteral(
                    "Python Dosyaları (*.py);;"
                    "Tüm Dosyalar (*.*)"));

            if (path.isEmpty())
                return false;
        }

        // Başka bir sekmenin dosyasının üzerine yazılmasını önle.

        for (int i = 0; i < m_editorTabs->count(); ++i)
        {
            auto* other =
                qobject_cast<Gokturk::Editor::EditorWidget*>(
                    m_editorTabs->widget(i));

            if (!other || other == editor)
                continue;

            const QString otherPath =
                other->property("filePath").toString();

            if (DocumentFileService::samePath(otherPath, path))
            {
                QMessageBox::warning(
                    this,
                    QStringLiteral("Dosya Zaten Açık"),
                    QStringLiteral(
                        "Bu dosya başka bir sekmede zaten açık."));

                return false;
            }
        }

        const auto saveResult =
            DocumentFileService::saveText(
                path,
                editor->textEditor()->toPlainText());

        if (!saveResult.success)
        {
            QMessageBox::critical(
                this,
                QStringLiteral("Dosya Kaydetme Hatası"),
                saveResult.error);

            return false;
        }

        editor->setProperty("filePath", path);
        editor->textEditor()->document()->setModified(false);

        updateEditorTabTitle(editor);
        updateWindowTitle();

        statusBar()->showMessage(
            QStringLiteral("Dosya kaydedildi: ") +
            QFileInfo(path).fileName(),
            3000);

        return true;
    }

    bool MainWindow::saveFile()
    {
        return saveEditor(currentEditor());
    }

    bool MainWindow::saveFileAs()
    {
        return saveEditor(currentEditor(), true);
    }

    bool MainWindow::maybeSaveEditor(
        Gokturk::Editor::EditorWidget* editor)
    {
        if (!editor)
            return true;

        auto* document =
            editor->textEditor()->document();

        if (!document->isModified())
            return true;

        const auto answer = QMessageBox::warning(
            this,
            QStringLiteral("Kaydedilmemiş Değişiklikler"),
            QStringLiteral(
                "Bu sekmede kaydedilmemiş değişiklikler var."),
            QMessageBox::Save |
            QMessageBox::Discard |
            QMessageBox::Cancel,
            QMessageBox::Save);

        if (answer == QMessageBox::Save)
            return saveEditor(editor);

        return answer == QMessageBox::Discard;
    }

    bool MainWindow::maybeSaveAll()
    {
        for (int i = 0; i < m_editorTabs->count(); ++i)
        {
            auto* editor =
                qobject_cast<Gokturk::Editor::EditorWidget*>(
                    m_editorTabs->widget(i));

            if (!editor)
                continue;

            if (!maybeSaveEditor(editor))
                return false;
        }

        return true;
    }

    bool MainWindow::closeEditorTab(int index)
    {
        if (index < 0 || index >= m_editorTabs->count())
            return false;

        auto* editor =
            qobject_cast<Gokturk::Editor::EditorWidget*>(
                m_editorTabs->widget(index));

        if (!editor)
            return false;

        if (!maybeSaveEditor(editor))
            return false;

        m_editorTabs->removeTab(index);
        editor->deleteLater();

        if (m_editorTabs->count() == 0)
            createEditorTab();

        updateWindowTitle();

        return true;
    }

    void MainWindow::runCurrentFile()
    {
        if (m_runWatcher->isRunning())
        {
            statusBar()->showMessage(
                QStringLiteral("Bir program zaten çalışıyor."),
                3000);

            return;
        }

        auto* editor = currentEditor();

        if (!editor)
            return;

        QString path =
            editor->property("filePath").toString();

        if (path.isEmpty() ||
            editor->textEditor()->document()->isModified())
        {
            if (!saveEditor(editor))
                return;

            path = editor->property("filePath").toString();
        }

        if (path.isEmpty())
            return;

        if (QFileInfo(path).suffix().compare(
            QStringLiteral("py"),
            Qt::CaseInsensitive) != 0)
        {
            QMessageBox::warning(
                this,
                QStringLiteral("Desteklenmeyen Dosya"),
                QStringLiteral(
                    "Şu anda yalnızca Python (.py) dosyaları "
                    "çalıştırılabilir."));

            return;
        }

        Gokturk::Runtime::RuntimeRequest request;

        request.language =
            Gokturk::Runtime::Language::Python;

        request.sourceFile = path.toStdWString();

        request.workingDirectory =
            QFileInfo(path).absolutePath().toStdWString();

        m_outputView->clear();
        m_errorView->clear();

        showOutputPanel(0);

        if (m_runAction)
            m_runAction->setEnabled(false);

        statusBar()->showMessage(
            QStringLiteral("Python programı çalıştırılıyor..."));

        m_runWatcher->setFuture(
            QtConcurrent::run(
                [this, request = std::move(request)]() mutable
                {
                    return m_runtimeEngine.execute(request);
                }
            )
        );
    }

    void MainWindow::handleRunFinished()
    {
        const auto result = m_runWatcher->result();

        const QString standardOutput = QString::fromUtf8(
            result.standardOutput.data(),
            static_cast<qsizetype>(
                result.standardOutput.size()));

        const QString standardError = QString::fromUtf8(
            result.standardError.data(),
            static_cast<qsizetype>(
                result.standardError.size()));

        m_outputView->setPlainText(standardOutput);
        m_errorView->setPlainText(standardError);

        if (result.error.hasError())
        {
            if (m_errorView->toPlainText().isEmpty())
            {
                m_errorView->setPlainText(
                    QString::fromUtf8(
                        result.error.message.data(),
                        static_cast<qsizetype>(
                            result.error.message.size())));
            }

            showOutputPanel(1);

            statusBar()->showMessage(
                QStringLiteral("Çalıştırma başarısız: ") +
                QString::fromUtf8(
                    result.error.message.data(),
                    static_cast<qsizetype>(
                        result.error.message.size())),
                7000);
        }
        else
        {
            showOutputPanel(
                standardError.isEmpty() ? 0 : 1);

            statusBar()->showMessage(
                QStringLiteral(
                    "Program tamamlandı. Çıkış kodu: %1 | Süre: %2 ms")
                    .arg(result.exitCode)
                    .arg(result.executionTime.count()),
                5000);
        }

        if (m_runAction)
            m_runAction->setEnabled(true);
    }

    void MainWindow::showOutputPanel(int tabIndex)
    {
        m_outputTabs->setVisible(true);
        m_outputTabs->setCurrentIndex(tabIndex);
    }

    void MainWindow::updateWindowTitle()
    {
        QString title = QStringLiteral("Göktürk Studio");

        if (auto* editor = currentEditor())
        {
            const QString path =
                editor->property("filePath").toString();

            title += QStringLiteral(" - ");

            title += path.isEmpty()
                ? QStringLiteral("Yeni Dosya")
                : QFileInfo(path).fileName();

            if (editor->textEditor()->document()->isModified())
                title += QStringLiteral(" *");
        }

        setWindowTitle(title);
    }

    void MainWindow::closeEvent(QCloseEvent* event)
    {
        if (!maybeSaveAll())
        {
            event->ignore();
            return;
        }

        event->accept();
    }
}
