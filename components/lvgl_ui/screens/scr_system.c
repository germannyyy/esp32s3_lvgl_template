#include "scr_system.h"

#include <stdio.h>
#include <stdint.h>

#include "lvgl.h"
#include "esp_log.h"
#include "esp_system.h"
#include "esp_chip_info.h"
#include "esp_flash.h"
#include "esp_idf_version.h"
#include "esp_private/esp_clk.h"

#include "ui.h"
#include "screens.h"

#define HEAP_REFRESH_MS  1000

static const char *TAG = "scr_system";

static lv_timer_t *s_timer = NULL;
static uint32_t    s_heap_min = UINT32_MAX;

static void blink_label(lv_obj_t *obj);

static void set_label_fmt(lv_obj_t *label, const char *fmt, unsigned long value)
{
    char buf[48];
    snprintf(buf, sizeof buf, fmt, value);
    lv_label_set_text(label, buf);
}

static void refresh_static_info(void)
{
    char buf[48];

    snprintf(buf, sizeof buf, "IDF: %s", esp_get_idf_version());
    lv_label_set_text(ui_lblIdfVer, buf);

    esp_chip_info_t info;
    esp_chip_info(&info);
    snprintf(buf, sizeof buf, "Chip: ESP32-S3 rev v%d.%d, %d nucleos",
             info.revision / 100, info.revision % 100, info.cores);
    lv_label_set_text(ui_lblChip, buf);

    uint32_t flash_size = 0;
    if (esp_flash_get_size(NULL, &flash_size) == ESP_OK) {
        set_label_fmt(ui_lblFlash, "Flash: %lu MB", (unsigned long)(flash_size / (1024 * 1024)));
    } else {
        lv_label_set_text(ui_lblFlash, "Flash: --");
    }

    set_label_fmt(ui_lblCpuFreq, "CPU: %lu MHz", (unsigned long)(esp_clk_cpu_freq() / 1000000));
}

static void refresh_heap_labels(void)
{
    set_label_fmt(ui_lblHeapFree, "Heap libre: %lu KB",
                  (unsigned long)(esp_get_free_heap_size() / 1024));
    set_label_fmt(ui_lblHeapMin, "Heap minimo: %lu KB",
                  (unsigned long)(s_heap_min / 1024));
}

/* Runs always (even when this screen is not visible) so the minimum keeps
 * being tracked; labels are only refreshed while the screen is active. */
static void heap_timer_cb(lv_timer_t *t)
{
    (void)t;
    uint32_t free_now = esp_get_free_heap_size();
    if (free_now < s_heap_min) {
        s_heap_min = free_now;
    }
    if (ui_screens_get_current() == SCREEN_SYSTEM) {
        refresh_heap_labels();
    }
}

static void blink_anim_cb(void *obj, int32_t v)
{
    lv_obj_set_style_opa((lv_obj_t *)obj, (lv_opa_t)v, 0);
}

static void blink_label(lv_obj_t *obj)
{
    lv_anim_t a;
    lv_anim_init(&a);
    lv_anim_set_var(&a, obj);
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
    /* Button action: reset the tracked heap minimum */
    s_heap_min = esp_get_free_heap_size();
    refresh_heap_labels();
    blink_label(ui_lblHeapMin);
}

void scr_system_prepare(void)
{
    s_heap_min = esp_get_free_heap_size();
    refresh_static_info();
    refresh_heap_labels();

    s_timer = lv_timer_create(heap_timer_cb, HEAP_REFRESH_MS, NULL);

    lv_obj_add_event_cb(ui_scrSystem, on_key, LV_EVENT_KEY, NULL);
    lv_obj_add_event_cb(ui_scrSystem, ui_screens_gesture_cb, LV_EVENT_GESTURE, NULL);
    ESP_LOGD(TAG, "prepared");
}

void scr_system_init(void)
{
    refresh_heap_labels();   /* no stale values when the screen appears */
}

void scr_system_uninit(void) {}
void scr_system_step(void) {}