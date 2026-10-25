#ifndef FALSE_KNIGHT_H
#define FALSE_KNIGHT_H

#include "ti_compat.h"
#include "game.h"

#define FK_WIDTH   24
#define FK_HEIGHT  32
#define FK_ARMOR_HITS 8
#define FK_MAGGOT_HITS 6

typedef enum {
    FK_STATE_INTRO,
    FK_STATE_IDLE,
    FK_STATE_SLAM,
    FK_STATE_JUMP_SLAM,
    FK_STATE_STAGGER,
    FK_STATE_RAGE,
    FK_STATE_DEFEATED
} fk_state_t;

typedef struct {
    int32_t x_fp, y_fp;
    int32_t vx_fp, vy_fp;
    bool facing_right;
    bool on_ground;

    fk_state_t state;
    int timer;
    int action_timer;
    int hurt_timer;
    int frame;

    int armor_hits;
    int maggot_hits;
    int total_staggers;

    bool fight_started;
} false_knight_t;

extern false_knight_t fk;

void init_false_knight(void);
void update_false_knight(void);
void draw_false_knight(void);

#endif /* FALSE_KNIGHT_H */
