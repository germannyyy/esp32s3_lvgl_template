#include "ui_input.h"

#include "lvgl.h"
#include "esp_log.h"

#include "ui.h"
#include "bsp_button.h"
#include "screens_update.h"

static const char *TAG = "ui_input";

#define PENDING_MAX 4

static lv_group_t     *s_group = NULL;
static lv_indev_t     *s_indev = NULL;
static lv_indev_drv_t  s_indev_drv;

/* Both are only touched from LVGL context (the queue handler and read_cb
 * run in the same task), so no locking is needed. */
static uint8_t s_pending = 0;
static bool    s_last_pressed = false;

/* Runs in the esp_timer task: NO lv_* calls allowed here. */
static void on_button_click(void *arg)
{
    (void)arg;
    ui_update_cmd(UI_UPDATE_BUTTON_PRESS, NULL);
}

static void keypad_read_cb(lv_indev_drv_t *drv, lv_indev_data_t *data)
{
    (void)drv;
    data->key = LV_KEY_ENTER;

    if (s_last_pressed) {
        /* Always release after a press so LVGL sees a full click */
        s_last_pressed = false;
        data->state = LV_INDEV_STATE_RELEASED;
    } else if (s_pending > 0) {
        s_pending--;
        s_last_pressed = true;
        data->state = LV_INDEV_STATE_PRESSED;
    } else {
        data->state = LV_INDEV_STATE_RELEASED;
    }
}

void ui_input_init(void)
{
    s_group = lv_group_create();   /* not the default group on purpose */

    lv_obj_t *screens[] = { ui_scrHome, ui_scrSystem, ui_scrSettings };
    for (size_t i = 0; i < sizeof(screens) / sizeof(screens[0]); i++) {
        lv_group_add_obj(s_group, screens[i]);
        /* No focus outline drawn around the whole screen */
        lv_obj_set_style_outline_width(screens[i], 0, LV_STATE_FOCUS_KEY);
    }

    lv_indev_drv_init(&s_indev_drv);
    s_indev_drv.type = LV_INDEV_TYPE_KEYPAD;
    s_indev_drv.read_cb = keypad_read_cb;
    s_indev = lv_indev_drv_register(&s_indev_drv);
    lv_indev_set_group(s_indev, s_group);

    if (bsp_button_register_click_cb(on_button_click, NULL) != ESP_OK) {
        ESP_LOGW(TAG, "button callback registration failed");
    }
}

void ui_input_push_enter(void)
{
    if (s_pending < PENDING_MAX) {
        s_pending++;
    }
}

void ui_input_focus_screen(ui_screens_t screen)
{
    lv_obj_t *scr = ui_screens_get_obj(screen);
    if (s_group == NULL || scr == NULL) {
        return;
    }
    if (lv_obj_get_group(scr) != s_group) {
        return;   /* the splash is not part of the group */
    }
    lv_group_focus_obj(scr);
}