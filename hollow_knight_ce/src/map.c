#include "map.h"
#include "gfx.h"
#include "player.h"

room_data_t current_room;
int last_bench_room = ROOM_DIRTMOUTH;
int last_bench_x = 5 * TILE_SIZE;
int last_bench_y = 11 * TILE_SIZE;

/* 0. King's Pass (Le Col du Roi) : Chute initiale, porte en bois fissurée, piquants */
static const uint8_t room_kings_pass[MAP_HEIGHT][MAP_WIDTH] = {
    {1,0,0,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1},
    {1,0,0,1,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,1},
    {1,0,0,1,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,1},
    {1,0,0,1,1,1,0,0,0,0,0,0,0,0,0,0,0,0,0,1},
    {1,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,1},
    {1,1,1,0,0,0,0,0,1,1,1,0,0,0,0,0,0,0,0,1},
    {1,0,0,0,0,0,0,0,0,0,0,0,0,0,1,1,0,0,0,1},
    {1,0,0,0,1,1,1,0,0,0,0,0,0,0,0,0,0,0,0,1},
    {1,0,0,0,0,0,0,0,0,0,0,1,1,0,0,0,0,11,0,1}, /* 11 = Barricade en bois destructible */
    {1,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,11,0,0}, /* Sortie vers Dirtmouth */
    {1,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,11,0,0},
    {1,1,1,0,0,1,1,1,0,0,0,0,0,0,1,1,1,1,1,1},
    {1,1,1,3,3,1,1,1,3,3,3,1,1,1,1,1,1,1,1,1},
    {1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1},
    {1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1}
};

/* 1. Dirtmouth (Village de surface) */
static const uint8_t room_dirtmouth[MAP_HEIGHT][MAP_WIDTH] = {
    {1,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,1},
    {1,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,1},
    {1,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,1},
    {1,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,1},
    {1,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,1},
    {1,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,1},
    {1,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,1},
    {1,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,1},
    {1,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,1},
    {0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,1},
    {0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,1,0,0,1},
    {1,1,1,1,0,5,0,0,0,0,0,0,0,0,0,0,1,0,0,1}, /* 5 = Banc de repos */
    {1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,0,0,1}, /* Puits vers le bas */
    {1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,0,0,1},
    {1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,0,0,1}
};

/* 2. Forgotten Crossroads (Puits de descente & Cavernes) */
static const uint8_t room_crossroads_shaft[MAP_HEIGHT][MAP_WIDTH] = {
    {1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,0,0,1}, /* Arrivée depuis le puits */
    {1,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,1,0,0,1},
    {1,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,1,0,0,1},
    {1,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,1,1,1,1},
    {1,0,0,0,0,0,0,0,0,0,0,0,1,1,1,1,0,0,0,1},
    {1,0,0,0,0,0,0,1,1,1,0,0,0,0,0,0,0,0,0,1},
    {1,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,1},
    {1,0,0,1,1,1,0,0,0,0,0,0,0,0,0,0,1,1,1,1},
    {1,0,0,0,0,0,0,0,0,0,1,1,1,0,0,0,0,0,0,1},
    {1,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0}, /* Sortie droite vers le Faux Chevalier */
    {1,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0},
    {1,1,1,1,0,0,1,1,1,1,0,0,0,1,1,1,1,1,1,1},
    {1,1,1,1,3,3,1,1,1,1,3,3,3,1,1,1,1,1,1,1}, /* Piquants */
    {1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1},
    {1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1}
};

/* 3. Arène du Boss : Le Faux Chevalier */
static const uint8_t room_false_knight[MAP_HEIGHT][MAP_WIDTH] = {
    {1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1},
    {1,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,1},
    {1,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,1},
    {1,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,1},
    {1,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,1},
    {1,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,1},
    {1,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,1},
    {1,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,1},
    {1,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,1},
    {0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0}, /* Portes gauche & droite */
    {0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0},
    {1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1},
    {1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1},
    {1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1},
    {1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1}
};

/* 4. Temple du Chaman (Ancestral Mound) : Obtention du sort Esprit Vengeur */
static const uint8_t room_shaman_temple[MAP_HEIGHT][MAP_WIDTH] = {
    {1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1},
    {1,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,1},
    {1,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,1},
    {1,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,1},
    {1,0,0,0,0,1,1,0,0,0,0,0,0,1,1,0,0,0,0,1},
    {1,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,1},
    {1,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,1},
    {1,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,1},
    {1,0,0,0,0,0,0,0,0,5,0,0,0,0,0,0,0,0,0,1}, /* 5 = Autel du Chaman escargot */
    {0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0}, /* Sortie gauche vers crossroads, droite vers Greenpath */
    {0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0},
    {1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1},
    {1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1},
    {1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1},
    {1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1}
};

/* 5. Greenpath Entrance & Lacs d'acide : Elder Baldur à détruire au sort ! */
static const uint8_t room_greenpath_lake[MAP_HEIGHT][MAP_WIDTH] = {
    {1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1},
    {1,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,1},
    {1,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,1},
    {1,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,1},
    {1,0,0,0,0,10,10,0,0,0,0,0,0,0,0,0,0,0,1},
    {1,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,1},
    {1,0,0,0,0,0,0,0,0,10,10,0,0,0,0,0,0,0,1},
    {1,0,0,0,0,0,0,0,0,0,0,0,0,0,0,10,10,0,1},
    {1,0,0,10,10,0,0,0,0,0,0,0,0,0,0,0,0,0,1},
    {0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,12,0,0}, /* 12 = Elder Baldur barrant le passage */
    {0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,12,0,0}, /* Sortie vers Hornet */
    {10,10,10,0,0,0,0,10,10,10,0,0,0,0,10,10,10,10,10,10},
    {10,10,10,4,4,4,4,10,10,10,4,4,4,4,10,10,10,10,10,10}, /* Acide */
    {10,10,10,10,10,10,10,10,10,10,10,10,10,10,10,10,10,10,10,10},
    {10,10,10,10,10,10,10,10,10,10,10,10,10,10,10,10,10,10,10,10}
};

/* 6. Arène de Boss : Hornet (Sanctuaire de Greenpath) */
static const uint8_t room_hornet_arena[MAP_HEIGHT][MAP_WIDTH] = {
    {1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1},
    {1,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,1},
    {1,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,1},
    {1,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,1},
    {1,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,1},
    {1,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,1},
    {1,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,1},
    {1,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,1},
    {1,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,1},
    {0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,1},
    {0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,1},
    {10,10,10,10,10,10,10,10,10,10,10,10,10,10,10,10,10,10,10,10},
    {10,10,10,10,10,10,10,10,10,10,10,10,10,10,10,10,10,10,10,10},
    {10,10,10,10,10,10,10,10,10,10,10,10,10,10,10,10,10,10,10,10},
    {10,10,10,10,10,10,10,10,10,10,10,10,10,10,10,10,10,10,10,10}
};

void init_maps(void) {
    load_room(ROOM_KINGS_PASS, 0);
}

void load_room(int room_id, int entrance_dir) {
    (void)entrance_dir;
    current_room_id = room_id;
    const uint8_t (*src)[MAP_WIDTH] = NULL;

    switch (room_id) {
        case ROOM_KINGS_PASS:
            src = room_kings_pass;
            current_room.name = "KING'S PASS";
            current_room.spawn_x = 20;
            current_room.spawn_y = 16;
            break;
        case ROOM_DIRTMOUTH:
            src = room_dirtmouth;
            current_room.name = "DIRTMOUTH";
            current_room.spawn_x = (entrance_dir == 1) ? (17 * TILE_SIZE) : 24;
            current_room.spawn_y = 11 * TILE_SIZE;
            break;
        case ROOM_CROSSROADS_SHAFT:
            src = room_crossroads_shaft;
            current_room.name = "FORGOTTEN CROSSROADS";
            current_room.spawn_x = (entrance_dir == 1) ? (18 * TILE_SIZE) : (17 * TILE_SIZE);
            current_room.spawn_y = (entrance_dir == 1) ? (9 * TILE_SIZE) : 16;
            break;
        case ROOM_FALSE_KNIGHT:
            src = room_false_knight;
            current_room.name = "FALSE KNIGHT'S LAIR";
            current_room.spawn_x = (entrance_dir == 1) ? (18 * TILE_SIZE) : 24;
            current_room.spawn_y = 9 * TILE_SIZE;
            break;
        case ROOM_SHAMAN_TEMPLE:
            src = room_shaman_temple;
            current_room.name = "ANCESTRAL MOUND";
            current_room.spawn_x = (entrance_dir == 1) ? (18 * TILE_SIZE) : 24;
            current_room.spawn_y = 9 * TILE_SIZE;
            player.has_spell = true; /* Déblocage de l'Esprit Vengeur au temple ! */
            break;
        case ROOM_GREENPATH_LAKE:
            src = room_greenpath_lake;
            current_room.name = "GREENPATH";
            current_room.spawn_x = (entrance_dir == 1) ? (18 * TILE_SIZE) : 24;
            current_room.spawn_y = 9 * TILE_SIZE;
            break;
        case ROOM_HORNET_ARENA:
            src = room_hornet_arena;
            current_room.name = "HORNET'S SANCTUARY";
            current_room.spawn_x = 24;
            current_room.spawn_y = 9 * TILE_SIZE;
            break;
        default:
            src = room_kings_pass;
            current_room.name = "KING'S PASS";
            break;
    }

    if (src) {
        memcpy(current_room.tiles, src, sizeof(current_room.tiles));
    }
}

void draw_current_room(uint8_t anim_frame) {
    gfx_FillScreen(COLOR_BLACK);

    if (current_room_id == ROOM_KINGS_PASS) {
        /* King's Pass : falaise et ruines */
        gfx_SetColor(COLOR_BLUE_DARK);
        gfx_FillRectangle(60, 20, 20, 100);
        gfx_FillRectangle(160, 16, 14, 120);
        gfx_SetColor(COLOR_GREY_DARK);
        gfx_PrintStringXY("LE COL DU ROI", 110, 30);
    } else if (current_room_id == ROOM_DIRTMOUTH) {
        /* Dirtmouth */
        gfx_SetColor(COLOR_BLUE_DARK);
        gfx_FillRectangle(40, 120, 50, 72);
        gfx_Line(40, 120, 65, 80);
        gfx_Line(65, 80, 90, 120);

        gfx_FillRectangle(140, 135, 45, 57);
        gfx_Line(140, 135, 162, 95);
        gfx_Line(162, 95, 185, 135);

        /* Lampadaire */
        gfx_SetColor(COLOR_GREY_DARK);
        gfx_Line(75, 140, 75, 192);
        gfx_Line(75, 140, 71, 144);
        gfx_SetColor(COLOR_GOLD_SOUL);
        gfx_FillRectangle(69, 145, 5, 6);
        gfx_SetColor(COLOR_WHITE);
        gfx_FillRectangle(70, 147, 3, 3);

        /* Puits */
        gfx_SetColor(COLOR_GREY_LIGHT);
        gfx_Line(262, 192, 276, 150);
        gfx_Line(300, 192, 286, 150);
        gfx_Line(276, 150, 286, 150);
        gfx_Circle(281, 152, 4);
        gfx_SetColor(COLOR_WHITE);
        for (int cy = 156; cy < 240; cy += 4) gfx_Line(281, cy, 281, cy + 2);

    } else if (current_room_id == ROOM_CROSSROADS_SHAFT) {
        /* Grand puits */
        gfx_SetColor(COLOR_BLUE_DARK);
        gfx_FillRectangle(50, 16, 14, 90);
        gfx_FillRectangle(130, 20, 18, 70);
        gfx_SetColor(COLOR_GREY_LIGHT);
        for (int cy = 0; cy < 120; cy += 4) gfx_Line(281, cy, 281, cy + 2);

    } else if (current_room_id == ROOM_FALSE_KNIGHT) {
        /* Arène du Faux Chevalier : piliers brisés */
        gfx_SetColor(COLOR_BLUE_DARK);
        gfx_FillRectangle(30, 16, 20, 160);
        gfx_FillRectangle(270, 16, 20, 160);

    } else if (current_room_id == ROOM_SHAMAN_TEMPLE) {
        /* Monticule Ancestral : coquille d'escargot géante */
        gfx_SetColor(COLOR_PURPLE_SHADOW);
        gfx_FillCircle(150, 120, 45);
        gfx_SetColor(COLOR_CYAN_GLOW);
        gfx_Circle(150, 120, 45);
        gfx_Circle(150, 120, 30);
        gfx_SetTextFGColor(COLOR_CYAN_GLOW);
        gfx_PrintStringXY("MONTICULE ANCESTRAL", 80, 25);
        gfx_SetTextFGColor(COLOR_WHITE);
        gfx_PrintStringXY("Sort obtenu : Esprit Vengeur !", 60, 40);

    } else if (current_room_id == ROOM_GREENPATH_LAKE) {
        /* Greenpath */
        gfx_SetColor(COLOR_GREEN_DARK);
        gfx_FillRectangle(30, 16, 12, 170);
        gfx_FillRectangle(150, 16, 16, 180);
        gfx_FillRectangle(260, 16, 12, 170);
        gfx_SetColor(COLOR_GREEN_MOSS);
        gfx_Line(36, 16, 32, 90);
        gfx_Line(158, 16, 162, 115);
        gfx_Line(266, 16, 262, 85);

    } else if (current_room_id == ROOM_HORNET_ARENA) {
        /* Sanctuaire de Hornet */
        gfx_SetColor(COLOR_GREEN_DARK);
        gfx_FillRectangle(16, 16, 18, 176);
        gfx_SetColor(COLOR_GREEN_MOSS);
        gfx_Rectangle(16, 16, 18, 176);
        gfx_Line(20, 40, 30, 40);
        gfx_Line(20, 80, 30, 80);

        gfx_SetColor(COLOR_GREEN_DARK);
        gfx_FillRectangle(286, 16, 18, 176);
        gfx_SetColor(COLOR_GREEN_MOSS);
        gfx_Rectangle(286, 16, 18, 176);
        gfx_Line(290, 40, 300, 40);
        gfx_Line(290, 80, 300, 80);

        gfx_SetColor(COLOR_GREEN_MOSS);
        gfx_Line(34, 25, 286, 25);
    }

    /* Rendu des tuiles */
    for (int y = 0; y < MAP_HEIGHT; y++) {
        for (int x = 0; x < MAP_WIDTH; x++) {
            uint8_t t = current_room.tiles[y][x];
            if (t != TILE_EMPTY) {
                draw_tile(t, x * TILE_SIZE, y * TILE_SIZE, anim_frame);
            }
        }
    }
}

uint8_t get_tile(int tile_x, int tile_y) {
    if (tile_x < 0 || tile_x >= MAP_WIDTH || tile_y < 0 || tile_y >= MAP_HEIGHT) {
        return TILE_EMPTY;
    }
    return current_room.tiles[tile_y][tile_x];
}

uint8_t get_tile_at_pixel(int px, int py) {
    return get_tile(px / TILE_SIZE, py / TILE_SIZE);
}

bool is_solid_pixel(int px, int py) {
    uint8_t t = get_tile_at_pixel(px, py);
    return (t == TILE_SOLID || t == TILE_MOSS_SOLID || t == TILE_BREAKABLE || t == TILE_ELDER_BALDUR);
}

bool is_hazard_pixel(int px, int py, bool *is_spikes, bool *is_acid) {
    uint8_t t = get_tile_at_pixel(px, py);
    if (t == TILE_SPIKES) {
        if (is_spikes) *is_spikes = true;
        return true;
    }
    if (t == TILE_ACID) {
        if (is_acid) *is_acid = true;
        return true;
    }
    return false;
}

void set_tile(int tile_x, int tile_y, uint8_t tile_type) {
    if (tile_x >= 0 && tile_x < MAP_WIDTH && tile_y >= 0 && tile_y < MAP_HEIGHT) {
        current_room.tiles[tile_y][tile_x] = tile_type;
    }
}
