#pragma once

#include <QtGlobal>

class QMainWindow;

#if defined(GOKTURKMENU_BUILD)
    #define GOKTURKMENU_API Q_DECL_EXPORT
#else
    #define GOKTURKMENU_API Q_DECL_IMPORT
#endif

namespace Gokturk::Menu
{
    GOKTURKMENU_API void installMenus(QMainWindow* window);
}