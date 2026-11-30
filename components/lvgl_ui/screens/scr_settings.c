#include "scr_settings.h"

#include "lvgl.h"
#include "esp_log.h"

#include "ui.h"
#include "screens.h"
#include "screens_timeout.h"
#include "bsp_display.h"

#define SETTINGS_DEFAULT_BRIGHTNESS   100
#define SETTINGS_DEFAULT_TIMEOUT_EN   false
#define SETTINGS_TIMEOUT_MS           30000
#define SETTINGS_BRIGHTNESS_MIN       10

static const char *TAG = "scr_settings";

/* Single place that applies the settings: used by the widget events and by
 * the button action, because lv_slider_set_value() / lv_obj_clear_state() do
 * not emit LV_EVENT_VALUE_CHANGED. */
static void apply_settings(int brightness, bool timeout_en)
{
    bsp_display_set_brightness((uint8_t)brightness);
    lv_label_set_text_fmt(ui_lblBrightnessPct, "%d%%", brightness);
    disp_timeout_set_off_ms(timeout_en ? SETTINGS_TIMEOUT_MS : TIMEOUT_NEVER);
}

static void on_slider_changed(lv_event_t *e)
{
    lv_obj_t *slider = lv_event_get_target(e);
    int v = (int)lv_slider_get_value(slider);
    bsp_display_set_brightness((uint8_t)v);       /* real time */
    lv_label_set_text_fmt(ui_lblBrightnessPct, "%d%%", v);
}

static void on_switch_changed(lv_event_t *e)
{
    lv_obj_t *sw = lv_event_get_target(e);
    bool checked = lv_obj_has_state(sw, LV_STATE_CHECKED);
    disp_timeout_set_off_ms(checked ? SETTINGS_TIMEOUT_MS : TIMEOUT_NEVER);
}

static void on_key(lv_event_t *e)
{
    if (lv_event_get_key(e) != LV_KEY_ENTER) {
        return;
    }
    /* Button action: restore defaults */
    lv_slider_set_value(ui_sldBrightness, SETTINGS_DEFAULT_BRIGHTNESS, LV_ANIM_ON);
    if (SETTINGS_DEFAULT_TIMEOUT_EN) {
        lv_obj_add_state(ui_swTimeout, LV_STATE_CHECKED);
    } else {
        lv_obj_clear_state(ui_swTimeout, LV_STATE_CHECKED);
    }
    apply_settings(SETTINGS_DEFAULT_BRIGHTNESS, SETTINGS_DEFAULT_TIMEOUT_EN);
}

void scr_settings_prepare(void)
{
    lv_slider_set_range(ui_sldBrightness, SETTINGS_BRIGHTNESS_MIN, 100);

    lv_obj_add_event_cb(ui_sldBrightness, on_slider_changed, LV_EVENT_VALUE_CHANGED, NULL);
    lv_obj_add_event_cb(ui_swTimeout, on_switch_changed, LV_EVENT_VALUE_CHANGED, NULL);

    lv_label_set_text_fmt(ui_lblBuild, "Compilado: %s %s", __DATE__, __TIME__);

    /* Without this, dragging the slider or tapping the switch would also be
     * read as a swipe by the screen and change the screen. */
    lv_obj_clear_flag(ui_sldBrightness, LV_OBJ_FLAG_GESTURE_BUBBLE);
    lv_obj_clear_flag(ui_swTimeout, LV_OBJ_FLAG_GESTURE_BUBBLE);

    lv_obj_add_event_cb(ui_scrSettings, on_key, LV_EVENT_KEY, NULL);
    lv_obj_add_event_cb(ui_scrSettings, ui_screens_gesture_cb, LV_EVENT_GESTURE, NULL);
    ESP_LOGD(TAG, "prepared");
}

void scr_settings_init(void)
{
    /* Sync the slider with the real brightness (100 after the splash fade-in) */
    int b = (int)bsp_display_get_brightness();
    if (b < SETTINGS_BRIGHTNESS_MIN) {
        b = SETTINGS_BRIGHTNESS_MIN;
    }
    lv_slider_set_value(ui_sldBrightness, b, LV_ANIM_OFF);
    lv_label_set_text_fmt(ui_lblBrightnessPct, "%d%%", b);
}

void scr_settings_uninit(void) {}
void scr_settings_step(void) {}