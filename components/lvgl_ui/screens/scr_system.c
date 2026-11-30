#include "scr_system.h"

#include "lvgl.h"

#include "ui.h"
#include "screens.h"

void scr_system_prepare(void)
{
    lv_obj_add_event_cb(ui_scrSystem, ui_screens_gesture_cb, LV_EVENT_GESTURE, NULL);
}

void scr_system_init(void) {}
void scr_system_uninit(void) {}
void scr_system_step(void) {}