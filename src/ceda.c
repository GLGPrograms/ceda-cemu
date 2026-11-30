#include "ceda.h"

// computer core
#include "bios.h"
#include "bus.h"
#include "cli.h"
#include "conf.h"
#include "cpu.h"
#include "fdc.h"
#include "floppy.h"
#include "gui.h"
#include "int.h"
#include "limits.h"
#include "macro.h"
#include "module.h"
#include "serial.h"
#include "sio2.h"
#include "speaker.h"
#include "time.h"
#include "timer.h"
#include "ubus.h"
#include "upd8255.h"
#include "video.h"

// user peripherals
#include "charmon.h"

#include <assert.h>
#include <stdint.h>

#include <unistd.h>

// These are all the same thing
// but measured with different units
#define CEDA_EMU_FREQ  100                       // [Hz]
#define CEDA_EMU_TICKS (4000000 / CEDA_EMU_FREQ) // [tick]
#define CEDA_EMU_RTIME 10000                     // [µs]

#define LOG_LEVEL LOG_LVL_INFO
#include "log.h"

static CEDAModule mod_bios;
static CEDAModule mod_bus;
static CEDAModule mod_cpu;
static CEDAModule mod_charmon;
static CEDAModule mod_cli;
static CEDAModule mod_fdc;
static CEDAModule mod_gui;
static CEDAModule mod_int;
static CEDAModule mod_serial;
static CEDAModule mod_speaker;
static CEDAModule mod_sio2;
static CEDAModule mod_timer;
static CEDAModule mod_ubus;
static CEDAModule mod_upd8255;
static CEDAModule mod_video;

static CEDAModule *modules[] = {
    &mod_bios,  &mod_cli,     &mod_gui, &mod_bus,   &mod_cpu,
    &mod_video, &mod_speaker, &mod_int, &mod_timer, &mod_serial,
    &mod_sio2,  &mod_upd8255, &mod_fdc, &mod_ubus,  &mod_charmon,
};

void ceda_init(void) {
    conf_init();
    cli_init(&mod_cli);
    gui_init(&mod_gui);

    fdc_init(&mod_fdc);
    upd8255_init(&mod_upd8255);
    rom_bios_init(&mod_bios);
    video_init(&mod_video);
    speaker_init(&mod_speaker);
    ubus_init(&mod_ubus);
    charmon_init(&mod_charmon);
    bus_init(&mod_bus);
    cpu_init(&mod_cpu);
    int_init(&mod_int);
    timer_init(&mod_timer);
    serial_init(&mod_serial);
    sio2_init(&mod_sio2);
}

static bool ceda_start(void) {
    for (unsigned int i = 0; i < ARRAY_SIZE(modules); ++i) {
        bool (*start)(void) = modules[i]->start;
        if (start) {
            bool ok = start();
            if (!ok)
                return false;
        }
    }
    return true;
}

static void ceda_poll(void) {
    for (unsigned int i = 0; i < ARRAY_SIZE(modules); ++i) {
        void (*poll)(ticks_t) = modules[i]->poll;
        if (poll) {
            poll(CEDA_EMU_TICKS);
        }
    }
}

static bool ceda_restart(void) {
    bool ret = false;
    for (unsigned int i = 0; i < ARRAY_SIZE(modules); ++i) {
        bool (*restart)(void) = modules[i]->restart;
        if (!restart)
            continue;
        ret = restart();
        if (!ret) {
            LOG_ERR("module %u: restart error\n", i);
            break;
        }
    }
    return ret;
}

static void ceda_cleanup(void) {
    for (int i = ARRAY_SIZE(modules) - 1; i >= 0; --i) {
        void (*cleanup)(void) = modules[i]->cleanup;
        if (cleanup) {
            cleanup();
        }
    }
}

int ceda_run(void) {
    int ret = 0;

    // acquire dynamic resources for all modules
    if (!ceda_start()) {
        LOG_ERR("cannot acquire dynamic resource\n");
        ret = 1;
        goto err;
    }

    // mount operating system disk (if any), and ignore errors
    floppy_load_image(CEDA_PREFIX "/share/ceda/SANCO-CPM22_us.bin", 0);

    cpu_pause(false);

    // main loop
    bool quit = false;
    while (!quit) {
        const us_time_t start = time_now_us();

        // advance emulator by CEDA_EMU_TICKS
        // for (int_least32_t tick = 0; tick < CEDA_EMU_TICKS && !quit; ++tick)
        // { poll all modules
        ceda_poll();

        // decide wether to exit
        if (gui_isQuit() || cli_isQuit()) {
            LOG_INFO("ceda: quit emulator\n");
            quit = true;
        }
        // decide wether to restart
        if (cli_checkRestart()) {
            if (!ceda_restart()) {
                LOG_ERR("ceda: error restarting machine: quit emulator\n");
                quit = true;
            }
        }
        // }

        // compute remaining real time for emulation
        // and sleep host cpu accordingly
        us_interval_t elapsed = time_now_us() - start;
        us_interval_t remaining = (CEDA_EMU_RTIME - elapsed);
        if (remaining > 0) {
            usleep((__useconds_t)remaining); /* NOLINT */
        } else {
            LOG_WARN("ceda: slow emulator\n");
        }
    }

err:
    // cleanup all modules
    ceda_cleanup();
    conf_cleanup();

    return ret;
}
