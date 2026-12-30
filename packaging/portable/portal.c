/* Small stand-in for the two desktop tools Bloodycord runs, through xdg-desktop-portal:
 *   portal zenity --file-selection [--multiple] [--separator=S] [--title=T]
 *   portal xdg-open URL
 * Exit status: 0 done, 1 cancelled, 2 not available. */
#include <gio/gio.h>
#include <stdio.h>
#include <string.h>

#define DESTINATION "org.freedesktop.portal.Desktop"
#define OBJECT "/org/freedesktop/portal/desktop"

struct answer { GMainLoop *loop; guint32 status; char **uris; };

static void on_response(GDBusConnection *bus, const char *sender, const char *path, const char *interface,
                        const char *signal, GVariant *parameters, gpointer data) {
    (void)bus; (void)sender; (void)path; (void)interface; (void)signal;
    struct answer *answer = data;
    g_autoptr(GVariant) results = NULL;
    g_variant_get(parameters, "(u@a{sv})", &answer->status, &results);
    g_variant_lookup(results, "uris", "^as", &answer->uris);
    g_main_loop_quit(answer->loop);
}

static void on_closed(GDBusConnection *bus, gboolean vanished, GError *error, gpointer data) {
    (void)bus; (void)vanished; (void)error;
    g_main_loop_quit(((struct answer *)data)->loop);
}

static int fail(const char *what, GError *error) {
    fprintf(stderr, "%s: %s\n", what, error ? error->message : "unknown error");
    return 2;
}

static int choose(GDBusConnection *bus, int argc, char **argv) {
    const char *separator = "|", *title = "Bloodycord";
    gboolean multiple = FALSE;
    for (int i = 0; i < argc; i++) {
        if (strcmp(argv[i], "--multiple") == 0) multiple = TRUE;
        else if (g_str_has_prefix(argv[i], "--separator=")) separator = argv[i] + 12;
        else if (g_str_has_prefix(argv[i], "--title=")) title = argv[i] + 8;
    }
    struct answer answer = { g_main_loop_new(NULL, FALSE), 2, NULL };
    /* The reply can arrive before the call returns, so listen on the path the portal will use. */
    g_autofree char *token = g_strdup_printf("bloodycord%u", g_random_int());
    g_autofree char *sender = g_strdup(g_dbus_connection_get_unique_name(bus) + 1);
    g_strdelimit(sender, ".", '_');
    g_autofree char *request = g_strdup_printf(OBJECT "/request/%s/%s", sender, token);
    g_dbus_connection_signal_subscribe(bus, DESTINATION, "org.freedesktop.portal.Request", "Response", request,
                                       NULL, G_DBUS_SIGNAL_FLAGS_NONE, on_response, &answer, NULL);
    g_signal_connect(bus, "closed", G_CALLBACK(on_closed), &answer);
    GVariantBuilder options;
    g_variant_builder_init(&options, G_VARIANT_TYPE_VARDICT);
    g_variant_builder_add(&options, "{sv}", "handle_token", g_variant_new_string(token));
    g_variant_builder_add(&options, "{sv}", "multiple", g_variant_new_boolean(multiple));
    g_autoptr(GError) error = NULL;
    g_autoptr(GVariant) reply = g_dbus_connection_call_sync(bus, DESTINATION, OBJECT,
        "org.freedesktop.portal.FileChooser", "OpenFile", g_variant_new("(ssa{sv})", "", title, &options),
        G_VARIANT_TYPE("(o)"), G_DBUS_CALL_FLAGS_NONE, -1, NULL, &error);
    if (!reply) return fail("Could not open the file dialog", error);
    g_main_loop_run(answer.loop);
    if (answer.status != 0 || !answer.uris) return answer.status == 1 ? 1 : 2;
    gboolean first = TRUE;
    for (char **uri = answer.uris; *uri; uri++) {
        g_autofree char *path = g_filename_from_uri(*uri, NULL, NULL);
        if (!path) continue;
        printf("%s%s", first ? "" : separator, path);
        first = FALSE;
    }
    printf("\n");
    return 0;
}

static int open_page(GDBusConnection *bus, const char *url) {
    if (!g_str_has_prefix(url, "https://") && !g_str_has_prefix(url, "http://")) return 2;
    GVariantBuilder options;
    g_variant_builder_init(&options, G_VARIANT_TYPE_VARDICT);
    g_autoptr(GError) error = NULL;
    g_autoptr(GVariant) reply = g_dbus_connection_call_sync(bus, DESTINATION, OBJECT,
        "org.freedesktop.portal.OpenURI", "OpenURI", g_variant_new("(ssa{sv})", "", url, &options),
        G_VARIANT_TYPE("(o)"), G_DBUS_CALL_FLAGS_NONE, -1, NULL, &error);
    return reply ? 0 : fail("Could not open the browser", error);
}

int main(int argc, char **argv) {
    if (argc < 3) return 2;
    g_autoptr(GError) error = NULL;
    g_autoptr(GDBusConnection) bus = g_bus_get_sync(G_BUS_TYPE_SESSION, NULL, &error);
    if (!bus) return fail("No desktop session", error);
    g_dbus_connection_set_exit_on_close(bus, FALSE);
    if (strcmp(argv[1], "zenity") == 0) return choose(bus, argc - 2, argv + 2);
    if (strcmp(argv[1], "xdg-open") == 0) return open_page(bus, argv[2]);
    return 2;
}
