#include <QApplication>
#include <QCoreApplication>
#include <QObject>
#include <QString>

#include "GokturkCore.hpp"
#include "gokturk/application/MainWindow.hpp"
#include "gokturk/welcome/WelcomeWidget.hpp"

int main(int argc, char* argv[])
{
    QApplication app(argc, argv);

    const Gokturk::Core core;

    const QString applicationName =
        QString::fromUtf8(core.name().c_str());

    const QString applicationVersion =
        QString::fromStdString(core.version());

    QCoreApplication::setApplicationName(applicationName);
    QCoreApplication::setApplicationVersion(applicationVersion);

    auto* welcomeWindow = new Gokturk::Welcome::WelcomeWidget();
    welcomeWindow->resize(1000, 600);

    welcomeWindow->setWindowTitle(
        QStringLiteral("%1 - Başlangıç").arg(applicationName)
    );

    welcomeWindow->setAttribute(Qt::WA_DeleteOnClose);

    QObject::connect(
        welcomeWindow,
        &Gokturk::Welcome::WelcomeWidget::finished,
        &app,
        [welcomeWindow, applicationName, applicationVersion]()
        {
            auto* window = new Gokturk::Application::MainWindow();

            window->setAttribute(Qt::WA_DeleteOnClose);
            window->setWindowTitle(
                QStringLiteral("%1 - %2")
                    .arg(applicationName, applicationVersion)
            );

            window->show();

            welcomeWindow->close();
        }
    );

    welcomeWindow->show();

    return app.exec();
}

