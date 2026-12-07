#pragma once

#include <lvgl.h>
#include <stdbool.h>
#include <stdint.h>

#include "codex_data.h"

/* CodexMeter-style dashboard theme for the Prospector 240x280 panel.
 * Ported from CodexMeter's "Classic" theme, adapted to the 280x240
 * landscape panel and ZMK's LVGL 9.3 display framework. */

#define CODEX_PANEL_W 280
#define CODEX_PANEL_H 240

void codex_theme_init(void);
void codex_theme_tick(void);
void codex_theme_update(const codex_view_model_t *vm);
void codex_theme_set_theme(int index);
int codex_theme_count(void);
