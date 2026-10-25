#include "gfx.h"
#include <string.h>
#include "np_text.h"

static color_t s_gfx_strip[SCREEN_W * STRIP_H];
color_t *gfx_buf = s_gfx_strip;
int gfx_y0, gfx_y1;
int gfx_clip_x0 = 0, gfx_clip_x1 = SCREEN_W;

void gfx_init(void) { gfx_buf = s_gfx_strip; }

void gfx_render(gfx_scene_t scene, void *ctx, int y0, int y1) {
  for (int y = y0; y < y1; y += STRIP_H) {
    gfx_y0 = y;
    gfx_y1 = NP_MIN(y + STRIP_H, y1);
    scene(ctx);
    np_push(0, y, SCREEN_W, gfx_y1 - y, gfx_buf);
  }
}

static inline color_t *px_at(int x, int y) { return gfx_buf + (y - gfx_y0) * SCREEN_W + x; }

color_t gfx_mix(color_t a, color_t b, int t) {
  uint32_t A = (a | (uint32_t)a << 16) & 0x07E0F81F, B = (b | (uint32_t)b << 16) & 0x07E0F81F;
  uint32_t M = ((A * (uint32_t)(32 - t) + B * (uint32_t)t) >> 5) & 0x07E0F81F;
  return (color_t)(M | M >> 16);
}

color_t gfx_rgb(uint32_t c) { return RGB((c >> 16) & 0xFF, (c >> 8) & 0xFF, c & 0xFF); }

uint32_t gfx_lerp888(uint32_t a, uint32_t b, int t) {
  uint32_t out = 0;
  for (int s = 0; s < 24; s += 8) {
    int ca = (a >> s) & 0xFF, cb = (b >> s) & 0xFF;
    out |= (uint32_t)((ca * (256 - t) + cb * t) >> 8) << s;
  }
  return out;
}

static bool clip(int *x, int *y, int *w, int *h) {
  int x0 = NP_MAX(*x, 0), y0 = NP_MAX(*y, gfx_y0);
  int x1 = NP_MIN(*x + *w, SCREEN_W), y1 = NP_MIN(*y + *h, gfx_y1);
  if (x1 <= x0 || y1 <= y0) return false;
  *x = x0, *y = y0, *w = x1 - x0, *h = y1 - y0;
  return true;
}

static void span(color_t *p, int n, color_t c) {
  if (n > 0 && ((uintptr_t)p & 2)) *p++ = c, n--;
  uint32_t two = c | (uint32_t)c << 16, *q = (uint32_t *)p;
  for (int i = 0; i < n / 2; i++) q[i] = two;
  if (n & 1) p[n - 1] = c;
}

void gfx_fill(int x, int y, int w, int h, color_t c) {
  if (!clip(&x, &y, &w, &h)) return;
  for (int j = 0; j < h; j++) span(px_at(x, y + j), w, c);
}

static void span_alpha(color_t *p, int n, color_t c, int t) {
  if (t >= 32) {
    span(p, n, c);
    return;
  }
  if (t <= 0) return;
  uint32_t C = ((c | (uint32_t)c << 16) & 0x07E0F81F) * (uint32_t)t;
  for (int i = 0; i < n; i++) {
    uint32_t A = (p[i] | (uint32_t)p[i] << 16) & 0x07E0F81F;
    uint32_t M = ((A * (uint32_t)(32 - t) + C) >> 5) & 0x07E0F81F;
    p[i] = (color_t)(M | M >> 16);
  }
}

void gfx_fill_alpha(int x, int y, int w, int h, color_t c, int a) {
  if (!clip(&x, &y, &w, &h)) return;
  int t = (a + 4) >> 3;
  for (int j = 0; j < h; j++) span_alpha(px_at(x, y + j), w, c, t);
}

void gfx_vgrad(int x, int y, int w, int h, uint32_t top, uint32_t bottom) {
  int x0 = x, y0 = y, h0 = h;
  if (!clip(&x, &y, &w, &h)) return;
  (void)x0;
  for (int j = 0; j < h; j++) {
    int row = y + j;
    int t = h0 > 1 ? (row - y0) * 256 / (h0 - 1) : 0;
    uint32_t c = gfx_lerp888(top, bottom, t);
    span(px_at(x, row), w, gfx_rgb(c));
  }
}

static inline int int_isqrt(int n) {
  if (n <= 0) return 0;
  int x = 0;
  while ((x + 1) * (x + 1) <= n) x++;
  return x;
}

static inline int corner_cut(int j, int h, int r) {
  if (r <= 0) return 0;
  int dy = 0;
  if (j < r) dy = r - 1 - j;
  else if (j >= h - r) dy = j - (h - r);
  else return 0;
  int dx2 = r * r - dy * dy;
  if (dx2 < 0) dx2 = 0;
  return r - int_isqrt(dx2);
}

void gfx_rrect(int x, int y, int w, int h, int r, color_t c, int a) {
  if (w <= 0 || h <= 0) return;
  if (2 * r > w) r = w / 2;
  if (2 * r > h) r = h / 2;
  int ya = NP_MAX(y, gfx_y0), yb = NP_MIN(y + h, gfx_y1);
  int t = (a + 4) >> 3;
  for (int row = ya; row < yb; row++) {
    int cut = corner_cut(row - y, h, r);
    int s0 = NP_MAX(x + cut, 0), s1 = NP_MIN(x + w - cut, SCREEN_W);
    if (s1 > s0) span_alpha(px_at(s0, row), s1 - s0, c, t);
  }
}

void gfx_rrect_outline(int x, int y, int w, int h, int r, int th, color_t c, int a) {
  if (w <= 0 || h <= 0 || th <= 0) return;
  if (2 * r > w) r = w / 2;
  if (2 * r > h) r = h / 2;
  int ya = NP_MAX(y, gfx_y0), yb = NP_MIN(y + h, gfx_y1);
  int t = (a + 4) >> 3;
  int ri = r > th ? r - th : 0;
  for (int row = ya; row < yb; row++) {
    int j = row - y;
    int cut_out = corner_cut(j, h, r);
    if (j < th || j >= h - th) {
      int s0 = NP_MAX(x + cut_out, 0), s1 = NP_MIN(x + w - cut_out, SCREEN_W);
      if (s1 > s0) span_alpha(px_at(s0, row), s1 - s0, c, t);
    } else {
      int cut_in = corner_cut(j - th, h - 2 * th, ri);
      int left_w = th + (cut_in > cut_out ? cut_in - cut_out : 0);
      int lx0 = NP_MAX(x + cut_out, 0), lx1 = NP_MIN(x + cut_out + left_w, SCREEN_W);
      if (lx1 > lx0) span_alpha(px_at(lx0, row), lx1 - lx0, c, t);
      
      int rx0 = NP_MAX(x + w - cut_out - left_w, 0), rx1 = NP_MIN(x + w - cut_out, SCREEN_W);
      if (rx1 > rx0 && rx0 >= lx1) span_alpha(px_at(rx0, row), rx1 - rx0, c, t);
    }
  }
}

void gfx_shadow(int x, int y, int w, int h, int r, int blur, int a) {
  (void)x; (void)y; (void)w; (void)h; (void)r; (void)blur; (void)a;
}

void gfx_circle(int cx, int cy, int r, color_t c, int a) {
  gfx_rrect(cx - r, cy - r, 2 * r, 2 * r, r, c, a);
}

void gfx_image(const uint8_t *idx, const color_t *pal, int ncolors, int sw, int sh, int dx, int dy, int dw, int dh,
               int radius, int dim) {
  if (dw <= 0 || dh <= 0) return;
  int ya = NP_MAX(dy, gfx_y0), yb = NP_MIN(dy + dh, gfx_y1);
  if (ya >= yb || dx >= SCREEN_W || dx + dw <= 0) return;
  color_t dimmed[256];
  if (dim > 0) {
    int t = (dim + 4) >> 3;
    for (int i = 0; i < ncolors && i < 256; i++) dimmed[i] = gfx_mix(pal[i], 0, t);
    pal = dimmed;
  }
  if (2 * radius > dw) radius = dw / 2;
  if (2 * radius > dh) radius = dh / 2;
  uint32_t step = ((uint32_t)sw << 16) / (uint32_t)dw;
  int x0 = NP_MAX(dx, gfx_clip_x0), x1 = NP_MIN(dx + dw, gfx_clip_x1);
  for (int row = ya; row < yb; row++) {
    int j = row - dy;
    const uint8_t *src = idx + (uint32_t)(j * sh / dh) * sw;
    int cut = corner_cut(j, dh, radius);
    int in0 = cut, in1 = dw - cut;
    color_t *p = px_at(0, row);
    int a0 = NP_MAX(x0, dx + in0), a1 = NP_MIN(x1, dx + in1);
    uint32_t fx = (uint32_t)(a0 - dx) * step;
    for (int x = a0; x < a1; x++, fx += step) p[x] = pal[src[fx >> 16]];
  }
}

void gfx_mask(const uint8_t *mask, int w, int h, int x, int y, color_t c, int a) {
  int ya = NP_MAX(y, gfx_y0), yb = NP_MIN(y + h, gfx_y1);
  for (int row = ya; row < yb; row++) {
    int j = row - y;
    for (int i = 0; i < w; i++) {
      int px = x + i;
      if (px < 0 || px >= SCREEN_W) continue;
      int n = j * w + i;
      int cov = (mask[n >> 1] >> ((n & 1) * 4)) & 15;
      if (!cov) continue;
      int k = (cov * a + 60) / 120;  /* 0..32 */
      color_t *p = px_at(px, row);
      *p = gfx_mix(*p, c, NP_MIN(k, 32));
    }
  }
}

void gfx_corners(int x, int y, int w, int h, int r, color_t c) {
  if (2 * r > w) r = w / 2;
  if (2 * r > h) r = h / 2;
  int ya = NP_MAX(y, gfx_y0), yb = NP_MIN(y + h, gfx_y1);
  for (int row = ya; row < yb; row++) {
    int cut = corner_cut(row - y, h, r);
    if (cut <= 0) continue;
    int xl0 = NP_MAX(x, 0), xl1 = NP_MIN(x + cut, SCREEN_W);
    if (xl1 > xl0) span(px_at(xl0, row), xl1 - xl0, c);
    int xr0 = NP_MAX(x + w - cut, 0), xr1 = NP_MIN(x + w, SCREEN_W);
    if (xr1 > xr0) span(px_at(xr0, row), xr1 - xr0, c);
  }
}

void gfx_icon(const np_icon_t *icon, int x, int y, color_t c, int a) { gfx_mask(icon->data, icon->w, icon->h, x, y, c, a); }

static const np_glyph_t *glyph(const np_font_t *f, char ch) {
  unsigned i = (unsigned char)ch - f->first;
  return i < f->count ? &f->glyphs[i] : &f->glyphs['?' - f->first];
}

/* Language builds (games/common/np_text.h): the letter at *s, *s moved past it; its glyph, or NULL
 * for one of the 12-pixel font (Chinese) */
static const np_glyph_t *glyph_at(const np_font_t *f, const char **s, uint32_t *cp) {
  if (!NP_TEXT_EXTRA || (uint8_t)**s < 0x80) {
    *cp = (uint8_t)**s;
    return glyph(f, *(*s)++);
  }
  *cp = np_utf8(s);
  for (int k = 0; k < np_font_extra_count; k++)
    if (np_font_extra[k] == *cp) return &f->glyphs[95 + k];
  return np_xglyph(*cp) ? NULL : &f->glyphs['?' - f->first];
}
/* the 12-pixel font's pixels: twice as big for the title font */
static int xscale(const np_font_t *f) { return f->ascent >= 16 ? 2 : 1; }
typedef struct {
  color_t c;
  int a;
} xplot_t;
static void xplot(int x, int y, void *ctx) {
  const xplot_t *p = ctx;
  if (x < 0 || x >= SCREEN_W || y < gfx_y0 || y >= gfx_y1) return;
  color_t *q = px_at(x, y);
  *q = gfx_mix(*q, p->c, NP_MIN((p->a * 32 + 60) / 120, 32));
}

int gfx_text(const np_font_t *f, int x, int baseline, const char *s, color_t c, int a) {
  int top = baseline - f->ascent, bottom = baseline + f->descent;
  bool visible = bottom > gfx_y0 && top < gfx_y1;
  while (*s) {
    uint32_t cp;
    const np_glyph_t *g = glyph_at(f, &s, &cp);
    if (!g) { /* (NP_TEXT_EXTRA only) */
      xplot_t p = {c, a};
      int sc = xscale(f);
      x += visible ? np_xdraw(cp, x, baseline - 10 * sc, sc, xplot, &p) : np_xadvance(cp, sc);
      continue;
    }
    if (visible && g->w) gfx_mask(f->data + g->offset, g->w, g->h, x + g->x, baseline + g->y, c, a);
    x += g->advance;
  }
  return x;
}

static int advance_at(const np_font_t *f, const char **s) {
  uint32_t cp;
  const np_glyph_t *g = glyph_at(f, s, &cp);
  return g ? g->advance : np_xadvance(cp, xscale(f));
}

int gfx_text_width(const np_font_t *f, const char *s) {
  int w = 0;
  while (*s) w += advance_at(f, &s);
  return w;
}

void gfx_text_center(const np_font_t *f, int cx, int baseline, const char *s, color_t c, int a) {
  gfx_text(f, cx - gfx_text_width(f, s) / 2, baseline, s, c, a);
}

void gfx_text_right(const np_font_t *f, int rx, int baseline, const char *s, color_t c, int a) {
  gfx_text(f, rx - gfx_text_width(f, s), baseline, s, c, a);
}

int gfx_paragraph(const np_font_t *f, int cx, int baseline, int width, int line, const char *s, color_t c, int a) {
  char buf[96];
  while (*s) {
    /* take as many words as fit (in Chinese, as many letters: a line may end after any of them) */
    int n = 0, last_space = -1, wpx = 0;
    while (s[n] && s[n] != '\n' && n < (int)sizeof(buf) - 4) {
      const char *p = s + n;
      uint32_t first = (uint8_t)*p;
      wpx += advance_at(f, &p);
      int len = (int)(p - (s + n));
      if (first == ' ') last_space = n;
      if (wpx > width && last_space > 0) {
        n = last_space;
        break;
      }
      if (NP_TEXT_EXTRA && first >= 0xE0 && wpx <= width) last_space = n + len; /* (after a Chinese letter) */
      n += len;
    }
    memcpy(buf, s, (size_t)n);
    buf[n] = 0;
    gfx_text_center(f, cx, baseline, buf, c, a);
    baseline += line;
    s += n;
    while (*s == ' ' || *s == '\n') s++;
  }
  return baseline;
}
