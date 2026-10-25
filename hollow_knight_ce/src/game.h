#ifndef GAME_H
#define GAME_H

#include "ti_compat.h"

#define SCREEN_WIDTH  320
#define SCREEN_HEIGHT 240
#define TILE_SIZE     16
#define MAP_WIDTH     20
#define MAP_HEIGHT    15

/* Progression authentique Hollow Knight (7 zones clés du début) */
#define TOTAL_ROOMS             7
#define ROOM_KINGS_PASS         0  /* Tutorial_01 : Chute initiale, apprentissage aiguillon & portes */
#define ROOM_DIRTMOUTH          1  /* Town : Elderbug, banc, puits */
#define ROOM_CROSSROADS_SHAFT   2  /* Crossroads_01 : Puits de descente & cavernes */
#define ROOM_FALSE_KNIGHT       3  /* Crossroads_10_boss : Boss Le Faux Chevalier ! */
#define ROOM_SHAMAN_TEMPLE      4  /* Ancestral Mound : Temple du Chaman -> Obtention Esprit Vengeur ! */
#define ROOM_GREENPATH_LAKE     5  /* Fungus1_01 : Lacs d'acide, Baldur, poursuite de Hornet */
#define ROOM_HORNET_ARENA       6  /* Fungus1_04_boss : Boss Hornet -> Obtention Cape de Dash ! */

/* États du jeu */
typedef enum {
    STATE_TITLE,
    STATE_PLAYING,
    STATE_DIALOGUE,
    STATE_GAME_OVER,
    STATE_VICTORY
} game_state_t;

/* Types de tuiles */
#define TILE_EMPTY          0
#define TILE_SOLID          1
#define TILE_ONEWAY         2
#define TILE_SPIKES         3
#define TILE_ACID           4
#define TILE_BENCH          5
#define TILE_DOOR_LEFT      6
#define TILE_DOOR_RIGHT     7
#define TILE_DOOR_DOWN      8
#define TILE_DOOR_UP        9
#define TILE_MOSS_SOLID     10
#define TILE_BREAKABLE      11
#define TILE_ELDER_BALDUR   12

/* Palette Color Indices */
#define COLOR_TRANSPARENT      0
#define COLOR_BLACK            1
#define COLOR_WHITE            2
#define COLOR_GREY_DARK        3
#define COLOR_GREY_LIGHT       4
#define COLOR_BLUE_DARK        5
#define COLOR_BLUE_LIGHT       6
#define COLOR_GREEN_MOSS       7
#define COLOR_GREEN_DARK       8
#define COLOR_ACID_GREEN       9
#define COLOR_RED_CLOAK        10
#define COLOR_RED_DARK         11
#define COLOR_GOLD_SOUL        12
#define COLOR_CYAN_GLOW        13
#define COLOR_ORANGE_INFECTION 14
#define COLOR_PURPLE_SHADOW    15

/* Système de particules */
typedef struct {
    int16_t x, y;
    int8_t vx, vy;
    uint8_t life;
    uint8_t color;
} particle_t;

#define MAX_PARTICLES 32

/* Projectile du sort Esprit Vengeur */
typedef struct {
    int32_t x_fp, y_fp;
    int32_t vx_fp;
    bool active;
    int life;
    int anim_frame;
} spell_proj_t;

/* Shockwave du Faux Chevalier */
typedef struct {
    int16_t x;
    int8_t dir;
    bool active;
    uint8_t life;
} shockwave_t;

extern game_state_t current_state;
extern int current_room_id;
extern particle_t particles[MAX_PARTICLES];
extern spell_proj_t spell_proj;
extern shockwave_t fk_shockwave;

void spawn_particle(int16_t x, int16_t y, int8_t vx, int8_t vy, uint8_t life, uint8_t color);
void update_particles(void);
void draw_particles(void);
void cast_vengeful_spirit(int px, int py, bool facing_right);

#endif /* GAME_H */
