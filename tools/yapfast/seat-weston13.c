/* Test-only virtual seat for Weston 13, the version Ubuntu 24.04 ships. Never opens a physical
 * input device. Derived from Yapfast's testing/display/seat.c (commit 98f12ca), which is pinned to
 * a later Weston; Bloodycord moved the calls to the Weston 13 signatures and dropped the
 * surface log. Copyright the Yapfast authors. SPDX-License-Identifier: GPL-3.0-or-later */
#include <libweston/libweston.h>
#include <stdlib.h>
#include <stdio.h>
#include <string.h>
#include <sys/socket.h>
#include <sys/un.h>
#include <unistd.h>
#include <time.h>
#include <errno.h>

extern void weston_seat_init(struct weston_seat *, struct weston_compositor *, const char *);
extern int weston_seat_init_keyboard(struct weston_seat *, struct xkb_keymap *);
extern int weston_seat_init_pointer(struct weston_seat *);
extern void weston_seat_release(struct weston_seat *);
extern void notify_motion(struct weston_seat *, const struct timespec *, struct weston_pointer_motion_event *);
extern void notify_button(struct weston_seat *, const struct timespec *, int32_t, enum wl_pointer_button_state);
extern void notify_pointer_frame(struct weston_seat *);
extern void notify_axis(struct weston_seat *, const struct timespec *, struct weston_pointer_axis_event *);
extern void notify_axis_source(struct weston_seat *, uint32_t);
extern void notify_key(struct weston_seat *, const struct timespec *, uint32_t, enum wl_keyboard_key_state, enum weston_key_state_update);

static struct weston_seat seat;
static struct wl_listener cleanup;
static struct wl_event_source *input_source;
static int input_fd = -1;

static int input_event(int fd, uint32_t mask, void *data) {
    (void)mask; (void)data;
    char message[128] = {0};
    if (recv(fd, message, sizeof(message) - 1, 0) <= 0) return 0;
    struct timespec now;
    clock_gettime(CLOCK_MONOTONIC, &now);
    double x, y;
    unsigned int code, down;
    int notches;
    if (sscanf(message, "move %lf %lf", &x, &y) == 2) {
        struct weston_pointer_motion_event motion = {
            .mask = WESTON_POINTER_MOTION_ABS,
            .abs = {.c = {x, y}}};
        notify_motion(&seat, &now, &motion);
        notify_pointer_frame(&seat);
    } else if (sscanf(message, "button %u %u", &code, &down) == 2) {
        notify_button(&seat, &now, (int32_t)code,
            down ? WL_POINTER_BUTTON_STATE_PRESSED : WL_POINTER_BUTTON_STATE_RELEASED);
        notify_pointer_frame(&seat);
    } else if (sscanf(message, "scroll %lf", &y) == 1) {
        /* Touchpad-style vertical scroll in surface pixels; negative scrolls up.
         * winit 0.30 turns only discrete steps from a wheel source into scrolling. */
        notify_axis_source(&seat, WL_POINTER_AXIS_SOURCE_FINGER);
        struct weston_pointer_axis_event axis = {.axis = WL_POINTER_AXIS_VERTICAL_SCROLL, .value = y};
        notify_axis(&seat, &now, &axis);
        notify_pointer_frame(&seat);
    } else if (sscanf(message, "wheel %d", &notches) == 1) {
        /* A mouse wheel's notches, discrete steps from a wheel source;
         * negative scrolls up. */
        notify_axis_source(&seat, WL_POINTER_AXIS_SOURCE_WHEEL);
        struct weston_pointer_axis_event axis = {
            .axis = WL_POINTER_AXIS_VERTICAL_SCROLL, .value = 15.0 * notches,
            .has_discrete = true, .discrete = notches};
        notify_axis(&seat, &now, &axis);
        notify_pointer_frame(&seat);
    } else if (strncmp(message, "lift", 4) == 0) {
        /* The touchpad's fingers lift: an axis of nothing, which Weston
         * sends as axis_stop, ending the scroll (winit's Ended phase). */
        notify_axis_source(&seat, WL_POINTER_AXIS_SOURCE_FINGER);
        struct weston_pointer_axis_event axis = {.axis = WL_POINTER_AXIS_VERTICAL_SCROLL, .value = 0};
        notify_axis(&seat, &now, &axis);
        notify_pointer_frame(&seat);
    } else if (sscanf(message, "key %u %u", &code, &down) == 2) {
        notify_key(&seat, &now, code,
            down ? WL_KEYBOARD_KEY_STATE_PRESSED : WL_KEYBOARD_KEY_STATE_RELEASED,
            STATE_UPDATE_AUTOMATIC);
    }
    return 0;
}

static void destroy_seat(struct wl_listener *listener, void *data) {
    (void)listener; (void)data;
    wl_list_remove(&cleanup.link);
    if (input_source) wl_event_source_remove(input_source);
    if (input_fd >= 0) close(input_fd);
    weston_seat_release(&seat);
}

WL_EXPORT int wet_module_init(struct weston_compositor *compositor, int *argc, char *argv[]) {
    (void)argc; (void)argv;
    weston_seat_init(&seat, compositor, "yapfast-private-virtual-seat");
    if (weston_seat_init_pointer(&seat) < 0 || weston_seat_init_keyboard(&seat, NULL) < 0)
        return -1;
    weston_compositor_add_destroy_listener_once(compositor, &cleanup, destroy_seat);
    const char *runtime = getenv("XDG_RUNTIME_DIR");
    if (!runtime || !getenv("YAPFAST_FRAMEWORK_ISOLATED_DISPLAY")) return -1;
    struct sockaddr_un address = {.sun_family = AF_UNIX};
    if (snprintf(address.sun_path, sizeof(address.sun_path), "%s/yapfast-input.sock", runtime) >= (int)sizeof(address.sun_path)) return -1;
    input_fd = socket(AF_UNIX, SOCK_DGRAM | SOCK_NONBLOCK | SOCK_CLOEXEC, 0);
    if (input_fd < 0 || bind(input_fd, (struct sockaddr *)&address, sizeof(address)) < 0) return -1;
    input_source = wl_event_loop_add_fd(wl_display_get_event_loop(compositor->wl_display), input_fd, WL_EVENT_READABLE, input_event, NULL);
    return 0;
}
