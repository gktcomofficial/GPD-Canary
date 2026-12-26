#pragma once

#include "WelcomeApi.hpp"

#include <QWidget>

class QPushButton;
class QStackedWidget;
class QLabel;
class QListWidget;

namespace Gokturk::Welcome
{
    class WelcomeSteps;
    class GOKTURKWELCOME_API WelcomeWidget final : public QWidget
    {
        Q_OBJECT

    public:
        explicit WelcomeWidget(QWidget* parent = nullptr);
        ~WelcomeWidget() override;

        void addRecentProject(const QString& projectPath);

    signals:
        void newProjectRequested();
        void openProjectRequested();
        void finished();
        void recentProjectRequested(const QString& projectPath);

    private:
        void initializeUi();
        void setStep(int index);
        void updateNavigation();
        void refreshRecentProjects();

        WelcomeSteps* m_steps{ nullptr };
        QStackedWidget* m_pages{ nullptr };
        QPushButton* m_backButton{ nullptr };
        QPushButton* m_nextButton{ nullptr };
        QListWidget* m_recentProjects{ nullptr };
        QLabel* m_emptyRecentLabel{ nullptr };

        int m_currentStep{ 0 };
    };
}