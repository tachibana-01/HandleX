// SPDX-License-Identifier: GPL-3.0-or-later
// Windows entry point for the portable HandleX bundle.
#include <windows.h>
#include <string>
int WINAPI wWinMain(HINSTANCE,HINSTANCE,PWSTR args,int)
{
    wchar_t path[32768];
    DWORD length=GetModuleFileNameW(nullptr,path,32768);
    if(!length || length>=32768)return 1;
    std::wstring dir(path,length);
    dir.resize(dir.find_last_of(L"\\")+1);
    const std::wstring exe=dir+L"runtime\\HandleX\\bin\\HandleX.exe";
    std::wstring cmd=L"\""+exe+L"\" "+(*args?args:L"--show");
    STARTUPINFOW start{};start.cb=sizeof(start);
    PROCESS_INFORMATION proc{};
    if(!CreateProcessW(exe.c_str(),cmd.data(),nullptr,nullptr,FALSE,0,nullptr,dir.c_str(),&start,&proc)){
        MessageBoxW(nullptr,L"Cannot start HandleX. Keep the runtime folder next to HandleX.exe.",L"HandleX",MB_ICONERROR);
        return 1;
    }
    CloseHandle(proc.hThread);CloseHandle(proc.hProcess);
    return 0;
}
