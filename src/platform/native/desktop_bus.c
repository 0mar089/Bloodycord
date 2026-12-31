/* The tray icon and the shortcuts that work in every app, over the session bus.
 *
 * The icon is a StatusNotifierItem with a com.canonical.dbusmenu menu, which KDE, and GNOME with its
 * AppIndicator extension, show. The shortcuts go through the desktop portal's GlobalShortcuts.
 * libsystemd is opened at run time, so a system without it only lacks both. Everything runs on the
 * window thread from bloodycord_desk_poll, and no call waits for an answer. */
#ifndef _GNU_SOURCE
#define _GNU_SOURCE
#endif
#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

#define EVENT_SHOW 1u
#define EVENT_STREAMER 2u
#define EVENT_QUIT 4u

#define STATE_TRAY 1u     /* The desktop shows the icon. */
#define STATE_SETTLED 2u  /* The desktop answered about the icon, or there is nobody to ask. */
#define STATE_PORTAL 4u   /* The portal has global shortcuts. */
#define STATE_BOUND 8u    /* The desktop took the shortcuts. */
#define STATE_REFUSED 16u /* It did not. */

#if defined(__linux__)

#include <ctype.h>
#include <dirent.h>
#include <dlfcn.h>
#include <stdio.h>
#include <string.h>
#include <strings.h>
#include <time.h>
#include <unistd.h>

typedef struct sd_bus sd_bus;
typedef struct sd_bus_message sd_bus_message;
typedef struct sd_bus_slot sd_bus_slot;
typedef struct { const char *name; const char *message; int need_free; } sd_bus_error;
typedef int (*handler_fn)(sd_bus_message *, void *, sd_bus_error *);

#define CALLS(X) \
    X(int, open_user, (sd_bus **)) \
    X(int, process, (sd_bus *, sd_bus_message **)) \
    X(sd_bus *, flush_close_unref, (sd_bus *)) \
    X(int, add_object, (sd_bus *, sd_bus_slot **, const char *, handler_fn, void *)) \
    X(int, get_unique_name, (sd_bus *, const char **)) \
    X(int, call_method_async, (sd_bus *, sd_bus_slot **, const char *, const char *, const char *, const char *, handler_fn, void *, const char *, ...)) \
    X(int, call_async, (sd_bus *, sd_bus_slot **, sd_bus_message *, handler_fn, void *, uint64_t)) \
    X(int, match_signal_async, (sd_bus *, sd_bus_slot **, const char *, const char *, const char *, const char *, handler_fn, handler_fn, void *)) \
    X(int, emit_signal, (sd_bus *, const char *, const char *, const char *, const char *, ...)) \
    X(int, send, (sd_bus *, sd_bus_message *, uint64_t *)) \
    X(int, message_new_method_call, (sd_bus *, sd_bus_message **, const char *, const char *, const char *, const char *)) \
    X(int, message_new_method_return, (sd_bus_message *, sd_bus_message **)) \
    X(int, reply_method_return, (sd_bus_message *, const char *, ...)) \
    X(int, message_append, (sd_bus_message *, const char *, ...)) \
    X(int, message_open_container, (sd_bus_message *, char, const char *)) \
    X(int, message_close_container, (sd_bus_message *)) \
    X(int, message_read, (sd_bus_message *, const char *, ...)) \
    X(int, message_enter_container, (sd_bus_message *, char, const char *)) \
    X(int, message_exit_container, (sd_bus_message *)) \
    X(int, message_skip, (sd_bus_message *, const char *)) \
    X(int, message_is_method_error, (sd_bus_message *, const char *)) \
    X(int, message_is_method_call, (sd_bus_message *, const char *, const char *)) \
    X(sd_bus_message *, message_unref, (sd_bus_message *))

#define DECLARE(result, name, args) result (*name) args;
static struct { CALLS(DECLARE) } sd;

static struct {
    sd_bus *bus;
    bool tried, tray, streamer, asked;
    uint32_t state, events, revision;
    char theme[512];
    char session[256];
} d;

static bool load(void) {
    void *lib = dlopen("libsystemd.so.0", RTLD_NOW | RTLD_LOCAL);
    if (!lib) return false;
#define FIND(result, name, args) if (!(*(void **)&sd.name = dlsym(lib, "sd_bus_" #name))) return false;
    CALLS(FIND)
    return true;
}

/* ---- icon ---- */

#define ITEM_PATH "/StatusNotifierItem"
#define ITEM_NAME "org.kde.StatusNotifierItem"
#define MENU_PATH "/MenuBar"
#define MENU_NAME "com.canonical.dbusmenu"
#define WATCHER "org.kde.StatusNotifierWatcher"
#define PROPERTIES "org.freedesktop.DBus.Properties"
#define INTROSPECT "org.freedesktop.DBus.Introspectable"

static const char ITEM_XML[] =
    "<!DOCTYPE node PUBLIC \"-//freedesktop//DTD D-BUS Object Introspection 1.0//EN\" \"http://www.freedesktop.org/standards/dbus/1.0/introspect.dtd\">"
    "<node><interface name=\"" ITEM_NAME "\">"
    "<property name=\"Category\" type=\"s\" access=\"read\"/><property name=\"Id\" type=\"s\" access=\"read\"/>"
    "<property name=\"Title\" type=\"s\" access=\"read\"/><property name=\"Status\" type=\"s\" access=\"read\"/>"
    "<property name=\"IconName\" type=\"s\" access=\"read\"/><property name=\"IconThemePath\" type=\"s\" access=\"read\"/>"
    "<property name=\"ItemIsMenu\" type=\"b\" access=\"read\"/><property name=\"Menu\" type=\"o\" access=\"read\"/>"
    "<method name=\"Activate\"><arg type=\"i\" direction=\"in\"/><arg type=\"i\" direction=\"in\"/></method>"
    "<method name=\"SecondaryActivate\"><arg type=\"i\" direction=\"in\"/><arg type=\"i\" direction=\"in\"/></method>"
    "<method name=\"ContextMenu\"><arg type=\"i\" direction=\"in\"/><arg type=\"i\" direction=\"in\"/></method>"
    "<method name=\"Scroll\"><arg type=\"i\" direction=\"in\"/><arg type=\"s\" direction=\"in\"/></method>"
    "</interface></node>";

static const char MENU_XML[] =
    "<!DOCTYPE node PUBLIC \"-//freedesktop//DTD D-BUS Object Introspection 1.0//EN\" \"http://www.freedesktop.org/standards/dbus/1.0/introspect.dtd\">"
    "<node><interface name=\"" MENU_NAME "\">"
    "<property name=\"Version\" type=\"u\" access=\"read\"/><property name=\"Status\" type=\"s\" access=\"read\"/>"
    "<property name=\"TextDirection\" type=\"s\" access=\"read\"/><property name=\"IconThemePath\" type=\"as\" access=\"read\"/>"
    "<method name=\"GetLayout\"><arg type=\"i\" direction=\"in\"/><arg type=\"i\" direction=\"in\"/><arg type=\"as\" direction=\"in\"/><arg type=\"u\" direction=\"out\"/><arg type=\"(ia{sv}av)\" direction=\"out\"/></method>"
    "<method name=\"GetGroupProperties\"><arg type=\"ai\" direction=\"in\"/><arg type=\"as\" direction=\"in\"/><arg type=\"a(ia{sv})\" direction=\"out\"/></method>"
    "<method name=\"Event\"><arg type=\"i\" direction=\"in\"/><arg type=\"s\" direction=\"in\"/><arg type=\"v\" direction=\"in\"/><arg type=\"u\" direction=\"in\"/></method>"
    "<method name=\"EventGroup\"><arg type=\"a(isvu)\" direction=\"in\"/><arg type=\"ai\" direction=\"out\"/></method>"
    "<method name=\"AboutToShow\"><arg type=\"i\" direction=\"in\"/><arg type=\"b\" direction=\"out\"/></method>"
    "<method name=\"AboutToShowGroup\"><arg type=\"ai\" direction=\"in\"/><arg type=\"ai\" direction=\"out\"/><arg type=\"ai\" direction=\"out\"/></method>"
    "<signal name=\"LayoutUpdated\"><arg type=\"u\"/><arg type=\"i\"/></signal>"
    "</interface></node>";

static const char *const ITEM_KEYS[] = { "Category", "Id", "Title", "Status", "IconName", "IconThemePath", "ItemIsMenu", "Menu", NULL };
static const char *const MENU_KEYS[] = { "Version", "Status", "TextDirection", "IconThemePath", NULL };

/* Appends the value of a property as a variant. */
static int put_property(sd_bus_message *m, bool menu, const char *key) {
    if (menu) {
        if (strcmp(key, "Version") == 0) return sd.message_append(m, "v", "u", 3u);
        if (strcmp(key, "Status") == 0) return sd.message_append(m, "v", "s", "normal");
        if (strcmp(key, "TextDirection") == 0) return sd.message_append(m, "v", "s", "ltr");
        if (strcmp(key, "IconThemePath") == 0) return sd.message_append(m, "v", "as", 0);
        return -1;
    }
    if (strcmp(key, "Category") == 0) return sd.message_append(m, "v", "s", "Communications");
    if (strcmp(key, "Id") == 0) return sd.message_append(m, "v", "s", "bloodycord");
    if (strcmp(key, "Title") == 0) return sd.message_append(m, "v", "s", "Bloodycord");
    if (strcmp(key, "Status") == 0) return sd.message_append(m, "v", "s", "Active");
    if (strcmp(key, "IconName") == 0) return sd.message_append(m, "v", "s", "bloodycord");
    if (strcmp(key, "IconThemePath") == 0) return sd.message_append(m, "v", "s", d.theme);
    if (strcmp(key, "ItemIsMenu") == 0) return sd.message_append(m, "v", "b", 0);
    if (strcmp(key, "Menu") == 0) return sd.message_append(m, "v", "o", MENU_PATH);
    return -1;
}

static int send_reply(sd_bus_message *reply, int result) {
    if (result >= 0) result = sd.send(NULL, reply, NULL);
    sd.message_unref(reply);
    return result < 0 ? result : 1;
}

static int properties(sd_bus_message *m, bool menu) {
    sd_bus_message *reply = NULL;
    const char *iface, *key;
    if (sd.message_is_method_call(m, PROPERTIES, "Get") > 0) {
        if (sd.message_read(m, "ss", &iface, &key) < 0 || sd.message_new_method_return(m, &reply) < 0) return 0;
        int result = put_property(reply, menu, key);
        if (result < 0) { sd.message_unref(reply); return 0; }
        return send_reply(reply, result);
    }
    if (sd.message_is_method_call(m, PROPERTIES, "GetAll") <= 0 || sd.message_new_method_return(m, &reply) < 0) return 0;
    int result = sd.message_open_container(reply, 'a', "{sv}");
    for (const char *const *one = menu ? MENU_KEYS : ITEM_KEYS; result >= 0 && *one; one++) {
        result = sd.message_open_container(reply, 'e', "sv");
        if (result >= 0) result = sd.message_append(reply, "s", *one);
        if (result >= 0) result = put_property(reply, menu, *one);
        if (result >= 0) result = sd.message_close_container(reply);
    }
    if (result >= 0) result = sd.message_close_container(reply);
    return send_reply(reply, result);
}

static int on_item(sd_bus_message *m, void *data, sd_bus_error *error) {
    (void)data; (void)error;
    if (sd.message_is_method_call(m, INTROSPECT, "Introspect") > 0) return sd.reply_method_return(m, "s", ITEM_XML);
    if (sd.message_is_method_call(m, ITEM_NAME, "Activate") > 0 || sd.message_is_method_call(m, ITEM_NAME, "SecondaryActivate") > 0) {
        d.events |= EVENT_SHOW;
        return sd.reply_method_return(m, "");
    }
    if (sd.message_is_method_call(m, ITEM_NAME, "ContextMenu") > 0 || sd.message_is_method_call(m, ITEM_NAME, "Scroll") > 0) return sd.reply_method_return(m, "");
    return properties(m, false);
}

/* ---- menu ---- */

enum { ROW_ROOT, ROW_SHOW, ROW_STREAMER, ROW_LINE, ROW_QUIT, ROW_COUNT };

static int put_row(sd_bus_message *m, int row) {
    if (row == ROW_ROOT) return sd.message_append(m, "a{sv}", 1, "children-display", "s", "submenu");
    if (row == ROW_LINE) return sd.message_append(m, "a{sv}", 1, "type", "s", "separator");
    if (row == ROW_STREAMER)
        return sd.message_append(m, "a{sv}", 3, "label", "s", "Streamer Mode", "toggle-type", "s", "checkmark", "toggle-state", "i", d.streamer ? 1 : 0);
    return sd.message_append(m, "a{sv}", 1, "label", "s", row == ROW_SHOW ? "Open Bloodycord" : "Quit Bloodycord");
}

static int layout(sd_bus_message *m) {
    int parent = 0;
    sd_bus_message *reply = NULL;
    if (sd.message_read(m, "i", &parent) < 0 || parent < 0 || parent >= ROW_COUNT || sd.message_new_method_return(m, &reply) < 0) return 0;
    int result = sd.message_append(reply, "u", d.revision);
    if (result >= 0) result = sd.message_open_container(reply, 'r', "ia{sv}av");
    if (result >= 0) result = sd.message_append(reply, "i", parent);
    if (result >= 0) result = put_row(reply, parent);
    if (result >= 0) result = sd.message_open_container(reply, 'a', "v");
    for (int row = ROW_SHOW; parent == ROW_ROOT && result >= 0 && row < ROW_COUNT; row++) {
        result = sd.message_open_container(reply, 'v', "(ia{sv}av)");
        if (result >= 0) result = sd.message_open_container(reply, 'r', "ia{sv}av");
        if (result >= 0) result = sd.message_append(reply, "i", row);
        if (result >= 0) result = put_row(reply, row);
        if (result >= 0) result = sd.message_append(reply, "av", 0);
        if (result >= 0) result = sd.message_close_container(reply);
        if (result >= 0) result = sd.message_close_container(reply);
    }
    if (result >= 0) result = sd.message_close_container(reply);
    if (result >= 0) result = sd.message_close_container(reply);
    return send_reply(reply, result);
}

static void press(int row, const char *what) {
    if (strcmp(what, "clicked") != 0) return;
    if (row == ROW_SHOW) d.events |= EVENT_SHOW;
    if (row == ROW_STREAMER) d.events |= EVENT_STREAMER;
    if (row == ROW_QUIT) d.events |= EVENT_QUIT;
}

static int on_menu(sd_bus_message *m, void *data, sd_bus_error *error) {
    (void)data; (void)error;
    int row = 0;
    const char *what = "";
    if (sd.message_is_method_call(m, INTROSPECT, "Introspect") > 0) return sd.reply_method_return(m, "s", MENU_XML);
    if (sd.message_is_method_call(m, MENU_NAME, "GetLayout") > 0) return layout(m);
    if (sd.message_is_method_call(m, MENU_NAME, "Event") > 0) {
        if (sd.message_read(m, "is", &row, &what) >= 0) press(row, what);
        return sd.reply_method_return(m, "");
    }
    if (sd.message_is_method_call(m, MENU_NAME, "EventGroup") > 0) {
        if (sd.message_enter_container(m, 'a', "(isvu)") >= 0) {
            while (sd.message_enter_container(m, 'r', "isvu") > 0) {
                if (sd.message_read(m, "is", &row, &what) < 0) break;
                press(row, what);
                if (sd.message_skip(m, "vu") < 0 || sd.message_exit_container(m) < 0) break;
            }
        }
        return sd.reply_method_return(m, "ai", 0);
    }
    if (sd.message_is_method_call(m, MENU_NAME, "AboutToShow") > 0) return sd.reply_method_return(m, "b", 0);
    if (sd.message_is_method_call(m, MENU_NAME, "AboutToShowGroup") > 0) return sd.reply_method_return(m, "aiai", 0, 0);
    if (sd.message_is_method_call(m, MENU_NAME, "GetGroupProperties") > 0) {
        sd_bus_message *reply = NULL;
        if (sd.message_new_method_return(m, &reply) < 0) return 0;
        int result = sd.message_open_container(reply, 'a', "(ia{sv})");
        for (row = ROW_ROOT; result >= 0 && row < ROW_COUNT; row++) {
            result = sd.message_open_container(reply, 'r', "ia{sv}");
            if (result >= 0) result = sd.message_append(reply, "i", row);
            if (result >= 0) result = put_row(reply, row);
            if (result >= 0) result = sd.message_close_container(reply);
        }
        if (result >= 0) result = sd.message_close_container(reply);
        return send_reply(reply, result);
    }
    return properties(m, true);
}

static int on_host(sd_bus_message *m, void *data, sd_bus_error *error) {
    (void)data; (void)error;
    int host = 0;
    bool shown = !sd.message_is_method_error(m, NULL) && sd.message_read(m, "v", "b", &host) >= 0 && host;
    d.state = (d.state & ~STATE_TRAY) | STATE_SETTLED | (shown ? STATE_TRAY : 0);
    return 1;
}

static int on_registered(sd_bus_message *m, void *data, sd_bus_error *error) {
    (void)data; (void)error;
    if (sd.message_is_method_error(m, NULL)) { d.state = (d.state & ~STATE_TRAY) | STATE_SETTLED; return 1; }
    sd.call_method_async(d.bus, NULL, WATCHER, "/StatusNotifierWatcher", PROPERTIES, "Get", on_host, NULL, "ss", WATCHER, "IsStatusNotifierHostRegistered");
    return 1;
}

static void show_icon(void) {
    const char *own = NULL;
    if (!d.tray || sd.get_unique_name(d.bus, &own) < 0) return;
    sd.call_method_async(d.bus, NULL, WATCHER, "/StatusNotifierWatcher", WATCHER, "RegisterStatusNotifierItem", on_registered, NULL, "s", own);
}

/* The panel started again, or went away. */
static int on_owner(sd_bus_message *m, void *data, sd_bus_error *error) {
    (void)data; (void)error;
    const char *name, *before, *after;
    if (sd.message_read(m, "sss", &name, &before, &after) < 0 || strcmp(name, WATCHER) != 0) return 0;
    if (after[0]) show_icon(); else d.state &= ~STATE_TRAY;
    return 0;
}

/* ---- global shortcuts ---- */

#define PORTAL "org.freedesktop.portal.Desktop"
#define PORTAL_PATH "/org/freedesktop/portal/desktop"
#define SHORTCUTS_NAME "org.freedesktop.portal.GlobalShortcuts"
#define REQUEST_NAME "org.freedesktop.portal.Request"

static int on_version(sd_bus_message *m, void *data, sd_bus_error *error) {
    (void)data; (void)error;
    if (!sd.message_is_method_error(m, NULL)) d.state |= STATE_PORTAL;
    return 1;
}

static int on_pressed(sd_bus_message *m, void *data, sd_bus_error *error) {
    (void)data; (void)error;
    const char *session, *id;
    if (sd.message_read(m, "os", &session, &id) < 0 || strcmp(session, d.session) != 0) return 0;
    if (strcmp(id, "show") == 0) d.events |= EVENT_SHOW;
    if (strcmp(id, "streamer") == 0) d.events |= EVENT_STREAMER;
    return 0;
}

static int on_refused(sd_bus_message *m, void *data, sd_bus_error *error) {
    (void)data; (void)error;
    if (sd.message_is_method_error(m, NULL)) { d.state |= STATE_REFUSED; d.asked = false; }
    return 1;
}

static void bind_shortcuts(void) {
    sd_bus_message *m = NULL;
    if (sd.message_new_method_call(d.bus, &m, PORTAL, PORTAL_PATH, SHORTCUTS_NAME, "BindShortcuts") < 0) return;
    if (sd.message_append(m, "oa(sa{sv})sa{sv}", d.session,
            2, "show", 1, "description", "s", "Open Bloodycord", "streamer", 1, "description", "s", "Turn streamer mode on or off",
            "", 1, "handle_token", "s", "bloodycord_bind") >= 0)
        sd.call_async(d.bus, NULL, m, on_refused, NULL, 0);
    sd.message_unref(m);
}

/* Both requests answer here: the first one with the session. */
static int on_response(sd_bus_message *m, void *data, sd_bus_error *error) {
    (void)error;
    uint32_t code = 2;
    if (sd.message_read(m, "u", &code) < 0) return 0;
    if (code != 0) { d.state |= STATE_REFUSED; d.asked = false; return 0; }
    if (data) { d.state = (d.state & ~STATE_REFUSED) | STATE_BOUND; return 0; }
    if (sd.message_enter_container(m, 'a', "{sv}") < 0) return 0;
    while (sd.message_enter_container(m, 'e', "sv") > 0) {
        const char *key = "", *value = "";
        if (sd.message_read(m, "s", &key) < 0) return 0;
        if (strcmp(key, "session_handle") == 0) {
            if (sd.message_read(m, "v", "s", &value) < 0) return 0;
            snprintf(d.session, sizeof d.session, "%s", value);
        } else if (sd.message_skip(m, "v") < 0) return 0;
        if (sd.message_exit_container(m) < 0) return 0;
    }
    if (d.session[0]) bind_shortcuts();
    return 0;
}

static void ask_shortcuts(void) {
    static bool listening;
    const char *own = NULL;
    if (d.asked || !(d.state & STATE_PORTAL) || sd.get_unique_name(d.bus, &own) < 0) return;
    d.asked = true;
    d.state &= ~STATE_REFUSED;
    char sender[128], path[256];
    snprintf(sender, sizeof sender, "%s", own + 1);
    for (char *c = sender; *c; c++) if (*c == '.') *c = '_';
    static const char *const tokens[] = { "bloodycord_session", "bloodycord_bind" };
    static int second = 1;
    for (int i = 0; !listening && i < 2; i++) {
        snprintf(path, sizeof path, PORTAL_PATH "/request/%s/%s", sender, tokens[i]);
        sd.match_signal_async(d.bus, NULL, PORTAL, path, REQUEST_NAME, "Response", on_response, NULL, i ? &second : NULL);
    }
    if (!listening) sd.match_signal_async(d.bus, NULL, PORTAL, PORTAL_PATH, SHORTCUTS_NAME, "Activated", on_pressed, NULL, NULL);
    listening = true;
    /* Newer portals ask programs outside a sandbox who they are. Older ones answer with an error, which is fine. */
    sd.call_method_async(d.bus, NULL, PORTAL, PORTAL_PATH, "org.freedesktop.host.portal.Registry", "Register", NULL, NULL, "sa{sv}", "bloodycord", 0);
    sd.call_method_async(d.bus, NULL, PORTAL, PORTAL_PATH, SHORTCUTS_NAME, "CreateSession", on_refused, NULL, "a{sv}", 2,
                         "handle_token", "s", tokens[0], "session_handle_token", "s", "bloodycord");
}

/* ---- calls from Blood ---- */

/* `tray` shows the icon and `shortcuts` asks the desktop for the keys. `theme` is a folder with the
 * icon for programs that are not installed, and may be empty. */
void bloodycord_desk_set(uint32_t tray, uint32_t shortcuts, uint32_t streamer, const uint8_t *theme, size_t theme_len) {
    if (!d.tried) {
        d.tried = true;
        d.revision = 1;
        if (theme_len < sizeof d.theme) memcpy(d.theme, theme, theme_len);
        if (!load() || sd.open_user(&d.bus) < 0) { d.bus = NULL; d.state = STATE_SETTLED; return; }
        sd.add_object(d.bus, NULL, ITEM_PATH, on_item, NULL);
        sd.add_object(d.bus, NULL, MENU_PATH, on_menu, NULL);
        sd.match_signal_async(d.bus, NULL, "org.freedesktop.DBus", "/org/freedesktop/DBus", "org.freedesktop.DBus", "NameOwnerChanged", on_owner, NULL, NULL);
        sd.call_method_async(d.bus, NULL, PORTAL, PORTAL_PATH, PROPERTIES, "Get", on_version, NULL, "ss", SHORTCUTS_NAME, "version");
    }
    if (!d.bus) return;
    if (tray && !d.tray) { d.tray = true; show_icon(); }
    if (shortcuts) ask_shortcuts();
    else if (d.state & STATE_BOUND) {
        sd.call_method_async(d.bus, NULL, PORTAL, d.session, "org.freedesktop.portal.Session", "Close", NULL, NULL, "");
        d.state &= ~STATE_BOUND;
        d.session[0] = 0;
        d.asked = false;
    }
    if (d.streamer != (streamer != 0)) {
        d.streamer = streamer != 0;
        d.revision++;
        if (d.tray) sd.emit_signal(d.bus, MENU_PATH, MENU_NAME, "LayoutUpdated", "ui", d.revision, 0);
    }
}

uint32_t bloodycord_desk_state(void) { return d.state; }

/* Linux keeps the first 15 letters of a process name. */
static bool listed(const char *names, const char *name) {
    while (*names) {
        while (*names == ',' || *names == ' ') names++;
        size_t len = strcspn(names, ",");
        size_t used = len;
        while (used && names[used - 1] == ' ') used--;
        if (used && strncasecmp(names, name, used > 15 ? 15 : used) == 0 && name[used > 15 ? 15 : used] == 0) return true;
        names += len;
    }
    return false;
}

int32_t bloodycord_desk_running(const uint8_t *names, size_t len) {
    static time_t next;
    static int32_t found;
    static char before[1024];
    char list[1024] = "";
    memcpy(list, names, len < sizeof list - 1 ? len : sizeof list - 1);
    struct timespec now;
    clock_gettime(CLOCK_MONOTONIC, &now);
    if (now.tv_sec < next && strcmp(list, before) == 0) return found;
    memcpy(before, list, sizeof before);
    next = now.tv_sec + 3;
    found = 0;
    DIR *all = opendir("/proc");
    if (!all) return 0;
    struct dirent *one;
    while (!found && (one = readdir(all))) {
        if (!isdigit((unsigned char)one->d_name[0])) continue;
        char path[300], name[64] = "";
        snprintf(path, sizeof path, "/proc/%s/comm", one->d_name);
        FILE *file = fopen(path, "re");
        if (!file) continue;
        if (fgets(name, sizeof name, file)) { name[strcspn(name, "\n")] = 0; found = listed(list, name); }
        fclose(file);
    }
    closedir(all);
    return found;
}

uint32_t bloodycord_desk_poll(void) {
    if (d.bus) {
        for (int i = 0; i < 64; i++) {
            int result = sd.process(d.bus, NULL);
            if (result < 0) { sd.flush_close_unref(d.bus); d.bus = NULL; d.state = STATE_SETTLED; break; }
            if (result == 0) break;
        }
    }
    uint32_t events = d.events;
    d.events = 0;
    return events;
}

void bloodycord_desk_close(void) {
    if (d.bus) sd.flush_close_unref(d.bus);
    d.bus = NULL;
    d.state = STATE_SETTLED;
}

#else

void bloodycord_desk_set(uint32_t tray, uint32_t shortcuts, uint32_t streamer, const uint8_t *theme, size_t theme_len) {
    (void)tray; (void)shortcuts; (void)streamer; (void)theme; (void)theme_len;
}
uint32_t bloodycord_desk_state(void) { return STATE_SETTLED; }
int32_t bloodycord_desk_running(const uint8_t *names, size_t len) { (void)names; (void)len; return 0; }
uint32_t bloodycord_desk_poll(void) { return 0; }
void bloodycord_desk_close(void) {}

#endif
