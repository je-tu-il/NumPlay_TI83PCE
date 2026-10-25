#ifndef TI_COMPAT_H
#define TI_COMPAT_H

#include <stdint.h>
#include <stdbool.h>
#include <stddef.h>
#include <string.h>

#ifdef __TICE__
/* Compilation cible pour TI-83 Premium CE / TI-84 Plus CE */
#include <tice.h>
#include <graphx.h>
#include <keypadc.h>
#include <sys/util.h>

#define CE_TARGET 1
#define delay_ms(ms) msleep(ms)

#else
/* Compilation Cible PC (Simulateur Win32 / Linux) */
#define CE_TARGET 0

#define GFX_LCD_WIDTH  320
#define GFX_LCD_HEIGHT 240

#define gfx_buffer ((uint8_t*)0)

typedef struct {
    uint8_t width;
    uint8_t height;
    uint8_t data[];
} gfx_sprite_t;

/* Couleurs et fonctions GraphX simulées */
void gfx_Begin(void);
void gfx_End(void);
void gfx_SetDrawBuffer(void);
void gfx_SwapDraw(void);
void gfx_BlitBuffer(void);
void gfx_FillScreen(uint8_t index);
void gfx_SetColor(uint8_t index);
void gfx_FillRectangle(int x, int y, int w, int h);
void gfx_Rectangle(int x, int y, int w, int h);
void gfx_Line(int x0, int y0, int x1, int y1);
void gfx_Circle(int x, int y, uint8_t r);
void gfx_FillCircle(int x, int y, uint8_t r);
void gfx_SetPalette(const uint16_t *pal, unsigned int size, unsigned int offset);
void gfx_TransparentSprite(const gfx_sprite_t *sprite, int x, int y);
void gfx_SetTransparentColor(uint8_t index);
void gfx_PrintStringXY(const char *string, int x, int y);
void gfx_SetTextFGColor(uint8_t index);
void gfx_SetTextBGColor(uint8_t index);
void gfx_SetTextTransparentColor(uint8_t index);
void gfx_SetTextScale(uint8_t w, uint8_t h);

/* Mapping touches KeypadC */
typedef uint8_t kb_key_t;
extern uint8_t kb_Data[8];

#define kb_Scan() sim_kb_scan()
void sim_kb_scan(void);

/* Masques de touches compatibles TI */
#define kb_group_7 7
#define kb_Down    (1 << 0)
#define kb_Left    (1 << 1)
#define kb_Right   (1 << 2)
#define kb_Up      (1 << 3)

#define kb_group_1 1
#define kb_2nd     (1 << 5)
#define kb_Mode    (1 << 6)
#define kb_Clear   (1 << 7)

#define kb_group_2 2
#define kb_Alpha   (1 << 7)

#define kb_group_6 6
#define kb_Enter   (1 << 0)

void delay_ms(uint32_t ms);

#endif /* __TICE__ */

#endif /* TI_COMPAT_H */
