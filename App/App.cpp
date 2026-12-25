#include "App.hpp"
#include "AppQueues.hpp"
#include "Rtos/StaticMutex.hpp"
#include "Tasks/GpsTask.hpp"
#include "Tasks/KeybLedsTask.hpp"
#include "Tasks/MainTask.hpp"
#include "Tasks/SdCardTask.hpp"
#include "Tasks/TrackSessionTask.hpp"
#include "Tasks/PowerSupplyTask.hpp"
#include "Common/Cords.hpp"

static app::AppQueues g_queues;
static app::StaticMutex<app::Laps> g_lapsMutex(app::lapsStorage());

static app::MainTask g_mainTask;
static app::GpsTask g_gpsTask;
static app::KeybLedsTask g_keybLedsTask;
static app::SdCardTask g_sdCardTask;
static app::TrackSessionTask g_trackSessionTask;
static app::PowerSupplyTask g_powerSupplyTask;

extern "C" void app_init(void)
{
    app::cordsInit();

    if (!g_queues.init() || !g_lapsMutex.init())
    {
        configASSERT(false);
        return;
    }

    // Start lower/equal-priority tasks before keybnleds_task (prio 32 > Default prio 24).
    const bool ok =
        g_gpsTask.start(g_queues) &&
        g_sdCardTask.start(g_queues) &&
        g_mainTask.start(g_queues, g_lapsMutex) &&
        g_keybLedsTask.start(g_queues) &&
        g_trackSessionTask.start(g_queues, g_lapsMutex) &&
        g_powerSupplyTask.start(g_queues);

    configASSERT(ok);
}
