#ifndef __UI_INPUT_H__
#define __UI_INPUT_H__

#include "screens.h"

/**
 * Physical button as an LVGL keypad input device.
 *
 *   [BOOT] -> bsp_button (esp_timer task) -> on_button_click()
 *          -> ui_update_cmd(UI_UPDATE_BUTTON_PRESS)        (no lv_* here)
 *          -> LVGL context: handle_button_press() -> ui_input_push_enter()
 *          -> keypad read_cb reports LV_KEY_ENTER pressed, then released
 *          -> LV_EVENT_KEY reaches the focused screen
 */

/** Create the group and the keypad indev. Call from LVGL context, after ui_init(). */
void ui_input_init(void);

/** Queue one Enter key press. Only from LVGL context. */
void ui_input_push_enter(void);

/** Focus the given screen's object inside the group. Called on every transition. */
void ui_input_focus_screen(ui_screens_t screen);

#endif