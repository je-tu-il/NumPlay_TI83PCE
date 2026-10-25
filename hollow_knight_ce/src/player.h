#ifndef PLAYER_H
#define PLAYER_H

#include "ti_compat.h"
#include "game.h"

#define PLAYER_WIDTH   12
#define PLAYER_HEIGHT  16

#define MAX_MASKS      5
#define MAX_SOUL       99
#define SOUL_PER_HIT   11
#define SOUL_HEAL_COST 33
#define SOUL_SPELL_COST 33

typedef struct {
    int32_t x_fp;
    int32_t y_fp;
    int32_t vx_fp;
    int32_t vy_fp;
    bool facing_right;
    bool on_ground;

    /* Capacités & Sorts */
    int masks;
    int soul;
    bool has_dash;
    bool has_spell;

    /* Physique exacte Team Cherry */
    int jump_steps;
    int jumped_steps;
    bool is_jumping;
    int recoil_steps;
    int recoil_dir; // -1 ou 1

    /* Actions & Timers */
    int attack_timer;
    int attack_dir; // 0=right, 1=left, 2=up, 3=down
    int attack_cooldown;
    int dash_timer;
    int dash_cooldown;
    int invuln_timer;
    int focus_timer;
    bool is_focusing;

    /* Checkpoint de respawn */
    int safe_x;
    int safe_y;

    /* Animation */
    int anim_frame;
    int state; // 0=idle, 1=run, 2=jump/fall, 3=hurt, 4=focus
} player_t;

extern player_t player;

void init_player(int spawn_x, int spawn_y);
void update_player(void);
void draw_player(void);
void hurt_player(int damage, int knockback_dir);
void trigger_pogo(void);
void trigger_nail_recoil(int dir);

#endif /* PLAYER_H */
