#ifndef ENEMIES_H
#define ENEMIES_H

#include "ti_compat.h"
#include "game.h"

#define MAX_ENEMIES 8

typedef enum {
    ENEMY_NONE,
    ENEMY_CRAWLID,
    ENEMY_VENGEFLY,
    ENEMY_MOSSCREEP
} enemy_type_t;

typedef struct {
    enemy_type_t type;
    int32_t x_fp, y_fp;
    int32_t vx_fp, vy_fp;
    int width, height;
    int hp;
    int max_hp;
    bool active;
    bool facing_right;
    int anim_frame;
    int hurt_timer;
} enemy_t;

extern enemy_t enemies[MAX_ENEMIES];

void init_enemies_for_room(int room_id);
void update_enemies(void);
void draw_enemies(void);

#endif /* ENEMIES_H */
