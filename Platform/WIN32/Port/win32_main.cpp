#ifndef WIN32_LEAN_AND_MEAN
#define WIN32_LEAN_AND_MEAN
#endif
#ifndef NOMINMAX
#define NOMINMAX
#endif
#include <windows.h>

#include "App.hpp"
#include "FreeRTOS.h"
#include "Port/Win32Display.hpp"
#include "Port/Win32PowerSupply.hpp"
#include "task.h"

static DWORD WINAPI rtosSchedulerThread(LPVOID)
{
    vTaskStartScheduler();
    return 0;
}

int main()
{
    auto& display = platform::win32::Win32Display::instance();
    if (!display.createWindow())
    {
        return 1;
    }

    app_init();

    auto& powerSupply = platform::win32::Win32PowerSupply::instance();
    powerSupply.setInterruptCallback([]() {
        platform::win32::Win32PowerSupply::notifyPowerSupplyTask();
    });
    if (!powerSupply.start(true))
    {
        return 1;
    }

    const HANDLE rtosThread = CreateThread(
        nullptr,
        0,
        &rtosSchedulerThread,
        nullptr,
        0,
        nullptr
    );
    if (rtosThread == nullptr)
    {
        return 1;
    }

    const int exitCode = display.runMessageLoop();

    vPortEndScheduler();
    WaitForSingleObject(rtosThread, 500);
    CloseHandle(rtosThread);

    return exitCode;
}
