/**
 * @file main.c
 *
 * PC simulator entry point for a UI exported from LVGL Pro: opens a window,
 * initializes the exported UI library and starts the LVGL loop.
 */

/* Built only by sim/CMakeLists.txt; lets a glob-based embedded build skip it. */
#ifdef LVGL_PRO_SIMULATOR_BUILD

#include "lvgl.h"
#include "hal.h"
#include UI_HEADER   /* exported UI library: header, UI_INIT and size come from
                        project.xml via sim/CMakeLists.txt */

/* Fake CAN data: revs up through gears 1-5 with shifts at 10200, then starts over.
 * Values are formatted like Core/Src/data.c so the screen looks like on the car. */
static void fake_data_cb(lv_timer_t * t)
{
    LV_UNUSED(t);
    static int32_t rpm = 1800;
    static int32_t gear = 1;
    static uint32_t tick = 0;
    tick++;

    rpm += 120;
    if(rpm > 10200) {               /* upshift */
        rpm = 7600;
        gear = gear < 5 ? gear + 1 : 1;
        if(gear == 1) rpm = 1800;   /* "stopped", start a new run */
    }

    lv_subject_snprintf(subject_rpm, "%d", (int)rpm);
    lv_subject_snprintf(subject_gear, "%d", (int)gear);
    lv_subject_snprintf(subject_speed, "%d", (int)(rpm * gear / 900));
    lv_subject_snprintf(subject_coolant, "%d", (int)(80 + (tick / 10) % 150));  /* slowly climbs past 220 */
    lv_subject_snprintf(subject_oil_press, "%d", (int)(20 + rpm / 250));
    lv_subject_snprintf(subject_battery, "%d.%d", 13 + (int)(tick / 50 % 2), (int)(tick % 10));
    lv_subject_snprintf(subject_air_tank, "%d", (int)(100 - gear * 6));
}

int main(void)
{
    lv_init();

    /* Before lv_lock(): the Windows driver's window thread needs the mutex. */
    hal_init(UI_WIDTH, UI_HEIGHT);

    /* Hold the LVGL mutex while building the UI: a no-op without an OS, but
     * required to stay off the Windows driver's render thread. */
    lv_lock();

    UI_INIT("A:");      /* "A:" = file-system drive for file-based assets */

    /* Load a screen from your project, e.g.:
     * lv_screen_load(my_screen_create()); */

    lv_screen_load(screen1_create());
    lv_timer_create(fake_data_cb, 50, NULL);

    lv_unlock();

    while(1) {
        uint32_t idle_ms = lv_timer_handler();
        if(idle_ms == LV_NO_TIMER_READY) idle_ms = LV_DEF_REFR_PERIOD;
        lv_sleep_ms(idle_ms);
    }

    return 0;
}

#endif /*LVGL_PRO_SIMULATOR_BUILD*/
