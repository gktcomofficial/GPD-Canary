#pragma once

#if defined(_WIN32)
    #if defined(GOKTURKEXPLORER_BUILD)
        #define GOKTURKEXPLORER_API __declspec(dllexport)
    #else
        #define GOKTURKEXPLORER_API __declspec(dllimport)
    #endif
#else
    #define GOKTURKEXPLORER_API
#endif
