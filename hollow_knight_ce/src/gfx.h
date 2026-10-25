#ifndef GFX_H
#define GFX_H

#include "ti_compat.h"
#include "game.h"

void init_graphics(void);
void render_hud(int masks, int max_masks, int soul, int max_soul, bool has_dash);
void draw_tile(uint8_t tile_type, int x, int y, uint8_t anim_frame);

/* Sprites et formes du joueur */
void draw_knight(int x, int y, bool facing_right, int state, int anim_frame, bool hurt_flash);
void draw_slash(int x, int y, int direction, int frame);

/* Sprites des ennemis */
void draw_crawlid(int x, int y, bool facing_right, int anim_frame);
void draw_vengefly(int x, int y, bool facing_right, int anim_frame);
void draw_mosscreep(int x, int y, int anim_frame);

/* Sprites de Hornet */
void draw_hornet(int x, int y, bool facing_right, int action_state, int frame, bool hurt_flash);
void draw_hornet_needle(int x, int y, int target_x, int target_y, bool returning);
void draw_thread_sphere(int x, int y, int radius, int frame);

#endif /* GFX_H */
