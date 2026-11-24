#include "scr_splash.h"

#include "lvgl.h"
#include "esp_log.h"

#include "ui.h"
#include "screens.h"
#include "bsp_display.h"

static const char *TAG = "scr_splash";

static int32_t s_dots_last = -1;
static bool s_navigating = false;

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

static void on_pressed(lv_event_t *e)
{
    (void)e;
    lv_obj_set_style_opa(ui_lblSplashStatus, LV_OPA_50, 0);   /* visual feedback */
    lv_point_t p = {0};
    lv_indev_t *indev = lv_indev_get_act();
    if (indev) {
        lv_indev_get_point(indev, &p);
    }
    ESP_LOGI(TAG, "touch at (%d, %d)", (int)p.x, (int)p.y);
}

static void on_clicked(lv_event_t *e)
{
    (void)e;
    if (s_navigating) {
        return;
    }
    s_navigating = true;
    ui_screens_navigate(SCREEN_HOME);
}

static void on_unload_start(lv_event_t *e)
{
    (void)e;
    dots_stop();
    lv_obj_set_style_opa(ui_lblSplashStatus, LV_OPA_COVER, 0);
}

void scr_splash_prepare(void)
{
    lv_obj_add_flag(ui_scrSplash, LV_OBJ_FLAG_CLICKABLE);
    lv_obj_clear_flag(ui_lblSplashStatus, LV_OBJ_FLAG_CLICKABLE);
    lv_obj_add_event_cb(ui_scrSplash, on_pressed, LV_EVENT_PRESSED, NULL);
    lv_obj_add_event_cb(ui_scrSplash, on_clicked, LV_EVENT_CLICKED, NULL);
    lv_obj_add_event_cb(ui_scrSplash, on_unload_start, LV_EVENT_SCREEN_UNLOAD_START, NULL);
}

/* ui_init() loads the splash BEFORE the callbacks are registered, so the
 * startup work is triggered from init(): the screen engine calls it on the
 * first tick when it detects the splash as the active screen. */
void scr_splash_init(void)
{
    ESP_LOGD(TAG, "init");
    s_navigating = false;
    bsp_display_fade_in(800);
    dots_start();
}

void scr_splash_uninit(void)
{
    dots_stop();
    lv_obj_set_style_opa(ui_lblSplashStatus, LV_OPA_COVER, 0);
}

void scr_splash_step(void) {}