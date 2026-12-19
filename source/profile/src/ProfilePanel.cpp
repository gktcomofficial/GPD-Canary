#include "gokturk/profile/ProfilePanel.hpp"

#include <QHBoxLayout>
#include <QLabel>
#include <QPushButton>
#include <QVBoxLayout>

namespace Gokturk::Profile
{
    ProfilePanel::ProfilePanel(QWidget* parent)
        : QWidget(parent)
    {
        initializeUi();
        connectSignals();
    }

    ProfilePanel::~ProfilePanel() = default;

    void ProfilePanel::initializeUi()
    {
        setObjectName(QStringLiteral("profilePanel"));
        setFixedHeight(64);
        setAttribute(Qt::WA_StyledBackground, true);

        auto* layout = new QHBoxLayout(this);
        layout->setContentsMargins(10, 6, 8, 6);
        layout->setSpacing(10);

        auto* avatar = new QLabel(QStringLiteral("◉"), this);
        avatar->setObjectName(QStringLiteral("profileAvatar"));
        avatar->setFixedSize(24, 24);
        avatar->setAlignment(Qt::AlignCenter);

        auto* textLayout = new QVBoxLayout();
        textLayout->setContentsMargins(0, 0, 0, 0);
        textLayout->setSpacing(2);

        auto* title = new QLabel(tr("Profil"), this);
        title->setObjectName(QStringLiteral("profileTitle"));

        auto* subtitle = new QLabel(tr("Hesap alanı"), this);
        subtitle->setObjectName(QStringLiteral("profileSubtitle"));

        textLayout->addWidget(title);
        textLayout->addWidget(subtitle);

        m_settingsButton = new QPushButton(QStringLiteral("⚙"), this);
        m_settingsButton->setObjectName(QStringLiteral("profileSettingsButton"));
        m_settingsButton->setFixedSize(32, 32);
        m_settingsButton->setToolTip(tr("Profile settings"));
        m_settingsButton->setAccessibleName(tr("Profile settings"));
        m_settingsButton->setFocusPolicy(Qt::StrongFocus);

        layout->addWidget(avatar);
        layout->addLayout(textLayout);
        layout->addStretch();
        layout->addWidget(m_settingsButton);

        setStyleSheet(QStringLiteral(

            "QWidget#profilePanel {"
            "    background-color: rgba(36, 36, 38, 175);"
            "    border: 1px solid rgba(255, 255, 255, 32);"
            "    border-radius: 10px;"
            "}"            "QLabel#profileAvatar {"
            "    color: #D1D1D6;"
            "    background-color: rgba(58, 58, 60, 160);"
            "    border: none;"
            "    border-radius: 12px;"
            "    font-size: 17px;"
            "}"
            "QLabel#profileTitle {"
            "    color: #F5F5F7;"
            "    background: transparent;"
            "    border: none;"
            "    font-size: 12px;"
            "}"
            "QLabel#profileSubtitle {"
            "    color: #98989D;"
            "    background: transparent;"
            "    border: none;"
            "    font-size: 11px;"
            "}"
            "QPushButton#profileSettingsButton {"
            "    color: #D1D1D6;"
            "    background-color: transparent;"
            "    border: none;"
            "    border-radius: 8px;"
            "    font-size: 17px;"
            "}"
            "QPushButton#profileSettingsButton:hover {"
            "    background-color: rgba(255, 255, 255, 14);"
            "}"
            "QPushButton#profileSettingsButton:pressed {"
            "    background-color: rgba(255, 255, 255, 25);"
            "}"
            "QPushButton#profileSettingsButton:focus {"
            "    border: 1px solid rgba(209, 209, 214, 180);"
            "}"
        ));
    }

    void ProfilePanel::connectSignals()
    {
        connect(
            m_settingsButton,
            &QPushButton::clicked,
            this,
            &ProfilePanel::settingsRequested
        );
    }
}
