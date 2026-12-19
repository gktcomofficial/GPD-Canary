#include "gokturk/welcome/WelcomeWidget.hpp"
#include "gokturk/welcome/WelcomeSteps.hpp"
#include "gokturk/welcome/ProjectMessages.hpp"

#include <QLineEdit>
#include <QComboBox>
#include <QFileDialog>
#include <QDir>
#include <QRegularExpression>

#include <QLabel>
#include <QFrame>
#include <QPushButton>
#include <QStackedWidget>
#include <QStyle>
#include <QVBoxLayout>
#include <QHBoxLayout>
#include <QSizePolicy>
#include <QFileInfo>
#include <QSettings>
#include <QListWidget>

namespace Gokturk::Welcome
{
    namespace
    {
        bool isValidProjectName(const QString& name)
        {
            if (name.isEmpty()
                || name == QStringLiteral(".")
                || name == QStringLiteral("..")
                || name.endsWith(QLatin1Char('.'))
                || name.endsWith(QLatin1Char(' ')))
            {
                return false;
            }

            static const QRegularExpression invalidCharacters(
                QStringLiteral(R"([<>:"/\\|?*])"));

            static const QRegularExpression reservedNames(
                QStringLiteral(
                    R"(^(CON|PRN|AUX|NUL|CONIN\$|CONOUT\$|COM[1-9¹²³]|LPT[1-9¹²³])(\..*)?$)"),
                QRegularExpression::CaseInsensitiveOption);

            if (invalidCharacters.match(name).hasMatch()
                || reservedNames.match(name).hasMatch())
            {
                return false;
            }

            for (const QChar character : name)
            {
                if (character.category() == QChar::Other_Control)
                    return false;
            }

            return true;
        }

        QString nextProjectName(const QString& location)
        {
            const QDir directory(location);

            for (quint32 index = 1; index < 1000000; ++index)
            {
                const QString candidate =
                    QStringLiteral("GokturkProject%1").arg(index);

                if (!directory.exists(candidate))
                    return candidate;
            }

            return QStringLiteral("GokturkProject");
        }

        QWidget* createInfoPage(
            const QString& title,
            const QString& description,
            QWidget* parent)
        {
            auto* page = new QWidget(parent);
            auto* layout = new QVBoxLayout(page);

            layout->setContentsMargins(32, 28, 32, 28);
            layout->setSpacing(14);

            auto* heading = new QLabel(title, page);
            heading->setObjectName(QStringLiteral("pageHeading"));

            auto* detail = new QLabel(description, page);
            detail->setObjectName(QStringLiteral("pageDescription"));
            detail->setWordWrap(true);

            layout->addWidget(heading);
            layout->addWidget(detail);
            layout->addStretch();

            return page;
        }
    }

    WelcomeWidget::WelcomeWidget(QWidget* parent)
        : QWidget(parent)
    {
        initializeUi();
        setStep(0);
    }

    WelcomeWidget::~WelcomeWidget() = default;

    void WelcomeWidget::initializeUi()
    {
        setObjectName(QStringLiteral("welcomeWidget"));

        auto* rootLayout = new QVBoxLayout(this);
        rootLayout->setContentsMargins(0, 0, 0, 0);
        rootLayout->setSpacing(0);

        auto* workspace = new QWidget(this);
        auto* workspaceLayout = new QHBoxLayout(workspace);

        workspaceLayout->setContentsMargins(0, 0, 0, 0);
        workspaceLayout->setSpacing(0);

        // Sol aşama menüsü
        auto* navigation = new QWidget(workspace);
        navigation->setObjectName(QStringLiteral("welcomeNavigation"));
        navigation->setFixedWidth(230);

        auto* navigationLayout = new QVBoxLayout(navigation);
        navigationLayout->setContentsMargins(20, 28, 16, 20);
        navigationLayout->setSpacing(12);

        auto* brand = new QLabel(
            QStringLiteral("Göktürk Studio"), navigation);
        brand->setObjectName(QStringLiteral("welcomeBrand"));

        auto* navigationTitle = new QLabel(
            QStringLiteral("BAŞLANGIÇ"), navigation);
        navigationTitle->setObjectName(QStringLiteral("navigationCaption"));

        navigationLayout->addWidget(brand);
        navigationLayout->addSpacing(28);
        navigationLayout->addWidget(navigationTitle);
        navigationLayout->addSpacing(12);

        m_steps = new WelcomeSteps(navigation);

        connect(m_steps, &WelcomeSteps::stepSelected,
                this, &WelcomeWidget::setStep);

        navigationLayout->addWidget(m_steps);
        navigationLayout->addStretch();

        // Sağ içerik alanı
        auto* content = new QWidget(workspace);
        content->setObjectName(QStringLiteral("welcomeContent"));

        auto* contentLayout = new QVBoxLayout(content);
        contentLayout->setContentsMargins(0, 0, 0, 0);
        contentLayout->setSpacing(0);

        m_pages = new QStackedWidget(content);

        // 1. Başlangıç
        auto* startPage = new QWidget(m_pages);
        auto* startLayout = new QVBoxLayout(startPage);

        startLayout->setContentsMargins(32, 28, 32, 28);
        startLayout->setSpacing(16);

        auto* startHeading = new QLabel(
            QStringLiteral("Hoş geldiniz"), startPage);
        startHeading->setObjectName(QStringLiteral("pageHeading"));
        startHeading->setSizePolicy(QSizePolicy::Preferred, QSizePolicy::Fixed);
        startHeading->setAlignment(Qt::AlignLeft | Qt::AlignVCenter);

        auto* startDescription = new QLabel(
            QStringLiteral("Göktürk Studio ile geliştirmeye başlayın."),
            startPage);
        startDescription->setObjectName(
            QStringLiteral("pageDescription"));
        startDescription->setSizePolicy(QSizePolicy::Preferred, QSizePolicy::Fixed);
        startDescription->setAlignment(Qt::AlignLeft | Qt::AlignVCenter);

        auto* newProjectButton = new QPushButton(
            QStringLiteral("Yeni Proje Oluştur"), startPage);
        newProjectButton->setObjectName(QStringLiteral("primaryButton"));
        newProjectButton->setMinimumHeight(44);

        auto* openProjectButton = new QPushButton(
            QStringLiteral("Mevcut Projeyi Aç"), startPage);
        openProjectButton->setObjectName(QStringLiteral("secondaryButton"));
        openProjectButton->setMinimumHeight(44);

        connect(newProjectButton, &QPushButton::clicked,
                this, &WelcomeWidget::newProjectRequested);

        connect(openProjectButton, &QPushButton::clicked,
                this, &WelcomeWidget::openProjectRequested);

        startLayout->addWidget(startHeading);
        startLayout->addWidget(startDescription);
        startLayout->addSpacing(18);
        startLayout->addWidget(newProjectButton);
        startLayout->addWidget(openProjectButton);
        startLayout->addSpacing(28);

        auto* recentPanel = new QFrame(startPage);
        recentPanel->setObjectName(QStringLiteral("recentProjectsPanel"));

        auto* recentLayout = new QVBoxLayout(recentPanel);
        recentLayout->setContentsMargins(14, 12, 14, 12);
        recentLayout->setSpacing(8);

        auto* recentHeading = new QLabel(
            QStringLiteral("Son Projeler"), recentPanel);
        recentHeading->setObjectName(QStringLiteral("recentProjectsHeading"));

        m_recentProjects = new QListWidget(recentPanel);
        m_recentProjects->setObjectName(QStringLiteral("recentProjectsList"));
        m_recentProjects->setMinimumHeight(90);
        m_recentProjects->setMaximumHeight(190);
        m_recentProjects->setSpacing(4);
        m_recentProjects->setWordWrap(true);
        m_recentProjects->setHorizontalScrollBarPolicy(Qt::ScrollBarAlwaysOff);

        m_emptyRecentLabel = new QLabel(
            QStringLiteral("Henüz açılmış bir proje yok."),
            startPage);
        m_emptyRecentLabel->setObjectName(QStringLiteral("recentProjectsEmpty"));

        connect(m_recentProjects, &QListWidget::itemClicked,
                this, [this](QListWidgetItem* item)
        {
            if (item)
                emit recentProjectRequested(item->data(Qt::UserRole).toString());
        });

        recentLayout->addWidget(recentHeading);
        recentLayout->addWidget(m_recentProjects);
        recentLayout->addWidget(m_emptyRecentLabel);

        startLayout->addWidget(recentPanel);
        startLayout->addStretch(1);


        m_pages->addWidget(startPage);

        // 2. Proje seçenekleri
        auto* projectPage = new QWidget(m_pages);
        auto* projectLayout = new QVBoxLayout(projectPage);
        projectLayout->setContentsMargins(32, 28, 32, 28);
        projectLayout->setSpacing(10);

        auto* projectHeading = new QLabel(
            QStringLiteral("Proje oluştur"), projectPage);
        projectHeading->setObjectName(QStringLiteral("pageHeading"));

        auto* projectDescription = new QLabel(
            QStringLiteral("Yeni projenin temel bilgilerini belirleyin."),
            projectPage);
        projectDescription->setObjectName(QStringLiteral("pageDescription"));

        auto* nameLabel = new QLabel(
            QStringLiteral("Proje Adı"), projectPage);

        auto* projectName = new QLineEdit(projectPage);
        projectName->setObjectName(QStringLiteral("projectNameInput"));
        projectName->setPlaceholderText(
            QStringLiteral("Örn. BenimProjem"));
        projectName->setMinimumHeight(38);
        projectName->setStyleSheet(R"(
            QLineEdit {
                background-color: #1B1B1B;
                color: #F5F5F7;
                border: 1px solid #383838;
                border-radius: 7px;
                padding: 0 12px;
                selection-background-color: #365FAD;
            }
            QLineEdit:focus {
                border: 1px solid #527BC4;
            }
            QLineEdit[invalid="true"] {
                border: 1px solid #E58B8B;
            }
        )");


        auto* locationLabel = new QLabel(
            QStringLiteral("Proje Konumu"), projectPage);

        auto* locationRow = new QWidget(projectPage);
        auto* locationLayout = new QHBoxLayout(locationRow);
        locationLayout->setContentsMargins(0, 0, 0, 0);
        locationLayout->setSpacing(8);

        auto* projectLocation = new QLineEdit(
            QDir::homePath(), locationRow);
        projectLocation->setObjectName(
            QStringLiteral("projectLocationInput"));
        projectLocation->setReadOnly(true);
        projectLocation->setMinimumHeight(38);
        projectLocation->setProperty(
            "baseLocation", QDir::homePath());
        projectLocation->setStyleSheet(R"(
            QLineEdit {
                background-color: #1B1B1B;
                color: #F5F5F7;
                border: 1px solid #383838;
                border-radius: 7px;
                padding: 0 12px;
            }
        )");

        auto* browseButton = new QPushButton(
            QStringLiteral("Gözat"), locationRow);
        browseButton->setObjectName(
            QStringLiteral("secondaryButton"));
        browseButton->setFixedSize(88, 38);

        locationLayout->addWidget(projectLocation, 1);
        locationLayout->addWidget(browseButton);

        projectName->setProperty("userEdited", false);
        projectName->setText(nextProjectName(
            projectLocation->property("baseLocation").toString()));

        const auto updateProjectPath =
            [projectName, projectLocation]()
        {
            const QString baseLocation =
                projectLocation->property("baseLocation").toString();

            const QString fullPath = QDir(baseLocation)
                .filePath(projectName->text());

            projectLocation->setText(
                QDir::cleanPath(QFileInfo(fullPath).absoluteFilePath()));
        };

        connect(projectName, &QLineEdit::textEdited,
                projectName, [projectName]()
        {
            projectName->setProperty("userEdited", true);
        });

        connect(projectName, &QLineEdit::textChanged,
                projectName, [projectName, updateProjectPath](const QString& name)
        {
            updateProjectPath();

            const bool valid = name.isEmpty() || isValidProjectName(name);
            projectName->setProperty("invalid", !valid);
            projectName->style()->unpolish(projectName);
            projectName->style()->polish(projectName);

            auto* message = projectName->parentWidget()
                ->findChild<QLabel*>(
                    QStringLiteral("projectValidationMessage"));

            if (message && !valid)
            {
                message->setText(ProjectMessages::invalidName());
                message->setStyleSheet(
                    "color: #E58B8B; font-size: 12px;");
                message->show();
            }
            else if (message)
            {
                message->hide();
            }
        });


        updateProjectPath();

        connect(browseButton, &QPushButton::clicked,
                this, [this, projectName, projectLocation,
                       updateProjectPath]()
        {
            const QString baseLocation =
                projectLocation->property("baseLocation").toString();

            const QString selected = QFileDialog::getExistingDirectory(
                this,
                QStringLiteral("Proje Konumunu Seç"),
                baseLocation);

            if (selected.isEmpty())
                return;

            projectLocation->setProperty("baseLocation", selected);

            if (!projectName->property("userEdited").toBool())
            {
                projectName->setText(nextProjectName(selected));
            }

            updateProjectPath();
        });

        auto* templateLabel = new QLabel(
            QStringLiteral("Proje Şablonu"), projectPage);

        auto* projectTemplate = new QComboBox(projectPage);
        projectTemplate->setObjectName(
            QStringLiteral("projectTemplateInput"));
        projectTemplate->addItem(QStringLiteral("Boş Proje"));
        projectTemplate->addItem(QStringLiteral("Konsol Uygulaması"));
        projectTemplate->addItem(QStringLiteral("Masaüstü Uygulaması"));
        projectTemplate->setMinimumHeight(38);
        projectTemplate->setCursor(Qt::PointingHandCursor);
        projectTemplate->setMaxVisibleItems(8);
        projectTemplate->setStyleSheet(R"(
            QComboBox {
                background-color: #1B1B1B;
                color: #F5F5F7;
                border: 1px solid #383838;
                border-radius: 7px;
                padding: 0 12px;
                selection-background-color: #365FAD;
            }

            QComboBox:hover {
                border: 1px solid #527BC4;
            }

            QComboBox:focus {
                border: 1px solid #527BC4;
            }

            QComboBox::drop-down {
                width: 0px;
                border: none;
            }

            QComboBox::down-arrow {
                image: none;
                width: 0px;
                height: 0px;
            }

            QComboBox QAbstractItemView {
                background-color: #202020;
                color: #F5F5F7;
                border: 1px solid #383838;
                border-radius: 7px;
                outline: none;
                padding: 4px;
                selection-background-color: #263D65;
                selection-color: #FFFFFF;
            }

            QComboBox QAbstractItemView::item {
                min-height: 34px;
                padding: 0 10px;
                border-radius: 4px;
            }

            QComboBox QAbstractItemView::item:hover {
                background-color: #292929;
            }

            QComboBox QAbstractItemView::item:selected {
                background-color: #263D65;
                color: #FFFFFF;
            }
        )");

        auto* languageLabel = new QLabel(
            QStringLiteral("Programlama Dili"), projectPage);

        auto* projectLanguage = new QComboBox(projectPage);
        projectLanguage->setObjectName(
            QStringLiteral("projectLanguageInput"));
        projectLanguage->addItem(
            QStringLiteral("Henüz kullanılamıyor"));
        projectLanguage->setEnabled(false);
        projectLanguage->setMinimumHeight(38);

        auto* languageInfo = new QLabel(
            ProjectMessages::languageUnavailable(), projectPage);
        languageInfo->setObjectName(
            QStringLiteral("projectLanguageInfo"));
        languageInfo->setWordWrap(true);

        auto* validationMessage = new QLabel(projectPage);
        validationMessage->setObjectName(
            QStringLiteral("projectValidationMessage"));
        validationMessage->setWordWrap(true);
        validationMessage->hide();

        projectLayout->addWidget(projectHeading);
        projectLayout->addWidget(projectDescription);
        projectLayout->addSpacing(12);
        projectLayout->addWidget(nameLabel);
        projectLayout->addWidget(projectName);
        
        projectLayout->addWidget(locationLabel);
        projectLayout->addWidget(locationRow);
        projectLayout->addWidget(templateLabel);
        projectLayout->addWidget(projectTemplate);
        projectLayout->addWidget(languageLabel);
        projectLayout->addWidget(projectLanguage);
        projectLayout->addWidget(languageInfo);
        projectLayout->addWidget(validationMessage);
        projectLayout->addStretch(1);

        m_pages->addWidget(projectPage);

        // 3. Hazırlık
        m_pages->addWidget(createInfoPage(
            QStringLiteral("Geliştirme ortamı"),
            QStringLiteral(
                "Gerekli araçlar ve geliştirme ortamı hazırlık durumu "
                "burada gösterilecek."),
            m_pages));

        contentLayout->addWidget(m_pages, 1);

        // Alt gezinme
        auto* footer = new QWidget(content);
        auto* footerLayout = new QHBoxLayout(footer);

        footerLayout->setContentsMargins(32, 12, 32, 20);
        footerLayout->setSpacing(10);

        m_backButton = new QPushButton(
            QStringLiteral("Geri"), footer);
        m_backButton->setObjectName(QStringLiteral("secondaryButton"));
        m_backButton->setFixedSize(88, 36);

        m_nextButton = new QPushButton(
            QStringLiteral("Devam Et"), footer);
        m_nextButton->setObjectName(QStringLiteral("primaryButton"));
        m_nextButton->setFixedSize(88, 36);

        auto* continueButton = new QPushButton(
            QStringLiteral("Oluşturmadan Devam Et"), footer);
        continueButton->setObjectName(QStringLiteral("secondaryButton"));
        continueButton->setFixedSize(190, 36);

        connect(continueButton, &QPushButton::clicked,
                this, &WelcomeWidget::finished);

        connect(m_backButton, &QPushButton::clicked, this, [this]()
        {
            setStep(m_currentStep - 1);
        });

        connect(m_nextButton, &QPushButton::clicked, this, [this]()
        {
            if (m_currentStep == 1)
            {
                auto* page = m_pages->currentWidget();
                auto* nameInput =
                    page->findChild<QLineEdit*>(
                        QStringLiteral("projectNameInput"));
                auto* locationInput =
                    page->findChild<QLineEdit*>(
                        QStringLiteral("projectLocationInput"));
                auto* message =
                    page->findChild<QLabel*>(
                        QStringLiteral("projectValidationMessage"));

                if (!nameInput || !locationInput || !message)
                    return;

                const QString name = nameInput->text();

                if (name.isEmpty())
                {
                    message->setText(ProjectMessages::emptyName());
                    message->setStyleSheet(
                        "color: #E58B8B; font-size: 12px;");
                    message->show();
                    nameInput->setFocus();
                    return;
                }

                if (!isValidProjectName(name))
                {
                    message->setText(ProjectMessages::invalidName());
                    message->setStyleSheet(
                        "color: #E58B8B; font-size: 12px;");
                    message->show();
                    nameInput->setFocus();
                    return;
                }

                if (QFileInfo::exists(locationInput->text()))
                {
                    message->setText(
                        ProjectMessages::existingDirectory());
                    message->setStyleSheet(
                        "color: #E58B8B; font-size: 12px;");
                    message->show();
                    nameInput->setFocus();
                    return;
                }

                message->hide();
            }

            if (m_currentStep < 2)
                setStep(m_currentStep + 1);
            else
                emit finished();
        });

        footerLayout->addWidget(m_backButton);
        footerLayout->addStretch();
        footerLayout->addWidget(continueButton);
        footerLayout->addWidget(m_nextButton);

        contentLayout->addWidget(footer);

        workspaceLayout->addWidget(navigation);
        workspaceLayout->addWidget(content, 1);

        rootLayout->addWidget(workspace);

        setStyleSheet(QStringLiteral(R"(
            QWidget#welcomeWidget {
                background-color: #151515;
                color: #F5F5F7;
            }

            QWidget#welcomeNavigation {
                background-color: #191919;
                border-right: 1px solid rgba(255, 255, 255, 20);
            }

            QWidget#welcomeContent {
                background-color: #151515;
            }

            QLabel#welcomeBrand {
                color: #F5F5F7;
                font-size: 19px;
                font-weight: 600;
            }

            QLabel#navigationCaption {
                color: #85858B;
                font-size: 10px;
                font-weight: 600;
                letter-spacing: 1px;
            }

            QLabel#pageHeading {
                color: #F5F5F7;
                font-size: 25px;
                font-weight: 600;
            }

            QLabel#recentProjectsHeading {
                color: #F5F5F7;
                font-size: 15px;
                font-weight: 600;
            }


            QLabel#pageDescription {
                color: #A0A0A5;
                font-size: 13px;
            }
            QLabel#recentProjectsHeading {
                color: #F5F5F7;
                font-size: 16px;
                font-weight: 600;
            }

            QLabel#recentProjectsEmpty {
                color: #85858B;
                font-size: 12px;
                padding: 12px 2px;
            }

            QFrame#recentProjectsPanel {
                background-color: rgba(255, 255, 255, 5);
                border: 1px solid rgba(255, 255, 255, 16);
                border-radius: 9px;
            }
            QListWidget#recentProjectsList {
                background: transparent;
                border: none;
                outline: none;
                color: #E5E5E7;
                font-size: 12px;
            }

            QListWidget#recentProjectsList::item {
                background-color: #1B1B1D;
                border: 1px solid rgba(255, 255, 255, 12);
                border-radius: 7px;
                padding: 10px;
                min-height: 42px;
            }

            QListWidget#recentProjectsList::item:hover {
                background-color: #24262A;
                border: 1px solid rgba(82, 130, 210, 100);
            }

            QListWidget#recentProjectsList::item:selected {
                background-color: rgba(54, 95, 173, 45);
                border: 1px solid rgba(82, 130, 210, 130);
            }

            QPushButton#welcomeStep {
                background-color: transparent;
                color: #A0A0A5;
                border: 1px solid transparent;
                border-radius: 6px;
                text-align: left;
                padding-left: 12px;
                font-size: 13px;
            }

            QPushButton#welcomeStep:hover {
                background-color: rgba(255, 255, 255, 10);
                color: #F5F5F7;
            }

            QPushButton#welcomeStep:checked {
                background-color: rgba(100, 149, 237, 24);
                color: #F5F5F7;
                border: 1px solid rgba(100, 149, 237, 70);
            }

            QPushButton#primaryButton {
                background-color: #365FAD;
                color: white;
                border: none;
                border-radius: 6px;
                padding: 0 18px;
                font-size: 13px;
            }

            QPushButton#primaryButton:hover {
                background-color: #416FC5;
            }

            QPushButton#secondaryButton {
                background-color: rgba(255, 255, 255, 8);
                color: #E5E5E7;
                border: 1px solid rgba(255, 255, 255, 28);
                border-radius: 6px;
                padding: 0 18px;
                min-height: 36px;
                font-size: 13px;
            }

            QPushButton#secondaryButton:hover {
                background-color: rgba(255, 255, 255, 16);
            }
        )"));

        refreshRecentProjects();
    }

    void WelcomeWidget::addRecentProject(const QString& projectPath)
    {
        const QFileInfo info(projectPath);

        if (!info.exists() || !info.isDir())
            return;

        const QString absolutePath = info.absoluteFilePath();

        QSettings settings(
            QStringLiteral("Gokturk"),
            QStringLiteral("GokturkStudio"));

        QStringList projects =
            settings.value(QStringLiteral("welcome/recentProjects")).toStringList();

        for (int i = projects.size() - 1; i >= 0; --i)
        {
            if (QString::compare(
                    projects[i], absolutePath, Qt::CaseInsensitive) == 0)
            {
                projects.removeAt(i);
            }
        }

        projects.prepend(absolutePath);

        while (projects.size() > 8)
            projects.removeLast();

        settings.setValue(
            QStringLiteral("welcome/recentProjects"), projects);

        refreshRecentProjects();
    }

    void WelcomeWidget::refreshRecentProjects()
    {
        if (!m_recentProjects || !m_emptyRecentLabel)
            return;

        QSettings settings(
            QStringLiteral("Gokturk"),
            QStringLiteral("GokturkStudio"));

        const QStringList projects =
            settings.value(QStringLiteral("welcome/recentProjects")).toStringList();

        m_recentProjects->clear();

        for (const QString& path : projects)
        {
            const QFileInfo info(path);

            if (!info.exists() || !info.isDir())
                continue;

            auto* item = new QListWidgetItem(
                QStringLiteral("%1\n%2")
                    .arg(info.fileName(), path));

            item->setData(Qt::UserRole, info.absoluteFilePath());
            item->setToolTip(path);

            m_recentProjects->addItem(item);
        }

        const bool hasProjects = m_recentProjects->count() > 0;

        m_recentProjects->setVisible(hasProjects);
        m_emptyRecentLabel->setVisible(!hasProjects);
    }
    void WelcomeWidget::setStep(int index)
    {
        if (index < 0 || index >= 3)
            return;

        m_currentStep = index;
        m_steps->setCurrentStep(index);
        m_pages->setCurrentIndex(index);
        updateNavigation();
    }

    void WelcomeWidget::updateNavigation()
    {
m_backButton->setEnabled(m_currentStep > 0);

        const bool isLastStep = (m_currentStep == 2);

        m_nextButton->setText(
            isLastStep
                ? QStringLiteral("Tamamla")
                : QStringLiteral("Devam Et"));

        m_nextButton->setObjectName(
            isLastStep
                ? QStringLiteral("secondaryButton")
                : QStringLiteral("primaryButton"));

        m_nextButton->style()->unpolish(m_nextButton);
        m_nextButton->style()->polish(m_nextButton);
    }
}
