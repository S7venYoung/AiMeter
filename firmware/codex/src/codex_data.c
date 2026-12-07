#include "codex_data.h"

#include <stdio.h>

static void format_percent(char *out, size_t size, int value) {
    if (value < 0) {
        strlcpy(out, "--%", size);
        return;
    }
    snprintf(out, size, "%d%%", value);
}

static void format_h5_reset(char *out, size_t size, int32_t sec) {
    if (sec < 0) {
        strlcpy(out, "-- \xe5\x90\x8e\xe9\x87\x8d\xe7\xbd\xae", size);
        return;
    }
    long minutes = (sec + 59) / 60;
    snprintf(out, size, "%02ld:%02ld \xe5\x90\x8e\xe9\x87\x8d\xe7\xbd\xae",
             minutes / 60, minutes % 60);
}

static void format_d7_reset(char *out, size_t size, int32_t sec) {
    if (sec < 0) {
        strlcpy(out, "-- \xe5\x90\x8e\xe9\x87\x8d\xe7\xbd\xae", size);
        return;
    }
    long days = (sec + 24 * 60 * 60 - 1) / (24 * 60 * 60);
    snprintf(out, size, "%ldd \xe5\x90\x8e\xe9\x87\x8d\xe7\xbd\xae", days);
}

static void format_compact_tokens(char *out, size_t size, bool valid, uint64_t tokens,
                                  bool two_decimal_large) {
    static const char *const units[] = {"", "K", "M", "B", "T", "P", "E"};
    if (!valid) {
        strlcpy(out, "--", size);
        return;
    }
    uint64_t scale = 1;
    unsigned unit = 0;
    while (tokens / scale >= 1000 && unit < 6) {
        scale *= 1000;
        unit++;
    }
    for (;;) {
        unsigned precision = unit == 0 ? 1 : (two_decimal_large && unit >= 3 ? 100
                                                      : (tokens / scale >= 100 ? 1 : 10));
        uint64_t step = scale / precision;
        uint64_t rounded = tokens / step;
        if (step > 1 && tokens % step >= step / 2) {
            rounded++;
        }
        if (rounded >= 1000 * precision && unit < 6) {
            scale *= 1000;
            unit++;
            continue;
        }
        if (precision == 10 && rounded >= 1000) {
            precision = 1;
            rounded = tokens / scale + (tokens % scale >= scale / 2);
        }
        if (precision == 100) {
            snprintf(out, size, "%llu.%02llu%s", (unsigned long long)(rounded / 100),
                     (unsigned long long)(rounded % 100), units[unit]);
        } else if (precision == 10 && rounded % 10 != 0) {
            snprintf(out, size, "%llu.%llu%s", (unsigned long long)(rounded / 10),
                     (unsigned long long)(rounded % 10), units[unit]);
        } else {
            snprintf(out, size, "%llu%s", (unsigned long long)(rounded / precision),
                     units[unit]);
        }
        return;
    }
}

void codex_build_view_model(codex_view_model_t *vm, const codex_usage_t *usage,
                            const codex_activity_t *activity, int battery_percent,
                            bool charging, uint32_t now_ms) {
    memset(vm, 0, sizeof(*vm));
    vm->state = CODEX_STATE_WAITING;
    vm->usage_valid = usage->valid;
    if (!usage->valid || strcmp(usage->status, "waiting") == 0) {
        vm->state = CODEX_STATE_WAITING;
    } else if (strcmp(usage->status, "stale") == 0) {
        vm->state = CODEX_STATE_STALE;
    } else if (strcmp(usage->status, "ok") == 0) {
        vm->state = CODEX_STATE_READY;
    } else {
        vm->state = CODEX_STATE_ERROR;
    }
    vm->h5_remaining = usage->h5_remaining < 0 ? -1 : (usage->h5_remaining > 100 ? 100 : usage->h5_remaining);
    vm->d7_remaining = usage->d7_remaining < 0 ? -1 : (usage->d7_remaining > 100 ? 100 : usage->d7_remaining);
    vm->token_usage_mode = vm->h5_remaining < 0 && vm->d7_remaining >= 0;
    vm->h5_reset_sec = usage->h5_reset_sec;
    vm->d7_reset_sec = usage->d7_reset_sec;
    vm->has_today_tokens = usage->has_today_tokens;
    vm->today_tokens = usage->today_tokens;
    vm->has_last_7d_tokens = usage->has_last_7d_tokens;
    vm->last_7d_tokens = usage->last_7d_tokens;
    vm->running_count = activity->valid && activity->running_count > 0 ? activity->running_count : 0;

    format_percent(vm->h5_percent_text, sizeof(vm->h5_percent_text), vm->h5_remaining);
    format_percent(vm->d7_percent_text, sizeof(vm->d7_percent_text), vm->d7_remaining);
    format_h5_reset(vm->h5_reset_text, sizeof(vm->h5_reset_text), vm->h5_reset_sec);
    format_d7_reset(vm->d7_reset_text, sizeof(vm->d7_reset_text), vm->d7_reset_sec);
    format_compact_tokens(vm->today_tokens_text, sizeof(vm->today_tokens_text), vm->has_today_tokens,
                          vm->today_tokens, false);
    format_compact_tokens(vm->last_7d_tokens_text, sizeof(vm->last_7d_tokens_text),
                          vm->has_last_7d_tokens, vm->last_7d_tokens, true);
    (void)charging;
    (void)now_ms;
}

void codex_apply_demo(codex_usage_t *usage, codex_activity_t *activity) {
    static bool initialized = false;
    if (!initialized) {
        long now = 1783070000; /* fixed demo epoch */
        usage->valid = true;
        usage->h5_remaining = 72;
        usage->d7_remaining = 84;
        usage->h5_reset_sec = 73 * 60;
        usage->d7_reset_sec = 3 * 24 * 60 * 60;
        usage->has_today_tokens = false;
        usage->today_tokens = 0;
        usage->has_last_7d_tokens = false;
        usage->last_7d_tokens = 0;
        strlcpy(usage->status, "ok", sizeof(usage->status));
        activity->valid = true;
        activity->running_count = 2;
        initialized = true;
    }
}
