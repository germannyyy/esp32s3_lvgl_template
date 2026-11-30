#ifndef __NAV_BAR_H__
#define __NAV_BAR_H__

#include "screens.h"

/**
 * Persistent bottom navigation bar. Lives on lv_layer_top(), so it stays above
 * every screen and is created only once. Call from LVGL context.
 */
void nav_bar_create(void);

/** Highlight the item of the active screen; hide the bar on the splash. */
void nav_bar_set_active(ui_screens_t screen);

#endif