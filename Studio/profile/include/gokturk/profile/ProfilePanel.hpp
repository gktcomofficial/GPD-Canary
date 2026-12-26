#pragma once

#include "ProfileApi.hpp"

#include <QWidget>

class QPushButton;

namespace Gokturk::Profile
{
    class GOKTURKPROFILE_API ProfilePanel final : public QWidget
    {
        Q_OBJECT

    public:
        explicit ProfilePanel(QWidget* parent = nullptr);
        ~ProfilePanel() override;

        ProfilePanel(const ProfilePanel&) = delete;
        ProfilePanel& operator=(const ProfilePanel&) = delete;

    signals:
        void settingsRequested();

    private:
        void initializeUi();
        void connectSignals();

        QPushButton* m_settingsButton{ nullptr };
    };
}
