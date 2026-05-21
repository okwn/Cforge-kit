/*
 * export.h - DLL export macros for cross-platform symbol visibility
 *
 * Usage:
 *   #define MYLIB_EXPORTS      // When building the library (in dllmain.c or library source)
 *   #include "mylib/export.h" // In all other source files that use the library
 *
 * When MYLIB_EXPORTS is defined (building the library):
 *   - MYLIB_API is exported (public symbol)
 * When MYLIB_EXPORTS is not defined (using the library):
 *   - MYLIB_API is imported (public symbol)
 */

#ifndef MYLIB_EXPORT_H
#define MYLIB_EXPORT_H

/*
 * MYLIB_NO_DLL: Define this when not building/using as a DLL on Windows
 * (e.g., static linking, or non-Windows platforms)
 */
#ifdef MYLIB_NO_DLL
    #define MYLIB_API
#elif defined(_WIN32) || defined(__CYGWIN__)
    /*
     * Windows DLL export/import
     * _mylib_EXPORTS: Defined when building the DLL
     * MYLIB_EXPORTS: User-facing define (set when building library)
     */
    #if defined(mylib_EXPORTS) || defined(MYLIB_EXPORTS)
        #define MYLIB_API __declspec(dllexport)
    #else
        #define MYLIB_API __declspec(dllimport)
    #endif
#else
    /*
     * Non-Windows platforms: no special annotation needed
     * Symbol visibility is controlled at compile time via -fvisibility=hidden
     */
    #define MYLIB_API __attribute__((visibility("default")))
#endif

/*
 * MYLIB_PRIVATE: Mark a symbol as private (not exported from shared library)
 * Use this for internal functions that should not be visible outside the library.
 */
#ifdef __GNUC__
    #define MYLIB_PRIVATE __attribute__((visibility("hidden")))
#else
    #define MYLIB_PRIVATE
#endif

#endif /* MYLIB_EXPORT_H */