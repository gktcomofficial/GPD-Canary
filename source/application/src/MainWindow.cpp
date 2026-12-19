#include "gokturk/application/MainWindow.hpp"

#include "gokturk/menu/MenuApi.hpp"
#include "gokturk/profile/ProfilePanel.hpp"
#include "gokturk/editor/EditorWidget.hpp"

#include <QFileDialog>
#include <QGuiApplication>
#include <QScreen>
#include <QHBoxLayout>
#include <QLabel>
#include <QPushButton>
#include <QSplitter>
#include <QStatusBar>
#include <QTabBar>
#include <QVBoxLayout>
#include <QWidget>

namespace Gokturk::Application
{
    MainWindow::MainWindow(QWidget* parent)
        : QMainWindow(parent)
    {
        initializeWindow();
        Gokturk::Menu::installMenus(this);
    }

    MainWindow::~MainWindow()
    {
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

        auto* splitter = new QSplitter(Qt::Horizontal, centralWidget);
        splitter->setChildrenCollapsible(false);

        auto* explorerContainer = new QWidget(splitter);
        explorerContainer->setMinimumWidth(194);
        explorerContainer->setMaximumWidth(230);
        explorerContainer->setObjectName(QStringLiteral("explorerContainer"));

        auto* explorerLayout = new QVBoxLayout(explorerContainer);
        explorerLayout->setContentsMargins(14, 10, 0, 0);
        explorerLayout->setSpacing(0);

        auto* explorerTitle = new QLabel(QStringLiteral("Proje Gezgini"), explorerContainer);
        explorerTitle->setObjectName(QStringLiteral("explorerTitle"));
        explorerTitle->setFixedSize(210, 36);
        explorerTitle->setAlignment(Qt::AlignVCenter | Qt::AlignLeft);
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
        explorerLayout->addWidget(explorerTitle, 0);
        explorerLayout->addSpacing(6);

        m_projectExplorer =
            new Gokturk::Explorer::ProjectExplorer(explorerContainer);

        m_projectExplorer->setFixedWidth(210);

        explorerLayout->addWidget(m_projectExplorer, 1);

        explorerLayout->addSpacing(6);

    m_profilePanel =
            new Gokturk::Profile::ProfilePanel(explorerContainer);

        m_profilePanel->setFixedWidth(210);
        explorerLayout->addWidget(m_profilePanel, 0);

        connect(
            m_profilePanel,
            &Gokturk::Profile::ProfilePanel::settingsRequested,
            this,
            [this]()
            {
                statusBar()->showMessage(
                    QStringLiteral("Profil ayarlari")
                );
            }
        );

        auto* editorArea = new QWidget(splitter);
        editorArea->setObjectName(QStringLiteral("editorArea"));

        auto* editorAreaLayout = new QVBoxLayout(editorArea);
        editorAreaLayout->setContentsMargins(6, 52, 14, 10);
        editorAreaLayout->setSpacing(0);

        auto* editorWorkspace = new QWidget(editorArea);
        editorWorkspace->setObjectName(QStringLiteral("editorWorkspace"));

        auto* workspaceLayout = new QHBoxLayout(editorWorkspace);
        workspaceLayout->setContentsMargins(0, 0, 0, 0);
        workspaceLayout->setSpacing(0);

        auto* editorColumn = new QWidget(editorWorkspace);
        auto* editorColumnLayout = new QVBoxLayout(editorColumn);
        editorColumnLayout->setContentsMargins(0, 0, 0, 0);
        editorColumnLayout->setSpacing(5);

        m_editorWidget = new Gokturk::Editor::EditorWidget(editorColumn);
        editorColumnLayout->addWidget(m_editorWidget, 1);

        auto* outputPanel = new QWidget(editorColumn);
        outputPanel->setObjectName(QStringLiteral("outputPanel"));
        outputPanel->setFixedHeight(110);
        outputPanel->setStyleSheet(QStringLiteral(
            "QWidget#outputPanel {"
            "background-color: rgba(25, 25, 27, 75);"
            "border: 1px solid rgba(255, 255, 255, 35);"
            "border-radius: 9px;"
            "}"
        ));

        auto* outputPanelLayout = new QVBoxLayout(outputPanel);
        outputPanelLayout->setContentsMargins(8, 6, 8, 6);
        outputPanelLayout->setSpacing(0);

        auto* outputTabs = new QTabBar(outputPanel);
        outputTabs->setObjectName(QStringLiteral("outputTabs"));
        outputTabs->setExpanding(false);
        outputTabs->setDrawBase(false);
        outputTabs->setUsesScrollButtons(false);

        outputTabs->addTab(QStringLiteral("Çıktı"));
        outputTabs->addTab(QStringLiteral("Hata"));
        outputTabs->addTab(QStringLiteral("Terminal"));
        outputTabs->setCurrentIndex(0);

        outputTabs->setStyleSheet(QStringLiteral(R"(
            QTabBar::tab {
                background: transparent;
                color: #98989D;
                border: 1px solid rgba(255, 255, 255, 35);
                border-radius: 7px;
                padding: 5px 13px;
                margin-right: 6px;
                font-size: 12px;
            }
            QTabBar::tab:selected {
                color: #F5F5F7;
                background: rgba(209, 209, 214, 42);
                border-color: rgba(255, 255, 255, 65);
            }
            QTabBar::tab:hover:!selected {
                background: rgba(255, 255, 255, 14);
                color: #F5F5F7;
            }
        )"));

        outputPanelLayout->addWidget(outputTabs, 0, Qt::AlignLeft);
        outputPanelLayout->addStretch(1);

        editorColumnLayout->addWidget(outputPanel, 0);
        workspaceLayout->addWidget(editorColumn, 7);

        auto* aiAssistantArea = new QWidget(editorWorkspace);
        aiAssistantArea->setObjectName(QStringLiteral("aiAssistantArea"));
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
                border-left: 1px solid rgba(255, 255, 255, 35);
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
    }
}


