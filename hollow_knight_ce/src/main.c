#include "ti_compat.h"
#include "game.h"
#include "gfx.h"
#include "map.h"
#include "player.h"
#include "enemies.h"
#include "hornet.h"
#include "false_knight.h"

game_state_t current_state = STATE_TITLE;
int current_room_id = ROOM_KINGS_PASS;
particle_t particles[MAX_PARTICLES];
static uint8_t global_frame = 0;

static int greenpath_cameo_x = 70;
static bool greenpath_cameo_active = true;

void spawn_particle(int16_t x, int16_t y, int8_t vx, int8_t vy, uint8_t life, uint8_t color) {
    for (int i = 0; i < MAX_PARTICLES; i++) {
        if (particles[i].life == 0) {
            particles[i].x = x;
            particles[i].y = y;
            particles[i].vx = vx;
            particles[i].vy = vy;
            particles[i].life = life;
            particles[i].color = color;
            break;
        }
    }
}

void update_particles(void) {
    for (int i = 0; i < MAX_PARTICLES; i++) {
        if (particles[i].life > 0) {
            particles[i].x += particles[i].vx;
            particles[i].y += particles[i].vy;
            particles[i].life--;
        }
    }
}

void draw_particles(void) {
    for (int i = 0; i < MAX_PARTICLES; i++) {
        if (particles[i].life > 0) {
            gfx_SetColor(particles[i].color);
            gfx_FillRectangle(particles[i].x, particles[i].y, 2, 2);
        }
    }
}

static void reset_to_bench(void) {
    load_room(last_bench_room, 0);
    init_player(last_bench_x, last_bench_y);
    init_enemies_for_room(last_bench_room);
    current_state = STATE_PLAYING;
}

int main(void) {
    init_graphics();
    init_maps();
    init_player(current_room.spawn_x, current_room.spawn_y);
    init_enemies_for_room(current_room_id);
    init_false_knight();
    init_hornet_boss();

    bool running = true;

    while (running) {
        kb_Scan();
        global_frame++;

        /* Quitter le jeu si la touche [Clear] est pressée */
        if (kb_Data[1] & kb_Clear) {
            running = false;
            break;
        }

        switch (current_state) {
            case STATE_TITLE:
                gfx_FillScreen(COLOR_BLACK);

                /* Titre stylisé */
                gfx_SetTextScale(2, 2);
                gfx_SetTextFGColor(COLOR_WHITE);
                gfx_PrintStringXY("HOLLOW KNIGHT", 56, 38);

                gfx_SetTextScale(1, 1);
                gfx_SetTextFGColor(COLOR_CYAN_GLOW);
                gfx_PrintStringXY("EDITION TI-83 PREMIUM CE", 72, 68);

                /* Illustration : Silhouette du Chevalier et Hornet */
                draw_knight(110, 92, true, 0, global_frame, false);
                draw_hornet(190, 87, false, 0, global_frame, false);

                /* Instructions */
                gfx_SetTextFGColor(COLOR_WHITE);
                if ((global_frame / 16) % 2 == 0) {
                    gfx_PrintStringXY("Appuyez sur [2nd] / Espace", 65, 128);
                }

                /* Commandes */
                gfx_SetTextFGColor(COLOR_GREY_LIGHT);
                gfx_PrintStringXY("[Fleches] : Se deplacer / Pogo", 24, 155);
                gfx_PrintStringXY("[2nd] : Sauter       [Alpha] : Aiguillon", 24, 170);
                gfx_PrintStringXY("[Enter] : Focus Soin [Haut]+[Enter] : Sort", 24, 185);
                gfx_PrintStringXY("[Mode] : Dash (obtenu apres Hornet)", 24, 200);

                if (kb_Data[1] & kb_2nd) {
                    current_state = STATE_PLAYING;
                }
                break;

            case STATE_PLAYING:
                /* Mise à jour logique */
                update_player();
                update_enemies();
                if (current_room_id == ROOM_FALSE_KNIGHT) {
                    update_false_knight();
                } else if (current_room_id == ROOM_HORNET_ARENA) {
                    update_hornet_boss();
                } else if (current_room_id == ROOM_GREENPATH_LAKE && greenpath_cameo_active) {
                    /* Cameo authentique de Hornet à l'entrée de Greenpath */
                    if (player.x_fp < ((int32_t)250 << 8)) {
                        greenpath_cameo_x -= 8;
                        spawn_particle(greenpath_cameo_x + 16, 56, 3, 0, 6, COLOR_WHITE);
                        if (greenpath_cameo_x < -30) {
                            greenpath_cameo_active = false;
                        }
                    }
                }
                update_particles();

                /* Rendu visuel */
                draw_current_room(global_frame);
                draw_particles();
                draw_enemies();
                if (current_room_id == ROOM_FALSE_KNIGHT) {
                    draw_false_knight();
                } else if (current_room_id == ROOM_HORNET_ARENA) {
                    draw_hornet_boss();
                } else if (current_room_id == ROOM_GREENPATH_LAKE && greenpath_cameo_active) {
                    draw_hornet(greenpath_cameo_x, 48, false, 1, global_frame, false);
                }
                draw_player();
                render_hud(player.masks, MAX_MASKS, player.soul, MAX_SOUL, player.has_dash);
                break;

            case STATE_GAME_OVER:
                gfx_FillScreen(COLOR_BLACK);
                gfx_SetTextScale(2, 2);
                gfx_SetTextFGColor(COLOR_RED_CLOAK);
                gfx_PrintStringXY("VOUS AVEZ PERI", 60, 80);

                gfx_SetTextScale(1, 1);
                gfx_SetTextFGColor(COLOR_WHITE);
                gfx_PrintStringXY("L'ombre vous a englouti...", 82, 120);

                if ((global_frame / 16) % 2 == 0) {
                    gfx_PrintStringXY("Appuyez sur [2nd] pour reaparaitre", 48, 155);
                }

                if (kb_Data[1] & kb_2nd) {
                    reset_to_bench();
                }
                break;

            case STATE_VICTORY:
                gfx_FillScreen(COLOR_BLACK);
                gfx_SetTextScale(2, 2);
                gfx_SetTextFGColor(COLOR_CYAN_GLOW);
                gfx_PrintStringXY("VICTOIRE !", 95, 40);

                gfx_SetTextScale(1, 1);
                gfx_SetTextFGColor(COLOR_WHITE);
                gfx_PrintStringXY("Hornet :", 30, 80);
                gfx_SetTextFGColor(COLOR_GREY_LIGHT);
                gfx_PrintStringXY("\"Assez ! Tu as la force de poursuivre", 30, 96);
                gfx_PrintStringXY("ta quete a travers Hallownest...\"", 30, 110);

                gfx_SetTextFGColor(COLOR_WHITE);
                gfx_PrintStringXY("Objet obtenu : Cape d'Aile de Papillon (Dash débloqué !)", 18, 138);

                draw_knight(150, 160, true, 0, global_frame, false);

                if ((global_frame / 16) % 2 == 0) {
                    gfx_SetTextFGColor(COLOR_CYAN_GLOW);
                    gfx_PrintStringXY("Appuyez sur [2nd] pour rejouer", 62, 200);
                }

                if (kb_Data[1] & kb_2nd) {
                    init_false_knight();
                    init_hornet_boss();
                    reset_to_bench();
                }
                break;

            default:
                break;
        }

        gfx_SwapDraw();
        delay_ms(16); /* ~60 FPS */
    }

    gfx_End();
    return 0;
}
