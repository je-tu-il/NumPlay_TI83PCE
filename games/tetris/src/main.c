#include <eadk.h>
#include <string.h>
#include <stdlib.h>
#include <stdbool.h>
#include "np.h"
#include "gfx.h"
#include "np_text.h"

#define BOARD_W 10
#define BOARD_H 20
#define BLOCK_SIZE 12
#define BOARD_X 100
#define BOARD_Y 0

/* Standard colors in RGB565 */
#define COLOR_BG      RGB(18, 20, 24)
#define COLOR_PANEL   RGB(28, 32, 40)
#define COLOR_GRID    RGB(35, 40, 50)
#define COLOR_TEXT    RGB(220, 225, 235)
#define COLOR_ACCENT  RGB(80, 140, 230)
#define COLOR_GHOST   RGB(50, 55, 65)

static const color_t PIECE_COLORS[8] = {
    0,
    RGB(0, 220, 220),   /* I - Cyan */
    RGB(30, 80, 240),   /* J - Blue */
    RGB(240, 140, 20),  /* L - Orange */
    RGB(240, 220, 20),  /* O - Yellow */
    RGB(40, 220, 60),   /* S - Green */
    RGB(160, 40, 220),  /* T - Purple */
    RGB(230, 40, 40)    /* Z - Red */
};

static void fast_itoa(char *o, int v) {
    if (v == 0) { *o++ = '0'; *o = '\0'; return; }
    char t[10]; int n = 0;
    while (v > 0) { t[n++] = (char)('0' + (v % 10)); v /= 10; }
    while (n > 0) *o++ = t[--n];
    *o = '\0';
}
static const uint16_t TETROMINOES[7][4] = {
    {0x0F00, 0x2222, 0x00F0, 0x4444}, /* I */
    {0x8E00, 0x6440, 0x0E20, 0x44C0}, /* J */
    {0x2E00, 0x4460, 0x0E80, 0xC440}, /* L */
    {0xCC00, 0xCC00, 0xCC00, 0xCC00}, /* O */
    {0x6C00, 0x4620, 0x06C0, 0x8C40}, /* S */
    {0x4E00, 0x4640, 0x0E40, 0x4C40}, /* T */
    {0xC600, 0x2640, 0x0C60, 0x4C80}  /* Z */
};

/* SRS Kick offsets */
static const int8_t KICKS_NORMAL[4][5][2] = {
    {{0,0}, {-1,0}, {-1, 1}, {0,-2}, {-1,-2}}, /* 0->1 */
    {{0,0}, { 1,0}, { 1,-1}, {0, 2}, { 1, 2}}, /* 1->2 */
    {{0,0}, { 1,0}, { 1, 1}, {0,-2}, { 1,-2}}, /* 2->3 */
    {{0,0}, {-1,0}, {-1,-1}, {0, 2}, {-1, 2}}  /* 3->0 */
};

static const int8_t KICKS_I[4][5][2] = {
    {{0,0}, {-2,0}, { 1,0}, {-2,-1}, { 1, 2}},
    {{0,0}, {-1,0}, { 2,0}, {-1, 2}, { 2,-1}},
    {{0,0}, { 2,0}, {-1,0}, { 2, 1}, {-1,-2}},
    {{0,0}, { 1,0}, {-2,0}, { 1,-2}, {-2, 1}}
};

typedef struct {
    uint8_t board[BOARD_H][BOARD_W];
    int cur_x, cur_y, cur_rot, cur_piece;
    int hold_piece;
    bool hold_locked;
    int bag[14], bag_idx;
    uint32_t score, high_score;
    int level, lines;
    bool game_over;
} GameState;

static GameState g;
#define strip_buffer gfx_buf

static void fill_bag(int *b) {
    int p[7] = {1, 2, 3, 4, 5, 6, 7};
    for (int i = 6; i > 0; i--) {
        int j = (int)(eadk_random() % (uint32_t)(i + 1));
        int tmp = p[i]; p[i] = p[j]; p[j] = tmp;
    }
    for (int i = 0; i < 7; i++) b[i] = p[i];
}

static int next_piece_from_bag(void) {
    if (g.bag_idx >= 7) {
        memcpy(&g.bag[0], &g.bag[7], 7 * sizeof(int));
        fill_bag(&g.bag[7]);
        g.bag_idx -= 7;
    }
    return g.bag[g.bag_idx++];
}

static bool check_collision(int px, int py, int piece, int rot) {
    uint16_t shape = TETROMINOES[piece - 1][rot & 3];
    for (int r = 0; r < 4; r++) {
        for (int c = 0; c < 4; c++) {
            if (shape & (1 << (15 - (r * 4 + c)))) {
                int bx = px + c;
                int by = py + r;
                if (bx < 0 || bx >= BOARD_W || by >= BOARD_H) return true;
                if (by >= 0 && g.board[by][bx]) return true;
            }
        }
    }
    return false;
}

static void spawn_piece(void) {
    g.cur_piece = next_piece_from_bag();
    g.cur_rot = 0;
    g.cur_x = 3;
    g.cur_y = 0;
    g.hold_locked = false;
    if (check_collision(g.cur_x, g.cur_y, g.cur_piece, g.cur_rot)) {
        g.game_over = true;
    }
}

static void lock_piece(void) {
    uint16_t shape = TETROMINOES[g.cur_piece - 1][g.cur_rot & 3];
    for (int r = 0; r < 4; r++) {
        for (int c = 0; c < 4; c++) {
            if (shape & (1 << (15 - (r * 4 + c)))) {
                int bx = g.cur_x + c;
                int by = g.cur_y + r;
                if (by >= 0 && by < BOARD_H && bx >= 0 && bx < BOARD_W) {
                    g.board[by][bx] = (uint8_t)g.cur_piece;
                }
            }
        }
    }
    
    /* Line clear */
    int lines_cleared = 0;
    for (int r = BOARD_H - 1; r >= 0; r--) {
        bool full = true;
        for (int c = 0; c < BOARD_W; c++) {
            if (!g.board[r][c]) { full = false; break; }
        }
        if (full) {
            lines_cleared++;
            for (int k = r; k > 0; k--) {
                memcpy(g.board[k], g.board[k - 1], BOARD_W);
            }
            memset(g.board[0], 0, BOARD_W);
            r++; /* check same row index again */
        }
    }
    
    if (lines_cleared > 0) {
        static const int pts[5] = {0, 100, 300, 500, 800};
        g.score += pts[lines_cleared] * (g.level + 1);
        g.lines += lines_cleared;
        g.level = g.lines / 10;
        if (g.score > g.high_score) g.high_score = g.score;
    }
    
    spawn_piece();
}

static int get_ghost_y(void) {
    int gy = g.cur_y;
    while (!check_collision(g.cur_x, gy + 1, g.cur_piece, g.cur_rot)) gy++;
    return gy;
}

static void try_rotate(int dir) {
    int old_rot = g.cur_rot;
    int new_rot = (g.cur_rot + dir + 4) % 4;
    int p = g.cur_piece;
    
    for (int k = 0; k < 5; k++) {
        int dx = (p == 1) ? KICKS_I[old_rot][k][0] : KICKS_NORMAL[old_rot][k][0];
        int dy = (p == 1) ? KICKS_I[old_rot][k][1] : KICKS_NORMAL[old_rot][k][1];
        if (dir < 0) { dx = -dx; dy = -dy; }
        if (!check_collision(g.cur_x + dx, g.cur_y - dy, p, new_rot)) {
            g.cur_x += dx;
            g.cur_y -= dy;
            g.cur_rot = new_rot;
            return;
        }
    }
}

static void try_hold(void) {
    if (g.hold_locked) return;
    int cur = g.cur_piece;
    if (g.hold_piece == 0) {
        g.hold_piece = cur;
        spawn_piece();
    } else {
        int tmp = g.hold_piece;
        g.hold_piece = cur;
        g.cur_piece = tmp;
        g.cur_rot = 0;
        g.cur_x = 3;
        g.cur_y = 0;
    }
    g.hold_locked = true;
}

static void init_game(void) {
    memset(&g, 0, sizeof(g));
    fill_bag(&g.bag[0]);
    fill_bag(&g.bag[7]);
    g.bag_idx = 0;
    
    uint32_t len = 0;
    const uint8_t *sav = np_file_read("tetris.sav", &len);
    if (sav && len >= sizeof(uint32_t)) {
        memcpy(&g.high_score, sav, sizeof(uint32_t));
    }
    spawn_piece();
}

static void save_game(void) {
    np_file_write("tetris.sav", &g.high_score, sizeof(uint32_t));
}

static void draw_block(int x, int y, color_t c, bool ghost) {
    if (ghost) {
        gfx_rrect_outline(x, y, BLOCK_SIZE, BLOCK_SIZE, 2, 1, c, 180);
    } else {
        gfx_rrect(x + 1, y + 1, BLOCK_SIZE - 2, BLOCK_SIZE - 2, 2, c, 256);
        gfx_rrect_outline(x, y, BLOCK_SIZE, BLOCK_SIZE, 2, 1, gfx_mix(c, 0xFFFF, 8), 256);
    }
}

static void draw_mini_piece(int piece, int cx, int cy) {
    if (piece < 1 || piece > 7) return;
    uint16_t shape = TETROMINOES[piece - 1][0];
    color_t c = PIECE_COLORS[piece];
    for (int r = 0; r < 4; r++) {
        for (int col = 0; col < 4; col++) {
            if (shape & (1 << (15 - (r * 4 + col)))) {
                gfx_rrect(cx + col * 8, cy + r * 8, 7, 7, 1, c, 256);
            }
        }
    }
}

static void scene(void *ctx) {
    (void)ctx;
    /* Background */
    gfx_fill(0, gfx_y0, SCREEN_W, gfx_y1 - gfx_y0, COLOR_BG);
    
    /* Playfield border & background */
    gfx_fill(BOARD_X, BOARD_Y, BOARD_W * BLOCK_SIZE, BOARD_H * BLOCK_SIZE, COLOR_PANEL);
    gfx_rrect_outline(BOARD_X - 2, BOARD_Y, BOARD_W * BLOCK_SIZE + 4, BOARD_H * BLOCK_SIZE, 0, 2, COLOR_GRID, 256);
    
    /* Board blocks */
    for (int r = 0; r < BOARD_H; r++) {
        int py = BOARD_Y + r * BLOCK_SIZE;
        if (py + BLOCK_SIZE < gfx_y0 || py >= gfx_y1) continue;
        for (int c = 0; c < BOARD_W; c++) {
            int px = BOARD_X + c * BLOCK_SIZE;
            if (g.board[r][c]) {
                draw_block(px, py, PIECE_COLORS[g.board[r][c]], false);
            }
        }
    }
    
    /* Ghost piece */
    if (!g.game_over && g.cur_piece) {
        int gy = get_ghost_y();
        uint16_t shape = TETROMINOES[g.cur_piece - 1][g.cur_rot & 3];
        for (int r = 0; r < 4; r++) {
            int py = BOARD_Y + (gy + r) * BLOCK_SIZE;
            if (py + BLOCK_SIZE < gfx_y0 || py >= gfx_y1) continue;
            for (int c = 0; c < 4; c++) {
                if (shape & (1 << (15 - (r * 4 + c)))) {
                    draw_block(BOARD_X + (g.cur_x + c) * BLOCK_SIZE, py, COLOR_GHOST, true);
                }
            }
        }
        
        /* Active piece */
        for (int r = 0; r < 4; r++) {
            int py = BOARD_Y + (g.cur_y + r) * BLOCK_SIZE;
            if (py + BLOCK_SIZE < gfx_y0 || py >= gfx_y1) continue;
            for (int c = 0; c < 4; c++) {
                if (shape & (1 << (15 - (r * 4 + c)))) {
                    draw_block(BOARD_X + (g.cur_x + c) * BLOCK_SIZE, py, PIECE_COLORS[g.cur_piece], false);
                }
            }
        }
    }
    
    /* Left Panel: HOLD & STATS */
    gfx_text_center(&np_font_small, 50, 20, "HOLD", COLOR_ACCENT, 256);
    gfx_rrect_outline(25, 26, 50, 42, 4, 1, COLOR_GRID, 256);
    if (g.hold_piece) draw_mini_piece(g.hold_piece, 34, 32);
    
    char buf[16];
    gfx_text_center(&np_font_small, 50, 90, "SCORE", COLOR_TEXT, 180);
    fast_itoa(buf, (int)g.score);
    gfx_text_center(&np_font_body, 50, 110, buf, COLOR_TEXT, 256);
    
    gfx_text_center(&np_font_small, 50, 140, "LEVEL", COLOR_TEXT, 180);
    fast_itoa(buf, g.level);
    gfx_text_center(&np_font_body, 50, 160, buf, COLOR_ACCENT, 256);
    
    gfx_text_center(&np_font_small, 50, 190, "LINES", COLOR_TEXT, 180);
    fast_itoa(buf, g.lines);
    gfx_text_center(&np_font_body, 50, 210, buf, COLOR_TEXT, 256);
    
    /* Right Panel: NEXT & HIGH SCORE */
    gfx_text_center(&np_font_small, 270, 20, "NEXT", COLOR_ACCENT, 256);
    gfx_rrect_outline(245, 26, 50, 100, 4, 1, COLOR_GRID, 256);
    for (int i = 0; i < 3; i++) {
        int np = g.bag[g.bag_idx + i];
        draw_mini_piece(np, 254, 32 + i * 32);
    }
    
    gfx_text_center(&np_font_small, 270, 150, "BEST", COLOR_TEXT, 180);
    fast_itoa(buf, (int)g.high_score);
    gfx_text_center(&np_font_body, 270, 170, buf, COLOR_TEXT, 256);
    
    if (g.game_over) {
        gfx_fill(BOARD_X, 80, BOARD_W * BLOCK_SIZE, 80, RGB(0, 0, 0));
        gfx_rrect_outline(BOARD_X, 80, BOARD_W * BLOCK_SIZE, 80, 4, 2, RGB(220, 40, 40), 256);
        gfx_text_center(&np_font_title, 160, 115, "GAME OVER", RGB(240, 60, 60), 256);
        gfx_text_center(&np_font_small, 160, 140, "Press OK to replay", COLOR_TEXT, 256);
    }
}

int main(void) {
    np_ce_init();
    gfx_buf = strip_buffer;
    init_game();
    
    uint32_t last_drop = eadk_timing_millis();
    uint64_t prev_raw = 0;
    
    for (;;) {
        uint32_t now = eadk_timing_millis();
        uint64_t raw = eadk_keyboard_scan();
        uint64_t hit = raw & ~prev_raw;
        prev_raw = raw;
        
        if (raw & ((1ull << eadk_key_home) | (1ull << eadk_key_on_off))) break;
        
        if (g.game_over) {
            if (hit & ((1ull << eadk_key_ok) | (1ull << eadk_key_exe))) {
                init_game();
            }
        } else {
            /* Left / Right */
            if (hit & ((1ull << eadk_key_left) | (1ull << eadk_key_four))) {
                if (!check_collision(g.cur_x - 1, g.cur_y, g.cur_piece, g.cur_rot)) g.cur_x--;
            }
            if (hit & ((1ull << eadk_key_right) | (1ull << eadk_key_six))) {
                if (!check_collision(g.cur_x + 1, g.cur_y, g.cur_piece, g.cur_rot)) g.cur_x++;
            }
            
            /* Rotate */
            if (hit & ((1ull << eadk_key_ok) | (1ull << eadk_key_exe) | (1ull << eadk_key_five))) {
                try_rotate(1);
            }
            if (hit & ((1ull << eadk_key_toolbox) | (1ull << eadk_key_alpha))) {
                try_rotate(-1);
            }
            
            /* Hard drop */
            if (hit & ((1ull << eadk_key_up) | (1ull << eadk_key_eight))) {
                int gy = get_ghost_y();
                g.score += (uint32_t)(gy - g.cur_y) * 2;
                g.cur_y = gy;
                lock_piece();
                last_drop = now;
            }
            
            /* Soft drop */
            if (raw & ((1ull << eadk_key_down) | (1ull << eadk_key_two))) {
                if (!check_collision(g.cur_x, g.cur_y + 1, g.cur_piece, g.cur_rot)) {
                    g.cur_y++;
                    g.score += 1;
                }
            }
            
            /* Hold */
            if (hit & ((1ull << eadk_key_backspace) | (1ull << eadk_key_shift) | (1ull << eadk_key_var))) {
                try_hold();
            }
            
            /* Gravity tick */
            uint32_t drop_interval = 800 > g.level * 60 ? 800 - g.level * 60 : 80;
            if (now - last_drop >= drop_interval) {
                last_drop = now;
                if (!check_collision(g.cur_x, g.cur_y + 1, g.cur_piece, g.cur_rot)) {
                    g.cur_y++;
                } else {
                    lock_piece();
                }
            }
        }
        
        eadk_display_wait_for_vblank();
        gfx_render(scene, NULL, 0, SCREEN_H);
        
        uint32_t spent = eadk_timing_millis() - now;
        if (spent < 16) eadk_timing_msleep(16 - spent);
    }
    
    save_game();
    np_ce_cleanup();
    return 0;
}
