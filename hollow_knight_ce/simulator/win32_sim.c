#ifndef __TICE__
#define _WIN32_WINNT 0x0600
#include <windows.h>
#include <stdint.h>
#include <stdbool.h>
#include <stdio.h>
#include <string.h>
#include "../src/ti_compat.h"

static HWND g_hwnd = NULL;
static HDC g_hdc_mem = NULL;
static HBITMAP g_hbm_mem = NULL;
static uint32_t *g_pixels_32 = NULL;

static uint8_t draw_buffer[GFX_LCD_WIDTH * GFX_LCD_HEIGHT];
static uint8_t disp_buffer[GFX_LCD_WIDTH * GFX_LCD_HEIGHT];
static RGBQUAD win_palette[256];
static uint8_t current_color = 1;
static uint8_t text_fg = 2;
static uint8_t text_scale_x = 1;
static uint8_t text_scale_y = 1;
static uint8_t trans_color = 0;

uint8_t kb_Data[8];

/* Police Bitmap 5x7 ASCII simplifiée pour affichage universel */
static const uint8_t font_5x7[][5] = {
    [' '] = {0x00, 0x00, 0x00, 0x00, 0x00},
    ['!'] = {0x00, 0x00, 0x5F, 0x00, 0x00},
    ['"'] = {0x00, 0x07, 0x00, 0x07, 0x00},
    ['#'] = {0x14, 0x7F, 0x14, 0x7F, 0x14},
    ['$'] = {0x24, 0x2A, 0x7F, 0x2A, 0x12},
    ['%'] = {0x23, 0x13, 0x08, 0x64, 0x62},
    ['&'] = {0x36, 0x49, 0x55, 0x22, 0x50},
    ['\'']= {0x00, 0x05, 0x03, 0x00, 0x00},
    ['('] = {0x00, 0x1C, 0x22, 0x41, 0x00},
    [')'] = {0x00, 0x41, 0x22, 0x1C, 0x00},
    ['*'] = {0x08, 0x2A, 0x1C, 0x2A, 0x08},
    ['+'] = {0x08, 0x08, 0x3E, 0x08, 0x08},
    [','] = {0x00, 0x50, 0x30, 0x00, 0x00},
    ['-'] = {0x08, 0x08, 0x08, 0x08, 0x08},
    ['.'] = {0x00, 0x60, 0x60, 0x00, 0x00},
    ['/'] = {0x20, 0x10, 0x08, 0x04, 0x02},
    ['0'] = {0x3E, 0x51, 0x49, 0x45, 0x3E},
    ['1'] = {0x00, 0x42, 0x7F, 0x40, 0x00},
    ['2'] = {0x42, 0x61, 0x51, 0x49, 0x46},
    ['3'] = {0x21, 0x41, 0x45, 0x4B, 0x31},
    ['4'] = {0x18, 0x14, 0x12, 0x7F, 0x10},
    ['5'] = {0x27, 0x45, 0x45, 0x45, 0x39},
    ['6'] = {0x3C, 0x4A, 0x49, 0x49, 0x30},
    ['7'] = {0x01, 0x71, 0x09, 0x05, 0x03},
    ['8'] = {0x36, 0x49, 0x49, 0x49, 0x36},
    ['9'] = {0x06, 0x49, 0x49, 0x29, 0x1E},
    [':'] = {0x00, 0x36, 0x36, 0x00, 0x00},
    [';'] = {0x00, 0x56, 0x36, 0x00, 0x00},
    ['<'] = {0x08, 0x14, 0x22, 0x41, 0x00},
    ['='] = {0x14, 0x14, 0x14, 0x14, 0x14},
    ['>'] = {0x00, 0x41, 0x22, 0x14, 0x08},
    ['?'] = {0x02, 0x01, 0x51, 0x09, 0x06},
    ['@'] = {0x32, 0x49, 0x79, 0x41, 0x3E},
    ['A'] = {0x7E, 0x11, 0x11, 0x11, 0x7E},
    ['B'] = {0x7F, 0x49, 0x49, 0x49, 0x36},
    ['C'] = {0x3E, 0x41, 0x41, 0x41, 0x22},
    ['D'] = {0x7F, 0x41, 0x41, 0x22, 0x1C},
    ['E'] = {0x7F, 0x49, 0x49, 0x49, 0x41},
    ['F'] = {0x7F, 0x09, 0x09, 0x09, 0x01},
    ['G'] = {0x3E, 0x41, 0x49, 0x49, 0x7A},
    ['H'] = {0x7F, 0x08, 0x08, 0x08, 0x7F},
    ['I'] = {0x00, 0x41, 0x7F, 0x41, 0x00},
    ['J'] = {0x20, 0x40, 0x41, 0x3F, 0x01},
    ['K'] = {0x7F, 0x08, 0x14, 0x22, 0x41},
    ['L'] = {0x7F, 0x40, 0x40, 0x40, 0x40},
    ['M'] = {0x7F, 0x02, 0x0C, 0x02, 0x7F},
    ['N'] = {0x7F, 0x04, 0x08, 0x10, 0x7F},
    ['O'] = {0x3E, 0x41, 0x41, 0x41, 0x3E},
    ['P'] = {0x7F, 0x09, 0x09, 0x09, 0x06},
    ['Q'] = {0x3E, 0x41, 0x51, 0x21, 0x5E},
    ['R'] = {0x7F, 0x09, 0x19, 0x29, 0x46},
    ['S'] = {0x46, 0x49, 0x49, 0x49, 0x31},
    ['T'] = {0x01, 0x01, 0x7F, 0x01, 0x01},
    ['U'] = {0x3F, 0x40, 0x40, 0x40, 0x3F},
    ['V'] = {0x1F, 0x20, 0x40, 0x20, 0x1F},
    ['W'] = {0x7F, 0x20, 0x18, 0x20, 0x7F},
    ['X'] = {0x63, 0x14, 0x08, 0x14, 0x63},
    ['Y'] = {0x07, 0x08, 0x70, 0x08, 0x07},
    ['Z'] = {0x61, 0x51, 0x49, 0x45, 0x43},
    ['['] = {0x00, 0x7F, 0x41, 0x41, 0x00},
    ['\\']= {0x02, 0x04, 0x08, 0x10, 0x20},
    [']'] = {0x00, 0x41, 0x41, 0x7F, 0x00},
    ['_'] = {0x40, 0x40, 0x40, 0x40, 0x40},
    ['a'] = {0x20, 0x54, 0x54, 0x54, 0x78},
    ['b'] = {0x7F, 0x48, 0x44, 0x44, 0x38},
    ['c'] = {0x38, 0x44, 0x44, 0x44, 0x20},
    ['d'] = {0x38, 0x44, 0x44, 0x48, 0x7F},
    ['e'] = {0x38, 0x54, 0x54, 0x54, 0x18},
    ['f'] = {0x08, 0x7E, 0x09, 0x01, 0x02},
    ['g'] = {0x0C, 0x52, 0x52, 0x52, 0x3E},
    ['h'] = {0x7F, 0x08, 0x04, 0x04, 0x78},
    ['i'] = {0x00, 0x44, 0x7D, 0x40, 0x00},
    ['j'] = {0x20, 0x40, 0x44, 0x3D, 0x00},
    ['k'] = {0x7F, 0x10, 0x28, 0x44, 0x00},
    ['l'] = {0x00, 0x41, 0x7F, 0x40, 0x00},
    ['m'] = {0x7C, 0x04, 0x18, 0x04, 0x78},
    ['n'] = {0x7C, 0x08, 0x04, 0x04, 0x78},
    ['o'] = {0x38, 0x44, 0x44, 0x44, 0x38},
    ['p'] = {0x7C, 0x14, 0x14, 0x14, 0x08},
    ['q'] = {0x08, 0x14, 0x14, 0x18, 0x7C},
    ['r'] = {0x7C, 0x08, 0x04, 0x04, 0x08},
    ['s'] = {0x48, 0x54, 0x54, 0x54, 0x20},
    ['t'] = {0x04, 0x3F, 0x44, 0x40, 0x20},
    ['u'] = {0x3C, 0x40, 0x40, 0x20, 0x7C},
    ['v'] = {0x1C, 0x20, 0x40, 0x20, 0x1C},
    ['w'] = {0x3C, 0x40, 0x30, 0x40, 0x3C},
    ['x'] = {0x44, 0x28, 0x10, 0x28, 0x44},
    ['y'] = {0x0C, 0x50, 0x50, 0x50, 0x3C},
    ['z'] = {0x44, 0x64, 0x54, 0x4C, 0x44}
};

static LRESULT CALLBACK WndProc(HWND hwnd, UINT msg, WPARAM wParam, LPARAM lParam) {
    if (msg == WM_CLOSE || msg == WM_DESTROY) {
        PostQuitMessage(0);
        exit(0);
    }
    return DefWindowProc(hwnd, msg, wParam, lParam);
}

void gfx_Begin(void) {
    WNDCLASS wc = {0};
    wc.lpfnWndProc = WndProc;
    wc.hInstance = GetModuleHandle(NULL);
    wc.lpszClassName = "HK_CE_SIM";
    wc.hCursor = LoadCursor(NULL, IDC_ARROW);
    RegisterClass(&wc);

    /* Fenêtre mise à l'échelle x3 : 960x720 px */
    int scale = 3;
    RECT r = {0, 0, GFX_LCD_WIDTH * scale, GFX_LCD_HEIGHT * scale};
    AdjustWindowRect(&r, WS_OVERLAPPEDWINDOW, FALSE);

    g_hwnd = CreateWindow("HK_CE_SIM", "Hollow Knight - TI-83 Premium CE (Simulateur PC)",
                          WS_OVERLAPPED | WS_CAPTION | WS_SYSMENU | WS_MINIMIZEBOX | WS_VISIBLE,
                          CW_USEDEFAULT, CW_USEDEFAULT,
                          r.right - r.left, r.bottom - r.top,
                          NULL, NULL, GetModuleHandle(NULL), NULL);

    BITMAPINFO bmi = {0};
    bmi.bmiHeader.biSize = sizeof(BITMAPINFOHEADER);
    bmi.bmiHeader.biWidth = GFX_LCD_WIDTH;
    bmi.bmiHeader.biHeight = -GFX_LCD_HEIGHT; // Top-down
    bmi.bmiHeader.biPlanes = 1;
    bmi.bmiHeader.biBitCount = 32;
    bmi.bmiHeader.biCompression = BI_RGB;

    HDC hdc_win = GetDC(g_hwnd);
    g_hdc_mem = CreateCompatibleDC(hdc_win);
    g_hbm_mem = CreateDIBSection(hdc_win, &bmi, DIB_RGB_COLORS, (void**)&g_pixels_32, NULL, 0);
    SelectObject(g_hdc_mem, g_hbm_mem);
    ReleaseDC(g_hwnd, hdc_win);

    memset(draw_buffer, 0, sizeof(draw_buffer));
    memset(disp_buffer, 0, sizeof(disp_buffer));
}

void gfx_End(void) {
    if (g_hdc_mem) DeleteDC(g_hdc_mem);
    if (g_hbm_mem) DeleteObject(g_hbm_mem);
    if (g_hwnd) DestroyWindow(g_hwnd);
}

void gfx_SetDrawBuffer(void) {}

void gfx_SwapDraw(void) {
    MSG msg;
    while (PeekMessage(&msg, NULL, 0, 0, PM_REMOVE)) {
        TranslateMessage(&msg);
        DispatchMessage(&msg);
    }

    /* Conversion de l'écran 8-bit indexé en 32-bit RGB */
    for (int i = 0; i < GFX_LCD_WIDTH * GFX_LCD_HEIGHT; i++) {
        uint8_t idx = draw_buffer[i];
        RGBQUAD q = win_palette[idx];
        g_pixels_32[i] = (q.rgbRed << 16) | (q.rgbGreen << 8) | q.rgbBlue;
    }

    /* Affichage avec mise à l'échelle vers la fenêtre */
    HDC hdc_win = GetDC(g_hwnd);
    RECT cr;
    GetClientRect(g_hwnd, &cr);
    StretchBlt(hdc_win, 0, 0, cr.right, cr.bottom,
               g_hdc_mem, 0, 0, GFX_LCD_WIDTH, GFX_LCD_HEIGHT,
               SRCCOPY);
    ReleaseDC(g_hwnd, hdc_win);
}

void gfx_FillScreen(uint8_t index) {
    memset(draw_buffer, index, sizeof(draw_buffer));
}

void gfx_SetColor(uint8_t index) {
    current_color = index;
}

void gfx_SetPalette(const uint16_t *pal, unsigned int size, unsigned int offset) {
    unsigned int count = size / sizeof(uint16_t);
    for (unsigned int i = 0; i < count && (i + offset) < 256; i++) {
        uint16_t c = pal[i];
        uint8_t r = (c >> 10) & 31;
        uint8_t g = (c >> 5) & 31;
        uint8_t b = c & 31;
        win_palette[i + offset].rgbRed = (r * 255) / 31;
        win_palette[i + offset].rgbGreen = (g * 255) / 31;
        win_palette[i + offset].rgbBlue = (b * 255) / 31;
    }
}

void gfx_SetTransparentColor(uint8_t index) {
    trans_color = index;
}

void gfx_FillRectangle(int x, int y, int w, int h) {
    for (int cy = y; cy < y + h; cy++) {
        if (cy < 0 || cy >= GFX_LCD_HEIGHT) continue;
        for (int cx = x; cx < x + w; cx++) {
            if (cx < 0 || cx >= GFX_LCD_WIDTH) continue;
            draw_buffer[cy * GFX_LCD_WIDTH + cx] = current_color;
        }
    }
}

void gfx_Rectangle(int x, int y, int w, int h) {
    for (int cx = x; cx < x + w; cx++) {
        if (y >= 0 && y < GFX_LCD_HEIGHT && cx >= 0 && cx < GFX_LCD_WIDTH) draw_buffer[y * GFX_LCD_WIDTH + cx] = current_color;
        if (y + h - 1 >= 0 && y + h - 1 < GFX_LCD_HEIGHT && cx >= 0 && cx < GFX_LCD_WIDTH) draw_buffer[(y + h - 1) * GFX_LCD_WIDTH + cx] = current_color;
    }
    for (int cy = y; cy < y + h; cy++) {
        if (x >= 0 && x < GFX_LCD_WIDTH && cy >= 0 && cy < GFX_LCD_HEIGHT) draw_buffer[cy * GFX_LCD_WIDTH + x] = current_color;
        if (x + w - 1 >= 0 && x + w - 1 < GFX_LCD_WIDTH && cy >= 0 && cy < GFX_LCD_HEIGHT) draw_buffer[cy * GFX_LCD_WIDTH + (x + w - 1)] = current_color;
    }
}

void gfx_Line(int x0, int y0, int x1, int y1) {
    int dx = abs(x1 - x0), sx = x0 < x1 ? 1 : -1;
    int dy = -abs(y1 - y0), sy = y0 < y1 ? 1 : -1;
    int err = dx + dy, e2;
    while (1) {
        if (x0 >= 0 && x0 < GFX_LCD_WIDTH && y0 >= 0 && y0 < GFX_LCD_HEIGHT) {
            draw_buffer[y0 * GFX_LCD_WIDTH + x0] = current_color;
        }
        if (x0 == x1 && y0 == y1) break;
        e2 = 2 * err;
        if (e2 >= dy) { err += dy; x0 += sx; }
        if (e2 <= dx) { err += dx; y0 += sy; }
    }
}

void gfx_Circle(int xc, int yc, uint8_t r) {
    int x = 0, y = r;
    int d = 3 - 2 * r;
    while (y >= x) {
        int pts[8][2] = {
            {xc+x, yc+y}, {xc-x, yc+y}, {xc+x, yc-y}, {xc-x, yc-y},
            {xc+y, yc+x}, {xc-y, yc+x}, {xc+y, yc-x}, {xc-y, yc-x}
        };
        for (int i = 0; i < 8; i++) {
            int px = pts[i][0], py = pts[i][1];
            if (px >= 0 && px < GFX_LCD_WIDTH && py >= 0 && py < GFX_LCD_HEIGHT) {
                draw_buffer[py * GFX_LCD_WIDTH + px] = current_color;
            }
        }
        x++;
        if (d > 0) { y--; d = d + 4 * (x - y) + 10; }
        else d = d + 4 * x + 6;
    }
}

void gfx_FillCircle(int xc, int yc, uint8_t r) {
    for (int y = -r; y <= r; y++) {
        for (int x = -r; x <= r; x++) {
            if (x * x + y * y <= r * r) {
                int px = xc + x;
                int py = yc + y;
                if (px >= 0 && px < GFX_LCD_WIDTH && py >= 0 && py < GFX_LCD_HEIGHT) {
                    draw_buffer[py * GFX_LCD_WIDTH + px] = current_color;
                }
            }
        }
    }
}

void gfx_SetTextFGColor(uint8_t index) {
    text_fg = index;
}

void gfx_SetTextScale(uint8_t w, uint8_t h) {
    text_scale_x = w ? w : 1;
    text_scale_y = h ? h : 1;
}

void gfx_PrintStringXY(const char *string, int x, int y) {
    int cur_x = x;
    for (size_t i = 0; string[i] != '\0'; i++) {
        unsigned char c = (unsigned char)string[i];
        if (c > 127) c = '?';
        const uint8_t *glyph = font_5x7[c];
        for (int col = 0; col < 5; col++) {
            uint8_t bits = glyph[col];
            for (int row = 0; row < 7; row++) {
                if (bits & (1 << row)) {
                    for (int sy = 0; sy < text_scale_y; sy++) {
                        for (int sx = 0; sx < text_scale_x; sx++) {
                            int px = cur_x + col * text_scale_x + sx;
                            int py = y + row * text_scale_y + sy;
                            if (px >= 0 && px < GFX_LCD_WIDTH && py >= 0 && py < GFX_LCD_HEIGHT) {
                                draw_buffer[py * GFX_LCD_WIDTH + px] = text_fg;
                            }
                        }
                    }
                }
            }
        }
        cur_x += 6 * text_scale_x;
    }
}

void sim_kb_scan(void) {
    memset(kb_Data, 0, sizeof(kb_Data));

    /* Flèches de direction */
    if (GetAsyncKeyState(VK_LEFT) & 0x8000)  kb_Data[kb_group_7] |= kb_Left;
    if (GetAsyncKeyState(VK_RIGHT) & 0x8000) kb_Data[kb_group_7] |= kb_Right;
    if (GetAsyncKeyState(VK_UP) & 0x8000)    kb_Data[kb_group_7] |= kb_Up;
    if (GetAsyncKeyState(VK_DOWN) & 0x8000)  kb_Data[kb_group_7] |= kb_Down;

    /* Touches TI mappées sur le clavier PC :
       [2nd]  (Saut)       : Espace ou 'Z'
       [Alpha](Aiguillon)  : 'X'
       [Mode] (Dash)       : 'C' ou Shift
       [Enter](Focus Soin) : Entrée ou 'A'
       [Clear](Quitter)    : Echap
    */
    if ((GetAsyncKeyState(VK_SPACE) & 0x8000) || (GetAsyncKeyState('Z') & 0x8000)) {
        kb_Data[kb_group_1] |= kb_2nd;
    }
    if (GetAsyncKeyState('X') & 0x8000) {
        kb_Data[kb_group_2] |= kb_Alpha;
    }
    if ((GetAsyncKeyState('C') & 0x8000) || (GetAsyncKeyState(VK_SHIFT) & 0x8000)) {
        kb_Data[kb_group_1] |= kb_Mode;
    }
    if ((GetAsyncKeyState(VK_RETURN) & 0x8000) || (GetAsyncKeyState('A') & 0x8000)) {
        kb_Data[kb_group_6] |= kb_Enter;
    }
    if (GetAsyncKeyState(VK_ESCAPE) & 0x8000) {
        kb_Data[kb_group_1] |= kb_Clear;
    }
}

void delay_ms(uint32_t ms) {
    Sleep(ms);
}

#endif /* !__TICE__ */
