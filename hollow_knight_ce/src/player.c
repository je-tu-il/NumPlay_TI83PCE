#include "player.h"
#include "map.h"
#include "gfx.h"

#define FP_SHIFT 8
#define TO_FP(val)   ((int32_t)(val) << FP_SHIFT)
#define FROM_FP(val) ((int32_t)(val) >> FP_SHIFT)

/* Constantes calibrées exactement sur HeroController (Team Cherry) */
#define FP_WALK_SPEED    420   /* 6.0f */
#define FP_RUN_SPEED     580   /* 8.3f */
#define FP_GRAVITY       55    /* 0.79f */
#define FP_MAX_FALL      1450  /* 20.0f */
#define FP_JUMP_IMPULSE -1180  /* 16.65f */
#define FP_POGO_BOUNCE  -1120  /* 12.0f */
#define FP_RECOIL_SPEED  260   /* 3.75f */
#define FP_DASH_SPEED    1400  /* 20.0f */

player_t player;
spell_proj_t spell_proj;

void init_player(int spawn_x, int spawn_y) {
    player.x_fp = TO_FP(spawn_x);
    player.y_fp = TO_FP(spawn_y);
    player.vx_fp = 0;
    player.vy_fp = 0;
    player.facing_right = true;
    player.on_ground = false;

    player.masks = MAX_MASKS;
    player.soul = 0;
    player.has_dash = false;   /* VRAI ORDRE : débloqué uniquement après Hornet ! */
    player.has_spell = false;  /* VRAI ORDRE : débloqué au Temple du Chaman ! */

    player.jump_steps = 0;
    player.jumped_steps = 0;
    player.is_jumping = false;
    player.recoil_steps = 0;
    player.recoil_dir = 0;

    player.attack_timer = 0;
    player.attack_dir = 0;
    player.attack_cooldown = 0;
    player.dash_timer = 0;
    player.dash_cooldown = 0;
    player.invuln_timer = 0;
    player.focus_timer = 0;
    player.is_focusing = false;

    player.safe_x = spawn_x;
    player.safe_y = spawn_y;
    player.anim_frame = 0;
    player.state = 0;

    spell_proj.active = false;
}

void trigger_pogo(void) {
    player.vy_fp = FP_POGO_BOUNCE;
    player.is_jumping = false;
    player.jump_steps = 0;
    player.dash_timer = 0;
    if (player.soul < MAX_SOUL) {
        player.soul += SOUL_PER_HIT;
        if (player.soul > MAX_SOUL) player.soul = MAX_SOUL;
    }
    int px = FROM_FP(player.x_fp) + PLAYER_WIDTH / 2;
    int py = FROM_FP(player.y_fp) + PLAYER_HEIGHT;
    for (int i = 0; i < 6; i++) {
        spawn_particle(px, py, (i - 3) * 2, -2 - (i % 2), 12, COLOR_WHITE);
    }
}

void trigger_nail_recoil(int dir) {
    player.recoil_steps = 8;
    player.recoil_dir = dir;
}

void hurt_player(int damage, int knockback_dir) {
    if (player.invuln_timer > 0) return;

    player.masks -= damage;
    player.invuln_timer = 45;
    player.is_focusing = false;
    player.focus_timer = 0;

    player.vy_fp = -550;
    player.vx_fp = knockback_dir * 550;

    int px = FROM_FP(player.x_fp) + PLAYER_WIDTH / 2;
    int py = FROM_FP(player.y_fp) + PLAYER_HEIGHT / 2;
    for (int i = 0; i < 8; i++) {
        spawn_particle(px, py, (i - 4) * 2, (i % 3) - 3, 16, COLOR_ORANGE_INFECTION);
    }

    if (player.masks <= 0) {
        current_state = STATE_GAME_OVER;
    }
}

void cast_vengeful_spirit(int px, int py, bool facing_right) {
    if (!player.has_spell || player.soul < SOUL_SPELL_COST || spell_proj.active) return;

    player.soul -= SOUL_SPELL_COST;
    spell_proj.active = true;
    spell_proj.x_fp = TO_FP(px + (facing_right ? 12 : -16));
    spell_proj.y_fp = TO_FP(py + 2);
    spell_proj.vx_fp = facing_right ? 1500 : -1500;
    spell_proj.life = 45;
    spell_proj.anim_frame = 0;

    /* Recul du sort sur le Chevalier */
    player.vx_fp = facing_right ? -400 : 400;

    for (int i = 0; i < 8; i++) {
        spawn_particle(px + 6, py + 8, (facing_right ? -1 : 1) * 3, (i % 3) - 1, 10, COLOR_WHITE);
    }
}

static void handle_screen_transitions(void) {
    int px = FROM_FP(player.x_fp);
    int py = FROM_FP(player.y_fp);

    /* Sortie par la droite */
    if (px > SCREEN_WIDTH - PLAYER_WIDTH) {
        if (current_room_id == ROOM_KINGS_PASS) {
            load_room(ROOM_DIRTMOUTH, 0);
            player.x_fp = TO_FP(16);
            player.y_fp = TO_FP(11 * TILE_SIZE);
        } else if (current_room_id == ROOM_DIRTMOUTH) {
            player.x_fp = TO_FP(SCREEN_WIDTH - PLAYER_WIDTH);
        } else if (current_room_id == ROOM_CROSSROADS_SHAFT) {
            load_room(ROOM_FALSE_KNIGHT, 0);
            player.x_fp = TO_FP(20);
            player.y_fp = TO_FP(10 * TILE_SIZE);
        } else if (current_room_id == ROOM_FALSE_KNIGHT) {
            load_room(ROOM_SHAMAN_TEMPLE, 0);
            player.x_fp = TO_FP(20);
            player.y_fp = TO_FP(10 * TILE_SIZE);
        } else if (current_room_id == ROOM_SHAMAN_TEMPLE) {
            load_room(ROOM_GREENPATH_LAKE, 0);
            player.x_fp = TO_FP(20);
            player.y_fp = TO_FP(10 * TILE_SIZE);
        } else if (current_room_id == ROOM_GREENPATH_LAKE) {
            load_room(ROOM_HORNET_ARENA, 0);
            player.x_fp = TO_FP(24);
            player.y_fp = TO_FP(10 * TILE_SIZE);
        }
    }
    /* Sortie par la gauche */
    else if (px < 0) {
        if (current_room_id == ROOM_DIRTMOUTH) {
            load_room(ROOM_KINGS_PASS, 1);
            player.x_fp = TO_FP(SCREEN_WIDTH - PLAYER_WIDTH - 16);
        } else if (current_room_id == ROOM_FALSE_KNIGHT) {
            load_room(ROOM_CROSSROADS_SHAFT, 1);
            player.x_fp = TO_FP(SCREEN_WIDTH - PLAYER_WIDTH - 20);
        } else if (current_room_id == ROOM_SHAMAN_TEMPLE) {
            load_room(ROOM_FALSE_KNIGHT, 1);
            player.x_fp = TO_FP(SCREEN_WIDTH - PLAYER_WIDTH - 20);
        } else if (current_room_id == ROOM_GREENPATH_LAKE) {
            load_room(ROOM_SHAMAN_TEMPLE, 1);
            player.x_fp = TO_FP(SCREEN_WIDTH - PLAYER_WIDTH - 20);
        } else {
            player.x_fp = TO_FP(0);
        }
    }
    /* Sortie par le bas (Chute dans le puits de Dirtmouth) */
    else if (py > SCREEN_HEIGHT - PLAYER_HEIGHT) {
        if (current_room_id == ROOM_DIRTMOUTH && px >= 16 * TILE_SIZE) {
            load_room(ROOM_CROSSROADS_SHAFT, 0);
            player.x_fp = TO_FP(17 * TILE_SIZE);
            player.y_fp = TO_FP(16);
        } else {
            hurt_player(1, 0);
            player.x_fp = TO_FP(player.safe_x);
            player.y_fp = TO_FP(player.safe_y);
            player.vx_fp = 0;
            player.vy_fp = 0;
        }
    }
}

void update_player(void) {
    kb_Scan();
    player.anim_frame++;

    if (player.invuln_timer > 0) player.invuln_timer--;
    if (player.dash_cooldown > 0) player.dash_cooldown--;
    if (player.attack_cooldown > 0) player.attack_cooldown--;

    /* Mise à jour du sort Esprit Vengeur */
    if (spell_proj.active) {
        spell_proj.anim_frame++;
        spell_proj.x_fp += spell_proj.vx_fp;
        spell_proj.life--;
        int sp_x = FROM_FP(spell_proj.x_fp);
        int sp_y = FROM_FP(spell_proj.y_fp);
        if (spell_proj.life == 0 || sp_x < 0 || sp_x > SCREEN_WIDTH) {
            spell_proj.active = false;
        } else {
            /* Particules de traînée spirituelle */
            spawn_particle(sp_x + 6, sp_y + 4, (spell_proj.vx_fp > 0 ? -2 : 2), (spell_proj.anim_frame % 3) - 1, 8, COLOR_WHITE);
            /* Destruction d'un Elder Baldur si présent */
            int tx = sp_x / TILE_SIZE, ty = sp_y / TILE_SIZE;
            if (get_tile(tx, ty) == TILE_ELDER_BALDUR) {
                set_tile(tx, ty, TILE_EMPTY);
                set_tile(tx, ty + 1, TILE_EMPTY);
                spell_proj.active = false;
                for (int p = 0; p < 16; p++) {
                    spawn_particle(sp_x, sp_y, (p - 8) * 2, -3, 18, COLOR_ORANGE_INFECTION);
                }
            }
        }
    }

    /* Entrées */
    bool left_pressed   = (kb_Data[7] & kb_Left) != 0;
    bool right_pressed  = (kb_Data[7] & kb_Right) != 0;
    bool up_pressed     = (kb_Data[7] & kb_Up) != 0;
    bool down_pressed   = (kb_Data[7] & kb_Down) != 0;
    bool jump_pressed   = (kb_Data[1] & kb_2nd) != 0;
    bool attack_pressed = (kb_Data[2] & kb_Alpha) != 0;
    bool dash_pressed   = (kb_Data[1] & kb_Mode) != 0;
    bool heal_pressed   = (kb_Data[6] & kb_Enter) != 0;

    /* 1. Guérison (Focus Soul) */
    if (heal_pressed && player.on_ground && player.soul >= SOUL_HEAL_COST && player.masks < MAX_MASKS && !left_pressed && !right_pressed) {
        player.is_focusing = true;
        player.focus_timer++;
        player.vx_fp = 0;
        if (player.focus_timer % 6 == 0) {
            int px = FROM_FP(player.x_fp) + PLAYER_WIDTH / 2;
            int py = FROM_FP(player.y_fp) + PLAYER_HEIGHT / 2;
            spawn_particle(px, py, (player.anim_frame % 5) - 2, -2, 10, COLOR_WHITE);
        }
        if (player.focus_timer >= 45) {
            player.masks++;
            player.soul -= SOUL_HEAL_COST;
            player.focus_timer = 0;
            int px = FROM_FP(player.x_fp) + PLAYER_WIDTH / 2;
            int py = FROM_FP(player.y_fp) + PLAYER_HEIGHT / 2;
            for (int i = 0; i < 12; i++) {
                spawn_particle(px, py, (i - 6) * 2, -3 - (i % 3), 16, COLOR_WHITE);
            }
        }
        return;
    } else {
        player.is_focusing = false;
        player.focus_timer = 0;
    }

    /* 2. Lancement du Sort Esprit Vengeur (Touche HAUT + FOCUS ou touche dédiée) */
    if (up_pressed && heal_pressed && player.has_spell) {
        cast_vengeful_spirit(FROM_FP(player.x_fp), FROM_FP(player.y_fp), player.facing_right);
    }

    /* 3. Dash (seulement si débloqué !) */
    if (dash_pressed && player.has_dash && player.dash_cooldown == 0 && player.dash_timer == 0) {
        player.dash_timer = 12;
        player.dash_cooldown = 32;
        player.vy_fp = 0;
        player.vx_fp = player.facing_right ? FP_DASH_SPEED : -FP_DASH_SPEED;
        int px = FROM_FP(player.x_fp) + (player.facing_right ? 0 : PLAYER_WIDTH);
        int py = FROM_FP(player.y_fp) + PLAYER_HEIGHT / 2;
        for (int i = 0; i < 6; i++) {
            spawn_particle(px, py, player.facing_right ? -3 : 3, (i % 3) - 1, 8, COLOR_WHITE);
        }
    }

    if (player.dash_timer > 0) {
        player.dash_timer--;
        player.vy_fp = 0;
    } else {
        /* 4. Recul de l'aiguillon (Nail Recoil) */
        if (player.recoil_steps > 0) {
            player.recoil_steps--;
            player.vx_fp = player.recoil_dir * FP_RECOIL_SPEED;
        } else {
            /* 5. Déplacement horizontal */
            if (left_pressed && !right_pressed) {
                player.vx_fp = -FP_RUN_SPEED;
                player.facing_right = false;
                player.state = 1;
            } else if (right_pressed && !left_pressed) {
                player.vx_fp = FP_RUN_SPEED;
                player.facing_right = true;
                player.state = 1;
            } else {
                player.vx_fp = 0;
                player.state = 0;
            }
        }

        /* 6. Saut variable authentique Team Cherry (JUMP_STEPS 9, JUMP_STEPS_MIN 4) */
        if (jump_pressed) {
            if (player.on_ground) {
                player.is_jumping = true;
                player.jump_steps = 9;
                player.jumped_steps = 0;
                player.vy_fp = FP_JUMP_IMPULSE;
                player.on_ground = false;
                int px = FROM_FP(player.x_fp) + PLAYER_WIDTH / 2;
                int py = FROM_FP(player.y_fp) + PLAYER_HEIGHT;
                spawn_particle(px, py, -2, -1, 6, COLOR_GREY_LIGHT);
                spawn_particle(px, py,  2, -1, 6, COLOR_GREY_LIGHT);
            } else if (player.is_jumping && player.jump_steps > 0) {
                player.jump_steps--;
                player.jumped_steps++;
            }
        } else {
            /* Relâchement anticipé du bouton saut : coupure de la vitesse verticale */
            if (player.is_jumping) {
                if (player.vy_fp < -300) player.vy_fp = -300;
                player.is_jumping = false;
                player.jump_steps = 0;
            }
        }

        /* 7. Gravité */
        if (!player.on_ground) {
            player.vy_fp += FP_GRAVITY;
            if (player.vy_fp > FP_MAX_FALL) player.vy_fp = FP_MAX_FALL;
            player.state = 2;
        }
    }

    /* 8. Attaque Aiguillon (Nail Slash) */
    if (attack_pressed && player.attack_timer == 0 && player.attack_cooldown == 0) {
        player.attack_timer = 9;
        player.attack_cooldown = 18;
        if (up_pressed) {
            player.attack_dir = 2;
        } else if (down_pressed && !player.on_ground) {
            player.attack_dir = 3;
        } else {
            player.attack_dir = player.facing_right ? 0 : 1;
        }
    }

    if (player.attack_timer > 0) {
        player.attack_timer--;
        /* Pogo sur piquants */
        if (player.attack_dir == 3) {
            int bottom_px = FROM_FP(player.x_fp) + PLAYER_WIDTH / 2;
            int bottom_py = FROM_FP(player.y_fp) + PLAYER_HEIGHT + 6;
            bool is_spikes = false, is_acid = false;
            if (is_hazard_pixel(bottom_px, bottom_py, &is_spikes, &is_acid) && is_spikes) {
                trigger_pogo();
            }
        }
        /* Briser une porte de bois */
        int front_x = FROM_FP(player.x_fp) + (player.facing_right ? PLAYER_WIDTH + 6 : -6);
        int front_y = FROM_FP(player.y_fp) + PLAYER_HEIGHT / 2;
        int tx = front_x / TILE_SIZE, ty = front_y / TILE_SIZE;
        if (get_tile(tx, ty) == TILE_BREAKABLE) {
            set_tile(tx, ty, TILE_EMPTY);
            set_tile(tx, ty + 1, TILE_EMPTY);
            trigger_nail_recoil(player.facing_right ? -1 : 1);
            for (int p = 0; p < 8; p++) {
                spawn_particle(front_x, front_y, (p - 4) * 2, -2, 12, COLOR_GREY_LIGHT);
            }
        }
    }

    /* 9. Collisions avec l'environnement */
    int32_t new_x = player.x_fp + player.vx_fp;
    int32_t new_y = player.y_fp + player.vy_fp;

    int px = FROM_FP(new_x);
    int py = FROM_FP(player.y_fp);

    /* Collisions X */
    if (player.vx_fp > 0) {
        if (is_solid_pixel(px + PLAYER_WIDTH, py + 2) || is_solid_pixel(px + PLAYER_WIDTH, py + PLAYER_HEIGHT - 2)) {
            new_x = TO_FP((px + PLAYER_WIDTH) / TILE_SIZE * TILE_SIZE - PLAYER_WIDTH);
            player.vx_fp = 0;
        }
    } else if (player.vx_fp < 0) {
        if (is_solid_pixel(px, py + 2) || is_solid_pixel(px, py + PLAYER_HEIGHT - 2)) {
            new_x = TO_FP((px / TILE_SIZE + 1) * TILE_SIZE);
            player.vx_fp = 0;
        }
    }
    player.x_fp = new_x;

    /* Collisions Y */
    px = FROM_FP(player.x_fp);
    py = FROM_FP(new_y);

    if (player.vy_fp >= 0) {
        if (is_solid_pixel(px + 2, py + PLAYER_HEIGHT) || is_solid_pixel(px + PLAYER_WIDTH - 2, py + PLAYER_HEIGHT)) {
            new_y = TO_FP((py + PLAYER_HEIGHT) / TILE_SIZE * TILE_SIZE - PLAYER_HEIGHT);
            player.vy_fp = 0;
            player.on_ground = true;
            player.safe_x = FROM_FP(player.x_fp);
            player.safe_y = FROM_FP(new_y);
        } else {
            player.on_ground = false;
        }
    } else if (player.vy_fp < 0) {
        if (is_solid_pixel(px + 2, py) || is_solid_pixel(px + PLAYER_WIDTH - 2, py)) {
            new_y = TO_FP((py / TILE_SIZE + 1) * TILE_SIZE);
            player.vy_fp = 0;
        }
        player.on_ground = false;
    }
    player.y_fp = new_y;

    /* 10. Dégâts environnementaux (Piquants / Acide) */
    px = FROM_FP(player.x_fp);
    py = FROM_FP(player.y_fp);
    bool hit_spikes = false, hit_acid = false;
    if (is_hazard_pixel(px + 4, py + PLAYER_HEIGHT - 1, &hit_spikes, &hit_acid) ||
        is_hazard_pixel(px + PLAYER_WIDTH - 4, py + PLAYER_HEIGHT - 1, &hit_spikes, &hit_acid)) {
        hurt_player(1, 0);
        player.x_fp = TO_FP(player.safe_x);
        player.y_fp = TO_FP(player.safe_y);
        player.vx_fp = 0;
        player.vy_fp = 0;
    }

    /* 11. Banc de repos */
    if (get_tile_at_pixel(px + PLAYER_WIDTH / 2, py + PLAYER_HEIGHT / 2) == TILE_BENCH) {
        player.masks = MAX_MASKS;
        last_bench_room = current_room_id;
        last_bench_x = px;
        last_bench_y = py;
    }

    handle_screen_transitions();
}

void draw_player(void) {
    int px = FROM_FP(player.x_fp);
    int py = FROM_FP(player.y_fp);
    bool flash = (player.invuln_timer > 0);

    draw_knight(px, py, player.facing_right, player.state, player.anim_frame, flash);

    /* Rendu de l'arc de slash */
    if (player.attack_timer > 0) {
        int sx = px + (player.facing_right ? PLAYER_WIDTH : 0);
        int sy = py + 4;
        if (player.attack_dir == 2) {
            sx = px + PLAYER_WIDTH / 2;
            sy = py - 4;
        } else if (player.attack_dir == 3) {
            sx = px + PLAYER_WIDTH / 2;
            sy = py + PLAYER_HEIGHT;
        }
        draw_slash(sx, sy, player.attack_dir, player.attack_timer);
    }

    /* Rendu du sort Esprit Vengeur */
    if (spell_proj.active) {
        int sp_x = FROM_FP(spell_proj.x_fp);
        int sp_y = FROM_FP(spell_proj.y_fp);
        gfx_SetColor(COLOR_WHITE);
        gfx_FillCircle(sp_x + 6, sp_y + 6, 6);
        gfx_SetColor(COLOR_CYAN_GLOW);
        gfx_Circle(sp_x + 6, sp_y + 6, 7);
        gfx_SetColor(COLOR_BLACK);
        /* Fente des yeux du projectile */
        bool right = (spell_proj.vx_fp > 0);
        gfx_FillRectangle(sp_x + (right ? 8 : 2), sp_y + 4, 2, 3);
    }
}
