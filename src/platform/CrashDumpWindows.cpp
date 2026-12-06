#include "CrashDump.h"

#include <QDir>

// Ainda não compilado nem testado aqui: o desenvolvimento é no macOS (como os outros Windows*.cpp).
#include <windows.h>

#include <dbghelp.h>

#include <cwchar>
#include <string>

namespace fourclip::CrashDump {

namespace {

// Preparado ao instalar: depois de uma queda, nada de alocar memória nem de usar o Qt.
std::wstring g_folder;
bool g_installed = false;
void (*g_afterDump)() = nullptr;

// 4clip-crash-20261130-140322.dmp
void dumpPath(wchar_t *out, size_t size)
{
    SYSTEMTIME now;
    GetLocalTime(&now);
    swprintf_s(out, size, L"%ls\\4clip-crash-%04u%02u%02u-%02u%02u%02u.dmp", g_folder.c_str(), now.wYear,
               now.wMonth, now.wDay, now.wHour, now.wMinute, now.wSecond);
}

void writeDump(EXCEPTION_POINTERS *exception)
{
    wchar_t path[MAX_PATH * 2];
    dumpPath(path, MAX_PATH * 2);
    const HANDLE file = CreateFileW(path, GENERIC_WRITE, 0, nullptr, CREATE_ALWAYS, FILE_ATTRIBUTE_NORMAL, nullptr);
    if (file == INVALID_HANDLE_VALUE)
        return;

    MINIDUMP_EXCEPTION_INFORMATION info;
    info.ThreadId = GetCurrentThreadId();
    info.ExceptionPointers = exception;
    info.ClientPointers = FALSE;
    // Pilhas de todas as threads e a lista de módulos: o bastante para saber onde caiu, com poucos MB.
    const auto type = static_cast<MINIDUMP_TYPE>(MiniDumpNormal | MiniDumpWithThreadInfo | MiniDumpWithUnloadedModules);
    MiniDumpWriteDump(GetCurrentProcess(), GetCurrentProcessId(), file, type, exception ? &info : nullptr, nullptr,
                      nullptr);
    CloseHandle(file);
}

LONG WINAPI onUnhandledException(EXCEPTION_POINTERS *exception)
{
    writeDump(exception);
    if (g_afterDump)
        g_afterDump();
    return EXCEPTION_CONTINUE_SEARCH;
}

} // namespace

void install(const QString &folder, void (*afterDump)())
{
    QDir().mkpath(folder);
    g_folder = QDir::toNativeSeparators(folder).toStdWString();
    g_afterDump = afterDump;
    g_installed = true;
    SetUnhandledExceptionFilter(onUnhandledException);
}

void writeNow()
{
    if (g_installed)
        writeDump(nullptr);
}

} // namespace fourclip::CrashDump
