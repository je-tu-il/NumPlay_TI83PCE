#ifndef MAP_H
#define MAP_H

#include "ti_compat.h"
#include "game.h"

typedef struct {
    uint8_t tiles[MAP_HEIGHT][MAP_WIDTH];
    const char *name;
    int spawn_x;
    int spawn_y;
    int bench_x;
    int bench_y;
} room_data_t;

extern room_data_t current_room;
extern int last_bench_room;
extern int last_bench_x;
extern int last_bench_y;

void init_maps(void);
void load_room(int room_id, int entrance_dir);
void draw_current_room(uint8_t anim_frame);

uint8_t get_tile(int tile_x, int tile_y);
uint8_t get_tile_at_pixel(int px, int py);
bool is_solid_pixel(int px, int py);
bool is_hazard_pixel(int px, int py, bool *is_spikes, bool *is_acid);
void set_tile(int tile_x, int tile_y, uint8_t tile_type);

#endif /* MAP_H */
