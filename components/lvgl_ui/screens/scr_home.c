#include "scr_home.h"
#include "screens.h"
#include <stdio.h>
#include <stdint.h>

#include "lvgl.h"
#include "esp_log.h"
#include "esp_timer.h"

#include "ui.h"
#include "bsp_battery.h"
#include "bsp_temp.h"

/* Chip temperature thresholds for the status indicator */
#define TEMP_ALERT_C      50.0f
#define TEMP_CRITICAL_C   65.0f

static const char *TAG = "scr_home";

static lv_timer_t *s_timer = NULL;
static int s_last_band = -1;    /* battery arc: 0 green, 1 amber, 2 red */
static int s_last_state = -1;   /* status panel: 0 normal, 1 alert, 2 critical, 3 no data */

static void refresh_battery(void)
{
    int pct = bsp_battery_get_percent(NULL);
    int band;

    if (pct >= 0) {
        lv_arc_set_value(ui_arcBattery, pct);
        lv_label_set_text_fmt(ui_lblBatPct, "%d%%", pct);
        band = (pct > 50) ? 0 : ((pct >= 20) ? 1 : 2);
    } else {
        lv_arc_set_value(ui_arcBattery, 0);
        lv_label_set_text(ui_lblBatPct, "--%");
        band = 2;
    }

    if (band != s_last_band) {   /* only touch the style when the band changes */
        s_last_band = band;
        lv_color_t color = (band == 0) ? lv_palette_main(LV_PALETTE_GREEN)
                         : (band == 1) ? lv_palette_main(LV_PALETTE_AMBER)
                                       : lv_palette_main(LV_PALETTE_RED);
        lv_obj_set_style_arc_color(ui_arcBattery, color, LV_PART_INDICATOR);
    }
}

static void update_status(bool has_reading, float celsius)
{
    int state;
    if (!has_reading) {
        state = 3;
    } else if (celsius >= TEMP_CRITICAL_C) {
        state = 2;
    } else if (celsius >= TEMP_ALERT_C) {
        state = 1;
    } else {
        state = 0;
    }

    if (state == s_last_state) {   /* only touch the styles when the state changes */
        return;
    }
    s_last_state = state;

    const char *icon;
    const char *text;
    lv_color_t color;
    switch (state) {
    case 0:
        icon = LV_SYMBOL_OK;
        text = "Normal";
        color = lv_palette_main(LV_PALETTE_GREEN);
        break;
    case 1:
        icon = LV_SYMBOL_WARNING;
        text = "Alerta";
        color = lv_palette_main(LV_PALETTE_AMBER);
        break;
    case 2:
        icon = LV_SYMBOL_WARNING;
        text = "Critico";
        color = lv_palette_main(LV_PALETTE_RED);
        break;
    default:
        icon = LV_SYMBOL_CLOSE;
        text = "Sin dato";
        color = lv_palette_main(LV_PALETTE_GREY);
        break;
    }

    lv_label_set_text(ui_lblStatusIcon, icon);
    lv_label_set_text(ui_lblStatusText, text);
    lv_obj_set_style_text_color(ui_lblStatusIcon, color, 0);
    lv_obj_set_style_border_color(ui_pnlStatus, color, 0);
}

static void refresh_temp(void)
{
    float c = 0.0f;
    char buf[24];
    bool ok = (bsp_temp_get_celsius(&c) == ESP_OK);

    if (ok) {
        /* No %f in lv_label_set_text_fmt: LV_SPRINTF_USE_FLOAT is disabled */
        snprintf(buf, sizeof buf, "%.1f \xC2\xB0" "C", c);
    } else {
        snprintf(buf, sizeof buf, "--.- \xC2\xB0" "C");
    }
    lv_label_set_text(ui_lblTemp, buf);
    update_status(ok, c);
}

static void refresh_uptime(void)
{
    uint64_t s = esp_timer_get_time() / 1000000ULL;
    char buf[16];
    snprintf(buf, sizeof buf, "%02lu:%02lu:%02lu",
             (unsigned long)(s / 3600),
             (unsigned long)((s / 60) % 60),
             (unsigned long)(s % 60));
    lv_label_set_text(ui_lblUptime, buf);
}

static void refresh_all(void)
{
    refresh_battery();
    refresh_temp();
    refresh_uptime();
}

static void home_timer_cb(lv_timer_t *t)
{
    (void)t;
    refresh_all();
}

static void blink_anim_cb(void *obj, int32_t v)
{
    lv_obj_set_style_opa((lv_obj_t *)obj, (lv_opa_t)v, 0);
}

/* Short feedback on the status panel: opacity 50% -> 100% in 200 ms */
static void blink_status_panel(void)
{
    lv_anim_del(ui_pnlStatus, blink_anim_cb);
    lv_anim_t a;
    lv_anim_init(&a);
    lv_anim_set_var(&a, ui_pnlStatus);
    lv_anim_set_exec_cb(&a, blink_anim_cb);
    lv_anim_set_values(&a, LV_OPA_50, LV_OPA_COVER);
    lv_anim_set_time(&a, 200);
    lv_anim_start(&a);
}

static void on_key(lv_event_t *e)
{
    if (lv_event_get_key(e) != LV_KEY_ENTER) {
        return;
    }
    /* Button action: immediate refresh + restart the 1 s period */
    refresh_all();
    if (s_timer != NULL) {
        lv_timer_reset(s_timer);
    }
    blink_status_panel();
}

static void on_load_start(lv_event_t *e)
{
    (void)e;
    refresh_all();   /* so the placeholder texts are never visible on entry */
}

static void on_loaded(lv_event_t *e)
{
    (void)e;
    if (s_timer == NULL) {
        s_timer = lv_timer_create(home_timer_cb, 1000, NULL);
    }
}

static void on_unloaded(lv_event_t *e)
{
    (void)e;
    if (s_timer != NULL) {
        lv_timer_del(s_timer);
        s_timer = NULL;
    }
}

void scr_home_prepare(void)
{
    lv_arc_set_range(ui_arcBattery, 0, 100);
    lv_arc_set_bg_angles(ui_arcBattery, 135, 45);   /* 270 deg arc, open at the bottom */
    lv_arc_set_rotation(ui_arcBattery, 0);
    lv_arc_set_mode(ui_arcBattery, LV_ARC_MODE_NORMAL);
    lv_obj_remove_style(ui_arcBattery, NULL, LV_PART_KNOB);   /* no knob */
    lv_obj_clear_flag(ui_arcBattery, LV_OBJ_FLAG_CLICKABLE);

    lv_obj_set_style_border_width(ui_pnlStatus, 2, 0);   /* colored border of the status panel */

    lv_obj_add_event_cb(ui_scrHome, on_load_start, LV_EVENT_SCREEN_LOAD_START, NULL);
    lv_obj_add_event_cb(ui_scrHome, on_loaded, LV_EVENT_SCREEN_LOADED, NULL);
    lv_obj_add_event_cb(ui_scrHome, on_unloaded, LV_EVENT_SCREEN_UNLOADED, NULL);
    lv_obj_add_event_cb(ui_scrHome, on_key, LV_EVENT_KEY, NULL);
    lv_obj_add_event_cb(ui_scrHome, ui_screens_gesture_cb, LV_EVENT_GESTURE, NULL);
}

void scr_home_init(void)
{
    ESP_LOGD(TAG, "init");
}

void scr_home_uninit(void)
{
    ESP_LOGD(TAG, "uninit");
}

void scr_home_step(void) {}