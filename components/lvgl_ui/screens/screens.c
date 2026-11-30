#include "screens.h"
#include "scr_splash.h"
#include "scr_home.h"
#include "scr_system.h"
#include "scr_settings.h"
#include "ui_input.h"
#include "nav_bar.h"
#include "ui.h"             /* Squareline export — screen object declarations */
#include "esp_log.h"

static const char *TAG = "screens";

/**
 * Screen registry.
 *
 * When you add a screen in Squareline Studio:
 *   1. Add its value to ui_screens_t in screens.h.
 *   2. Create scr_<name>.c/h in this directory.
 *   3. Add an entry below mapping the enum to the Squareline lv_obj_t* and
 *      your controller callbacks.
 *
 * The .screen_obj field must point to the extern lv_obj_t* variable that
 * Squareline declares in its generated header (e.g. &ui_Screen1).
 */
static const screen_config_t screen_configs[SCREEN_MAX] = {
    [SCREEN_SPLASH]   = SCREEN_REGISTER("Splash",   ui_scrSplash,   splash),
    [SCREEN_HOME]     = SCREEN_REGISTER("Home",     ui_scrHome,     home),
    [SCREEN_SYSTEM]   = SCREEN_REGISTER("System",   ui_scrSystem,   system),
    [SCREEN_SETTINGS] = SCREEN_REGISTER("Settings", ui_scrSettings, settings),
};

static ui_screens_t s_active_screen = SCREEN_MAX; /* SCREEN_MAX = "unknown" */

/* ------------------------------------------------------------------ */

void ui_screens_prepare(void)
{
    for (int i = 0; i < SCREEN_MAX; i++) {
        if (screen_configs[i].prepare) {
            screen_configs[i].prepare();
        }
    }
}

ui_screens_t ui_screens_get_current(void)
{
    lv_obj_t *active = lv_scr_act();
    for (int i = 0; i < SCREEN_MAX; i++) {
        if (screen_configs[i].screen_obj && *screen_configs[i].screen_obj == active) {
            return (ui_screens_t)i;
        }
    }
    return SCREEN_MAX;
}

void ui_screens_navigate(ui_screens_t screen)
{
    if (screen >= SCREEN_MAX) return;
    const screen_config_t *cfg = &screen_configs[screen];
    if (cfg->screen_obj && *cfg->screen_obj) {
        lv_disp_load_scr(*cfg->screen_obj);
    }
}

void ui_screens_navigate_anim(ui_screens_t screen, lv_scr_load_anim_t anim, uint32_t time_ms)
{
    if (screen >= SCREEN_MAX) return;
    const screen_config_t *cfg = &screen_configs[screen];
    if (cfg->screen_obj && *cfg->screen_obj) {
        lv_scr_load_anim(*cfg->screen_obj, anim, time_ms, 0, false);
    }
}

lv_obj_t *ui_screens_get_obj(ui_screens_t screen)
{
    if (screen >= SCREEN_MAX) return NULL;
    const screen_config_t *cfg = &screen_configs[screen];
    return cfg->screen_obj ? *cfg->screen_obj : NULL;
}

void ui_screens_on_activity(void)
{
    lv_disp_trig_activity(lv_disp_get_default());
}

void ui_screens_step(void)
{
    ui_screens_t current = ui_screens_get_current();

    /* Detect screen transition */
    if (current != s_active_screen) {
        if (s_active_screen < SCREEN_MAX && screen_configs[s_active_screen].uninit) {
            screen_configs[s_active_screen].uninit();
        }
        if (current < SCREEN_MAX) {
            ESP_LOGD(TAG, "-> %s", screen_configs[current].name);
            if (screen_configs[current].init) {
                screen_configs[current].init();
            }
            ui_input_focus_screen(current);
            nav_bar_set_active(current);
        }
        s_active_screen = current;
    }

    /* Drive active screen */
    if (current < SCREEN_MAX && screen_configs[current].step) {
        screen_configs[current].step();
    }
}

/* ------------------------------------------------------------------ */
/* Swipe navigation: HOME <-> SYSTEM <-> SETTINGS (no wrap-around)     */
/* ------------------------------------------------------------------ */

static const ui_screens_t s_swipe_order[] = { SCREEN_HOME, SCREEN_SYSTEM, SCREEN_SETTINGS };
#define SWIPE_COUNT    ((int)(sizeof(s_swipe_order) / sizeof(s_swipe_order[0])))
#define SWIPE_ANIM_MS  250

static int swipe_index(ui_screens_t screen)
{
    for (int i = 0; i < SWIPE_COUNT; i++) {
        if (s_swipe_order[i] == screen) {
            return i;
        }
    }
    return -1;
}

void ui_screens_gesture_cb(lv_event_t *e)
{
    (void)e;
    lv_indev_t *indev = lv_indev_get_act();
    if (indev == NULL) {
        return;
    }

    /* Ignore the swipe while a widget is being scrolled */
    if (lv_indev_get_scroll_obj(indev) != NULL) {
        return;
    }

    /* Ignore it while a screen-load animation is still running */
    if (lv_disp_get_default()->scr_to_load != NULL) {
        return;
    }

    lv_dir_t dir = lv_indev_get_gesture_dir(indev);
    int idx = swipe_index(ui_screens_get_current());
    if (idx < 0) {
        return;
    }

    if (dir == LV_DIR_LEFT && idx < SWIPE_COUNT - 1) {
        /* Finger moves right-to-left: go to the next screen */
        ui_screens_navigate_anim(s_swipe_order[idx + 1], LV_SCR_LOAD_ANIM_MOVE_LEFT, SWIPE_ANIM_MS);
        lv_indev_wait_release(indev);   /* one physical swipe = one navigation */
    } else if (dir == LV_DIR_RIGHT && idx > 0) {
        ui_screens_navigate_anim(s_swipe_order[idx - 1], LV_SCR_LOAD_ANIM_MOVE_RIGHT, SWIPE_ANIM_MS);
        lv_indev_wait_release(indev);
    }
}