#pragma once

#if defined(_WIN32)
    #if defined(GOKTURKPROFILE_BUILD)
        #define GOKTURKPROFILE_API __declspec(dllexport)
    #else
        #define GOKTURKPROFILE_API __declspec(dllimport)
    #endif
#else
    #define GOKTURKPROFILE_API
#endif
