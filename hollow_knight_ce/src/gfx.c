#include "gfx.h"
#include <math.h>

#define RGB1555(r, g, b) (((((r) & 31) << 10) | (((g) & 31) << 5) | ((b) & 31)))

static const uint16_t game_palette[16] = {
    RGB1555(0, 0, 0),    /* 0: Transparent */
    RGB1555(2, 2, 3),    /* 1: Noir / Vide */
    RGB1555(31, 31, 31), /* 2: Blanc pur (Masque, yeux, fil) */
    RGB1555(8, 9, 11),   /* 3: Gris sombre (Roche, corps) */
    RGB1555(20, 20, 22), /* 4: Gris clair (Aiguille, pierre) */
    RGB1555(3, 5, 12),   /* 5: Bleu sombre (Grottes, cape) */
    RGB1555(12, 17, 26), /* 6: Bleu-gris pâle */
    RGB1555(6, 18, 8),   /* 7: Vert mousse clair */
    RGB1555(2, 9, 4),    /* 8: Vert sombre feuillage */
    RGB1555(10, 28, 4),  /* 9: Vert acide fluorescent */
    RGB1555(25, 4, 6),   /* 10: Rouge cape Hornet */
    RGB1555(14, 2, 3),   /* 11: Rouge sombre ombres */
    RGB1555(30, 26, 12), /* 12: Doré âme / banc */
    RGB1555(10, 28, 30), /* 13: Cyan luminescence */
    RGB1555(31, 16, 2),  /* 14: Orange infection */
    RGB1555(12, 6, 18)   /* 15: Violet obscurité */
};

void init_graphics(void) {
    gfx_Begin();
    gfx_SetDrawBuffer();
    gfx_SetPalette(game_palette, sizeof(game_palette), 0);
    gfx_SetTransparentColor(COLOR_TRANSPARENT);
}

void render_hud(int masks, int max_masks, int soul, int max_soul, bool has_dash) {
    (void)has_dash;
    /* 1. Vase d'âme (Cercle à gauche) */
    int orb_x = 18;
    int orb_y = 18;
    int orb_r = 10;
    
    /* Contour de l'orbe */
    gfx_SetColor(COLOR_GREY_LIGHT);
    gfx_Circle(orb_x, orb_y, orb_r);
    gfx_Circle(orb_x, orb_y, orb_r + 1);

    /* Remplissage de l'âme */
    int fill_h = (soul * (orb_r * 2 - 2)) / max_soul;
    if (fill_h > 0) {
        gfx_SetColor(COLOR_WHITE);
        int start_y = orb_y + orb_r - 1 - fill_h;
        for (int y = start_y; y <= orb_y + orb_r - 1; y++) {
            int dy = y - orb_y;
            int dx = (int)sqrt((double)(orb_r * orb_r - dy * dy));
            if (dx > 1) {
                gfx_Line(orb_x - dx + 1, y, orb_x + dx - 1, y);
            }
        }
    }

    /* 2. Masques de vie (Petites icônes blanches) */
    int mask_start_x = 36;
    int mask_y = 12;
    for (int i = 0; i < max_masks; i++) {
        int mx = mask_start_x + i * 14;
        if (i < masks) {
            /* Masque plein (Blanc) */
            gfx_SetColor(COLOR_WHITE);
            gfx_FillRectangle(mx + 2, mask_y + 1, 7, 9);
            gfx_FillRectangle(mx + 1, mask_y + 3, 9, 6);
            /* Cornes */
            gfx_Line(mx + 2, mask_y + 1, mx + 1, mask_y - 2);
            gfx_Line(mx + 8, mask_y + 1, mx + 9, mask_y - 2);
            /* Yeux noirs */
            gfx_SetColor(COLOR_BLACK);
            gfx_FillRectangle(mx + 3, mask_y + 4, 2, 3);
            gfx_FillRectangle(mx + 6, mask_y + 4, 2, 3);
        } else {
            /* Masque brisé (Gris avec fissure) */
            gfx_SetColor(COLOR_GREY_DARK);
            gfx_Rectangle(mx + 2, mask_y + 1, 7, 9);
            gfx_Line(mx + 5, mask_y + 2, mx + 4, mask_y + 6);
            gfx_Line(mx + 4, mask_y + 6, mx + 6, mask_y + 9);
        }
    }
}

void draw_tile(uint8_t tile_type, int x, int y, uint8_t anim_frame) {
    switch (tile_type) {
        case TILE_SOLID:
            /* Roche sombre de Hallownest */
            gfx_SetColor(COLOR_GREY_DARK);
            gfx_FillRectangle(x, y, TILE_SIZE, TILE_SIZE);
            gfx_SetColor(COLOR_BLUE_DARK);
            gfx_Rectangle(x, y, TILE_SIZE, TILE_SIZE);
            gfx_SetColor(COLOR_GREY_LIGHT);
            gfx_Line(x + 2, y + 2, x + 5, y + 2);
            gfx_Line(x + 10, y + 12, x + 14, y + 12);
            break;

        case TILE_MOSS_SOLID:
            /* Roche couverte de mousse de Greenpath */
            gfx_SetColor(COLOR_GREEN_DARK);
            gfx_FillRectangle(x, y, TILE_SIZE, TILE_SIZE);
            gfx_SetColor(COLOR_GREEN_MOSS);
            gfx_FillRectangle(x, y, TILE_SIZE, 4);
            /* Touffes d'herbe qui dépassent */
            gfx_Line(x + 2, y, x + 1, y - 2);
            gfx_Line(x + 7, y, x + 8, y - 3);
            gfx_Line(x + 12, y, x + 11, y - 2);
            break;

        case TILE_ONEWAY:
            /* Plateforme traversable */
            gfx_SetColor(COLOR_GREY_LIGHT);
            gfx_FillRectangle(x, y, TILE_SIZE, 3);
            gfx_SetColor(COLOR_GREY_DARK);
            gfx_Line(x, y + 3, x + TILE_SIZE - 1, y + 3);
            break;

        case TILE_SPIKES:
            /* Piquants métalliques acérés */
            gfx_SetColor(COLOR_WHITE);
            gfx_Line(x + 2, y + 15, x + 4, y + 2);
            gfx_Line(x + 4, y + 2, x + 6, y + 15);
            gfx_Line(x + 9, y + 15, x + 11, y + 2);
            gfx_Line(x + 11, y + 2, x + 13, y + 15);
            gfx_SetColor(COLOR_GREY_LIGHT);
            gfx_Line(x + 3, y + 15, x + 5, y + 3);
            gfx_Line(x + 10, y + 15, x + 12, y + 3);
            break;

        case TILE_ACID:
            /* Lac d'acide de Greenpath (Animé) */
            gfx_SetColor(COLOR_GREEN_DARK);
            gfx_FillRectangle(x, y + 3, TILE_SIZE, TILE_SIZE - 3);
            gfx_SetColor(COLOR_ACID_GREEN);
            int wave = (anim_frame + x) % 8;
            gfx_Line(x, y + 2 + (wave > 4 ? 1 : 0), x + TILE_SIZE - 1, y + 2 + (wave > 4 ? 0 : 1));
            /* Bulles d'acide */
            if ((anim_frame + x) % 17 == 0) {
                gfx_SetColor(COLOR_WHITE);
                gfx_FillRectangle(x + 6, y + 6, 2, 2);
            }
            break;

        case TILE_BENCH:
            /* Banc en fer forgé de repos */
            gfx_SetColor(COLOR_GREY_LIGHT);
            gfx_Line(x, y + 10, x + 15, y + 10);
            gfx_Line(x + 2, y + 10, x + 2, y + 15);
            gfx_Line(x + 13, y + 10, x + 13, y + 15);
            gfx_Line(x + 1, y + 6, x + 14, y + 6);
            /* Dossier courbé */
            gfx_Line(x + 3, y + 3, x + 12, y + 3);
            gfx_SetColor(COLOR_CYAN_GLOW);
            gfx_FillRectangle(x + 7, y + 2, 2, 2); /* Petite lueur */
            break;

        case TILE_BREAKABLE:
            /* Mur ou barricade fissurée */
            gfx_SetColor(COLOR_GREY_DARK);
            gfx_FillRectangle(x, y, TILE_SIZE, TILE_SIZE);
            gfx_SetColor(COLOR_BLACK);
            gfx_Line(x + 4, y + 2, x + 7, y + 8);
            gfx_Line(x + 7, y + 8, x + 12, y + 14);
            gfx_Line(x + 7, y + 8, x + 3, y + 12);
            break;

        case TILE_ELDER_BALDUR:
            /* Grand Baldur roulé en boule bloquant la route de Greenpath */
            gfx_SetColor(COLOR_GREY_DARK);
            gfx_FillCircle(x + 8, y + 8, 7);
            gfx_SetColor(COLOR_ORANGE_INFECTION);
            gfx_FillCircle(x + 8, y + 8, 4);
            gfx_SetColor(COLOR_WHITE);
            gfx_Circle(x + 8, y + 8, 7);
            break;

        default:
            break;
    }
}

void draw_knight(int x, int y, bool facing_right, int state, int anim_frame, bool hurt_flash) {
    if (hurt_flash && (anim_frame % 4 < 2)) return;

    /* Couleur de la cape selon ombre */
    uint8_t cloak_color = COLOR_BLUE_DARK;
    uint8_t mask_color = COLOR_WHITE;

    /* Corps / Cape */
    int leg_offset = (state == 1) ? ((anim_frame / 4) % 2) : 0; // State 1 = Run
    gfx_SetColor(cloak_color);
    gfx_FillRectangle(x + 2, y + 9, 8, 8);
    gfx_FillRectangle(x + 3, y + 16 - leg_offset, 6, 2);

    /* Masque blanc */
    gfx_SetColor(mask_color);
    gfx_FillRectangle(x + 2, y + 2, 8, 7);
    gfx_FillRectangle(x + 1, y + 3, 10, 5);

    /* Cornes iconiques du Chevalier */
    if (facing_right) {
        /* Corne arrière */
        gfx_Line(x + 3, y + 2, x + 2, y - 4);
        gfx_Line(x + 2, y - 4, x + 1, y - 2);
        /* Corne avant */
        gfx_Line(x + 7, y + 2, x + 9, y - 4);
        gfx_Line(x + 9, y - 4, x + 8, y - 2);
        /* Yeux noirs */
        gfx_SetColor(COLOR_BLACK);
        gfx_FillRectangle(x + 5, y + 4, 2, 3);
        gfx_FillRectangle(x + 8, y + 4, 2, 3);
    } else {
        /* Corne avant */
        gfx_Line(x + 4, y + 2, x + 2, y - 4);
        gfx_Line(x + 2, y - 4, x + 3, y - 2);
        /* Corne arrière */
        gfx_Line(x + 8, y + 2, x + 9, y - 4);
        gfx_Line(x + 9, y - 4, x + 10, y - 2);
        /* Yeux noirs */
        gfx_SetColor(COLOR_BLACK);
        gfx_FillRectangle(x + 2, y + 4, 2, 3);
        gfx_FillRectangle(x + 5, y + 4, 2, 3);
    }
}

void draw_slash(int x, int y, int direction, int frame) {
    (void)frame;
    gfx_SetColor(COLOR_WHITE);
    if (direction == 0) {
        /* Coup vers la droite */
        gfx_Line(x, y + 6, x + 12, y);
        gfx_Line(x + 12, y, x + 16, y + 8);
        gfx_Line(x + 16, y + 8, x + 8, y + 14);
        gfx_SetColor(COLOR_CYAN_GLOW);
        gfx_Line(x + 2, y + 6, x + 11, y + 2);
    } else if (direction == 1) {
        /* Coup vers la gauche */
        gfx_Line(x, y + 6, x - 12, y);
        gfx_Line(x - 12, y, x - 16, y + 8);
        gfx_Line(x - 16, y + 8, x - 8, y + 14);
        gfx_SetColor(COLOR_CYAN_GLOW);
        gfx_Line(x - 2, y + 6, x - 11, y + 2);
    } else if (direction == 2) {
        /* Coup vers le haut */
        gfx_Line(x - 8, y, x, y - 14);
        gfx_Line(x, y - 14, x + 8, y);
        gfx_SetColor(COLOR_CYAN_GLOW);
        gfx_Line(x - 6, y + 1, x, y - 11);
    } else if (direction == 3) {
        /* Coup vers le bas (Pogo !) */
        gfx_Line(x - 8, y, x, y + 14);
        gfx_Line(x, y + 14, x + 8, y);
        gfx_SetColor(COLOR_CYAN_GLOW);
        gfx_Line(x - 6, y - 1, x, y + 11);
    }
}

void draw_crawlid(int x, int y, bool facing_right, int anim_frame) {
    /* Coquille bombée sombre */
    gfx_SetColor(COLOR_GREY_DARK);
    gfx_FillRectangle(x + 2, y + 2, 12, 6);
    gfx_SetColor(COLOR_GREY_LIGHT);
    gfx_Line(x + 4, y + 3, x + 11, y + 3);

    /* Pattes qui bougent */
    gfx_SetColor(COLOR_BLACK);
    int leg_shift = (anim_frame / 4) % 2;
    gfx_Line(x + 3, y + 8, x + 2 + leg_shift, y + 10);
    gfx_Line(x + 7, y + 8, x + 8 - leg_shift, y + 10);
    gfx_Line(x + 11, y + 8, x + 12 + leg_shift, y + 10);

    /* Tête */
    int hx = facing_right ? (x + 13) : (x + 1);
    gfx_SetColor(COLOR_BLACK);
    gfx_FillRectangle(hx, y + 5, 2, 3);
}

void draw_vengefly(int x, int y, bool facing_right, int anim_frame) {
    /* Ailes translucides rapides */
    gfx_SetColor(COLOR_GREY_LIGHT);
    int wing_lift = (anim_frame % 4 < 2) ? 4 : 0;
    gfx_Line(x + 6, y + 3, x + 2, y - 2 + wing_lift);
    gfx_Line(x + 8, y + 3, x + 12, y - 2 + wing_lift);

    /* Corps sombre */
    gfx_SetColor(COLOR_GREY_DARK);
    gfx_FillRectangle(x + 4, y + 4, 7, 7);

    /* Gros œil orange de l'Infection */
    gfx_SetColor(COLOR_ORANGE_INFECTION);
    int eye_x = facing_right ? (x + 9) : (x + 4);
    gfx_FillRectangle(eye_x, y + 5, 2, 2);
    /* Petite mandibule */
    gfx_SetColor(COLOR_WHITE);
    gfx_Line(eye_x, y + 9, eye_x + (facing_right ? 2 : -2), y + 11);
}

void draw_mosscreep(int x, int y, int anim_frame) {
    /* Buisson de mousse mouvant */
    gfx_SetColor(COLOR_GREEN_DARK);
    gfx_FillRectangle(x + 2, y + 3, 12, 8);
    gfx_SetColor(COLOR_GREEN_MOSS);
    gfx_Line(x + 4, y + 2, x + 11, y + 2);
    gfx_Line(x + 2, y + 4, x + 13, y + 4);

    /* Petits yeux noirs curieux */
    gfx_SetColor(COLOR_BLACK);
    int blink = (anim_frame % 30 == 0) ? 0 : 2;
    gfx_FillRectangle(x + 5, y + 6, 1, blink);
    gfx_FillRectangle(x + 9, y + 6, 1, blink);
}

void draw_hornet(int x, int y, bool facing_right, int action_state, int frame, bool hurt_flash) {
    if (hurt_flash && (frame % 4 < 2)) return;

    /* action_state:
       0 = Idle/Walk, 1 = Lunge/Dash, 2 = Needle Throw, 3 = Gossamer Storm, 4 = Aerial Dive, 5 = Stagger
    */

    if (action_state == 5) {
        /* Stagger : Hornet à genoux, essoufflée */
        gfx_SetColor(COLOR_RED_CLOAK);
        gfx_FillRectangle(x + 2, y + 10, 14, 10);
        gfx_SetColor(COLOR_WHITE);
        gfx_FillRectangle(x + 4, y + 7, 8, 6);
        gfx_SetColor(COLOR_BLACK);
        gfx_FillRectangle(x + (facing_right ? 8 : 5), y + 9, 2, 2);
        /* Cornes courbées vers le sol */
        gfx_SetColor(COLOR_WHITE);
        gfx_Line(x + 5, y + 7, x + 2, y + 3);
        gfx_Line(x + 10, y + 7, x + 13, y + 4);
        return;
    }

    /* 1. Robe / Cape Rouge Vive */
    gfx_SetColor(COLOR_RED_CLOAK);
    if (action_state == 1) {
        /* Lunge (Fend l'air horizontalement) */
        gfx_FillRectangle(x + 2, y + 8, 16, 8);
        gfx_SetColor(COLOR_RED_DARK);
        gfx_Line(x + 2, y + 16, x + 18, y + 16);
    } else {
        /* Silhouette évasée standard */
        gfx_FillRectangle(x + 3, y + 8, 10, 10);
        gfx_FillRectangle(x + 1, y + 13, 14, 7);
        gfx_SetColor(COLOR_RED_DARK);
        gfx_Line(x + 1, y + 20, x + 14, y + 20);
    }

    /* 2. Masque blanc ovale épuré */
    gfx_SetColor(COLOR_WHITE);
    int head_x = x + 4;
    int head_y = y + 2;
    gfx_FillRectangle(head_x, head_y, 8, 8);
    gfx_FillRectangle(head_x - 1, head_y + 2, 10, 5);

    /* 3. Yeux noirs en amande inclinés */
    gfx_SetColor(COLOR_BLACK);
    if (facing_right) {
        gfx_Line(head_x + 4, head_y + 3, head_x + 6, head_y + 5);
        gfx_Line(head_x + 6, head_y + 5, head_x + 5, head_y + 6);
    } else {
        gfx_Line(head_x + 3, head_y + 3, head_x + 1, head_y + 5);
        gfx_Line(head_x + 1, head_y + 5, head_x + 2, head_y + 6);
    }

    /* 4. Cornes longues et pointues de Hornet */
    gfx_SetColor(COLOR_WHITE);
    if (facing_right) {
        gfx_Line(head_x + 2, head_y, head_x - 1, head_y - 6);
        gfx_Line(head_x - 1, head_y - 6, head_x, head_y - 8);

        gfx_Line(head_x + 6, head_y, head_x + 8, head_y - 6);
        gfx_Line(head_x + 8, head_y - 6, head_x + 9, head_y - 8);
    } else {
        gfx_Line(head_x + 1, head_y, head_x - 1, head_y - 6);
        gfx_Line(head_x - 1, head_y - 6, head_x - 2, head_y - 8);

        gfx_Line(head_x + 5, head_y, head_x + 8, head_y - 6);
        gfx_Line(head_x + 8, head_y - 6, head_x + 7, head_y - 8);
    }

    /* 5. Aiguille tenue à la main (si pas en train de la projeter) */
    if (action_state != 2) {
        gfx_SetColor(COLOR_GREY_LIGHT);
        if (action_state == 1) { // Lunge
            int nx = facing_right ? (x + 18) : (x - 8);
            gfx_Line(x + (facing_right ? 12 : 3), y + 10, nx + (facing_right ? 10 : -2), y + 10);
            gfx_SetColor(COLOR_WHITE);
            gfx_Line(nx + (facing_right ? 10 : -2), y + 10, nx + (facing_right ? 14 : -6), y + 10);
        } else if (action_state == 4) { // Aerial Dive
            int dir = facing_right ? 1 : -1;
            gfx_Line(x + 8, y + 16, x + 8 + dir * 12, y + 28);
        } else {
            /* Au repos sur l'épaule */
            int dir = facing_right ? -1 : 1;
            gfx_Line(x + 8, y + 12, x + 8 + dir * 8, y - 2);
        }
    }
}

void draw_hornet_needle(int x, int y, int target_x, int target_y, bool returning) {
    (void)returning;
    /* Fil de soie argenté reliant Hornet à son aiguille */
    gfx_SetColor(COLOR_WHITE);
    gfx_Line(x, y, target_x, target_y);

    /* Aiguille géante projetée */
    gfx_SetColor(COLOR_GREY_LIGHT);
    bool right = target_x >= x;
    int nx = target_x + (right ? 14 : -14);
    gfx_Line(target_x, target_y - 2, nx, target_y);
    gfx_Line(target_x, target_y + 2, nx, target_y);
    gfx_Line(target_x - (right ? 4 : -4), target_y, nx, target_y);

    /* Pointe brillante */
    gfx_SetColor(COLOR_WHITE);
    gfx_FillRectangle(nx - 1, target_y - 1, 3, 3);
}

void draw_thread_sphere(int x, int y, int radius, int frame) {
    /* Gossamer Storm: Tempête de fils de soie autour de Hornet */
    gfx_SetColor(COLOR_WHITE);
    int step = 6;
    for (int a = 0; a < 360; a += 45) {
        double rad = (a + (frame * 15)) * 3.14159 / 180.0;
        int px1 = x + (int)(cos(rad) * radius);
        int py1 = y + (int)(sin(rad) * radius);
        double rad2 = rad + 2.0;
        int px2 = x + (int)(cos(rad2) * (radius - step));
        int py2 = y + (int)(sin(rad2) * (radius - step));
        gfx_Line(px1, py1, px2, py2);
    }
    gfx_SetColor(COLOR_CYAN_GLOW);
    gfx_Circle(x, y, radius);
}
