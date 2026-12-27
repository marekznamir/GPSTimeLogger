#include "App.hpp"
#include "AppQueues.hpp"
#include "Rtos/StaticMutex.hpp"
#include "Tasks/GpsTask.hpp"
#include "Tasks/KeybLedsTask.hpp"
#include "Tasks/MainTask.hpp"
#include "Tasks/SdCardTask.hpp"
#include "Tasks/TrackSessionTask.hpp"
#include "Tasks/PowerSupplyTask.hpp"
#include "PowerSupply/bq25892.hpp"
#include "Common/Cords.hpp"
#include "Common/DateTime.hpp"
#include "TrackSession/TrackSession.hpp"

static app::AppQueues g_queues;
static app::StaticMutex<app::Laps> g_lapsMutex(app::lapsStorage());
static app::StaticMutex<app::bq25892::DeviceState> g_bqStateMutex(app::bq25892::stateStorage());
static app::StaticMutex<app::DateTime> g_dateTimeMutex(app::dateTimeStorage());
static app::StaticMutex<app::delta::SessionTelemetry> g_telemetryMutex(app::delta::telemetryStorage());

static app::MainTask g_mainTask;
static app::GpsTask g_gpsTask;
static app::KeybLedsTask g_keybLedsTask;
static app::SdCardTask g_sdCardTask;
static app::TrackSessionTask g_trackSessionTask;
static app::PowerSupplyTask g_powerSupplyTask;

extern "C" void app_init(void)
{
    app::cordsInit();

    if (!g_queues.init() ||
        !g_lapsMutex.init() ||
        !g_bqStateMutex.init() ||
        !g_dateTimeMutex.init() ||
        !g_telemetryMutex.init())
    {
        configASSERT(false);
        return;
    }

    // Start lower/equal-priority tasks before keybnleds_task (prio 32 > Default prio 24).
    const bool ok =
        g_gpsTask.start(g_queues, g_dateTimeMutex) &&
        g_sdCardTask.start(g_queues) &&
        g_mainTask.start(g_queues, g_lapsMutex, g_bqStateMutex, g_dateTimeMutex, g_telemetryMutex) &&
        g_keybLedsTask.start(g_queues) &&
        g_trackSessionTask.start(g_queues, g_lapsMutex, g_telemetryMutex) &&
        g_powerSupplyTask.start(g_queues, g_bqStateMutex);

    configASSERT(ok);
}
