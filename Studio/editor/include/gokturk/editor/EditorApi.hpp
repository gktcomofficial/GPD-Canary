#pragma once

#if defined(GOKTURKEDITOR_BUILD)
#define GOKTURKEDITOR_API __declspec(dllexport)
#else
#define GOKTURKEDITOR_API __declspec(dllimport)
#endif
