#pragma once

#include "WelcomeApi.hpp"

#include <QWidget>
#include <array>

class QPushButton;
class QFrame;

namespace Gokturk::Welcome
{
    class GOKTURKWELCOME_API WelcomeSteps final : public QWidget
    {
        Q_OBJECT

    public:
        explicit WelcomeSteps(QWidget* parent = nullptr);

        void setCurrentStep(int index);
        int currentStep() const noexcept;

    signals:
        void stepSelected(int index);

    private:
        void initializeUi();
        void updateAppearance();

        std::array<QPushButton*, 3> m_steps{};
        std::array<QFrame*, 2> m_connectors{};

        int m_currentStep{ 0 };
    };
}