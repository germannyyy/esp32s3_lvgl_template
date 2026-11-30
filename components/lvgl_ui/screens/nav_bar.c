#include "nav_bar.h"

#include "lvgl.h"

#define NAV_BAR_HEIGHT  36
#define NAV_ANIM_MS     250
#define NAV_ITEM_COUNT  3

typedef struct {
    ui_screens_t screen;
    const char  *symbol;
} nav_item_cfg_t;

static const nav_item_cfg_t s_cfg[NAV_ITEM_COUNT] = {
    { SCREEN_HOME,     LV_SYMBOL_HOME     },
    { SCREEN_SYSTEM,   LV_SYMBOL_LIST     },
    { SCREEN_SETTINGS, LV_SYMBOL_SETTINGS },
};

static lv_obj_t *s_bar = NULL;
static lv_obj_t *s_items[NAV_ITEM_COUNT];

static int index_of(ui_screens_t screen)
{
    for (int i = 0; i < NAV_ITEM_COUNT; i++) {
        if (s_cfg[i].screen == screen) {
            return i;
        }
    }
    return -1;
}

static void on_item_clicked(lv_event_t *e)
{
    ui_screens_t target = (ui_screens_t)(uintptr_t)lv_event_get_user_data(e);
    int cur_idx = index_of(ui_screens_get_current());
    int tgt_idx = index_of(target);

    if (cur_idx < 0 || tgt_idx < 0 || cur_idx == tgt_idx) {
        return;
    }
    ui_screens_navigate_anim(target,
        (tgt_idx > cur_idx) ? LV_SCR_LOAD_ANIM_MOVE_LEFT : LV_SCR_LOAD_ANIM_MOVE_RIGHT,
        NAV_ANIM_MS);
}

void nav_bar_create(void)
{
    if (s_bar != NULL) {
        return;
    }

    s_bar = lv_obj_create(lv_layer_top());
    lv_obj_remove_style_all(s_bar);
    lv_obj_set_size(s_bar, LV_PCT(100), NAV_BAR_HEIGHT);
    lv_obj_align(s_bar, LV_ALIGN_BOTTOM_MID, 0, 0);
    lv_obj_set_style_bg_color(s_bar, lv_color_black(), 0);
    lv_obj_set_style_bg_opa(s_bar, LV_OPA_60, 0);
    /* The bar itself must not swallow touches or swipes */
    lv_obj_clear_flag(s_bar, LV_OBJ_FLAG_SCROLLABLE | LV_OBJ_FLAG_CLICKABLE);
    lv_obj_set_flex_flow(s_bar, LV_FLEX_FLOW_ROW);
    lv_obj_set_flex_align(s_bar, LV_FLEX_ALIGN_SPACE_EVENLY,
                          LV_FLEX_ALIGN_CENTER, LV_FLEX_ALIGN_CENTER);

    for (int i = 0; i < NAV_ITEM_COUNT; i++) {
        s_items[i] = lv_label_create(s_bar);
        lv_label_set_text(s_items[i], s_cfg[i].symbol);
        lv_obj_add_flag(s_items[i], LV_OBJ_FLAG_CLICKABLE);
        lv_obj_set_ext_click_area(s_items[i], 14);
        lv_obj_add_event_cb(s_items[i], on_item_clicked, LV_EVENT_CLICKED,
                            (void *)(uintptr_t)s_cfg[i].screen);
    }

    /* Hidden until a non-splash screen becomes active */
    lv_obj_add_flag(s_bar, LV_OBJ_FLAG_HIDDEN);
}

void nav_bar_set_active(ui_screens_t screen)
{
    if (s_bar == NULL) {
        return;
    }

    int active = index_of(screen);
    if (active < 0) {
        lv_obj_add_flag(s_bar, LV_OBJ_FLAG_HIDDEN);   /* splash / unknown */
        return;
    }

    lv_obj_clear_flag(s_bar, LV_OBJ_FLAG_HIDDEN);
    for (int i = 0; i < NAV_ITEM_COUNT; i++) {
        lv_obj_set_style_text_color(s_items[i],
            (i == active) ? lv_theme_get_color_primary(s_bar)
                          : lv_palette_main(LV_PALETTE_GREY), 0);
    }
}