#include "eadk.h"
#include "np.h"
#include "np_text.h"
#include "font8x8.h"
#include <tice.h>

const np_xfont_t np_xfont = {0, 0, 0, 0, 0, 0};
#include <keypadc.h>
#include <sys/lcd.h>
#include <sys/timers.h>
#include <fileioc.h>
#include <string.h>
#include <stdlib.h>

/* Arena for launcher & games */
#define CE_ARENA_SIZE 16384
uint8_t np_arena[CE_ARENA_SIZE];
const uint32_t np_arena_size = CE_ARENA_SIZE;
static uint32_t s_arena_offset = 0;

void *np_alloc(uint32_t size) {
    size = (size + 3) & ~3;
    if (s_arena_offset + size > CE_ARENA_SIZE) return NULL;
    void *ptr = &np_arena[s_arena_offset];
    s_arena_offset += size;
    return ptr;
}

void np_alloc_reset(void) {
    s_arena_offset = 0;
}

uint32_t np_arena_room(void) {
    return CE_ARENA_SIZE - s_arena_offset;
}

/* Timer & Timing */
static bool s_timer_initialized = false;

static void init_timer(void) {
    if (!s_timer_initialized) {
        timer_Control &= ~(0x7 << 0); // timer 1
        timer_Set(1, 0);
        timer_Enable(1, TIMER_32K, TIMER_NOINT, TIMER_UP);
        s_timer_initialized = true;
    }
}

uint32_t eadk_timing_millis(void) {
    init_timer();
    uint32_t ticks = timer_Get(1);
    return (uint32_t)(((uint64_t)ticks * 125) >> 12);
}

void eadk_timing_msleep(uint32_t ms) {
    msleep(ms);
}

void eadk_display_wait_for_vblank(void) {
    /* Non-blocking on TI-84 Plus CE (LCD streams continuously via DMA) */
}

/* 16bpp direct VRAM push */
void eadk_display_push_rect(eadk_rect_t rect, const uint16_t *pixels) {
    if (!pixels) return;
    if (rect.x >= 320 || rect.y >= 240) return;
    
    uint16_t w = rect.width;
    uint16_t h = rect.height;
    if (rect.x + w > 320) w = 320 - rect.x;
    if (rect.y + h > 240) h = 240 - rect.y;
    
    volatile uint16_t *vram = (volatile uint16_t*)0xD40000;
    if (rect.x == 0 && w == 320 && rect.width == 320) {
        memcpy((void*)&vram[rect.y * 320], pixels, (size_t)320 * h * sizeof(uint16_t));
    } else {
        for (uint16_t r = 0; r < h; r++) {
            memcpy((void*)&vram[(rect.y + r) * 320 + rect.x], 
                   &pixels[r * rect.width], 
                   w * sizeof(uint16_t));
        }
    }
}

void eadk_display_push_rect_uniform(eadk_rect_t rect, uint16_t color) {
    if (rect.x >= 320 || rect.y >= 240) return;
    uint16_t w = rect.width, h = rect.height;
    if (rect.x + w > 320) w = 320 - rect.x;
    if (rect.y + h > 240) h = 240 - rect.y;
    volatile uint16_t *vram = (volatile uint16_t*)0xD40000;
    for (uint16_t r = 0; r < h; r++) {
        volatile uint16_t *line = &vram[(rect.y + r) * 320 + rect.x];
        for (uint16_t c = 0; c < w; c++) line[c] = color;
    }
}

void eadk_display_pull_rect(eadk_rect_t rect, uint16_t *pixels) {
    if (!pixels || rect.x >= 320 || rect.y >= 240) return;
    uint16_t w = rect.width, h = rect.height;
    if (rect.x + w > 320) w = 320 - rect.x;
    if (rect.y + h > 240) h = 240 - rect.y;
    volatile uint16_t *vram = (volatile uint16_t*)0xD40000;
    for (uint16_t r = 0; r < h; r++) {
        memcpy(&pixels[r * rect.width], (const void*)&vram[(rect.y + r) * 320 + rect.x], w * sizeof(uint16_t));
    }
}

int eadk_event_get(int32_t *timeout_ms) {
    uint32_t start = eadk_timing_millis();
    int32_t limit = timeout_ms ? *timeout_ms : -1;
    static uint64_t prev_k = 0;
    static uint32_t repeat_at = 0;
    
    for (;;) {
        uint64_t k = eadk_keyboard_scan();
        uint64_t hit = k & ~prev_k;
        uint32_t now = eadk_timing_millis();
        
        if (hit) {
            repeat_at = now + 240;
        } else if (k && (int32_t)(now - repeat_at) >= 0) {
            hit = k;
            repeat_at = now + 80;
        }
        prev_k = k;
        
        if (hit) {
            for (int i = 0; i < 64; i++) {
                if (hit & ((uint64_t)1 << i)) {
                    if (timeout_ms && limit > 0) {
                        int32_t elapsed = (int32_t)(now - start);
                        *timeout_ms = limit > elapsed ? limit - elapsed : 0;
                    }
                    return i;
                }
            }
        }
        
        if (limit >= 0) {
            int32_t elapsed = (int32_t)(now - start);
            if (elapsed >= limit) {
                if (timeout_ms) *timeout_ms = 0;
                return -1;
            }
        }
        msleep(4);
    }
}

uint32_t eadk_random(void) {
    return (uint32_t)rand() ^ ((uint32_t)rand() << 16);
}

/* Keyboard scanner */
uint64_t eadk_keyboard_scan(void) {
    kb_Scan();
    uint64_t s = 0;
    
    /* Arrows */
    if (kb_Data[7] & kb_Left)  s |= ((uint64_t)1 << eadk_key_left);
    if (kb_Data[7] & kb_Right) s |= ((uint64_t)1 << eadk_key_right);
    if (kb_Data[7] & kb_Up)    s |= ((uint64_t)1 << eadk_key_up);
    if (kb_Data[7] & kb_Down)  s |= ((uint64_t)1 << eadk_key_down);
    
    /* Enter / 2nd = OK / EXE */
    if ((kb_Data[6] & kb_Enter) || (kb_Data[1] & kb_2nd)) {
        s |= ((uint64_t)1 << eadk_key_ok);
        s |= ((uint64_t)1 << eadk_key_exe);
    }
    
    /* Clear / Mode = Back / Home */
    if (kb_Data[1] & kb_Mode)  s |= ((uint64_t)1 << eadk_key_back);
    if (kb_Data[6] & kb_Clear) {
        s |= ((uint64_t)1 << eadk_key_back);
        s |= ((uint64_t)1 << eadk_key_home);
    }
    if (kb_Data[1] & kb_Del)   s |= ((uint64_t)1 << eadk_key_backspace);
    
    /* Numbers (also act as direction shortcuts) */
    if (kb_Data[3] & kb_1) s |= ((uint64_t)1 << eadk_key_one);
    if (kb_Data[4] & kb_2) {
        s |= ((uint64_t)1 << eadk_key_two);
        s |= ((uint64_t)1 << eadk_key_down);
    }
    if (kb_Data[5] & kb_3) s |= ((uint64_t)1 << eadk_key_three);
    if (kb_Data[3] & kb_4) {
        s |= ((uint64_t)1 << eadk_key_four);
        s |= ((uint64_t)1 << eadk_key_left);
    }
    if (kb_Data[4] & kb_5) {
        s |= ((uint64_t)1 << eadk_key_five);
        s |= ((uint64_t)1 << eadk_key_ok);
    }
    if (kb_Data[5] & kb_6) {
        s |= ((uint64_t)1 << eadk_key_six);
        s |= ((uint64_t)1 << eadk_key_right);
    }
    if (kb_Data[3] & kb_7) s |= ((uint64_t)1 << eadk_key_seven);
    if (kb_Data[4] & kb_8) {
        s |= ((uint64_t)1 << eadk_key_eight);
        s |= ((uint64_t)1 << eadk_key_up);
    }
    if (kb_Data[5] & kb_9) s |= ((uint64_t)1 << eadk_key_nine);
    if (kb_Data[4] & kb_0) s |= ((uint64_t)1 << eadk_key_zero);
    
    /* Operators */
    if (kb_Data[6] & kb_Add)  s |= ((uint64_t)1 << eadk_key_plus);
    if (kb_Data[6] & kb_Sub)  s |= ((uint64_t)1 << eadk_key_minus);
    if (kb_Data[6] & kb_Mul)  s |= ((uint64_t)1 << eadk_key_multiplication);
    if (kb_Data[6] & kb_Div)  s |= ((uint64_t)1 << eadk_key_division);
    if (kb_Data[2] & kb_Alpha) s |= ((uint64_t)1 << eadk_key_alpha);
    if (kb_Data[1] & kb_Vars)  s |= ((uint64_t)1 << eadk_key_var);
    if (kb_Data[2] & kb_Math)  s |= ((uint64_t)1 << eadk_key_toolbox);
    
    return s;
}

/* File storage on TI-OS AppVars */
static uint8_t s_file_buf[1024];

static void make_ti_name(char *dst, const char *src) {
    int j = 0;
    for (int i = 0; src[i] && j < 8; i++) {
        char c = src[i];
        if (c >= 'a' && c <= 'z') c = c - 'a' + 'A';
        if ((c >= 'A' && c <= 'Z') || (c >= '0' && c <= '9')) {
            dst[j++] = c;
        }
    }
    dst[j] = '\0';
}

const uint8_t *np_file_read(const char *name, uint32_t *len) {
    char ti_name[9] = {0};
    make_ti_name(ti_name, name);
    ti_var_t f = ti_Open(ti_name, "r");
    if (!f) {
        if (len) *len = 0;
        return NULL;
    }
    uint16_t sz = ti_GetSize(f);
    if (sz > sizeof(s_file_buf)) sz = sizeof(s_file_buf);
    ti_Read(s_file_buf, sz, 1, f);
    ti_Close(f);
    if (len) *len = sz;
    return s_file_buf;
}

bool np_file_write(const char *name, const void *data, uint32_t len) {
    char ti_name[9] = {0};
    make_ti_name(ti_name, name);
    ti_var_t f = ti_Open(ti_name, "w");
    if (!f) return false;
    ti_Write(data, len, 1, f);
    ti_SetArchiveStatus(true, f);
    ti_Close(f);
    return true;
}

/* Also provide ef_read and ef_write aliases */
const uint8_t *ef_read(const char *name, uint32_t *len) { return np_file_read(name, len); }
bool ef_write(const char *name, const void *data, uint32_t len) { return np_file_write(name, data, len); }

void np_push(int x, int y, int w, int h, const color_t *px) {
    eadk_display_push_rect((eadk_rect_t){(uint16_t)x, (uint16_t)y, (uint16_t)w, (uint16_t)h}, px);
}

void np_ce_init(void) {
    init_timer();
    srand(eadk_timing_millis());
    // Clear screen black in 16bpp
    memset((void*)0xD40000, 0, 320 * 240 * 2);
}

void eadk_display_draw_string(const char *text, eadk_point_t point, bool large_font, uint16_t text_color, uint16_t background_color) {
    if (!text) return;
    int scale = large_font ? 2 : 1;
    int px = point.x;
    int py = point.y;
    volatile uint16_t *vram = (volatile uint16_t*)0xD40000;
    
    for (int i = 0; text[i]; i++) {
        uint8_t ch = (uint8_t)text[i];
        if (ch > 127) ch = '?';
        const uint8_t *bitmap = font8x8_basic[ch];
        
        for (int r = 0; r < 8; r++) {
            uint8_t row = bitmap[r];
            for (int c = 0; c < 8; c++) {
                bool on = (row >> c) & 1;
                uint16_t col = on ? text_color : background_color;
                if (!on && background_color == text_color) continue;
                
                for (int dy = 0; dy < scale; dy++) {
                    int y = py + r * scale + dy;
                    if (y < 0 || y >= 240) continue;
                    for (int dx = 0; dx < scale; dx++) {
                        int x = px + c * scale + dx;
                        if (x < 0 || x >= 320) continue;
                        vram[y * 320 + x] = col;
                    }
                }
            }
        }
        px += 8 * scale;
    }
}

void np_ce_cleanup(void) {
    // Nothing needed on exit; TI-OS redraws home screen
}
