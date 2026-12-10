#pragma once

#if defined(_WIN32)
#  if defined(dataAccess_EXPORTS)
#    define M360_DATA_API __declspec(dllexport)
#  else
#    define M360_DATA_API __declspec(dllimport)
#  endif
#  if defined(logicaNegocio_EXPORTS)
#    define M360_BUSINESS_API __declspec(dllexport)
#  else
#    define M360_BUSINESS_API __declspec(dllimport)
#  endif
#  if defined(gui_EXPORTS)
#    define M360_GUI_API __declspec(dllexport)
#  else
#    define M360_GUI_API __declspec(dllimport)
#  endif
#else
#  define M360_DATA_API __attribute__((visibility("default")))
#  define M360_BUSINESS_API __attribute__((visibility("default")))
#  define M360_GUI_API __attribute__((visibility("default")))
#endif
