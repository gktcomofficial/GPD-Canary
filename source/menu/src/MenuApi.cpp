#include "gokturk/menu/MenuApi.hpp"

#include <QAction>
#include <QKeySequence>
#include <QMainWindow>
#include <QApplication>
#include <QStyle>
#include <QTimer>
#include <QMenu>
#include <QMenuBar>
#include <QPointer>
#include <QStatusBar>
#include <QWidget>

namespace Gokturk::Menu
{
    namespace
    {
        void applySubmenuSpacing(QMenu* menu)
        {
            if (menu == nullptr)
                return;

            for (QAction* action : menu->actions())
            {
                QMenu* submenu = action->menu();
                if (submenu == nullptr)
                    continue;

                QObject::connect(
                    submenu,
                    &QMenu::aboutToShow,
                    submenu,
                    [submenu, menu]()
                    {
                        QTimer::singleShot(0, submenu, [submenu, menu]()
                        {
                            if (!submenu || !menu)
                                return;

                            const QPoint rightEdge =
                                menu->mapToGlobal(QPoint(menu->width(), 0));

                            constexpr int submenuGap = 5;

                            submenu->move(
                                rightEdge.x() + submenuGap,
                                submenu->y()
                            );
                        });
                    }
                );

                applySubmenuSpacing(submenu);
            }
        }

        QAction* addAction(
            QMenu* menu,
            const QString& text,
            const QString& objectName,
            QMainWindow* window,
            const QString& shortcut = {})
        {
            QAction* action = menu->addAction(text);
            action->setObjectName(objectName);

            if (!shortcut.isEmpty())
            {
                action->setShortcut(QKeySequence(shortcut));
                action->setShortcutContext(Qt::WindowShortcut);
            }

            const QPointer<QMainWindow> guardedWindow(window);

            QObject::connect(
                action,
                &QAction::triggered,
                window,
                [guardedWindow, text]()
                {
                    if (guardedWindow && guardedWindow->statusBar())
                    {
                        guardedWindow->statusBar()->showMessage(
                            text + QStringLiteral(" komutu henüz bağlanmadı."),
                            3000
                        );
                    }
                }
            );

            return action;
        }
    }

    void installMenus(QMainWindow* window)
    {
        if (window == nullptr || window->menuBar() == nullptr)
        {
            return;
        }

        QMenuBar* bar = window->menuBar();
        bar->clear();

        // Dosya
        QMenu* fileMenu = bar->addMenu(QStringLiteral("Dosya"));
        fileMenu->setObjectName(QStringLiteral("fileMenu"));
        fileMenu->setFixedWidth(240);

        QMenu* newMenu = fileMenu->addMenu(QStringLiteral("Yeni"));
        newMenu->setObjectName(QStringLiteral("fileNewMenu"));
        newMenu->setFixedWidth(240);

        addAction(newMenu, QStringLiteral("Yeni Dosya"),
            QStringLiteral("file.new"), window, QStringLiteral("Ctrl+N"));

        addAction(newMenu, QStringLiteral("Yeni Proje"),
            QStringLiteral("file.newProject"), window, QStringLiteral("Ctrl+Shift+N"));

        addAction(newMenu, QStringLiteral("Yeni Pencere"),
            QStringLiteral("file.newWindow"), window, QStringLiteral("Ctrl+Alt+N"));

        fileMenu->addSeparator();

        addAction(fileMenu, QStringLiteral("Dosya Aç"),
            QStringLiteral("file.open"), window, QStringLiteral("Ctrl+O"));

        addAction(fileMenu, QStringLiteral("Klasör Aç"),
            QStringLiteral("file.openFolder"), window);

        addAction(fileMenu, QStringLiteral("Çalışma Alanı Aç"),
            QStringLiteral("file.openWorkspace"), window);

        QMenu* recentMenu = fileMenu->addMenu(
            QStringLiteral("Son Kullanılanlar")
        );
        recentMenu->setObjectName(QStringLiteral("fileRecentMenu"));
        recentMenu->setFixedWidth(240);

        addAction(recentMenu, QStringLiteral("Son Açılan Dosyalar"),
            QStringLiteral("file.recentFiles"), window);

        addAction(recentMenu, QStringLiteral("Son Açılan Projeler"),
            QStringLiteral("file.recentProjects"), window);

        recentMenu->addSeparator();

        addAction(recentMenu, QStringLiteral("Listeyi Temizle"),
            QStringLiteral("file.clearRecent"), window);

        fileMenu->addSeparator();

        addAction(fileMenu, QStringLiteral("Kaydet"),
            QStringLiteral("file.save"), window, QStringLiteral("Ctrl+S"));

        addAction(fileMenu, QStringLiteral("Farklı Kaydet"),
            QStringLiteral("file.saveAs"), window, QStringLiteral("Ctrl+Shift+S"));

        addAction(fileMenu, QStringLiteral("Tümünü Kaydet"),
            QStringLiteral("file.saveAll"), window, QStringLiteral("Ctrl+Alt+S"));

        fileMenu->addSeparator();

        addAction(fileMenu, QStringLiteral("Yazdır"),
            QStringLiteral("file.print"), window, QStringLiteral("Ctrl+P"));

        addAction(fileMenu, QStringLiteral("Paylaş"),
            QStringLiteral("file.share"), window);

        fileMenu->addSeparator();

        addAction(fileMenu, QStringLiteral("Tercihler"),
            QStringLiteral("file.preferences"), window, QStringLiteral("Ctrl+,"));

        addAction(fileMenu, QStringLiteral("Düzenleyiciyi Kapat"),
            QStringLiteral("file.closeEditor"), window, QStringLiteral("Ctrl+W"));

        addAction(fileMenu, QStringLiteral("Pencereyi Kapat"),
            QStringLiteral("file.closeWindow"), window, QStringLiteral("Alt+F4"));

        fileMenu->addSeparator();

        addAction(fileMenu, QStringLiteral("Çıkış"),
            QStringLiteral("file.exit"), window, QStringLiteral("Ctrl+Q"));

        // Düzenle
        QMenu* editMenu = bar->addMenu(QStringLiteral("Düzenle"));

        addAction(editMenu, QStringLiteral("Geri Al"),
            QStringLiteral("edit.undo"), window, QStringLiteral("Ctrl+Z"));

        addAction(editMenu, QStringLiteral("Yinele"),
            QStringLiteral("edit.redo"), window, QStringLiteral("Ctrl+Y"));

        editMenu->addSeparator();

        addAction(editMenu, QStringLiteral("Kes"),
            QStringLiteral("edit.cut"), window, QStringLiteral("Ctrl+X"));

        addAction(editMenu, QStringLiteral("Kopyala"),
            QStringLiteral("edit.copy"), window, QStringLiteral("Ctrl+C"));

        addAction(editMenu, QStringLiteral("Yapıştır"),
            QStringLiteral("edit.paste"), window, QStringLiteral("Ctrl+V"));

        addAction(editMenu, QStringLiteral("Tümünü Seç"),
            QStringLiteral("edit.selectAll"), window, QStringLiteral("Ctrl+A"));

        editMenu->addSeparator();

        addAction(editMenu, QStringLiteral("Bul"),
            QStringLiteral("edit.find"), window, QStringLiteral("Ctrl+F"));

        addAction(editMenu, QStringLiteral("Değiştir"),
            QStringLiteral("edit.replace"), window, QStringLiteral("Ctrl+H"));

        // Görünüm
        QMenu* viewMenu = bar->addMenu(QStringLiteral("Görünüm"));

        addAction(viewMenu, QStringLiteral("Proje Gezgini"),
            QStringLiteral("view.explorer"), window, QStringLiteral("Ctrl+Shift+E"));

        addAction(viewMenu, QStringLiteral("Yapay Zekâ Asistanı"),
            QStringLiteral("view.aiAssistant"), window, QStringLiteral("Ctrl+Shift+I"));

        addAction(viewMenu, QStringLiteral("Çıktı Paneli"),
            QStringLiteral("view.output"), window, QStringLiteral("Ctrl+Shift+U"));

        addAction(viewMenu, QStringLiteral("Terminal"),
            QStringLiteral("view.terminal"), window, QStringLiteral("Ctrl+Shift+T"));

        viewMenu->addSeparator();

        addAction(viewMenu, QStringLiteral("Tam Ekran"),
            QStringLiteral("view.fullscreen"), window, QStringLiteral("F11"));

        // Çalıştır
        QMenu* runMenu = bar->addMenu(QStringLiteral("Çalıştır"));

        addAction(runMenu, QStringLiteral("Derle"),
            QStringLiteral("run.build"), window, QStringLiteral("Ctrl+Shift+B"));

        addAction(runMenu, QStringLiteral("Çalıştır"),
            QStringLiteral("run.start"), window, QStringLiteral("F5"));

        addAction(runMenu, QStringLiteral("Hata Ayıklamayı Başlat"),
            QStringLiteral("run.debug"), window, QStringLiteral("F9"));

        addAction(runMenu, QStringLiteral("Durdur"),
            QStringLiteral("run.stop"), window, QStringLiteral("Shift+F5"));

        // Yardım
        QMenu* helpMenu = bar->addMenu(QStringLiteral("Yardım"));

        addAction(helpMenu, QStringLiteral("Belgeler"),
            QStringLiteral("help.docs"), window);

        addAction(helpMenu, QStringLiteral("Klavye Kısayolları"),
            QStringLiteral("help.shortcuts"), window, QStringLiteral("Ctrl+K"));

        addAction(helpMenu, QStringLiteral("Hakkında"),
            QStringLiteral("help.about"), window);

        // Görünüm

        window->setStyleSheet(window->styleSheet() + QStringLiteral(R"(
            QMenuBar {
                background-color: #1E1E1E;
                color: #F5F5F7;
                border-bottom: 1px solid #38383A;
                padding: 3px 8px;
                spacing: 4px;
            }

            QMenuBar::item {
                background-color: transparent;
                border-radius: 5px;
                padding: 6px 11px;
                margin: 0px;
            }

            QMenuBar::item:selected {
                background-color: #3A3A3C;
                color: #FFFFFF;
            }

            QMenuBar::item:pressed {
                background-color: #48484A;
                color: #FFFFFF;
            }

            QMenu {
                background-color: #242426;
                color: #F5F5F7;
                border: 1px solid rgba(255, 255, 255, 32);
                border-radius: 9px;
                padding: 6px;
                min-width: 0px;
            }

            QMenu::item {
                color: #F5F5F7;
                padding: 7px 3px 7px 10px;
                border-radius: 4px;
                margin: 0px 0px 1px 0px;
            }

            QMenu::item:selected {
                background-color: rgba(209, 209, 214, 42);
                color: #FFFFFF;
            }

            QMenu::item:pressed {
                background-color: rgba(209, 209, 214, 65);
                color: #FFFFFF;
            }

            QMenu::separator {
                height: 1px;
                background-color: rgba(255, 255, 255, 25);
                margin: 3px 7px;
            }

            QMenu::right-arrow {
                width: 8px;
                height: 8px;
            }
        )"));

        applySubmenuSpacing(fileMenu);
        applySubmenuSpacing(editMenu);
        applySubmenuSpacing(viewMenu);
        applySubmenuSpacing(runMenu);
        applySubmenuSpacing(helpMenu);
    }
}




