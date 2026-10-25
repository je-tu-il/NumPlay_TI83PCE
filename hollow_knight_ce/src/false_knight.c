#include "false_knight.h"
#include "player.h"
#include "map.h"
#include "gfx.h"
#include <stdlib.h>

#define FP_SHIFT 8
#define TO_FP(val)   ((int32_t)(val) << FP_SHIFT)
#define FROM_FP(val) ((int32_t)(val) >> FP_SHIFT)

false_knight_t fk;
shockwave_t fk_shockwave;

void init_false_knight(void) {
    fk.x_fp = TO_FP(210);
    fk.y_fp = TO_FP(10 * TILE_SIZE);
    fk.vx_fp = 0;
    fk.vy_fp = 0;
    fk.facing_right = false;
    fk.on_ground = true;

    fk.state = FK_STATE_INTRO;
    fk.timer = 0;
    fk.action_timer = 0;
    fk.hurt_timer = 0;
    fk.frame = 0;

    fk.armor_hits = 0;
    fk.maggot_hits = 0;
    fk.total_staggers = 0;
    fk.fight_started = false;

    fk_shockwave.active = false;
    fk_shockwave.life = 0;
}

void update_false_knight(void) {
    if (current_room_id != ROOM_FALSE_KNIGHT) return;

    fk.frame++;
    if (fk.hurt_timer > 0) fk.hurt_timer--;

    int pk_x = FROM_FP(player.x_fp);
    int pk_y = FROM_FP(player.y_fp);
    int fk_x = FROM_FP(fk.x_fp);
    int fk_y = FROM_FP(fk.y_fp);

    /* Verrouillage de l'arène au début */
    if (!fk.fight_started) {
        fk.fight_started = true;
        set_tile(0, 10, TILE_SOLID);
        set_tile(0, 11, TILE_SOLID);
        set_tile(19, 10, TILE_SOLID);
        set_tile(19, 11, TILE_SOLID);
    }

    if (fk.state != FK_STATE_SLAM && fk.state != FK_STATE_STAGGER && fk.state != FK_STATE_RAGE) {
        fk.facing_right = (pk_x > fk_x);
    }

    /* Mise à jour de la shockwave */
    if (fk_shockwave.active) {
        fk_shockwave.x += fk_shockwave.dir * 4;
        fk_shockwave.life--;
        if (fk_shockwave.life == 0 || fk_shockwave.x < 10 || fk_shockwave.x > 310) {
            fk_shockwave.active = false;
        } else {
            /* Collision avec le joueur */
            if (player.invuln_timer == 0 && abs(fk_shockwave.x - (pk_x + PLAYER_WIDTH / 2)) < 12 && pk_y >= 10 * TILE_SIZE - 4) {
                hurt_player(1, fk_shockwave.dir);
            }
        }
    }

    /* Machine à états */
    switch (fk.state) {
        case FK_STATE_INTRO:
            fk.timer++;
            if (fk.timer >= 90) {
                fk.state = FK_STATE_IDLE;
                fk.timer = 0;
            }
            break;

        case FK_STATE_IDLE:
            fk.timer++;
            /* Pas lourd vers le joueur */
            if (fk.timer % 40 == 0) {
                fk.vx_fp = fk.facing_right ? 120 : -120;
            } else if (fk.timer % 40 == 20) {
                fk.vx_fp = 0;
            }
            fk.x_fp += fk.vx_fp;

            if (fk.timer >= 60) {
                fk.timer = 0;
                int dist = abs(pk_x - fk_x);
                if (dist > 80 && (rand() % 100 < 50)) {
                    fk.state = FK_STATE_JUMP_SLAM;
                    fk.action_timer = 0;
                    fk.vy_fp = -750;
                    fk.vx_fp = fk.facing_right ? 450 : -450;
                    fk.on_ground = false;
                } else {
                    fk.state = FK_STATE_SLAM;
                    fk.action_timer = 0;
                }
            }
            break;

        case FK_STATE_SLAM:
            fk.action_timer++;
            if (fk.action_timer == 15) {
                /* Écrasement au sol de la masse */
                fk_shockwave.active = true;
                fk_shockwave.x = fk_x + (fk.facing_right ? FK_WIDTH + 8 : -8);
                fk_shockwave.dir = fk.facing_right ? 1 : -1;
                fk_shockwave.life = 45;
                for (int p = 0; p < 8; p++) {
                    spawn_particle(fk_shockwave.x, 10 * TILE_SIZE + 14, (p - 4) * 2, -2, 10, COLOR_WHITE);
                }
            } else if (fk.action_timer >= 35) {
                fk.state = FK_STATE_IDLE;
                fk.timer = 0;
            }
            break;

        case FK_STATE_JUMP_SLAM:
            fk.action_timer++;
            if (!fk.on_ground) {
                fk.vy_fp += 45;
                fk.x_fp += fk.vx_fp;
                fk.y_fp += fk.vy_fp;
                if (FROM_FP(fk.y_fp) >= 10 * TILE_SIZE) {
                    fk.y_fp = TO_FP(10 * TILE_SIZE);
                    fk.vy_fp = 0;
                    fk.vx_fp = 0;
                    fk.on_ground = true;
                    /* Double onde de choc */
                    fk_shockwave.active = true;
                    fk_shockwave.x = fk_x + (fk.facing_right ? 1 : -1) * 12;
                    fk_shockwave.dir = fk.facing_right ? 1 : -1;
                    fk_shockwave.life = 40;
                    for (int p = 0; p < 12; p++) {
                        spawn_particle(fk_x + FK_WIDTH / 2, 10 * TILE_SIZE + 14, (p - 6) * 3, -3, 14, COLOR_WHITE);
                    }
                    fk.state = FK_STATE_IDLE;
                    fk.timer = 0;
                }
            }
            break;

        case FK_STATE_STAGGER:
            /* Armure ouverte : la larve sort ! */
            fk.action_timer++;
            if (fk.action_timer >= 120) { // Fin du stagger sans mort
                fk.state = FK_STATE_RAGE;
                fk.action_timer = 0;
            }
            break;

        case FK_STATE_RAGE:
            /* Coups de masse furieux au sol */
            fk.action_timer++;
            if (fk.action_timer % 15 == 0) {
                /* Débris qui tombent du plafond */
                int rx = 60 + (rand() % 200);
                spawn_particle(rx, 20, 0, 4, 30, COLOR_GREY_LIGHT);
            }
            if (fk.action_timer >= 60) {
                fk.state = FK_STATE_IDLE;
                fk.timer = 0;
                fk.armor_hits = 0;
            }
            break;

        case FK_STATE_DEFEATED:
            fk.action_timer++;
            break;
    }

    /* Maintien dans l'arène */
    fk_x = FROM_FP(fk.x_fp);
    if (fk_x < 24) fk.x_fp = TO_FP(24);
    if (fk_x > 270) fk.x_fp = TO_FP(270);

    /* Dégâts infligés par l'aiguillon */
    if (player.attack_timer > 0 && fk.hurt_timer == 0 && fk.state != FK_STATE_DEFEATED) {
        int slash_x = pk_x + (player.facing_right ? PLAYER_WIDTH : -16);
        int slash_y = pk_y + 2;
        int slash_w = 16, slash_h = 16;
        if (player.attack_dir == 2) { slash_x = pk_x; slash_y = pk_y - 14; }
        else if (player.attack_dir == 3) { slash_x = pk_x; slash_y = pk_y + PLAYER_HEIGHT; }

        if (slash_x < fk_x + FK_WIDTH && slash_x + slash_w > fk_x &&
            slash_y < fk_y + FK_HEIGHT && slash_y + slash_h > fk_y) {

            fk.hurt_timer = 14;
            if (player.soul < MAX_SOUL) player.soul += SOUL_PER_HIT;
            if (player.attack_dir == 3) trigger_pogo();
            trigger_nail_recoil(player.facing_right ? -1 : 1);

            if (fk.state == FK_STATE_STAGGER) {
                /* Frappe sur la larve sans défense ! */
                fk.maggot_hits++;
                for (int p = 0; p < 8; p++) {
                    spawn_particle(fk_x + FK_WIDTH / 2, fk_y + 8, (p - 4) * 2, -3, 16, COLOR_ORANGE_INFECTION);
                }
                if (fk.maggot_hits >= FK_MAGGOT_HITS) {
                    fk.total_staggers++;
                    fk.maggot_hits = 0;
                    if (fk.total_staggers >= 2) {
                        /* Défaite du Faux Chevalier ! */
                        fk.state = FK_STATE_DEFEATED;
                        set_tile(0, 10, TILE_EMPTY);
                        set_tile(0, 11, TILE_EMPTY);
                        set_tile(19, 10, TILE_EMPTY);
                        set_tile(19, 11, TILE_EMPTY);
                        for (int p = 0; p < 24; p++) {
                            spawn_particle(fk_x + FK_WIDTH / 2, fk_y + FK_HEIGHT / 2, (p - 12) * 2, -4, 25, COLOR_ORANGE_INFECTION);
                        }
                    } else {
                        fk.state = FK_STATE_RAGE;
                        fk.action_timer = 0;
                    }
                }
            } else {
                /* Frappe sur l'armure de fer */
                fk.armor_hits++;
                for (int p = 0; p < 6; p++) {
                    spawn_particle(fk_x + FK_WIDTH / 2, fk_y + 12, (p - 3) * 2, -2, 10, COLOR_WHITE);
                }
                if (fk.armor_hits >= FK_ARMOR_HITS) {
                    fk.state = FK_STATE_STAGGER;
                    fk.action_timer = 0;
                }
            }
        }
    }

    /* Dégâts infligés par le sort Esprit Vengeur */
    if (spell_proj.active && spell_proj.x_fp > 0) {
        int sp_x = FROM_FP(spell_proj.x_fp);
        int sp_y = FROM_FP(spell_proj.y_fp);
        if (sp_x < fk_x + FK_WIDTH && sp_x + 20 > fk_x &&
            sp_y < fk_y + FK_HEIGHT && sp_y + 12 > fk_y) {
            fk.armor_hits += 2;
            spell_proj.active = false;
            for (int p = 0; p < 10; p++) {
                spawn_particle(fk_x + FK_WIDTH / 2, fk_y + 12, (p - 5) * 2, -2, 12, COLOR_WHITE);
            }
        }
    }

    /* Dégâts de contact */
    if (player.invuln_timer == 0 && fk.state != FK_STATE_STAGGER && fk.state != FK_STATE_DEFEATED) {
        if (pk_x < fk_x + FK_WIDTH && pk_x + PLAYER_WIDTH > fk_x &&
            pk_y < fk_y + FK_HEIGHT && pk_y + PLAYER_HEIGHT > fk_y) {
            hurt_player(1, (pk_x > fk_x) ? 1 : -1);
        }
    }
}

void draw_false_knight(void) {
    if (current_room_id != ROOM_FALSE_KNIGHT) return;

    int x = FROM_FP(fk.x_fp);
    int y = FROM_FP(fk.y_fp);
    bool flash = (fk.hurt_timer > 0 && fk.frame % 2 == 0);
    if (flash) return;

    if (fk.state == FK_STATE_DEFEATED) {
        /* Armure vide effondrée au sol */
        gfx_SetColor(COLOR_GREY_DARK);
        gfx_FillRectangle(x, y + 18, FK_WIDTH, 14);
        gfx_SetColor(COLOR_WHITE);
        gfx_Line(x + 4, y + 24, x + 18, y + 24);
        return;
    }

    /* Corps blindé imposant */
    gfx_SetColor(COLOR_GREY_DARK);
    gfx_FillRectangle(x + 2, y + 10, FK_WIDTH - 4, 18);
    gfx_SetColor(COLOR_GREY_LIGHT);
    gfx_Rectangle(x + 2, y + 10, FK_WIDTH - 4, 18);

    /* Casque lourd */
    gfx_SetColor(COLOR_GREY_LIGHT);
    gfx_FillRectangle(x + 4, y + 2, 16, 10);
    gfx_SetColor(COLOR_BLACK);
    /* Fente des yeux rougeoyants */
    gfx_FillRectangle(x + (fk.facing_right ? 12 : 6), y + 6, 4, 2);
    gfx_SetColor(COLOR_ORANGE_INFECTION);
    gfx_FillRectangle(x + (fk.facing_right ? 13 : 7), y + 6, 2, 2);

    /* Si étourdi (Stagger) : la larve blanche sort du casque ! */
    if (fk.state == FK_STATE_STAGGER) {
        gfx_SetColor(COLOR_WHITE);
        int maggot_x = x + (fk.facing_right ? 16 : 2);
        gfx_FillRectangle(maggot_x, y - 2, 8, 8);
        gfx_SetColor(COLOR_BLACK);
        gfx_FillRectangle(maggot_x + 2, y + 1, 2, 2);
        gfx_FillRectangle(maggot_x + 5, y + 1, 2, 2);
    }

    /* Masse gigantesque */
    gfx_SetColor(COLOR_GREY_LIGHT);
    int mace_x = fk.facing_right ? (x + FK_WIDTH + 4) : (x - 12);
    int mace_y = (fk.state == FK_STATE_SLAM) ? (y + 16) : (y - 4);
    /* Manche */
    gfx_Line(x + (fk.facing_right ? 16 : 6), y + 14, mace_x + 4, mace_y + 4);
    /* Tête de masse sphérique hérissée */
    gfx_SetColor(COLOR_GREY_DARK);
    gfx_FillCircle(mace_x + 4, mace_y + 4, 7);
    gfx_SetColor(COLOR_WHITE);
    gfx_Circle(mace_x + 4, mace_y + 4, 7);
    /* Pointes de la masse */
    gfx_Line(mace_x - 3, mace_y + 4, mace_x + 11, mace_y + 4);
    gfx_Line(mace_x + 4, mace_y - 3, mace_x + 4, mace_y + 11);

    /* Rendu de la shockwave */
    if (fk_shockwave.active) {
        gfx_SetColor(COLOR_WHITE);
        gfx_Line(fk_shockwave.x, 10 * TILE_SIZE + 4, fk_shockwave.x + fk_shockwave.dir * 6, 10 * TILE_SIZE + 15);
        gfx_SetColor(COLOR_CYAN_GLOW);
        gfx_Line(fk_shockwave.x + fk_shockwave.dir * 2, 10 * TILE_SIZE + 6, fk_shockwave.x + fk_shockwave.dir * 8, 10 * TILE_SIZE + 15);
    }

    /* Dialogue d'intro */
    if (fk.state == FK_STATE_INTRO) {
        gfx_SetColor(COLOR_BLACK);
        gfx_FillRectangle(40, 40, 240, 36);
        gfx_SetColor(COLOR_WHITE);
        gfx_Rectangle(40, 40, 240, 36);
        gfx_SetTextFGColor(COLOR_WHITE);
        gfx_PrintStringXY("LE FAUX CHEVALIER", 84, 46);
        gfx_SetTextFGColor(COLOR_ORANGE_INFECTION);
        gfx_PrintStringXY("Protegez-vous des ondes de choc !", 48, 58);
    }
}
