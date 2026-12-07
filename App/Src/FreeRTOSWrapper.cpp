#include "FreeRTOSWrapper.hpp"
#include "NEO_M9N/NEO_M9N.hpp"
#include "SD_CARD/SD_CARD.hpp"
#include "KEYB_N_LEDS/keyb_n_leds.hpp"

#include "main.h"
#include "FreeRTOS.h"
#include "task.h"
#include "cmsis_os2.h"
#include "usart.h"
#include "stream_buffer.h"
#include "sdmmc.h"

#include <cstring>
#include <cstdio>
#include <atomic>

#include "Display/Inc/DisplayController.hpp"
#include "Display/Inc/Terminal/Terminal.hpp"
#include "Delta/Inc/TrackSession.hpp"
#include "AppContext.hpp"
#include "PWM_Dimming.h"
#include "Display/Inc/DisplayContext.hpp"

uint8_t dmaBufferGpsRx[DMA_BUFFER_SIZE];
uint8_t dmaBufferClientRx[DMA_BUFFER_SIZE];

StreamBufferHandle_t xStreamBufferGps = nullptr;
StreamBufferHandle_t xStreamBufferClient = nullptr;

static std::atomic<bool> requestTrackSessionStart{false};
static char sessionStartDate[32] = "0000-00-00_00-00-00";
static bool sessionDateCaptured = false;

// importante

bool IS_IN_CFG_MODE = false; // temp val, dla trybu configure

// comprende?

Display::DisplayController displayController;
Display::Command::Terminal Display::terminal0;
Delta::TrackSession track_session;
SDCard sd_card;


void initialise()
{
    pwm_dimming_init();
    keyb_n_leds_init();

    /* DisplayContext setup: */
    Display::set_brightness_level(&DeviceCfg.brightness_level);
    Display::set_save_settings_callback([]() {
        if (sdCardQueueHandle != nullptr)
        {
            const SdCmdId cmd = SD_CMD_SAVE_SETTINGS;
            osMessageQueuePut(sdCardQueueHandle, &cmd, 0, 0);
        }
    });
    Display::set_display_cords(
        []() -> std::size_t {
            return track_session.getRefLap().size;
        },
        [](std::size_t idx) -> Display::DisplayPoint {
            const Delta::Cords& ref = track_session.getRefLap();
            if (ref.data == nullptr || idx >= ref.size)
            {
                return Display::DisplayPoint{};
            }
            const Delta::Point& p = ref.data[idx];
            return Display::DisplayPoint{ p.x, p.y, p.t, p.headMot };
        }
    );
    Display::set_track_session_start_callback([]() {
        requestTrackSessionStart.store(true);
    });

    /* Delta setup: */
    track_session.set_request_screen_callback([](Delta::ScreenId screen_id) {
        if (screenQueueHandle != nullptr)
        {
            uint8_t id = screen_id;
            osMessageQueuePut(screenQueueHandle, &id, 0, 0);
        }
    });
    track_session.set_request_track_save_callback([](const Delta::TrackData& data) {
        if (sdCardQueueHandle == nullptr)
        {
            return;
        }

        const SDTrackMetadata meta{
            data.lat0,
            data.lon0,
            data.sf_dir_x,
            data.sf_dir_y,
            data.sf_x,
            data.sf_y,
            data.sf_head_mot,
            data.fastest_lap,
            0
        };

        if (sd_card.set_track_data(meta, sessionStartDate))
        {
            const SdCmdId cmd = SD_CMD_SAVE_TRACK;
            if (osMessageQueuePut(sdCardQueueHandle, &cmd, 0, 0) != osOK)
            {
                sd_card.cancel_track_save();
            }
        }
    });
    track_session.set_request_fastest_lap_save_callback([](const Delta::Cords* cords) {
        if (sdCardQueueHandle == nullptr)
        {
            return;
        }

        if (sd_card.set_fastest_lap_data(cords))
        {
            const SdCmdId cmd = SD_CMD_SAVE_FASTEST_LAP;
            if (osMessageQueuePut(sdCardQueueHandle, &cmd, 0, 0) != osOK)
            {
                sd_card.cancel_fastest_lap_save();
            }
        }
    });
    track_session.set_request_session_log_append_callback([](const Delta::Cords* cords) {
        sd_card.append_session_log(cords);
    });
}

bool IS_INITIALISED = false;

void App_MainTask(void *arg)
{
    if(!IS_INITIALISED)
    {
        osThreadFlagsWait(FLAG_SD_READY, osFlagsWaitAny, osWaitForever);
        initialise();
        displayController.init();

        IS_INITIALISED = true;
        osThreadFlagsSet(GpsHandle, FLAG_START_GPS);
    }

    if(IS_IN_CFG_MODE)
    {
        osThreadFlagsSet(CfgHandle, FLAG_START_CFG);    
    }

    for(;;)
    {
        uint8_t btn;

        while (osMessageQueueGet(buttonQueueHandle, &btn, nullptr, 0) == osOK)
        {
            displayController.phy_button_pressed(btn);
        }

        uint8_t next_screen;
        while (screenQueueHandle != nullptr && osMessageQueueGet(screenQueueHandle, &next_screen, nullptr, 0) == osOK)
        {
            displayController.request_screen(next_screen);
        }

        pwm_dimming_set_comp();
        displayController.draw();
        osDelay(50);
    }
}

void App_GpsTask(void *arg)
{
    osThreadFlagsWait(FLAG_START_GPS, osFlagsWaitAny, osWaitForever);

    xStreamBufferGps = xStreamBufferCreate(X_BUFFER_SIZE, X_BUFFER_TRIGGER_SIZE);

    HAL_UARTEx_ReceiveToIdle_DMA(&huart1, dmaBufferGpsRx, DMA_BUFFER_SIZE);
    __HAL_DMA_DISABLE_IT(huart1.hdmarx, DMA_IT_HT);

    uint8_t gpsData[256];
    bool sessionStarted = false;

    for(;;)
    {
        auto messageSize = xStreamBufferReceive(xStreamBufferGps, gpsData, X_BUFFER_SIZE, pdMS_TO_TICKS(100));

        if (requestTrackSessionStart.exchange(false))
        {
            sd_card.request_session_close();
            std::snprintf(sessionStartDate, sizeof(sessionStartDate), "0000-00-00_00-00-00");
            sessionDateCaptured = false;
            track_session.start();
            sessionStarted = true;
        }

        UBX_NAV_PVT payload;
        if(messageSize > 0 && UBXFrameDecode(gpsData, payload.data) == 0)
        {
            if (sessionStarted)
            {
                if (!sessionDateCaptured && payload.pvt.validDate && payload.pvt.validTime)
                {
                    std::snprintf(
                        sessionStartDate,
                        sizeof(sessionStartDate),
                        "%04u-%02u-%02u_%02u-%02u-%02u",
                        static_cast<unsigned>(payload.pvt.year),
                        static_cast<unsigned>(payload.pvt.month),
                        static_cast<unsigned>(payload.pvt.day),
                        static_cast<unsigned>(payload.pvt.hour),
                        static_cast<unsigned>(payload.pvt.min),
                        static_cast<unsigned>(payload.pvt.sec)
                    );
                    sessionDateCaptured = true;
                }

                Display::terminal0.clear();
                track_session.processData(
                    payload.pvt.lat,
                    payload.pvt.lon,
                    payload.pvt.height,
                    payload.pvt.velN,
                    payload.pvt.velE,
                    payload.pvt.headMot,
                    payload.pvt.fixType,
                    payload.pvt.gnssFixOK && !payload.pvt.invalidLlh,
                    payload.pvt.sAcc
                );
                Display::terminal0.printf("Delta [ms]: %d\n", track_session.getDelta());
                Display::terminal0.printf("Velocity [mm^2/s^2]: %d\n", (payload.pvt.velN * payload.pvt.velE));
                Display::terminal0.printf("Lat [deg * 10^7]: %d\n", payload.pvt.lat);
                Display::terminal0.printf("Lon [deg * 10^7]: %d\n", payload.pvt.lon);
                Display::terminal0.printf("Fix:  %d %d\n", payload.pvt.fixType, payload.pvt.numSV);
            }
            else 
            {
                if(!(payload.pvt.gnssFixOK) || payload.pvt.fixType < 3)
                {
                    //TemporaryLatLon.update(payload.pvt.lat, payload.pvt.lon);
                }
            }

            HAL_UART_Transmit_DMA(&huart2, gpsData, messageSize);
        }
        osDelay(1);
    }
}

void App_CfgTask(void *arg)
{
    osThreadFlagsWait(FLAG_START_CFG, osFlagsWaitAny, osWaitForever);

    xStreamBufferClient = xStreamBufferCreate(X_BUFFER_SIZE, X_BUFFER_TRIGGER_SIZE);

    HAL_UARTEx_ReceiveToIdle_DMA(&huart2, dmaBufferClientRx, DMA_BUFFER_SIZE);

    uint8_t clientData[128];

    for(;;)
    {
        auto messageSize = xStreamBufferReceive(xStreamBufferClient, clientData, X_BUFFER_SIZE, portMAX_DELAY);

        //HAL_UART_Transmit(&huart2, clientData, messageSize, 100); // instant response with same message on port

        HAL_UART_Transmit(&huart1, clientData, messageSize, 100);

        osDelay(1);
    }
    
}

void App_KeybNLeds(void *arg)
{
    for(;;)
    {
        keyb_n_leds();
    }
}

void App_SdCard(void *arg)
{
    osDelay(200);
    device_cfg_init();
    MX_SDMMC1_SD_Init();
    sd_card.init();
    osThreadFlagsSet(MainHandle, FLAG_SD_READY);

    SdCmdId cmd = 0;
    for(;;)
    {
        if (sdCardQueueHandle != nullptr && osMessageQueueGet(sdCardQueueHandle, &cmd, nullptr, osWaitForever) == osOK)
        {
            switch (cmd)
            {
                case SD_CMD_SAVE_SETTINGS:
                    sd_card.save_settings();
                    break;
                case SD_CMD_SAVE_TRACK:
                    sd_card.save_track();
                    break;
                case SD_CMD_SAVE_FASTEST_LAP:
                    sd_card.save_fastest_lap();
                    break;
                case SD_CMD_SESSION_LOG_APPEND:
                    sd_card.append_session_chunks();
                    break;
                case SD_CMD_SESSION_CLOSE:
                    sd_card.close_session();
                    break;
                default:
                    break;
            }
        }
        else
        {
            osDelay(50);
        }
    }
}
