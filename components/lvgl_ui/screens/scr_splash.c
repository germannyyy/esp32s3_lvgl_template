#include "scr_splash.h"

#include "lvgl.h"
#include "esp_log.h"

#include "ui.h"
#include "bsp_display.h"

static const char *TAG = "scr_splash";

static int32_t s_dots_last = -1;

static void dots_exec_cb(void *var, int32_t v)
{
    static const char *txt[] = { "Iniciando", "Iniciando.", "Iniciando..", "Iniciando..." };
    int32_t n = v % 4;
    if (n == s_dots_last) {
        return;
    }
    s_dots_last = n;
    lv_label_set_text_static((lv_obj_t *)var, txt[n]);
}

static void dots_start(void)
{
    s_dots_last = -1;
    lv_anim_t a;
    lv_anim_init(&a);
    lv_anim_set_var(&a, ui_lblSplashStatus);
    lv_anim_set_exec_cb(&a, dots_exec_cb);
    lv_anim_set_values(&a, 0, 4);
    lv_anim_set_time(&a, 1600);
    lv_anim_set_path_cb(&a, lv_anim_path_linear);
    lv_anim_set_repeat_count(&a, LV_ANIM_REPEAT_INFINITE);
    lv_anim_start(&a);
}

static void dots_stop(void)
{
    lv_anim_del(ui_lblSplashStatus, dots_exec_cb);
}

void scr_splash_prepare(void)
{
    lv_obj_clear_flag(ui_lblSplashStatus, LV_OBJ_FLAG_CLICKABLE);
}

/* ui_init() loads the splash BEFORE the callbacks are registered, so the
 * startup work is triggered from init(): the screen engine calls it on the
 * first tick when it detects the splash as the active screen. */
void scr_splash_init(void)
{
    ESP_LOGD(TAG, "init");
    bsp_display_fade_in(800);
    dots_start();
}

void scr_splash_uninit(void)
{
    dots_stop();
}

void scr_splash_step(void) {}