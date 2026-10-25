#include "hornet.h"
#include "player.h"
#include "map.h"
#include "gfx.h"
#include <stdlib.h>

#define FP_SHIFT 8
#define TO_FP(val)   ((int32_t)(val) << FP_SHIFT)
#define FROM_FP(val) ((int32_t)(val) >> FP_SHIFT)

hornet_boss_t hornet;

void init_hornet_boss(void) {
    hornet.x_fp = TO_FP(220);
    hornet.y_fp = TO_FP(10 * TILE_SIZE);
    hornet.vx_fp = 0;
    hornet.vy_fp = 0;
    hornet.facing_right = false;
    hornet.on_ground = true;

    hornet.hp = HORNET_MAX_HP;
    hornet.stagger_counter = 0;
    hornet.state = HORNET_STATE_INTRO;
    hornet.timer = 0;
    hornet.action_timer = 0;
    hornet.hurt_timer = 0;
    hornet.frame = 0;

    hornet.needle_x = 0;
    hornet.needle_y = 0;
    hornet.needle_vx = 0;
    hornet.needle_dist = 0;
    hornet.needle_returning = false;

    hornet.storm_radius = 0;
    hornet.fight_started = false;
}

void update_hornet_boss(void) {
    if (current_room_id != ROOM_HORNET_ARENA) return;

    hornet.frame++;
    if (hornet.hurt_timer > 0) hornet.hurt_timer--;

    int pk_x = FROM_FP(player.x_fp);
    int pk_y = FROM_FP(player.y_fp);
    int hx = FROM_FP(hornet.x_fp);
    int hy = FROM_FP(hornet.y_fp);

    /* Déclenchement de la fermeture de l'arène dès l'entrée */
    if (!hornet.fight_started) {
        hornet.fight_started = true;
        /* Verrouillage des portes gauche et droite */
        set_tile(0, 10, TILE_MOSS_SOLID);
        set_tile(0, 11, TILE_MOSS_SOLID);
        set_tile(19, 10, TILE_MOSS_SOLID);
        set_tile(19, 11, TILE_MOSS_SOLID);
    }

    /* Orientation vers le joueur */
    if (hornet.state != HORNET_STATE_LUNGE && hornet.state != HORNET_STATE_NEEDLE_THROW && hornet.state != HORNET_STATE_STAGGER) {
        hornet.facing_right = (pk_x > hx);
    }

    /* Machine à états de Hornet */
    switch (hornet.state) {
        case HORNET_STATE_INTRO:
            hornet.timer++;
            if (hornet.timer >= 100) {
                hornet.state = HORNET_STATE_IDLE;
                hornet.timer = 0;
            }
            break;

        case HORNET_STATE_IDLE:
            hornet.timer++;
            /* Gravité standard */
            if (!hornet.on_ground) {
                hornet.vy_fp += 40;
                hornet.y_fp += hornet.vy_fp;
                if (FROM_FP(hornet.y_fp) >= 10 * TILE_SIZE) {
                    hornet.y_fp = TO_FP(10 * TILE_SIZE);
                    hornet.vy_fp = 0;
                    hornet.on_ground = true;
                }
            }

            /* Choix de l'attaque suivante */
            int cooldown = (hornet.hp < 12) ? 22 : 36; // Phase 2 plus rapide
            if (hornet.timer >= cooldown) {
                hornet.timer = 0;
                int dist = abs(pk_x - hx);
                int r = rand() % 100;

                if (dist > 110) {
                    if (r < 50) {
                        hornet.state = HORNET_STATE_LUNGE;
                        hornet.action_timer = 0;
                    } else {
                        hornet.state = HORNET_STATE_NEEDLE_THROW;
                        hornet.action_timer = 0;
                        hornet.needle_x = hx;
                        hornet.needle_y = hy + 10;
                        hornet.needle_dist = 0;
                        hornet.needle_returning = false;
                        hornet.needle_vx = hornet.facing_right ? 8 : -8;
                    }
                } else if (dist < 50) {
                    hornet.state = HORNET_STATE_GOSSAMER_STORM;
                    hornet.action_timer = 0;
                    hornet.vy_fp = -600; // Petit saut en l'air
                    hornet.on_ground = false;
                } else {
                    if (r < 40) {
                        hornet.state = HORNET_STATE_AERIAL_DIVE;
                        hornet.action_timer = 0;
                        hornet.vy_fp = -850;
                        hornet.on_ground = false;
                    } else if (r < 70) {
                        hornet.state = HORNET_STATE_LUNGE;
                        hornet.action_timer = 0;
                    } else {
                        hornet.state = HORNET_STATE_GOSSAMER_STORM;
                        hornet.action_timer = 0;
                        hornet.vy_fp = -550;
                        hornet.on_ground = false;
                    }
                }
            }
            break;

        case HORNET_STATE_LUNGE:
            /* Attaque de ruée vers l'avant à pleine vitesse */
            hornet.action_timer++;
            if (hornet.action_timer < 14) {
                /* Préparation / Armement de l'aiguille */
                hornet.vx_fp = 0;
            } else if (hornet.action_timer < 32) {
                /* Charge furieuse */
                hornet.vx_fp = hornet.facing_right ? 1200 : -1200;
                hornet.x_fp += hornet.vx_fp;
                /* Particules de vent */
                if (hornet.action_timer % 3 == 0) {
                    spawn_particle(FROM_FP(hornet.x_fp), FROM_FP(hornet.y_fp) + 12, hornet.facing_right ? -3 : 3, 0, 8, COLOR_RED_CLOAK);
                }
            } else {
                /* Fin de la ruée */
                hornet.vx_fp = 0;
                hornet.state = HORNET_STATE_IDLE;
                hornet.timer = 0;
            }
            break;

        case HORNET_STATE_NEEDLE_THROW:
            /* Lancer de l'aiguille rattachée au fil */
            hornet.action_timer++;
            if (!hornet.needle_returning) {
                hornet.needle_x += hornet.needle_vx;
                hornet.needle_dist += abs(hornet.needle_vx);
                if (hornet.needle_dist >= 140 || hornet.needle_x < 24 || hornet.needle_x > 296) {
                    hornet.needle_returning = true;
                }
            } else {
                /* Retour rapide */
                int dir = (hx - hornet.needle_x);
                if (abs(dir) <= 10) {
                    hornet.state = HORNET_STATE_IDLE;
                    hornet.timer = 0;
                } else {
                    hornet.needle_x += (dir > 0) ? 9 : -9;
                }
            }

            /* Collision de l'aiguille avec le joueur */
            if (player.invuln_timer == 0) {
                if (abs(hornet.needle_x - (pk_x + PLAYER_WIDTH / 2)) < 12 &&
                    abs(hornet.needle_y - (pk_y + PLAYER_HEIGHT / 2)) < 12) {
                    
                    /* Si le joueur fait un pogo vers le bas sur l'aiguille ! */
                    if (player.attack_timer > 0 && player.attack_dir == 3) {
                        trigger_pogo();
                        hornet.needle_returning = true;
                    } else {
                        hurt_player(1, (pk_x > hornet.needle_x) ? 1 : -1);
                    }
                }
            }
            break;

        case HORNET_STATE_GOSSAMER_STORM:
            /* Lévitation au milieu de fils tourbillonnants */
            hornet.action_timer++;
            if (hornet.action_timer < 10) {
                hornet.y_fp += hornet.vy_fp;
            } else if (hornet.action_timer < 45) {
                /* Sphère de fils acérés */
                hornet.storm_radius = (hornet.action_timer - 10);
                if (hornet.storm_radius > 26) hornet.storm_radius = 26;

                /* Dégâts de la sphère */
                if (player.invuln_timer == 0) {
                    int dx = (pk_x + PLAYER_WIDTH / 2) - (hx + HORNET_WIDTH / 2);
                    int dy = (pk_y + PLAYER_HEIGHT / 2) - (hy + HORNET_HEIGHT / 2);
                    if (dx * dx + dy * dy < hornet.storm_radius * hornet.storm_radius) {
                        hurt_player(1, (dx > 0) ? 1 : -1);
                    }
                }
            } else {
                /* Retombée */
                hornet.storm_radius = 0;
                hornet.vy_fp += 50;
                hornet.y_fp += hornet.vy_fp;
                if (FROM_FP(hornet.y_fp) >= 10 * TILE_SIZE) {
                    hornet.y_fp = TO_FP(10 * TILE_SIZE);
                    hornet.vy_fp = 0;
                    hornet.on_ground = true;
                    hornet.state = HORNET_STATE_IDLE;
                    hornet.timer = 0;
                }
            }
            break;

        case HORNET_STATE_AERIAL_DIVE:
            /* Saut puis piqué oblique */
            hornet.action_timer++;
            if (hornet.action_timer < 12) {
                hornet.y_fp += hornet.vy_fp;
            } else {
                /* Descente en piqué */
                hornet.x_fp += hornet.facing_right ? 600 : -600;
                hornet.y_fp += 800;
                if (FROM_FP(hornet.y_fp) >= 10 * TILE_SIZE) {
                    hornet.y_fp = TO_FP(10 * TILE_SIZE);
                    hornet.on_ground = true;
                    /* Onde de choc à l'impact au sol */
                    for (int p = 0; p < 8; p++) {
                        spawn_particle(hx + HORNET_WIDTH / 2, 10 * TILE_SIZE + 16, (p - 4) * 3, -1, 10, COLOR_WHITE);
                    }
                    hornet.state = HORNET_STATE_IDLE;
                    hornet.timer = 0;
                }
            }
            break;

        case HORNET_STATE_STAGGER:
            /* Étourdie au sol */
            hornet.action_timer++;
            if (hornet.action_timer >= 90) {
                hornet.state = HORNET_STATE_IDLE;
                hornet.timer = 0;
                hornet.stagger_counter = 0;
            }
            break;

        case HORNET_STATE_DEFEATED:
            /* Combat terminé : Hornet se replie */
            hornet.action_timer++;
            if (hornet.action_timer < 20) {
                hornet.vy_fp = -700;
                hornet.y_fp += hornet.vy_fp;
            }
            break;
    }

    /* Maintien dans les limites de l'arène */
    hx = FROM_FP(hornet.x_fp);
    if (hx < 20) hornet.x_fp = TO_FP(20);
    if (hx > 280) hornet.x_fp = TO_FP(280);

    /* Détection des coups d'aiguillon du Chevalier sur Hornet */
    if (player.attack_timer > 0 && hornet.hurt_timer == 0 && hornet.state != HORNET_STATE_DEFEATED) {
        int slash_x = pk_x + (player.facing_right ? PLAYER_WIDTH : -16);
        int slash_y = pk_y + 2;
        int slash_w = 16, slash_h = 16;
        if (player.attack_dir == 2) { // Haut
            slash_x = pk_x;
            slash_y = pk_y - 14;
        } else if (player.attack_dir == 3) { // Bas
            slash_x = pk_x;
            slash_y = pk_y + PLAYER_HEIGHT;
        }

        /* Test overlap */
        if (slash_x < hx + HORNET_WIDTH && slash_x + slash_w > hx &&
            slash_y < hy + HORNET_HEIGHT && slash_y + slash_h > hy) {
            
            hornet.hp--;
            hornet.hurt_timer = 15;
            hornet.stagger_counter++;

            /* Gain d'âme */
            if (player.soul < MAX_SOUL) {
                player.soul += SOUL_PER_HIT;
                if (player.soul > MAX_SOUL) player.soul = MAX_SOUL;
            }

            /* Pogo si coup vers le bas */
            if (player.attack_dir == 3) {
                trigger_pogo();
            }

            /* Particules d'impact */
            for (int p = 0; p < 8; p++) {
                spawn_particle(hx + HORNET_WIDTH / 2, hy + HORNET_HEIGHT / 2, (p - 4) * 2, -2 - (p % 2), 12, COLOR_WHITE);
            }

            /* Sortie du stagger si frappée pendant */
            if (hornet.state == HORNET_STATE_STAGGER) {
                hornet.state = HORNET_STATE_IDLE;
                hornet.timer = 0;
                hornet.stagger_counter = 0;
            } else if (hornet.stagger_counter >= HORNET_STAGGER_HITS) {
                /* Déclenchement de l'étourdissement */
                hornet.state = HORNET_STATE_STAGGER;
                hornet.action_timer = 0;
                hornet.stagger_counter = 0;
                for (int p = 0; p < 10; p++) {
                    spawn_particle(hx + HORNET_WIDTH / 2, hy + 6, (p - 5) * 2, -3, 20, COLOR_CYAN_GLOW);
                }
            }

            /* Victoire si HP <= 0 */
            if (hornet.hp <= 0) {
                hornet.state = HORNET_STATE_DEFEATED;
                hornet.action_timer = 0;
                player.has_dash = true; /* Déblocage officiel de la Cape d'Aile de Papillon ! */
                /* Réouverture des portes */
                set_tile(0, 10, TILE_EMPTY);
                set_tile(0, 11, TILE_EMPTY);
                set_tile(19, 10, TILE_EMPTY);
                set_tile(19, 11, TILE_EMPTY);
                current_state = STATE_VICTORY;
            }
        }
    }

    /* Dégâts de contact si Hornet fonce sur le joueur */
    if (hornet.state == HORNET_STATE_LUNGE || hornet.state == HORNET_STATE_AERIAL_DIVE) {
        if (player.invuln_timer == 0) {
            if (pk_x < hx + HORNET_WIDTH && pk_x + PLAYER_WIDTH > hx &&
                pk_y < hy + HORNET_HEIGHT && pk_y + PLAYER_HEIGHT > hy) {
                hurt_player(1, (pk_x > hx) ? 1 : -1);
            }
        }
    }
}

void draw_hornet_boss(void) {
    if (current_room_id != ROOM_HORNET_ARENA) return;

    int hx = FROM_FP(hornet.x_fp);
    int hy = FROM_FP(hornet.y_fp);

    int visual_state = 0;
    if (hornet.state == HORNET_STATE_LUNGE) visual_state = 1;
    else if (hornet.state == HORNET_STATE_NEEDLE_THROW) visual_state = 2;
    else if (hornet.state == HORNET_STATE_GOSSAMER_STORM) visual_state = 3;
    else if (hornet.state == HORNET_STATE_AERIAL_DIVE) visual_state = 4;
    else if (hornet.state == HORNET_STATE_STAGGER) visual_state = 5;

    bool flash = (hornet.hurt_timer > 0);
    draw_hornet(hx, hy, hornet.facing_right, visual_state, hornet.frame, flash);

    /* Rendu de l'aiguille projetée */
    if (hornet.state == HORNET_STATE_NEEDLE_THROW) {
        draw_hornet_needle(hx + 8, hy + 10, hornet.needle_x, hornet.needle_y, hornet.needle_returning);
    }

    /* Rendu de la tempête de fils */
    if (hornet.state == HORNET_STATE_GOSSAMER_STORM && hornet.storm_radius > 0) {
        draw_thread_sphere(hx + HORNET_WIDTH / 2, hy + HORNET_HEIGHT / 2, hornet.storm_radius, hornet.frame);
    }

    /* Dialogue d'introduction fidèle au jeu original */
    if (hornet.state == HORNET_STATE_INTRO) {
        /* Boîte de dialogue épurée style Hollow Knight */
        gfx_SetColor(COLOR_BLACK);
        gfx_FillRectangle(40, 40, 240, 42);
        gfx_SetColor(COLOR_WHITE);
        gfx_Rectangle(40, 40, 240, 42);

        gfx_SetTextFGColor(COLOR_WHITE);
        gfx_PrintStringXY("HORNET :", 48, 46);
        gfx_SetTextFGColor(COLOR_GREY_LIGHT);
        gfx_PrintStringXY("\"I know what you are...\"", 48, 58);
        gfx_PrintStringXY("\"I cannot allow you to go further.\"", 48, 68);
    }

    /* Aucune barre de vie : fidèle à Hollow Knight ! */
}
