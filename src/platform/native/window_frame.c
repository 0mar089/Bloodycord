/* Client-side window controls for Wayland desktops that draw no title bar, such as GNOME.
 *
 * The UI toolkit owns the window and has no call to move, resize, minimize or maximize it. This file
 * defines wl_proxy_add_listener in the executable, so it sees the toolkit register its listeners.
 * It remembers the window and the pointer, wraps a few callbacks, and passes everything else on to
 * libwayland. A press on the title bar or on a window edge is handled here and never reaches the
 * toolkit, so the toolkit never waits for a release that the compositor kept.
 *
 * All state belongs to the window thread. Drivers may add listeners from other threads; those calls
 * only pass through. Where the desktop draws its own frame (X11, KDE, Sway) nothing here is active. */
#define _GNU_SOURCE
#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

#if defined(__linux__) && __has_include(<wayland-client.h>)

#include <dlfcn.h>
#include <pthread.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>
#include <wayland-client.h>

#define TOPLEVEL_SHOW_MENU 4u
#define TOPLEVEL_MOVE 5u
#define TOPLEVEL_RESIZE 6u
#define TOPLEVEL_SET_MAXIMIZED 9u
#define TOPLEVEL_UNSET_MAXIMIZED 10u
#define TOPLEVEL_SET_MINIMIZED 13u

#define STATE_MAXIMIZED 1u
#define STATE_FULLSCREEN 2u
#define STATE_RESIZING 3u
#define STATE_ACTIVATED 4u

#define EDGE_TOP 1u
#define EDGE_BOTTOM 2u
#define EDGE_LEFT 4u
#define EDGE_RIGHT 8u

#define BUTTON_LEFT 0x110u
#define BUTTON_RIGHT 0x111u
#define EDGE_PT 5.0
#define CORNER_PT 8.0
#define DRAG_PT 3.0
#define DOUBLE_CLICK_MS 400u

enum { CURSOR_ARROW, CURSOR_EW, CURSOR_NS, CURSOR_NWSE, CURSOR_NESW, CURSOR_COUNT };

typedef int (*add_listener_fn)(struct wl_proxy *, void (**)(void), void *);

struct toplevel_listener {
    void (*configure)(void *, struct wl_proxy *, int32_t, int32_t, struct wl_array *);
    void (*close)(void *, struct wl_proxy *);
    void (*configure_bounds)(void *, struct wl_proxy *, int32_t, int32_t);
    void (*wm_capabilities)(void *, struct wl_proxy *, struct wl_array *);
};

static struct {
    const struct wl_registry_listener *registry_l;
    void *registry_d;
    const struct wl_pointer_listener *pointer_l;
    void *pointer_d;
    const struct toplevel_listener *top_l;
    void *top_d;
    struct wl_proxy *top;
    struct wl_seat *seat;
    struct wl_pointer *pointer;
    struct wl_surface *surface;
    struct wl_compositor *compositor;
    struct wl_shm *shm;
    bool server_frame;
    bool shapes;
    bool maximized, fullscreen, active;
    int32_t width, height;
    int32_t floating_w, floating_h;
    double bar, from, inset;
    double x, y;
    uint32_t enter_serial;
    bool inside;
    /* A left press on the bar that has not become a drag yet. */
    bool armed;
    uint32_t armed_serial;
    double armed_x, armed_y;
    /* A press handled here; its release is swallowed too. */
    uint32_t held;
    uint32_t last_click;
    bool clicked;
    uint32_t edge;
    int shown;
} g = { .shown = -1 };

static add_listener_fn real_add_listener;
static pthread_once_t once = PTHREAD_ONCE_INIT;
static void find_real(void) { real_add_listener = (add_listener_fn)dlsym(RTLD_NEXT, "wl_proxy_add_listener"); }

/* ---- pointer shapes, for compositors without the cursor-shape protocol ---- */

struct cursor_lib {
    void *(*load)(const char *, int, struct wl_shm *);
    void *(*get)(void *, const char *);
    struct wl_buffer *(*buffer)(void *);
};
/* Public layout of wayland-cursor.h; the library is optional at run time. */
struct cursor_image { uint32_t width, height, hotspot_x, hotspot_y, delay; };
struct cursor { unsigned int image_count; struct cursor_image **images; char *name; };

static struct {
    bool tried;
    struct cursor_lib lib;
    void *theme;
    struct wl_surface *surface;
} c;

static void load_cursors(void) {
    if (c.tried || !g.shm || !g.compositor) return;
    c.tried = true;
    void *lib = dlopen("libwayland-cursor.so.0", RTLD_NOW | RTLD_LOCAL);
    if (!lib) return;
    *(void **)&c.lib.load = dlsym(lib, "wl_cursor_theme_load");
    *(void **)&c.lib.get = dlsym(lib, "wl_cursor_theme_get_cursor");
    *(void **)&c.lib.buffer = dlsym(lib, "wl_cursor_image_get_buffer");
    if (!c.lib.load || !c.lib.get || !c.lib.buffer) return;
    const char *asked = getenv("XCURSOR_SIZE");
    int size = asked ? atoi(asked) : 24;
    if (size < 8 || size > 256) size = 24;
    c.theme = c.lib.load(getenv("XCURSOR_THEME"), size, g.shm);
    if (c.theme) c.surface = wl_compositor_create_surface(g.compositor);
}

static void show_cursor(uint32_t kind) {
    static const char *const names[CURSOR_COUNT][2] = {
        [CURSOR_ARROW] = { "default", "left_ptr" },         [CURSOR_EW] = { "ew-resize", "sb_h_double_arrow" },
        [CURSOR_NS] = { "ns-resize", "sb_v_double_arrow" }, [CURSOR_NWSE] = { "nwse-resize", "bottom_right_corner" },
        [CURSOR_NESW] = { "nesw-resize", "bottom_left_corner" },
    };
    if (g.shapes || !g.inside || !g.pointer || kind >= CURSOR_COUNT || g.shown == (int)kind) return;
    load_cursors();
    if (!c.surface) return;
    struct cursor *found = c.lib.get(c.theme, names[kind][0]);
    if (!found) found = c.lib.get(c.theme, names[kind][1]);
    if (!found || found->image_count == 0) return;
    struct cursor_image *image = found->images[0];
    struct wl_buffer *buffer = c.lib.buffer(image);
    if (!buffer) return;
    wl_pointer_set_cursor(g.pointer, g.enter_serial, c.surface, (int32_t)image->hotspot_x, (int32_t)image->hotspot_y);
    wl_surface_attach(c.surface, buffer, 0, 0);
    wl_surface_damage(c.surface, 0, 0, (int32_t)image->width, (int32_t)image->height);
    wl_surface_commit(c.surface);
    g.shown = (int)kind;
}

static void refresh_cursor(void) {
    uint32_t kind = CURSOR_ARROW;
    switch (g.edge) {
        case 0: break;
        case EDGE_LEFT: case EDGE_RIGHT: kind = CURSOR_EW; break;
        case EDGE_TOP: case EDGE_BOTTOM: kind = CURSOR_NS; break;
        case EDGE_TOP | EDGE_LEFT: case EDGE_BOTTOM | EDGE_RIGHT: kind = CURSOR_NWSE; break;
        default: kind = CURSOR_NESW; break;
    }
    show_cursor(kind);
}

/* ---- window ---- */

static bool framed(void) { return g.top && !g.server_frame; }

static void request(uint32_t opcode) {
    if (g.top) wl_proxy_marshal_flags(g.top, opcode, NULL, wl_proxy_get_version(g.top), 0);
}

static void toggle_maximize(void) {
    if (!g.fullscreen) request(g.maximized ? TOPLEVEL_UNSET_MAXIMIZED : TOPLEVEL_SET_MAXIMIZED);
}

static uint32_t edge_at(double x, double y) {
    if (g.maximized || g.fullscreen || g.width <= 0 || g.height <= 0) return 0;
    bool near_x = x < CORNER_PT || x >= g.width - CORNER_PT;
    bool near_y = y < CORNER_PT || y >= g.height - CORNER_PT;
    if (near_x && near_y)
        return (y < CORNER_PT ? EDGE_TOP : EDGE_BOTTOM) | (x < CORNER_PT ? EDGE_LEFT : EDGE_RIGHT);
    if (x < EDGE_PT) return EDGE_LEFT;
    if (x >= g.width - EDGE_PT) return EDGE_RIGHT;
    if (y < EDGE_PT) return EDGE_TOP;
    if (y >= g.height - EDGE_PT) return EDGE_BOTTOM;
    return 0;
}

static bool on_bar(double x, double y) { return !g.fullscreen && y >= 0 && y < g.bar && x >= g.from && x < g.width - g.inset; }

static void top_configure(void *d, struct wl_proxy *top, int32_t w, int32_t h, struct wl_array *states) {
    (void)d;
    bool was_large = g.maximized || g.fullscreen;
    g.maximized = g.fullscreen = g.active = false;
    const uint32_t *state;
    wl_array_for_each(state, states) {
        if (*state == STATE_MAXIMIZED) g.maximized = true;
        if (*state == STATE_FULLSCREEN) g.fullscreen = true;
        if (*state == STATE_ACTIVATED) g.active = true;
    }
    bool large = g.maximized || g.fullscreen;
    /* A size of 0 lets the client choose. The toolkit would keep the maximized size. */
    if ((w <= 0 || h <= 0) && was_large && !large && g.floating_w > 0) {
        w = g.floating_w;
        h = g.floating_h;
    }
    if (w > 0 && h > 0) {
        g.width = w;
        g.height = h;
        if (!large) { g.floating_w = w; g.floating_h = h; }
    }
    if (g.top_l->configure) g.top_l->configure(g.top_d, top, w, h, states);
}
static void top_close(void *d, struct wl_proxy *top) {
    (void)d;
    if (g.top_l->close) g.top_l->close(g.top_d, top);
}
static void top_bounds(void *d, struct wl_proxy *top, int32_t w, int32_t h) {
    (void)d;
    if (g.top_l->configure_bounds) g.top_l->configure_bounds(g.top_d, top, w, h);
}
static void top_caps(void *d, struct wl_proxy *top, struct wl_array *caps) {
    (void)d;
    if (g.top_l->wm_capabilities) g.top_l->wm_capabilities(g.top_d, top, caps);
}
static const struct toplevel_listener top_l = {
    .configure = top_configure, .close = top_close, .configure_bounds = top_bounds, .wm_capabilities = top_caps,
};

/* ---- pointer ---- */

/* Over an edge the toolkit is told that the pointer is outside, so nothing under it looks hovered. */
static void forward_motion(struct wl_pointer *p, uint32_t t, wl_fixed_t x, wl_fixed_t y) {
    if (g.edge) x = y = wl_fixed_from_int(-1);
    if (g.pointer_l->motion) g.pointer_l->motion(g.pointer_d, p, t, x, y);
}

static void ptr_enter(void *d, struct wl_pointer *p, uint32_t serial, struct wl_surface *sf, wl_fixed_t x, wl_fixed_t y) {
    (void)d;
    g.x = wl_fixed_to_double(x);
    g.y = wl_fixed_to_double(y);
    g.surface = sf;
    g.enter_serial = serial;
    g.inside = true;
    g.shown = -1;
    g.armed = false;
    g.held = 0;
    g.edge = framed() ? edge_at(g.x, g.y) : 0;
    if (g.pointer_l->enter) g.pointer_l->enter(g.pointer_d, p, serial, sf, x, y);
    if (g.edge) forward_motion(p, 0, x, y);
    refresh_cursor();
}
static void ptr_leave(void *d, struct wl_pointer *p, uint32_t serial, struct wl_surface *sf) {
    (void)d;
    g.inside = false;
    g.armed = false;
    g.held = 0;
    g.edge = 0;
    if (g.pointer_l->leave) g.pointer_l->leave(g.pointer_d, p, serial, sf);
}
static void ptr_motion(void *d, struct wl_pointer *p, uint32_t t, wl_fixed_t x, wl_fixed_t y) {
    (void)d;
    g.x = wl_fixed_to_double(x);
    g.y = wl_fixed_to_double(y);
    if (g.armed) {
        double dx = g.x - g.armed_x, dy = g.y - g.armed_y;
        if (dx * dx + dy * dy < DRAG_PT * DRAG_PT) return;
        g.armed = false;
        g.clicked = false;
        if (g.top && g.seat)
            wl_proxy_marshal_flags(g.top, TOPLEVEL_MOVE, NULL, wl_proxy_get_version(g.top), 0, g.seat, g.armed_serial);
        return;
    }
    g.edge = framed() ? edge_at(g.x, g.y) : 0;
    forward_motion(p, t, x, y);
    refresh_cursor();
}
static void ptr_button(void *d, struct wl_pointer *p, uint32_t serial, uint32_t t, uint32_t button, uint32_t state) {
    (void)d;
    bool pressed = state == WL_POINTER_BUTTON_STATE_PRESSED;
    if (!pressed && g.held == button) {
        g.held = 0;
        g.armed = false;
        return;
    }
    if (pressed && framed() && g.held == 0 && g.seat) {
        uint32_t edge = edge_at(g.x, g.y);
        if (edge && button == BUTTON_LEFT) {
            g.held = button;
            wl_proxy_marshal_flags(g.top, TOPLEVEL_RESIZE, NULL, wl_proxy_get_version(g.top), 0, g.seat, serial, edge);
            return;
        }
        if (on_bar(g.x, g.y) && button == BUTTON_RIGHT) {
            g.held = button;
            wl_proxy_marshal_flags(g.top, TOPLEVEL_SHOW_MENU, NULL, wl_proxy_get_version(g.top), 0,
                                   g.seat, serial, (int32_t)g.x, (int32_t)g.y);
            return;
        }
        if (on_bar(g.x, g.y) && button == BUTTON_LEFT) {
            g.held = button;
            if (g.clicked && t - g.last_click <= DOUBLE_CLICK_MS) {
                g.clicked = false;
                toggle_maximize();
                return;
            }
            g.clicked = true;
            g.last_click = t;
            g.armed = true;
            g.armed_serial = serial;
            g.armed_x = g.x;
            g.armed_y = g.y;
            return;
        }
    }
    if (pressed) g.clicked = false;
    if (g.pointer_l->button) g.pointer_l->button(g.pointer_d, p, serial, t, button, state);
}
static void ptr_axis(void *d, struct wl_pointer *p, uint32_t t, uint32_t axis, wl_fixed_t v) {
    (void)d;
    if (g.pointer_l->axis) g.pointer_l->axis(g.pointer_d, p, t, axis, v);
}
static void ptr_frame(void *d, struct wl_pointer *p) {
    (void)d;
    if (g.pointer_l->frame) g.pointer_l->frame(g.pointer_d, p);
}
static void ptr_source(void *d, struct wl_pointer *p, uint32_t source) {
    (void)d;
    if (g.pointer_l->axis_source) g.pointer_l->axis_source(g.pointer_d, p, source);
}
static void ptr_stop(void *d, struct wl_pointer *p, uint32_t t, uint32_t axis) {
    (void)d;
    if (g.pointer_l->axis_stop) g.pointer_l->axis_stop(g.pointer_d, p, t, axis);
}
static void ptr_discrete(void *d, struct wl_pointer *p, uint32_t axis, int32_t v) {
    (void)d;
    if (g.pointer_l->axis_discrete) g.pointer_l->axis_discrete(g.pointer_d, p, axis, v);
}
/* The toolkit binds the seat below version 8, so the later events never arrive. */
static const struct wl_pointer_listener pointer_l = {
    .enter = ptr_enter, .leave = ptr_leave, .motion = ptr_motion, .button = ptr_button, .axis = ptr_axis,
    .frame = ptr_frame, .axis_source = ptr_source, .axis_stop = ptr_stop, .axis_discrete = ptr_discrete,
};

/* ---- registry ---- */

static void reg_global(void *d, struct wl_registry *reg, uint32_t name, const char *iface, uint32_t version) {
    (void)d;
    if (strcmp(iface, "zxdg_decoration_manager_v1") == 0) g.server_frame = true;
    else if (strcmp(iface, "wp_cursor_shape_manager_v1") == 0) g.shapes = true;
    else if (strcmp(iface, "wl_shm") == 0 && !g.shm) g.shm = wl_registry_bind(reg, name, &wl_shm_interface, 1);
    else if (strcmp(iface, "wl_compositor") == 0 && !g.compositor)
        g.compositor = wl_registry_bind(reg, name, &wl_compositor_interface, 1);
    if (g.registry_l->global) g.registry_l->global(g.registry_d, reg, name, iface, version);
}
static void reg_remove(void *d, struct wl_registry *reg, uint32_t name) {
    (void)d;
    if (g.registry_l->global_remove) g.registry_l->global_remove(g.registry_d, reg, name);
}
static const struct wl_registry_listener registry_l = { .global = reg_global, .global_remove = reg_remove };

/* The toolkit registers its registry first, before it starts a graphics driver, and drivers own no
 * seat pointer or toplevel, so every wrapped object below belongs to the window. */
int wl_proxy_add_listener(struct wl_proxy *proxy, void (**implementation)(void), void *data) {
    pthread_once(&once, find_real);
    if (!real_add_listener) return -1;
    const char *kind = wl_proxy_get_class(proxy);
    if (strcmp(kind, "wl_registry") == 0 && !g.registry_l) {
        g.registry_l = (const struct wl_registry_listener *)implementation;
        g.registry_d = data;
        return real_add_listener(proxy, (void (**)(void))&registry_l, NULL);
    }
    if (strcmp(kind, "wl_seat") == 0 && !g.seat) {
        g.seat = (struct wl_seat *)proxy;
    } else if (strcmp(kind, "wl_pointer") == 0) {
        g.pointer = (struct wl_pointer *)proxy;
        g.pointer_l = (const struct wl_pointer_listener *)implementation;
        g.pointer_d = data;
        return real_add_listener(proxy, (void (**)(void))&pointer_l, NULL);
    } else if (strcmp(kind, "xdg_toplevel") == 0) {
        g.top = proxy;
        g.top_l = (const struct toplevel_listener *)implementation;
        g.top_d = data;
        return real_add_listener(proxy, (void (**)(void))&top_l, NULL);
    }
    return real_add_listener(proxy, implementation, data);
}

/* ---- calls from Blood ---- */

/* Bit 0: Bloodycord must draw the window buttons. 1: maximized. 2: fullscreen. 3: focused. */
uint32_t bloodycord_frame_state(void) {
    return (framed() ? 1u : 0u) | (g.maximized ? 2u : 0u) | (g.fullscreen ? 4u : 0u) | (g.active ? 8u : 0u) | (g.top ? 16u : 0u);
}

/* The window closed, and its connection with it. The next one registers everything again. */
void bloodycord_frame_reset(void) {
    memset(&g, 0, sizeof g);
    memset(&c, 0, sizeof c);
    g.shown = -1;
}

/* The size the window opens with, in points; later sizes come from the compositor. */
void bloodycord_frame_open(float width, float height) {
    if (g.width > 0) return;
    g.width = g.floating_w = (int32_t)width;
    g.height = g.floating_h = (int32_t)height;
}

/* The draggable part of the title bar: `height` points tall, `left` and `right` points short of the
 * window's sides, where the buttons are. */
void bloodycord_frame_region(float height, float left, float right) {
    g.bar = height;
    g.from = left;
    g.inset = right;
}

void bloodycord_frame_minimize(void) { if (framed()) request(TOPLEVEL_SET_MINIMIZED); }
void bloodycord_frame_maximize(void) { if (framed()) toggle_maximize(); }

#else /* Other systems draw their own frame. */

uint32_t bloodycord_frame_state(void) { return 0; }
void bloodycord_frame_reset(void) {}
void bloodycord_frame_open(float width, float height) { (void)width; (void)height; }
void bloodycord_frame_region(float height, float left, float right) { (void)height; (void)left; (void)right; }
void bloodycord_frame_minimize(void) {}
void bloodycord_frame_maximize(void) {}

#endif
