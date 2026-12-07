#pragma once

#include <stdbool.h>
#include <stdint.h>
#include <string.h>

/* Lightweight Codex usage data model for the Prospector dock.
 * Mirrors CodexMeter's UsageModel/ActivityModel but without ArduinoJson. */

typedef enum {
    CODEX_STATE_WAITING = 0,
    CODEX_STATE_READY,
    CODEX_STATE_STALE,
    CODEX_STATE_ERROR,
} codex_data_state_t;

typedef struct {
    bool valid;
    int h5_remaining;      /* 0-100, -1 unknown */
    int d7_remaining;      /* 0-100, -1 unknown */
    int32_t h5_reset_sec;  /* seconds until h5 window resets, -1 unknown */
    int32_t d7_reset_sec;
    bool has_today_tokens;
    uint64_t today_tokens;
    bool has_last_7d_tokens;
    uint64_t last_7d_tokens;
    char status[16];
} codex_usage_t;

typedef struct {
    bool valid;
    int running_count;     /* active Codex sessions */
} codex_activity_t;

typedef struct {
    codex_data_state_t state;
    bool usage_valid;
    bool token_usage_mode; /* show token dashboard instead of h5 */
    int h5_remaining;
    int d7_remaining;
    int32_t h5_reset_sec;
    int32_t d7_reset_sec;
    bool has_today_tokens;
    uint64_t today_tokens;
    bool has_last_7d_tokens;
    uint64_t last_7d_tokens;
    int running_count;
    char h5_percent_text[8];
    char d7_percent_text[8];
    char h5_reset_text[24];
    char d7_reset_text[24];
    char today_tokens_text[24];
    char last_7d_tokens_text[24];
} codex_view_model_t;

/* Build the display view model from raw usage/activity + battery. */
void codex_build_view_model(codex_view_model_t *vm, const codex_usage_t *usage,
                            const codex_activity_t *activity, int battery_percent,
                            bool charging, uint32_t now_ms);

/* Demo data used until a real data feed is wired in. */
void codex_apply_demo(codex_usage_t *usage, codex_activity_t *activity);
