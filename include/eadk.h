#ifndef EADK_CE_H
#define EADK_CE_H

#include <stdint.h>
#include <stdbool.h>
#include <stddef.h>

#ifdef __cplusplus
extern "C" {
#endif

typedef struct {
    uint16_t x;
    uint16_t y;
} eadk_point_t;

typedef struct {
    uint16_t x;
    uint16_t y;
    uint16_t width;
    uint16_t height;
} eadk_rect_t;

typedef uint16_t eadk_color_t;

/* Keys enumerated to match NumWorks EADK constants */
enum {
    eadk_key_left = 0,
    eadk_key_up = 1,
    eadk_key_down = 2,
    eadk_key_right = 3,
    eadk_key_ok = 4,
    eadk_key_back = 5,
    eadk_key_home = 6,
    eadk_key_on_off = 7,
    eadk_key_shift = 12,
    eadk_key_alpha = 13,
    eadk_key_xnt = 14,
    eadk_key_var = 15,
    eadk_key_toolbox = 16,
    eadk_key_backspace = 17,
    eadk_key_exp = 18,
    eadk_key_ln = 19,
    eadk_key_log = 20,
    eadk_key_i = 21,
    eadk_key_comma = 22,
    eadk_key_power = 23,
    eadk_key_sine = 24,
    eadk_key_cosine = 25,
    eadk_key_tangent = 26,
    eadk_key_pi = 27,
    eadk_key_sqrt = 28,
    eadk_key_square = 29,
    eadk_key_seven = 30,
    eadk_key_eight = 31,
    eadk_key_nine = 32,
    eadk_key_parenthesis_open = 33,
    eadk_key_parenthesis_close = 34,
    eadk_key_four = 36,
    eadk_key_five = 37,
    eadk_key_six = 38,
    eadk_key_multiplication = 39,
    eadk_key_division = 40,
    eadk_key_one = 42,
    eadk_key_two = 43,
    eadk_key_three = 44,
    eadk_key_plus = 45,
    eadk_key_minus = 46,
    eadk_key_zero = 48,
    eadk_key_dot = 49,
    eadk_key_ee = 50,
    eadk_key_ans = 51,
    eadk_key_exe = 52
};

typedef uint64_t eadk_keyboard_state_t;

static inline bool eadk_keyboard_key_down(eadk_keyboard_state_t state, uint8_t key) {
    return (state & ((uint64_t)1 << key)) != 0;
}

uint64_t eadk_keyboard_scan(void);
uint32_t eadk_timing_millis(void);
void eadk_timing_msleep(uint32_t ms);
void eadk_display_push_rect(eadk_rect_t rect, const uint16_t *pixels);
void eadk_display_push_rect_uniform(eadk_rect_t rect, uint16_t color);
void eadk_display_pull_rect(eadk_rect_t rect, uint16_t *pixels);
void eadk_display_draw_string(const char *text, eadk_point_t point, bool large_font, uint16_t text_color, uint16_t background_color);
int eadk_event_get(int32_t *timeout);
void eadk_display_wait_for_vblank(void);
uint32_t eadk_random(void);

/* App hooks */
void np_ce_init(void);
void np_ce_cleanup(void);

#ifdef __cplusplus
}
#endif

#endif /* EADK_CE_H */
