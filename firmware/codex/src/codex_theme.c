#include "codex_theme.h"

#include <zephyr/kernel.h>
#include <zephyr/logging/log.h>
#include <zephyr/sys/printk.h>

#include "codex_data.h"
LOG_MODULE_DECLARE(zmk, CONFIG_ZMK_LOG_LEVEL);

/* ------------------------------------------------------------------ */
/* Layout constants adapted from CodexMeter Classic (480x480 -> 280x240) */
/* ------------------------------------------------------------------ */

#define PANEL_W (CODEX_PANEL_W - 24)   /* 256 */
#define PANEL_H 92
#define PANEL_CONTENT_W (PANEL_W - 28)
#define PANEL_CONTENT_H 60
#define TOP_TITLE_Y 14
#define ACTIVITY_MAX_DOTS 12
#define ACTIVITY_DOT_SIZE 6
#define ACTIVITY_DOT_GAP 6
#define ACTIVITY_DOT_Y 214

#define THEME_COUNT 4
#define THEME_SETTINGS_KEY "codex_theme/selected"

static const lv_color_t BG = lv_color_hex(0x0f1115);
static const lv_color_t PANEL = lv_color_hex(0x1b1f2a);
static const lv_color_t TEXT = lv_color_hex(0xf6f7fb);
static const lv_color_t DIM = lv_color_hex(0x8d96a8);
static const lv_color_t CODEX_BLUE = lv_color_hex(0x18a8ff);
static const lv_color_t BATTERY_GREEN = lv_color_hex(0x2fda77);
static const lv_color_t BATTERY_YELLOW = lv_color_hex(0xffd43b);
static const lv_color_t BATTERY_RED = lv_color_hex(0xff4d4f);

struct codex_theme_state {
    lv_obj_t *root;
    lv_obj_t *top_title;
    lv_obj_t *top_battery;
    lv_obj_t *top_battery_fill;
    lv_obj_t *h5_content;
    lv_obj_t *h5_pct;
    lv_obj_t *h5_reset;
    lv_obj_t *token_content;
    lv_obj_t *token_today_value;
    lv_obj_t *token_7d_value;
    lv_obj_t *d7_heading;
    lv_obj_t *d7_pct;
    lv_obj_t *d7_reset;
    lv_obj_t *activity_dots[ACTIVITY_MAX_DOTS];
    bool token_usage_mode;
    int activity_visible_count;
};

static struct codex_theme_state g_state;
static int g_theme = 0;

/* ------------------------------------------------------------------ */
/* Helpers (LVGL 9.3 compatible)                                       */
/* ------------------------------------------------------------------ */

static void strip_obj(lv_obj_t *obj) {
    lv_obj_remove_style_all(obj);
    lv_obj_remove_flag(obj, LV_OBJ_FLAG_SCROLLABLE);
    lv_obj_set_scrollbar_mode(obj, LV_SCROLLBAR_MODE_OFF);
}

static lv_obj_t *make_label(lv_obj_t *parent, const char *text, const lv_font_t *font,
                            lv_color_t color) {
    lv_obj_t *label = lv_label_create(parent);
    lv_label_set_text(label, text);
    lv_obj_set_style_text_font(label, font, 0);
    lv_obj_set_style_text_color(label, color, 0);
    lv_obj_set_style_text_letter_space(label, 0, 0);
    return label;
}

static lv_obj_t *make_panel(struct codex_theme_state *state, int y) {
    lv_obj_t *panel = lv_obj_create(state->root);
    strip_obj(panel);
    lv_obj_set_size(panel, PANEL_W, PANEL_H);
    lv_obj_set_pos(panel, 12, y);
    lv_obj_set_style_radius(panel, 8, 0);
    lv_obj_set_style_bg_color(panel, PANEL, 0);
    lv_obj_set_style_border_width(panel, 1, 0);
    lv_obj_set_style_border_color(panel, lv_color_hex(0x303747), 0);
    return panel;
}

static lv_obj_t *make_panel_content(lv_obj_t *panel) {
    lv_obj_t *content = lv_obj_create(panel);
    strip_obj(content);
    lv_obj_set_size(content, PANEL_CONTENT_W, PANEL_CONTENT_H);
    lv_obj_center(content);
    return content;
}

static lv_obj_t *make_battery_icon(struct codex_theme_state *state) {
    lv_obj_t *icon = lv_obj_create(state->root);
    strip_obj(icon);
    lv_obj_set_size(icon, 22, 12);

    lv_obj_t *body = lv_obj_create(icon);
    strip_obj(body);
    lv_obj_set_size(body, 18, 10);
    lv_obj_set_pos(body, 0, 1);
    lv_obj_set_style_radius(body, 2, 0);
    lv_obj_set_style_bg_opa(body, LV_OPA_TRANSP, 0);
    lv_obj_set_style_border_width(body, 1, 0);
    lv_obj_set_style_border_color(body, DIM, 0);

    state->top_battery_fill = lv_obj_create(body);
    strip_obj(state->top_battery_fill);
    lv_obj_set_size(state->top_battery_fill, 12, 5);
    lv_obj_set_pos(state->top_battery_fill, 2, 2);
    lv_obj_set_style_radius(state->top_battery_fill, 1, 0);
    lv_obj_set_style_bg_color(state->top_battery_fill, DIM, 0);
    lv_obj_set_style_bg_opa(state->top_battery_fill, LV_OPA_COVER, 0);

    lv_obj_t *cap = lv_obj_create(icon);
    strip_obj(cap);
    lv_obj_set_size(cap, 3, 5);
    lv_obj_set_pos(cap, 20, 3);
    lv_obj_set_style_radius(cap, 1, 0);
    lv_obj_set_style_bg_color(cap, DIM, 0);
    lv_obj_set_style_bg_opa(cap, LV_OPA_COVER, 0);
    return icon;
}

static lv_obj_t *make_activity_dot(lv_obj_t *parent) {
    lv_obj_t *dot = lv_obj_create(parent);
    strip_obj(dot);
    lv_obj_set_size(dot, ACTIVITY_DOT_SIZE, ACTIVITY_DOT_SIZE);
    lv_obj_set_style_radius(dot, LV_RADIUS_CIRCLE, 0);
    lv_obj_set_style_bg_color(dot, CODEX_BLUE, 0);
    lv_obj_set_style_bg_opa(dot, LV_OPA_COVER, 0);
    lv_obj_add_flag(dot, LV_OBJ_FLAG_HIDDEN);
    return dot;
}

static lv_color_t battery_fill_color(int pct) {
    if (pct <= 20) return BATTERY_RED;
    if (pct <= 50) return BATTERY_YELLOW;
    return BATTERY_GREEN;
}

/* ------------------------------------------------------------------ */
/* Data -> view model (kept in codex_data.c)                          */
/* ------------------------------------------------------------------ */

/* ------------------------------------------------------------------ */
/* Update                                                             */
/* ------------------------------------------------------------------ */

static void set_token_usage_mode(struct codex_theme_state *state, bool enabled) {
    if (state->token_usage_mode == enabled) return;
    state->token_usage_mode = enabled;

    if (enabled) {
        lv_obj_add_flag(state->h5_content, LV_OBJ_FLAG_HIDDEN);
        lv_obj_clear_flag(state->token_content, LV_OBJ_FLAG_HIDDEN);
        lv_label_set_text(state->top_title, "Token\u7528\u91cf");
    } else {
        lv_obj_clear_flag(state->h5_content, LV_OBJ_FLAG_HIDDEN);
        lv_obj_add_flag(state->token_content, LV_OBJ_FLAG_HIDDEN);
        lv_label_set_text(state->top_title, "\u5269\u4f59\u7528\u91cf");
    }
    lv_obj_align(state->top_title, LV_ALIGN_TOP_MID, 0, TOP_TITLE_Y);
}

static void update_activity(struct codex_theme_state *state, int running_count) {
    int count = running_count < 0 ? 0 : running_count;
    if (count > ACTIVITY_MAX_DOTS) count = ACTIVITY_MAX_DOTS;

    int total_w = count > 0 ? count * ACTIVITY_DOT_SIZE + (count - 1) * ACTIVITY_DOT_GAP : 0;
    int start_x = (CODEX_PANEL_W - total_w) / 2;

    for (int i = 0; i < ACTIVITY_MAX_DOTS; i++) {
        if (i < count) {
            lv_obj_set_pos(state->activity_dots[i], start_x + i * (ACTIVITY_DOT_SIZE + ACTIVITY_DOT_GAP),
                          ACTIVITY_DOT_Y);
            lv_obj_clear_flag(state->activity_dots[i], LV_OBJ_FLAG_HIDDEN);
        } else {
            lv_obj_add_flag(state->activity_dots[i], LV_OBJ_FLAG_HIDDEN);
        }
    }
    state->activity_visible_count = count;
}

static void update_usage(struct codex_theme_state *state, const codex_view_model_t *vm) {
    set_token_usage_mode(state, vm->token_usage_mode);
    lv_label_set_text(state->h5_pct, vm->h5_percent_text);
    lv_label_set_text(state->h5_reset, vm->h5_reset_text);
    lv_label_set_text(state->token_today_value, vm->today_tokens_text);
    lv_label_set_text(state->token_7d_value, vm->last_7d_tokens_text);
    lv_label_set_text(state->d7_pct, vm->d7_percent_text);
    lv_label_set_text(state->d7_reset, vm->d7_reset_text);
}

static void update_battery(struct codex_theme_state *state, int pct, bool charging) {
    if (pct < 0) {
        lv_label_set_text(state->top_battery, charging ? "USB" : "--%");
        lv_obj_set_width(state->top_battery_fill, charging ? 12 : 2);
        lv_obj_set_style_bg_color(state->top_battery_fill, charging ? BATTERY_GREEN : DIM, 0);
        return;
    }
    char buf[8];
    snprintf(buf, sizeof(buf), "%d%%", pct);
    lv_label_set_text(state->top_battery, buf);
    int width = 2 + (pct * 10 + 50) / 100;
    if (width < 2) width = 2;
    if (width > 12) width = 12;
    lv_obj_set_width(state->top_battery_fill, width);
    lv_obj_set_style_bg_color(state->top_battery_fill, battery_fill_color(pct), 0);
}

/* ------------------------------------------------------------------ */
/* Theme switching                                                     */
/* ------------------------------------------------------------------ */

static const uint32_t theme_backgrounds[] = {0x0f1115, 0x071a24, 0x170e22, 0x101411};
static const uint32_t theme_accents[] = {0x18a8ff, 0x45d6ff, 0xd981ff, 0xffbf18};

static void apply_theme(void) {
    lv_color_t background = lv_color_hex(theme_backgrounds[g_theme]);
    lv_color_t accent = lv_color_hex(theme_accents[g_theme]);
    if (g_state.root) {
        lv_obj_set_style_bg_color(g_state.root, background, 0);
    }
    if (g_state.top_title) {
        lv_obj_set_style_text_color(g_state.top_title, accent, 0);
    }
}

/* ------------------------------------------------------------------ */
/* Public API                                                          */
/* ------------------------------------------------------------------ */

static codex_usage_t g_usage;
static codex_activity_t g_activity;
static bool g_demo_applied = false;
static int g_battery = -1;
static bool g_charging = false;

void codex_theme_init(void) {
    memset(&g_state, 0, sizeof(g_state));

    g_state.root = lv_obj_create(lv_scr_act());
    strip_obj(g_state.root);
    lv_obj_set_size(g_state.root, CODEX_PANEL_W, CODEX_PANEL_H);
    lv_obj_set_pos(g_state.root, 0, 0);
    lv_obj_set_style_bg_color(g_state.root, BG, 0);
    lv_obj_set_style_bg_opa(g_state.root, LV_OPA_COVER, 0);

    lv_obj_t *top_logo = make_label(g_state.root, "Codex", &lv_font_montserrat_24, CODEX_BLUE);
    lv_obj_align(top_logo, LV_ALIGN_TOP_LEFT, 14, 8);

    g_state.top_title = make_label(g_state.root, "\u5269\u4f59\u7528\u91cf", &lv_font_montserrat_24, TEXT);
    lv_obj_align(g_state.top_title, LV_ALIGN_TOP_MID, 0, TOP_TITLE_Y);

    lv_obj_t *battery_icon = make_battery_icon(&g_state);
    lv_obj_align(battery_icon, LV_ALIGN_TOP_RIGHT, -12, 12);
    g_state.top_battery = make_label(g_state.root, "--%", &lv_font_montserrat_16, DIM);
    lv_obj_align(g_state.top_battery, LV_ALIGN_TOP_RIGHT, -44, 12);

    lv_obj_t *panel_h5 = make_panel(&g_state, 46);
    g_state.h5_content = make_panel_content(panel_h5);
    lv_obj_t *label = make_label(g_state.h5_content, "5h \u5269\u4f59:", &lv_font_montserrat_16, DIM);
    lv_obj_align(label, LV_ALIGN_TOP_LEFT, 0, 0);
    g_state.h5_pct = make_label(g_state.h5_content, "--%", &lv_font_montserrat_24, TEXT);
    lv_obj_align(g_state.h5_pct, LV_ALIGN_BOTTOM_LEFT, 0, 0);
    g_state.h5_reset = make_label(g_state.h5_content, "-- \u540e\u91cd\u7f6e", &lv_font_montserrat_16, DIM);
    lv_obj_align(g_state.h5_reset, LV_ALIGN_BOTTOM_RIGHT, 0, 0);

    g_state.token_content = make_panel_content(panel_h5);
    label = make_label(g_state.token_content, "\u4eca\u65e5\u7528\u91cf", &lv_font_montserrat_16, DIM);
    lv_obj_align(label, LV_ALIGN_TOP_LEFT, 0, 0);
    g_state.token_today_value = make_label(g_state.token_content, "--", &lv_font_montserrat_24, TEXT);
    lv_obj_align(g_state.token_today_value, LV_ALIGN_BOTTOM_LEFT, 0, 0);
    label = make_label(g_state.token_content, "\u8fd17\u5929", &lv_font_montserrat_16, DIM);
    lv_obj_align(label, LV_ALIGN_TOP_RIGHT, 0, 0);
    g_state.token_7d_value = make_label(g_state.token_content, "--", &lv_font_montserrat_24, TEXT);
    lv_obj_align(g_state.token_7d_value, LV_ALIGN_BOTTOM_RIGHT, 0, 0);
    lv_obj_add_flag(g_state.token_content, LV_OBJ_FLAG_HIDDEN);

    lv_obj_t *panel_d7 = make_panel(&g_state, 150);
    lv_obj_t *content_d7 = make_panel_content(panel_d7);
    g_state.d7_heading = make_label(content_d7, "7d \u5269\u4f59:", &lv_font_montserrat_16, DIM);
    lv_obj_align(g_state.d7_heading, LV_ALIGN_TOP_LEFT, 0, 0);
    g_state.d7_pct = make_label(content_d7, "--%", &lv_font_montserrat_24, TEXT);
    lv_obj_align(g_state.d7_pct, LV_ALIGN_BOTTOM_LEFT, 0, 0);
    g_state.d7_reset = make_label(content_d7, "-- \u540e\u91cd\u7f6e", &lv_font_montserrat_16, DIM);
    lv_obj_align(g_state.d7_reset, LV_ALIGN_BOTTOM_RIGHT, 0, 0);

    for (int i = 0; i < ACTIVITY_MAX_DOTS; i++) {
        g_state.activity_dots[i] = make_activity_dot(g_state.root);
    }


    apply_theme();
}

void codex_theme_update(const codex_view_model_t *vm) {
    if (vm) {
        update_usage(&g_state, vm);
        update_activity(&g_state, vm->running_count);
        update_battery(&g_state, g_battery, g_charging);
    }
}

void codex_theme_tick(void) {
    /* Activity colour animation would go here (LVGL 9.3 animator). */
}

int codex_theme_count(void) { return THEME_COUNT; }

void codex_theme_set_theme(int index) {
    if (index < 0 || index >= THEME_COUNT) return;
    g_theme = index;
    apply_theme();
}
