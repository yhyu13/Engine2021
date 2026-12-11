#pragma once
#include <sstream>
#if !defined(WIN32) && !defined(WINDOWS_APP)
#include <csignal>
#include <cstdio>
#include <cwchar>
#include <cstring>
#include <cerrno>
#include <cstddef>

// Minimal portable substitutes for the MSVC "secure CRT" helpers used by the engine.
using errno_t = int;
static inline errno_t fopen_s(std::FILE** f, const char* name, const char* mode)
{
    if (!f) return EINVAL;
    *f = std::fopen(name, mode);
    return *f ? 0 : errno;
}
static inline errno_t memcpy_s(void* dest, std::size_t destsz, const void* src, std::size_t count)
{
    if (count > destsz) return ERANGE;
    std::memcpy(dest, src, count);
    return 0;
}
static inline errno_t strcpy_s(char* dest, std::size_t destsz, const char* src)
{
    if (!dest || !src) return EINVAL;
    const std::size_t n = std::strlen(src);
    if (n + 1 > destsz) return ERANGE;
    std::memcpy(dest, src, n + 1);
    return 0;
}
#endif
#if defined(WCHAR_UTF8_CHAR_CONV)
#include <locale>
#include <codecvt>
#endif

#include "engine/core/logging/LoggingCore.h"

#if defined(WIN32) || defined(WINDOWS_APP)
#define DEBUG_BREAK() __debugbreak()
#else
#define DEBUG_BREAK() raise(SIGTRAP)
#define __debugbreak() raise(SIGTRAP)
#endif

#if defined(WIN32) || defined(WINDOWS_APP)
#define MS_ALIGN8 __declspec(align(8))
#define MS_ALIGN16 __declspec(align(16))
#define MS_ALIGN32 __declspec(align(32))
#define MS_ALIGN64 __declspec(align(64))
#else
#define MS_ALIGN8 __attribute__((aligned(8)))
#define MS_ALIGN16 __attribute__((aligned(16)))
#define MS_ALIGN32 __attribute__((aligned(32)))
#define MS_ALIGN64 __attribute__((aligned(64)))
#define _CRT_WIDE_IMPL(s) L##s
#define _CRT_WIDE(s) _CRT_WIDE_IMPL(s)
#endif

#if defined(WIN32) || defined(WINDOWS_APP)
#define PLATFORM_CACHE_LINE 64
#define CACHE_ALIGN __declspec(align(PLATFORM_CACHE_LINE))
#else
#define PLATFORM_CACHE_LINE 128
#define CACHE_ALIGN __attribute__((aligned(PLATFORM_CACHE_LINE)))
#endif

#define TWO_5 32
#define TWO_6 64
#define TWO_7 128
#define TWO_8 256
#define TWO_9 512
#define TWO_10 1024
#define TWO_11 2048
#define TWO_12 4096
#define TWO_16 65536

#define __COMBINE_(X,Y) X##Y  // yuhang : mostly used for combine variable name with line number (e.g. COMBINE(x, __LINE__))
#define COMBINE(X,Y) __COMBINE_(X,Y)

#ifdef ENGINE_BUILD_DLL
#if defined(WIN32) || defined(WINDOWS_APP)
#define ENGINE_API __declspec(dllexport)
#else
#define ENGINE_API __attribute__((visibility("default")))
#endif
#else
#define ENGINE_API
#endif

#define NONCOPYABLE(Class) Class( const Class& ) = delete; Class( const Class&& ) = delete; \
							Class& operator=(const Class&) = delete; Class& operator=(const Class&&) = delete;

#define NONINSTANTIABLE(Class) Class() = delete; ~Class() = delete; Class( const Class& ) = delete; Class( const Class&& ) = delete; \
							Class& operator=(const Class&) = delete; Class& operator=(const Class&&) = delete;

template <typename... Args>
inline std::string AssertMessage(const Args&... args)
{
    std::stringstream ss;
    ((ss << args), ...);
    return ss.str();
}

#ifndef _SHIPPING
#define ASSERT(x, ...) do { if(!(x)) { if (Logger::init) ENGINE_CRITICAL("Assertion failed: {2} at {0} : {1}", __FILE__, __LINE__, AssertMessage(__VA_ARGS__)); DEBUG_BREAK(); } } while (0)
#else
    #if 1
    #define ASSERT(x, ...) do { if(!(x)) { if (Logger::init) ENGINE_CRITICAL("Assertion failed: {2} at {0} : {1}", __FILE__, __LINE__, AssertMessage(__VA_ARGS__)); DEBUG_BREAK(); } } while (0)
    #else
    #define ASSERT(x, ...)
    #endif // DEBUG
#endif

#ifndef _SHIPPING
#define CRITICAL_PRINT(...) do { if (Logger::init) ENGINE_CRITICAL(__VA_ARGS__); DEBUG_BREAK(); } while (0)
#define ERROR_PRINT(...) do { if (Logger::init) ENGINE_ERROR(__VA_ARGS__); DEBUG_BREAK(); } while (0)
#define WARN_PRINT(...) do { if (Logger::init) ENGINE_WARN(__VA_ARGS__); } while (0)
#define DEBUG_PRINT(...) do { if (Logger::init) ENGINE_DEBUG(__VA_ARGS__); } while (0)
#define PRINT(...) do { if (Logger::init) ENGINE_INFO(__VA_ARGS__); } while (0)
#else
#define CRITICAL_PRINT(...) do { if (Logger::init) ENGINE_CRITICAL(__VA_ARGS__); } while (0)
#define ERROR_PRINT(...) do { if (Logger::init) ENGINE_ERROR(__VA_ARGS__); } while (0)
#define WARN_PRINT(...) do { if (Logger::init) ENGINE_WARN(__VA_ARGS__); } while (0)
#define DEBUG_PRINT(...) 
#define PRINT(...) 
#endif // DEBUG

template <class T>
std::wstring wStr(const T& t)
{
    std::wstringstream ss;
    ss << t;
    return ss.str();
}

template <class T>
std::string Str(const T& t)
{
    std::stringstream ss;
    if constexpr (requires { ss << t; })
    {
        ss << t;
    }
    else if constexpr (std::is_enum_v<T>)
    {
        ss << static_cast<std::underlying_type_t<T>>(t);
    }
    else
    {
        ss << "<unprintable>";
    }
    return ss.str();
}

template <typename... Args>
std::string Str(const char* fmt, const Args&... args)
{
    char str[1024];
#if defined(WIN32) || defined(WINDOWS_APP)
    _snprintf_s(str, 1024, fmt, args...);
#else
    std::snprintf(str, 1024, fmt, args...);
#endif
    return std::string(str);
}

template <typename... Args>
std::wstring wStr(const wchar_t* fmt, const Args&... args)
{
    wchar_t str[1024];
#if defined(WIN32) || defined(WINDOWS_APP)
    _snwprintf_s(str, 1024, fmt, args...);
#else
    std::swprintf(str, 1024, fmt, args...);
#endif
    return std::wstring(str);
}

template <typename ...__TRIVIAL__>
std::wstring wStr(const std::string& str)
{
#if defined(WCHAR_UTF8_CHAR_CONV)
    std::wstring_convert<std::codecvt_utf8<wchar_t>> strCnv;
    return strCnv.from_bytes(str);
#else
    return std::wstring(str.begin(), str.end());
#endif
}

template <typename ...__TRIVIAL__>
std::string Str(const std::wstring& wStr)
{
#if defined(WCHAR_UTF8_CHAR_CONV)
    std::wstring_convert<std::codecvt_utf8<wchar_t>> strCnv;
    return strCnv.to_bytes(wStr);
#else
    return std::string(wStr.begin(), wStr.end());
#endif
}
