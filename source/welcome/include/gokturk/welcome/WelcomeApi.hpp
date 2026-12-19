#pragma once

#if defined(GOKTURKWELCOME_BUILD)
#define GOKTURKWELCOME_API __declspec(dllexport)
#else
#define GOKTURKWELCOME_API __declspec(dllimport)
#endif