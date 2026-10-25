#ifndef HORNET_H
#define HORNET_H

#include "ti_compat.h"
#include "game.h"

#define HORNET_WIDTH   16
#define HORNET_HEIGHT  24
#define HORNET_MAX_HP  24
#define HORNET_STAGGER_HITS 7

typedef enum {
    HORNET_STATE_INTRO,
    HORNET_STATE_IDLE,
    HORNET_STATE_LUNGE,
    HORNET_STATE_NEEDLE_THROW,
    HORNET_STATE_GOSSAMER_STORM,
    HORNET_STATE_AERIAL_DIVE,
    HORNET_STATE_STAGGER,
    HORNET_STATE_DEFEATED
} hornet_state_t;

typedef struct {
    int32_t x_fp, y_fp;
    int32_t vx_fp, vy_fp;
    bool facing_right;
    bool on_ground;

    int hp;
    int stagger_counter;
    hornet_state_t state;
    int timer;
    int action_timer;
    int hurt_timer;
    int frame;

    /* Données de projection d'aiguille */
    int needle_x, needle_y;
    int needle_vx;
    int needle_dist;
    bool needle_returning;

    /* Tempête de fils (Gossamer Storm) */
    int storm_radius;

    /* Déclencheur du combat */
    bool fight_started;
} hornet_boss_t;

extern hornet_boss_t hornet;

void init_hornet_boss(void);
void update_hornet_boss(void);
void draw_hornet_boss(void);

#endif /* HORNET_H */
