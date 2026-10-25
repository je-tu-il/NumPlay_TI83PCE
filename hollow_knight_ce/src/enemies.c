#include "enemies.h"
#include "player.h"
#include "map.h"
#include "gfx.h"

#define FP_SHIFT 8
#define TO_FP(val)   ((int32_t)(val) << FP_SHIFT)
#define FROM_FP(val) ((int32_t)(val) >> FP_SHIFT)

enemy_t enemies[MAX_ENEMIES];

static void spawn_enemy(int slot, enemy_type_t type, int px, int py) {
    if (slot < 0 || slot >= MAX_ENEMIES) return;
    enemy_t *e = &enemies[slot];
    e->type = type;
    e->x_fp = TO_FP(px);
    e->y_fp = TO_FP(py);
    e->vx_fp = 0;
    e->vy_fp = 0;
    e->active = true;
    e->anim_frame = 0;
    e->hurt_timer = 0;
    e->facing_right = false;

    switch (type) {
        case ENEMY_CRAWLID:
            e->width = 16;
            e->height = 10;
            e->hp = e->max_hp = 2;
            e->vx_fp = -150;
            break;
        case ENEMY_VENGEFLY:
            e->width = 14;
            e->height = 14;
            e->hp = e->max_hp = 3;
            break;
        case ENEMY_MOSSCREEP:
            e->width = 14;
            e->height = 12;
            e->hp = e->max_hp = 2;
            e->vx_fp = 120;
            break;
        default:
            e->active = false;
            break;
    }
}

void init_enemies_for_room(int room_id) {
    for (int i = 0; i < MAX_ENEMIES; i++) {
        enemies[i].active = false;
    }

    if (room_id == ROOM_KINGS_PASS) {
        spawn_enemy(0, ENEMY_CRAWLID, 130, 8 * TILE_SIZE);
    } else if (room_id == ROOM_CROSSROADS_SHAFT) {
        spawn_enemy(0, ENEMY_CRAWLID, 120, 5 * TILE_SIZE);
        spawn_enemy(1, ENEMY_CRAWLID, 60, 8 * TILE_SIZE);
    } else if (room_id == ROOM_GREENPATH_LAKE) {
        spawn_enemy(0, ENEMY_MOSSCREEP, 170, 6 * TILE_SIZE);
        spawn_enemy(1, ENEMY_VENGEFLY, 100, 50);
    }
}

void update_enemies(void) {
    int pk_x = FROM_FP(player.x_fp);
    int pk_y = FROM_FP(player.y_fp);

    /* Hitbox d'attaque du joueur */
    bool slashing = (player.attack_timer > 0);
    int slash_x = 0, slash_y = 0, slash_w = 0, slash_h = 0;
    if (slashing) {
        if (player.attack_dir == 0) { // Droite
            slash_x = pk_x + PLAYER_WIDTH;
            slash_y = pk_y + 2;
            slash_w = 16;
            slash_h = 14;
        } else if (player.attack_dir == 1) { // Gauche
            slash_x = pk_x - 16;
            slash_y = pk_y + 2;
            slash_w = 16;
            slash_h = 14;
        } else if (player.attack_dir == 2) { // Haut
            slash_x = pk_x - 2;
            slash_y = pk_y - 14;
            slash_w = 16;
            slash_h = 14;
        } else if (player.attack_dir == 3) { // Bas (Pogo !)
            slash_x = pk_x - 2;
            slash_y = pk_y + PLAYER_HEIGHT;
            slash_w = 16;
            slash_h = 14;
        }
    }

    for (int i = 0; i < MAX_ENEMIES; i++) {
        enemy_t *e = &enemies[i];
        if (!e->active) continue;

        e->anim_frame++;
        if (e->hurt_timer > 0) e->hurt_timer--;

        int ex = FROM_FP(e->x_fp);
        int ey = FROM_FP(e->y_fp);

        /* 1. Comportement IA spécifique */
        if (e->type == ENEMY_CRAWLID) {
            /* Marche sur le sol et fait demi-tour au mur ou bord */
            e->x_fp += e->vx_fp;
            ex = FROM_FP(e->x_fp);

            /* Collision murale */
            if (is_solid_pixel(ex + (e->facing_right ? e->width : 0), ey + e->height / 2)) {
                e->vx_fp = -e->vx_fp;
                e->facing_right = !e->facing_right;
            }
            /* Détection du vide devant pour faire demi-tour */
            int front_x = ex + (e->facing_right ? e->width + 2 : -2);
            if (!is_solid_pixel(front_x, ey + e->height + 2)) {
                e->vx_fp = -e->vx_fp;
                e->facing_right = !e->facing_right;
            }
        } else if (e->type == ENEMY_VENGEFLY) {
            /* Vol stationnaire et charge vers le joueur s'il est proche */
            int dx = pk_x - ex;
            int dy = pk_y - ey;
            e->facing_right = (dx > 0);

            if (dx * dx + dy * dy < 140 * 140) {
                /* Aggro : accélère vers le Chevalier */
                e->vx_fp = (dx > 0) ? 220 : -220;
                e->vy_fp = (dy > 0) ? 140 : -140;
            } else {
                /* Flottement paisible */
                e->vx_fp = 0;
                e->vy_fp = ((e->anim_frame / 8) % 2 == 0) ? 40 : -40;
            }
            e->x_fp += e->vx_fp;
            e->y_fp += e->vy_fp;
        } else if (e->type == ENEMY_MOSSCREEP) {
            /* Va et vient tranquille */
            e->x_fp += e->vx_fp;
            ex = FROM_FP(e->x_fp);
            if (is_solid_pixel(ex + (e->facing_right ? e->width : 0), ey + e->height / 2)) {
                e->vx_fp = -e->vx_fp;
                e->facing_right = !e->facing_right;
            }
        }

        /* 2. Collisions avec l'attaque du joueur */
        ex = FROM_FP(e->x_fp);
        ey = FROM_FP(e->y_fp);

        if (slashing && e->hurt_timer == 0) {
            /* AABB overlap test */
            if (slash_x < ex + e->width && slash_x + slash_w > ex &&
                slash_y < ey + e->height && slash_y + slash_h > ey) {
                
                /* Dégâts infligés */
                e->hp--;
                e->hurt_timer = 14;

                /* Soul gain */
                if (player.soul < MAX_SOUL) {
                    player.soul += SOUL_PER_HIT;
                    if (player.soul > MAX_SOUL) player.soul = MAX_SOUL;
                }

                /* Pogo sur coup vers le bas ou recul d'aiguillon */
                if (player.attack_dir == 3) {
                    trigger_pogo();
                } else if (player.attack_dir == 0 || player.attack_dir == 1) {
                    trigger_nail_recoil(player.facing_right ? -1 : 1);
                }

                /* Particules d'impact */
                for (int p = 0; p < 6; p++) {
                    spawn_particle(ex + e->width / 2, ey + e->height / 2, (p - 3) * 2, -2, 10, COLOR_WHITE);
                }

                /* Mort de l'ennemi */
                if (e->hp <= 0) {
                    e->active = false;
                    for (int p = 0; p < 12; p++) {
                        spawn_particle(ex + e->width / 2, ey + e->height / 2, (p - 6) * 2, (p % 4) - 3, 16, COLOR_ORANGE_INFECTION);
                    }
                    continue;
                }
            }
        }

        /* Dégâts par le sort Esprit Vengeur */
        if (spell_proj.active && e->active) {
            int sp_x = FROM_FP(spell_proj.x_fp);
            int sp_y = FROM_FP(spell_proj.y_fp);
            if (sp_x < ex + e->width && sp_x + 16 > ex &&
                sp_y < ey + e->height && sp_y + 12 > ey) {
                e->hp -= 3;
                spell_proj.active = false;
                for (int p = 0; p < 8; p++) {
                    spawn_particle(ex + e->width / 2, ey + e->height / 2, (p - 4) * 2, -2, 12, COLOR_WHITE);
                }
                if (e->hp <= 0) {
                    e->active = false;
                    for (int p = 0; p < 12; p++) {
                        spawn_particle(ex + e->width / 2, ey + e->height / 2, (p - 6) * 2, (p % 4) - 3, 16, COLOR_ORANGE_INFECTION);
                    }
                    continue;
                }
            }
        }

        /* 3. Dégâts au joueur s'il touche l'ennemi */
        if (e->active && player.invuln_timer == 0) {
            if (pk_x < ex + e->width && pk_x + PLAYER_WIDTH > ex &&
                pk_y < ey + e->height && pk_y + PLAYER_HEIGHT > ey) {
                hurt_player(1, (pk_x > ex) ? 1 : -1);
            }
        }
    }
}

void draw_enemies(void) {
    for (int i = 0; i < MAX_ENEMIES; i++) {
        enemy_t *e = &enemies[i];
        if (!e->active) continue;

        int ex = FROM_FP(e->x_fp);
        int ey = FROM_FP(e->y_fp);

        if (e->hurt_timer > 0 && (e->anim_frame % 2 == 0)) {
            /* Clignotement de dégât */
            continue;
        }

        switch (e->type) {
            case ENEMY_CRAWLID:
                draw_crawlid(ex, ey, e->facing_right, e->anim_frame);
                break;
            case ENEMY_VENGEFLY:
                draw_vengefly(ex, ey, e->facing_right, e->anim_frame);
                break;
            case ENEMY_MOSSCREEP:
                draw_mosscreep(ex, ey, e->anim_frame);
                break;
            default:
                break;
        }
    }
}
