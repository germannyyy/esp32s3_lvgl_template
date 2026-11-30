#include "scr_settings.h"

#include "lvgl.h"

#include "ui.h"
#include "screens.h"

void scr_settings_prepare(void)
{
    lv_obj_add_event_cb(ui_scrSettings, ui_screens_gesture_cb, LV_EVENT_GESTURE, NULL);
}

void scr_settings_init(void) {}
void scr_settings_uninit(void) {}
void scr_settings_step(void) {}