/* MW3 BLES01431 1.24 Spec Ops overlay: enemy ESP, aimbot, menu, HUD panel, watermark.
 * Compiled with clang and linked into the unused tail of the text segment (see build.py).
 * No initialised writable data: everything lives in struct state (zero at boot). */
typedef unsigned char u8; typedef unsigned short u16; typedef unsigned int u32; typedef int s32;
typedef unsigned long u64;

#define P(a)    ((u64)(u32)(a))
#define U8(a)   (*(volatile u8  *)P(a))
#define U16(a)  (*(volatile u16 *)P(a))
#define U32(a)  (*(volatile u32 *)P(a))
#define S32(a)  (*(volatile s32 *)P(a))
#define F32(a)  (*(volatile float *)P(a))

/* ---- game functions (adapters in stubs.s) ---- */
extern void  g_DrawRect(float x, float y, float w, float h, float s0, float t0, float s1, float t1,
                        const float *color, u64 material);
extern void  g_DrawQuad(const float *verts, const float *color, u64 material);
extern void  g_DrawText(const char *text, s32 maxChars, u64 font, float x, float y, float sx, float sy,
                        float rot, const float *color, s32 style);
extern s32   g_TextWidth(const char *text, s32 maxChars, u64 font);
extern u32   g_ScrPlace(s32 localClient);
extern u32   g_ClientDObj(s32 entnum, s32 localClient);
extern s32   g_TagPos(u64 cent, u64 dobj, s32 tag, float *out);
extern s32   g_Milliseconds(void);

/* ---- game data ---- */
#define GENT(i)     (0x10EEAD8u + (u32)(i) * 0x270)
#define CENT(i)     (0x7560DCu + (u32)(i) * 0x188)
#define CG(c)       (0x6E4AB4u + (u32)(c) * 0x38890)
#define CG_PS       0x15AF0
#define CG_REFDEF   0x208B0
#define CA_ANGLES(c) (0x851FFCu + (u32)(c) * 0xBE50 + 0x58)
#define CONN_STATE(c) S32(0x851CD8u + (u32)(c) * 0x198)
#define LEVEL       0x10E6128u
#define TAG_J_HEAD  U16(0x1693388)
#define MAT_WHITE   U32(0x874EFC)
#define SCREEN_W    S32(0x874ED0)
#define SCREEN_H    S32(0x874ED4)
#define GOD_OFF(cn) U32(0x25AC340u + (u32)(cn) * 16)      /* shared with cave.s */
#define DVAR_DRAWHUD U32(0x830D2C)

enum { O_BOX, O_LINE, O_HEALTH, O_DIST, O_VISONLY, O_AIM, O_BONE, O_SPEED, O_FOV, O_FIRE,
       O_DOT, O_PANEL, O_HIDEHUD, O_THEME, O_RAPID, O_RECOIL, O_AMMO, O_GOD, O_COUNT };
#define MAXE 40
enum { V_NONE, V_PLAIN, V_BUFFERED };                   /* enemy.vehicle */
#define HEALTH_BUFFER 20000                             /* _vehicle script: health += 20000, dead below that */
struct enemy { u16 num; u8 head, vehicle; float off[3]; s32 max, since; };
struct state {
    u32 init; u8 opt[20];
    u8 open, sel, l1, ads; u32 eaten;
    s32 lastMs; float anim, selY;
    s32 count, target[2]; float w, h;
    struct enemy e[MAXE];
};
#define G (*(struct state *)P(STATE))
_Static_assert(sizeof(struct state) <= 0x400, "state too large");
_Static_assert(O_COUNT <= sizeof(((struct state *)0)->opt), "too many settings");
/* the weapon hooks in stubs.s read these three directly, build.py passes their position */
_Static_assert(O_RAPID == OPT_RAPID && O_RECOIL == OPT_RECOIL && O_AMMO == OPT_AMMO, "fix OPT in build.py");
_Static_assert(__builtin_offsetof(struct state, opt) == 4, "fix OPT in build.py");

static const char *const V_ONOFF[] = { "Off", "On" };
static const char *const V_SHOW[]  = { "All enemies", "Visible only" };
static const char *const V_AIM[]   = { "Off", "While aiming", "Always" };
static const char *const V_BONE[]  = { "Head", "Body" };
static const char *const V_SPEED[] = { "Smooth", "Fast", "Instant" };
static const char *const V_FOV[]   = { "Narrow", "Medium", "Wide", "Everywhere" };
static const char *const V_THEME[] = { "Cyan", "Violet", "Lime", "Amber", "Red" };
static const struct item { const char *name; const char *const *val; u8 n, def; } ITEM[O_COUNT] = {
    { "Enemy boxes",    V_ONOFF, 2, 1 }, { "Snap lines",     V_ONOFF, 2, 1 },
    { "Health bars",    V_ONOFF, 2, 1 }, { "Distance",       V_ONOFF, 2, 1 },
    { "Show",           V_SHOW,  2, 0 }, { "Aimbot",         V_AIM,   3, 1 },
    { "Aim at",         V_BONE,  2, 0 }, { "Aim speed",      V_SPEED, 3, 1 },
    { "Aim range",      V_FOV,   4, 1 }, { "Auto fire",      V_ONOFF, 2, 0 },
    { "Center dot",     V_ONOFF, 2, 1 }, { "Status panel",   V_ONOFF, 2, 1 },
    { "Hide game HUD",  V_ONOFF, 2, 0 }, { "Color",          V_THEME, 5, 0 },
    { "Rapid fire",     V_ONOFF, 2, 1 }, { "No recoil",      V_ONOFF, 2, 1 },
    { "Unlimited ammo", V_ONOFF, 2, 1 }, { "God mode",       V_ONOFF, 2, 1 },
};
static const float THEME[5][3] = { { .20f,.85f,1.f }, { .66f,.45f,1.f }, { .55f,1.f,.35f },
                                   { 1.f,.72f,.20f }, { 1.f,.30f,.35f } };
static const float FOV[4] = { 8.f, 20.f, 45.f, 180.f };
static const float SPEED[3] = { .15f, .40f, 1.f };

/* ---- small helpers ---- */
static inline float fabsf_(float x) { return __builtin_fabsf(x); }
static inline float sqrtf_(float x) { return __builtin_sqrtf(x); }
static inline float minf(float a, float b) { return a < b ? a : b; }
static inline float maxf(float a, float b) { return a > b ? a : b; }
static int finite_(float x) { return x > -1e6f && x < 1e6f; }       /* false for NaN too */

static float atan2deg(float y, float x) {
    float ax = fabsf_(x), ay = fabsf_(y), m = maxf(ax, ay);
    if (m < 1e-6f) return 0.f;
    float t = minf(ax, ay) / m, add = 0.f;
    if (t > .41421356f) { t = (t - 1.f) / (t + 1.f); add = .78539816f; }
    float z = t * t;
    float a = add + t + t * z * (-.333329491539f + z * (.199777106478f + z * (-.138776856032f + z * .0805374449538f)));
    if (ay > ax) a = 1.57079633f - a;
    if (x < 0.f) a = 3.14159265f - a;
    a *= 57.2957795f;
    return y < 0.f ? -a : a;
}
static float wrap180(float a) {
    if (!finite_(a)) return 0.f;
    while (a > 180.f) a -= 360.f;
    while (a < -180.f) a += 360.f;
    return a;
}
static char *puts_(char *d, const char *s) { while (*s) *d++ = *s++; *d = 0; return d; }
static char *putn(char *d, s32 v) {
    char t[12]; int n = 0; u32 u = v < 0 ? -(u32)v : (u32)v;
    if (v < 0) *d++ = '-';
    do { t[n++] = '0' + u % 10; u /= 10; } while (u);
    while (n) *d++ = t[--n];
    *d = 0; return d;
}
static void setup(void) {
    if (G.init == 0x4D573301) return;
    for (int i = 0; i < O_COUNT; i++) G.opt[i] = ITEM[i].def;
    G.target[0] = G.target[1] = -1;
    G.init = 0x4D573301;
}
static int ptr_ok(u32 p) { return p >= 0x10000 && p < 0x40000000 && !(p & 3); }

/* ---- drawing, in render pixels ---- */
struct col { float c[4]; };
static struct col rgba(float r, float g, float b, float a) { return (struct col){ { r, g, b, a } }; }
static struct col accent(float a) { const float *t = THEME[G.opt[O_THEME] % 5]; return rgba(t[0], t[1], t[2], a); }
static void rect(float x, float y, float w, float h, struct col c) {
    if (w > 0.f && h > 0.f) g_DrawRect(x, y, w, h, 0.f, 0.f, 1.f, 1.f, c.c, MAT_WHITE);
}
static void line(float x0, float y0, float x1, float y1, float t, struct col c) {
    float dx = x1 - x0, dy = y1 - y0, l = sqrtf_(dx * dx + dy * dy);
    if (!(l > .5f)) return;
    float nx = dy / l * t * .5f, ny = -dx / l * t * .5f;
    float v[8] = { x0 + nx, y0 + ny, x1 + nx, y1 + ny, x1 - nx, y1 - ny, x0 - nx, y0 - ny };
    g_DrawQuad(v, c.c, MAT_WHITE);
}
static void panel(float x, float y, float w, float h, float r, struct col c) {
    float q = r / 3.f;                                  /* stepped round corners, no overlap */
    rect(x + r, y, w - 2 * r, h, c);
    rect(x, y + r, r, h - 2 * r, c);
    rect(x + w - r, y + r, r, h - 2 * r, c);
    rect(x + q, y + q, r - q, r - q, c);
    rect(x + w - r, y + q, r - q, r - q, c);
    rect(x + q, y + h - r, r - q, r - q, c);
    rect(x + w - r, y + h - r, r - q, r - q, c);
}
static u32 font(void) {
    static const u32 slot[4] = { 0x1D9E000, 0x1D9DFF0, 0x1D9DFE8, 0x874EC0 };
    for (int i = 0; i < 4; i++) { u32 f = U32(slot[i]); if (ptr_ok(f) && S32(f + 4) > 0 && S32(f + 4) < 200) return f; }
    return 0;
}
/* align: 0 left, 1 centre, 2 right.  y = top of the line, px = line height. Returns the width. */
static float text(const char *s, float x, float y, float px, int align, struct col c) {
    u32 f = font();
    if (!f || !*s) return 0.f;
    float k = px / (float)S32(f + 4), kx = k * (G.w / 1280.f) / (G.h / 720.f);
    float w = (float)g_TextWidth(s, 0x7FFFFFFF, f) * kx;
    if (align) x -= align == 1 ? w * .5f : w;
    g_DrawText(s, 0x7FFFFFFF, f, x, y + px * .82f, kx, k, 0.f, c.c, 3);
    return w;
}
static int screen(void) {
    s32 w = SCREEN_W, h = SCREEN_H;
    if (w < 320 || w > 4096 || h < 240 || h > 4096 || !MAT_WHITE) return 0;
    G.w = (float)w; G.h = (float)h;
    return 1;
}

/* ---- enemies ---- */
static int in_game(int lc) {
    return lc >= 0 && lc < 2 && CONN_STATE(lc) == 6 && U32(LEVEL + 4) == GENT(0);
}
static int client_num(int lc) { s32 n = S32(CG(lc) + CG_PS + 0x104); return n >= 0 && n < 4 ? n : -1; }
static int team_of(u32 ent, int *vehicle) {
    u32 s = U32(ent + 0x114);
    *vehicle = 0;
    if (ptr_ok(s)) { s32 t = S32(s + 4); return t >= 0 && t < 6 ? t : 0; }
    if (ptr_ok(U32(ent + 0x118))) { s32 t = S32(ent + 0x78); *vehicle = 1; return t >= 0 && t < 6 ? t : 0; }
    return 0;
}
static int alive_enemy(u32 ent, int myTeam, int *vehicle) {
    static const u8 foes[6] = { 0, 0xC, 0xA, 0x6, 0, 0 };
    if (!U8(ent + 0xB4) || S32(ent + 0x150) <= 0) return 0;
    if (U8(ent) != 0xD && !ptr_ok(U32(ent + 0x118))) return 0;
    return (foes[myTeam] >> team_of(ent, vehicle)) & 1;
}
/* position of the entity as it is drawn right now, 0 if this client does not show it */
static int shown_origin(int num, float *o) {
    u32 c = CENT(num), e = GENT(num);
    if (U16(c + 0x144) != num || U8(c + 0xC0) != U8(e)) return 0;
    for (int i = 0; i < 3; i++) {
        o[i] = F32(c + 0x10 + i * 4);
        if (!(fabsf_(o[i] - F32(e + 0xEC + i * 4)) < 400.f)) return 0;
    }
    return 1;
}
static s32 real_health(u32 ent, int vehicle) {
    return S32(ent + 0x150) - (vehicle == V_BUFFERED ? HEALTH_BUFFER : 0);
}
/* Full health of an enemy. The game's own max (+0x154) is useless here: every script write to .health
 * (0x175594) overwrites it, and juggernaut scripts write health after each hit. So remember the highest
 * value seen. In the first second the spawn scripts still set the final value, which may be lower. */
static void track_health(struct enemy *e, u32 ent, const struct enemy *old, s32 now) {
    s32 hp;
    if (old && old->vehicle == V_BUFFERED) e->vehicle = V_BUFFERED;
    if (e->vehicle && S32(ent + 0x150) > HEALTH_BUFFER) e->vehicle = V_BUFFERED;
    hp = real_health(ent, e->vehicle);
    e->max = old ? old->max : S32(ent + 0x154) - (e->vehicle == V_BUFFERED ? HEALTH_BUFFER : 0);
    e->since = old ? old->since : now;
    if (hp > e->max || ((u32)(now - e->since) < 1000 && S32(ent + 0x150) == S32(ent + 0x154))) e->max = hp;
}
static void gather(int lc) {
    struct enemy old[MAXE];
    int cn = client_num(lc), veh, n = 0, m = 0, olds = G.count;
    s32 now = S32(LEVEL + 0x34);
    if (olds < 0 || olds > MAXE) olds = 0;
    for (int i = 0; i < olds; i++) old[i] = G.e[i];
    G.count = 0;
    if (cn < 0) return;
    int team = team_of(GENT(cn), &veh);
    s32 max = S32(LEVEL + 8);
    if (max < 0 || max > 2046) max = 2046;
    for (int i = 4; i < max && n < MAXE; i++) {
        u32 ent = GENT(i);
        if (!alive_enemy(ent, team, &veh)) continue;
        struct enemy *e = &G.e[n];
        float o[3], p[3];
        e->num = i; e->vehicle = veh; e->head = 0;
        while (m < olds && old[m].num < i) m++;         /* both lists are in entity order */
        track_health(e, ent, m < olds && old[m].num == i ? &old[m] : 0, now);
        if (real_health(ent, e->vehicle) <= 0) { n++; continue; }   /* crashing: keep it known, not shown */
        if (!veh && shown_origin(i, o)) {
            u32 dobj = g_ClientDObj(i, lc);
            if (dobj && g_TagPos(CENT(i), dobj, TAG_J_HEAD, p)) {
                e->head = 1;
                for (int k = 0; k < 3; k++) { e->off[k] = p[k] - o[k]; if (!(fabsf_(e->off[k]) < 200.f)) e->head = 0; }
            }
        }
        n++;
    }
    G.count = n;
}
/* Set by the game's own sight trace (0x12FA8): lis 8 = 0x80000, shifted by the player's entity number. */
static int visible(u32 ent, int cn) { return (U32(ent + 0x13C) & (0x80000u << cn)) != 0; }

static int project(int lc, const float *p, float *x, float *y) {
    u32 rd = CG(lc) + CG_REFDEF, pl = g_ScrPlace(lc);
    float d[3], a[3];
    for (int i = 0; i < 3; i++) d[i] = p[i] - F32(rd + 0x18 + i * 4);
    for (int r = 0; r < 3; r++)
        a[r] = d[0] * F32(rd + 0x24 + r * 12) + d[1] * F32(rd + 0x28 + r * 12) + d[2] * F32(rd + 0x2C + r * 12);
    float tx = F32(rd + 0x10), ty = F32(rd + 0x14);
    if (!(a[0] > 4.f) || !(tx > .001f) || !(ty > .001f)) return 0;
    *x = F32(pl + 0x20) * .5f * (1.f - a[1] / tx / a[0]);
    *y = F32(pl + 0x24) * .5f * (1.f - a[2] / ty / a[0]);
    return finite_(*x) && finite_(*y);
}

static void draw_enemy(int lc, int cn, const struct enemy *e, float W, float H) {
    u32 ent = GENT(e->num);
    int veh;
    float o[3], x0, y0, x1, y1, u = G.h / 720.f, uw = G.w / 1280.f;
    if (!alive_enemy(ent, team_of(GENT(cn), &veh), &veh) || !shown_origin(e->num, o)) return;
    if (real_health(ent, e->vehicle) <= 0) return;
    int vis = visible(ent, cn);
    if (G.opt[O_VISONLY] && !vis) return;
    float top = F32(ent + 0xC0) + F32(ent + 0xCC), bot = e->vehicle ? F32(ent + 0xC0) - F32(ent + 0xCC) : 0.f;
    if (e->head) top = maxf(minf(top, e->off[2] + 24.f), e->off[2] + 9.f);
    if (!(top - bot > 8.f)) top = bot + 8.f;
    if (!(top - bot < 600.f)) return;
    float feet[3] = { o[0], o[1], o[2] + bot }, head[3] = { o[0], o[1], o[2] + top };
    if (!project(lc, feet, &x0, &y0) || !project(lc, head, &x1, &y1)) return;
    float h = y0 - y1, cx = (x0 + x1) * .5f;
    if (h < 4.f) h = 4.f;
    float w = h * (e->vehicle ? 1.5f : .5f) * uw / u, x = cx - w * .5f, y = y1;
    if (cx < -w || cx > W + w || y0 < -h || y1 > H + h) return;
    struct col c = vis ? rgba(.35f, 1.f, .55f, .95f) : rgba(1.f, .33f, .38f, .85f);
    struct col dark = rgba(0.f, 0.f, 0.f, .55f);

    if (G.opt[O_LINE]) {
        struct col l = c; l.c[3] = .45f;
        line(W * .5f, H * .96f, cx, y0, 1.5f * u, l);
    }
    if (G.opt[O_BOX]) {                                 /* corner brackets */
        float t = maxf(1.f, 2.f * u), a = maxf(3.f, w * .28f), b = maxf(3.f, h * .18f);
        rect(x, y, a, t, c);             rect(x, y + t, t, b, c);
        rect(x + w - a, y, a, t, c);     rect(x + w - t, y + t, t, b, c);
        rect(x, y + h - t, a, t, c);     rect(x, y + h - t - b, t, b, c);
        rect(x + w - a, y + h - t, a, t, c); rect(x + w - t, y + h - t - b, t, b, c);
    }
    if (G.opt[O_HEALTH]) {
        float hp = (float)real_health(ent, e->vehicle), mx = (float)e->max;
        float f = mx > 0.f ? minf(1.f, hp / mx) : 1.f;
        float bw = maxf(w, 34.f * uw), bh = maxf(3.f, 4.f * u), bx = cx - bw * .5f, by = y - bh - 5.f * u;
        rect(bx - 1.f, by - 1.f, bw + 2.f, bh + 2.f, dark);
        rect(bx, by, bw * f, bh, rgba(minf(1.f, 2.f - 2.f * f), minf(1.f, .25f + 1.5f * f), .28f, .95f));
    }
    if (G.opt[O_DIST]) {
        char s[24]; float q = 0.f;
        for (int i = 0; i < 3; i++) { float k = o[i] - F32(CG(lc) + CG_REFDEF + 0x18 + i * 4); q += k * k; }
        puts_(putn(s, (s32)(sqrtf_(q) * .0254f + .5f)), "m");
        text(s, cx, y + h + 2.f * u, 14.f * u, 1, rgba(1.f, 1.f, 1.f, .9f));
    }
}

/* ---- hooks called from stubs.s ---- */
void ov_esp(s32 lc) {                                   /* CG_Draw2D, below the game's HUD */
    setup();
    if (!screen() || !in_game(lc)) return;
    int cn = client_num(lc);
    u32 pl = g_ScrPlace(lc);
    float W = F32(pl + 0x20), H = F32(pl + 0x24);
    if (cn < 0 || !(W > 100.f && W < 5000.f && H > 100.f && H < 5000.f)) return;
    if (S32(CG(lc) + CG_PS + 4) >= 6) return;           /* dead */
    for (int i = 0; i < G.count && i < MAXE; i++) draw_enemy(lc, cn, &G.e[i], W, H);
    if (G.opt[O_DOT]) {
        float s = 2.f * G.h / 720.f;
        rect(W * .5f - s, H * .5f - s, 2 * s, 2 * s, rgba(0.f, 0.f, 0.f, .5f));
        rect(W * .5f - s * .5f, H * .5f - s * .5f, s, s, accent(1.f));
    }
}

static void draw_menu(float u, float uw) {
    s32 now = g_Milliseconds();
    float dt = (float)(now - G.lastMs) * .001f;
    G.lastMs = now;
    if (!(dt > 0.f && dt < .1f)) dt = .016f;
    G.anim += ((G.open ? 1.f : 0.f) - G.anim) * minf(1.f, dt * 12.f);
    G.selY += ((float)G.sel - G.selY) * minf(1.f, dt * 18.f);
    if (G.anim < .02f) return;
    float a = G.anim, rh = 24.f * u, w = 350.f * uw, hd = 46.f * u;
    float h = hd + rh * O_COUNT + 34.f * u, x = (70.f - (1.f - a) * 60.f) * uw, y = 104.f * u, pad = 16.f * uw;
    panel(x, y, w, h, 6.f * u, rgba(.05f, .06f, .08f, .88f * a));
    rect(x + 6.f * uw, y, w - 12.f * uw, 2.f * u, accent(a));
    text("SPEC OPS", x + pad, y + 12.f * u, 22.f * u, 0, rgba(1.f, 1.f, 1.f, a));
    text("erarnitox.de", x + w - pad, y + 15.f * u, 16.f * u, 2, accent(a));
    rect(x + 6.f * uw, y + hd + G.selY * rh, w - 12.f * uw, rh, accent(.20f * a));
    rect(x + 6.f * uw, y + hd + G.selY * rh, 3.f * uw, rh, accent(a));
    for (int i = 0; i < O_COUNT; i++) {
        float ty = y + hd + rh * i + 4.f * u; int on = i == G.sel, v = G.opt[i] % ITEM[i].n;
        int off = ITEM[i].val == V_ONOFF && !v;
        text(ITEM[i].name, x + pad, ty, 17.f * u, 0, rgba(1.f, 1.f, 1.f, (on ? 1.f : .72f) * a));
        text(ITEM[i].val[v], x + w - pad, ty, 17.f * u, 2, off ? rgba(.6f, .62f, .66f, .8f * a) : accent(a));
    }
    text("D-pad: select / change     L1 + D-pad left: close", x + pad, y + h - 24.f * u, 13.f * u, 0,
         rgba(.7f, .72f, .76f, .85f * a));
}

void ov_hud(s32 lc) {                                   /* CG_Draw2D, above the game's HUD */
    setup();
    if (!screen() || !in_game(lc)) return;
    int cn = client_num(lc);
    if (cn < 0) return;
    u32 pl = g_ScrPlace(lc), ps = CG(lc) + CG_PS;
    float W = F32(pl + 0x20), H = F32(pl + 0x24), u = G.h / 720.f, uw = G.w / 1280.f;
    if (lc == 0) {                                      /* menu <-> shared god mode flag */
        G.opt[O_GOD] = GOD_OFF(cn) == 0;
        u32 dv = DVAR_DRAWHUD;
        if (G.opt[O_HIDEHUD] && ptr_ok(dv)) U8(dv + 8) = 0;
    }
    if (G.opt[O_PANEL] && W > 100.f && S32(ps + 4) < 6) {
        char s[24];
        float w = 430.f * uw, h = 30.f * u, x = (W - w) * .5f, y = H * .95f - h, ty = y + 7.f * u;
        s32 hp = S32(ps + 0x160), mx = S32(ps + 0x168);
        float f = mx > 0 ? maxf(0.f, minf(1.f, (float)hp / (float)mx)) : 1.f;
        panel(x, y, w, h, 6.f * u, rgba(.05f, .06f, .08f, .72f));
        rect(x + 6.f * uw, y + h - 2.f * u, w - 12.f * uw, 2.f * u, accent(.9f));
        text("HP", x + 14.f * uw, ty, 16.f * u, 0, rgba(.7f, .72f, .76f, 1.f));
        rect(x + 42.f * uw, y + 11.f * u, 120.f * uw, 8.f * u, rgba(1.f, 1.f, 1.f, .14f));
        rect(x + 42.f * uw, y + 11.f * u, 120.f * uw * f, 8.f * u, f > .35f ? accent(1.f) : rgba(1.f, .3f, .3f, 1.f));
        putn(s, hp); text(s, x + 170.f * uw, ty, 16.f * u, 0, rgba(1.f, 1.f, 1.f, 1.f));
        int left = 0;
        for (int i = 0; i < G.count && i < MAXE; i++) left += real_health(GENT(G.e[i].num), G.e[i].vehicle) > 0;
        putn(puts_(s, "Enemies "), left);
        text(s, x + 262.f * uw, ty, 16.f * u, 1, rgba(1.f, 1.f, 1.f, 1.f));
        if (GOD_OFF(cn)) text("God off", x + w - 14.f * uw, ty, 16.f * u, 2, rgba(.6f, .62f, .66f, 1.f));
        else             text("God on",  x + w - 14.f * uw, ty, 16.f * u, 2, accent(1.f));
    }
    if (lc == 0) draw_menu(u, uw);
}

void ov_frame(void) {                                   /* end of every frame, menus included */
    static const char name[] = "erarnitox.de";
    setup();
    u32 f;
    if (!screen() || !(f = font())) return;
    float u = G.h / 720.f, uw = G.w / 1280.f, px = 18.f * u;
    float tw = (float)g_TextWidth(name, 0x7FFFFFFF, f) * px / (float)S32(f + 4) * uw / u;
    float w = tw + 26.f * uw, h = 28.f * u, x = G.w * .955f - w, y = G.h * .045f;
    panel(x, y, w, h, 6.f * u, rgba(.05f, .06f, .08f, .70f));
    rect(x + 8.f * uw, y + 8.f * u, 3.f * uw, h - 16.f * u, accent(1.f));
    text(name, x + 17.f * uw, y + 5.f * u, px, 0, rgba(1.f, 1.f, 1.f, .95f));
}

void ov_input(s32 lc, u64 cmd) {                        /* CL_CreateCmd, before the command is finished */
    setup();
    if (lc < 0 || lc > 1) return;
    if (!in_game(lc)) { G.count = 0; G.target[lc] = -1; if (lc == 0) G.l1 = G.ads = 0; return; }
    if (lc == 0) G.ads = (U32(cmd + 4) & 0x80800) != 0;
    gather(lc);
    int cn = client_num(lc), mode = G.opt[O_AIM], veh;
    u32 ps = CG(lc) + CG_PS, rd = CG(lc) + CG_REFDEF, ang = CA_ANGLES(lc);
    s32 last = G.target[lc];
    G.target[lc] = -1;
    if (cn < 0 || !mode || S32(ps + 4) >= 6) return;
    if (mode == 1 && !(U32(cmd + 4) & 0x80800) && !(lc == 0 && G.l1)) return;
    float dp = F32(ps + 0x60), dy = F32(ps + 0x64), bestP = 0.f, bestY = 0.f;
    float vp = F32(ang), vy = F32(ang + 4), best = FOV[G.opt[O_FOV] & 3];
    if (!finite_(dp) || !finite_(dy) || !finite_(vp) || !finite_(vy)) return;
    int team = team_of(GENT(cn), &veh), pick = -1;
    for (int i = 0; i < G.count; i++) {
        struct enemy *e = &G.e[i];
        u32 ent = GENT(e->num);
        float o[3], d[3];
        if (!visible(ent, cn) || !alive_enemy(ent, team, &veh) || !shown_origin(e->num, o)) continue;
        if (real_health(ent, e->vehicle) <= 0) continue;
        if (e->head && G.opt[O_BONE] == 0) { for (int k = 0; k < 3; k++) o[k] += e->off[k]; o[2] += 2.f; }
        else if (e->head) { o[0] += e->off[0] * .5f; o[1] += e->off[1] * .5f; o[2] += e->off[2] * .72f; }
        else o[2] += F32(ent + 0xC0);
        for (int k = 0; k < 3; k++) d[k] = o[k] - F32(rd + 0x18 + k * 4);
        float hz = sqrtf_(d[0] * d[0] + d[1] * d[1]);
        if (!(hz > 1.f)) continue;
        float p = wrap180(-atan2deg(d[2], hz) - dp - vp), y = wrap180(atan2deg(d[1], d[0]) - dy - vy);
        float off = sqrtf_(p * p + y * y);
        if (e->num == last) off *= .6f;                 /* stay on the current target */
        if (off < best) { best = off; pick = e->num; bestP = p; bestY = y; }
    }
    if (pick < 0) return;
    float k = SPEED[G.opt[O_SPEED] % 3];
    float np = wrap180(vp + bestP * k + dp);            /* clamp the real pitch */
    if (np > 85.f) np = 85.f;
    if (np < -85.f) np = -85.f;
    F32(ang) = wrap180(np - dp);
    F32(ang + 4) = wrap180(vy + bestY * k);
    G.target[lc] = pick;
    if (G.opt[O_FIRE] && fabsf_(bestP) < 1.5f && fabsf_(bestY) < 1.5f) U32(cmd + 4) |= 1;
}

static void change(int d) {
    int i = G.sel, n = ITEM[i].n, v = (G.opt[i] % n + d + n) % n, cn;
    G.opt[i] = v;
    if (i == O_GOD && (cn = client_num(0)) >= 0) GOD_OFF(cn) = !v;
    if (i == O_HIDEHUD && !v && ptr_ok(DVAR_DRAWHUD)) U8(DVAR_DRAWHUD + 8) = 1;
}
/* Binding ids: odd = press, next = release. 13 aim, 29 aim (akimbo), 15/17/19/21 d-pad up/down/left/right.
 * Returns 1 when the menu uses the button, so the game never sees it. */
s32 ov_key(s32 lc, s32 id) {
    setup();
    if (lc != 0) return 0;
    if (id == 13 || id == 29) G.l1 = 1;
    if (id == 14 || id == 30) G.l1 = 0;
    if (id < 15 || id > 22) return 0;
    int b = (id - 15) >> 1;
    if (!(id & 1)) { int was = (G.eaten >> b) & 1; G.eaten &= ~(1u << b); return was; }
    if (!in_game(0)) { G.open = 0; return 0; }
    if (b == 2 && (G.l1 || G.ads)) G.open ^= 1;
    else if (!G.open) return 0;
    else if (b == 0) G.sel = G.sel ? G.sel - 1 : O_COUNT - 1;
    else if (b == 1) G.sel = G.sel + 1 < O_COUNT ? G.sel + 1 : 0;
    else change(b == 2 ? -1 : 1);
    G.eaten |= 1u << b;
    return 1;
}
