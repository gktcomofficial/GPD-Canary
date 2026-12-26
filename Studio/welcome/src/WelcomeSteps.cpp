#include "gokturk/welcome/WelcomeSteps.hpp"

#include <QFrame>
#include <QHBoxLayout>
#include <QStyle>
#include <QPushButton>
#include <QVBoxLayout>


namespace Gokturk::Welcome
{
    namespace
    {
        constexpr int StepCount = 3;

        const std::array<const char*, StepCount> StepNames{
            "Başlangıç",
            "Proje",
            "Hazırlık"
        };

        const std::array<const char*, StepCount> StepDescriptions{
            "Proje oluştur veya aç",
            "Proje bilgilerini düzenle",
            "Geliştirme ortamını hazırla"
        };
    }

    WelcomeSteps::WelcomeSteps(QWidget* parent)
        : QWidget(parent)
    {
        initializeUi();
        updateAppearance();
    }

    void WelcomeSteps::initializeUi()
    {
        auto* layout = new QVBoxLayout(this);
        layout->setContentsMargins(0, 12, 16, 12);
        layout->setSpacing(0);

        for (int i = 0; i < StepCount; ++i)
        {
            auto* button = new QPushButton(this);
            button->setObjectName("welcomeStep");
            button->setMinimumHeight(72);
            button->setSizePolicy(QSizePolicy::Expanding, QSizePolicy::Fixed);
            button->setMaximumWidth(QWIDGETSIZE_MAX);
            button->setAttribute(Qt::WA_TransparentForMouseEvents, true);
            button->setFocusPolicy(Qt::NoFocus);
            button->setCursor(Qt::ArrowCursor);
            button->setCheckable(false);
            button->setCursor(Qt::PointingHandCursor);
            button->setCheckable(true);
            button->setText(
                QStringLiteral("%1  %2\n   %3")
                    .arg(i + 1)
                    .arg(QString::fromUtf8(StepNames[i]))
                    .arg(QString::fromUtf8(StepDescriptions[i]))
            );

            m_steps[static_cast<std::size_t>(i)] = button;
            layout->addWidget(button);

            if (i < StepCount - 1)
            {
                auto* connector = new QFrame(this);
                connector->setObjectName("welcomeStepConnector");
                connector->setFrameShape(QFrame::NoFrame);
                connector->setFixedWidth(2);
                connector->setMinimumHeight(28);
                connector->setMaximumHeight(28);

                m_connectors[static_cast<std::size_t>(i)] = connector;

                auto* connectorLayout = new QHBoxLayout();
                connectorLayout->setContentsMargins(28, 0, 0, 0);
                connectorLayout->addWidget(connector, 0, Qt::AlignLeft);

                auto* connectorContainer = new QWidget(this);
                connectorContainer->setLayout(connectorLayout);
                layout->addWidget(connectorContainer);
            }
        }

        setStyleSheet(R"(
            QWidget {
                background: transparent;
            }

            QPushButton#welcomeStep {
                color: #9299A5;
                background-color: transparent;
                border: 1px solid transparent;
                border-radius: 10px;
                text-align: left;
                padding: 8px 14px;
                font-size: 13px;
            }

            QPushButton#welcomeStep[stepState="active"] {
                color: #F5F5F7;
                background-color: rgba(54, 95, 173, 38);
                border: 1px solid rgba(82, 130, 210, 100);
                font-weight: 600;
            }

            QPushButton#welcomeStep[stepState="completed"] {
                color: #70DDB4;
                background-color: rgba(54, 211, 153, 12);
            }

            QPushButton#welcomeStep[stepState="pending"] {
                color: #777D87;
                background-color: transparent;
            }

            QFrame#welcomeStepConnector {
                background-color: rgba(255, 255, 255, 35);
                border: none;
            }
        )");

        setMinimumWidth(220);
    }

    void WelcomeSteps::setCurrentStep(int index)
    {
        if (index < 0 || index >= StepCount)
            return;

        if (m_currentStep == index)
            return;

        m_currentStep = index;
        updateAppearance();
    }

    int WelcomeSteps::currentStep() const noexcept
    {
        return m_currentStep;
    }

    void WelcomeSteps::updateAppearance()
    {
        for (int i = 0; i < StepCount; ++i)
        {
            auto* button = m_steps[static_cast<std::size_t>(i)];

            const char* state = "pending";
            QString marker = QString::number(i + 1);

            if (i < m_currentStep)
            {
                state = "completed";
                marker = QStringLiteral("✓");
            }
            else if (i == m_currentStep)
            {
                state = "active";
            }

            button->setProperty("stepState", state);
            button->setText(
                QStringLiteral("%1  %2\n   %3")
                    .arg(marker)
                    .arg(QString::fromUtf8(StepNames[i]))
                    .arg(QString::fromUtf8(StepDescriptions[i]))
            );



            button->style()->unpolish(button);
            button->style()->polish(button);
        }

        for (int i = 0; i < StepCount - 1; ++i)
        {
            auto* connector = m_connectors[static_cast<std::size_t>(i)];

            connector->setStyleSheet(
                i < m_currentStep
                    ? "background-color: #36D399;"
                    : "background-color: rgba(255, 255, 255, 35);"
            );
        }
    }
}