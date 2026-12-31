#!/usr/bin/env python3
"""A desktop with a tray and a GlobalShortcuts portal, for a private session bus only.

It takes the names of the real services, so run it inside `dbus-run-session`. Each line on stdin is a
press: `icon`, `show`, `streamer` or `quit` (menu rows), or `key show` / `key streamer` (shortcuts).
"""
import sys
import dbus
import dbus.service
from dbus.mainloop.glib import DBusGMainLoop
from gi.repository import GLib

WATCHER, PORTAL = "org.kde.StatusNotifierWatcher", "org.freedesktop.portal.Desktop"
SHORTCUTS, PROPERTIES = "org.freedesktop.portal.GlobalShortcuts", "org.freedesktop.DBus.Properties"
MENU = "com.canonical.dbusmenu"
DBusGMainLoop(set_as_default=True)
bus = dbus.SessionBus()
names = [dbus.service.BusName(WATCHER, bus, do_not_queue=True), dbus.service.BusName(PORTAL, bus, do_not_queue=True)]
items, sessions = [], []


def say(*words):
    print(*words, flush=True)


class Watcher(dbus.service.Object):
    @dbus.service.method(WATCHER, in_signature="s", sender_keyword="sender")
    def RegisterStatusNotifierItem(self, service, sender=None):
        items.append(sender)
        say("registered", str(service) == sender)
        GLib.timeout_add(100, look)

    @dbus.service.method(PROPERTIES, in_signature="ss", out_signature="v")
    def Get(self, interface, name):
        return dbus.Boolean(True)


class Request(dbus.service.Object):
    @dbus.service.signal("org.freedesktop.portal.Request", signature="ua{sv}")
    def Response(self, code, results):
        pass


class Portal(dbus.service.Object):
    @dbus.service.method(PROPERTIES, in_signature="ss", out_signature="v")
    def Get(self, interface, name):
        return dbus.UInt32(1)

    def answer(self, sender, token, results):
        path = f"/org/freedesktop/portal/desktop/request/{sender[1:].replace('.', '_')}/{token}"
        request = Request(bus, path)
        GLib.timeout_add(50, lambda: request.Response(dbus.UInt32(0), dbus.Dictionary(results, signature="sv")) and False)
        return dbus.ObjectPath(path)

    @dbus.service.method(SHORTCUTS, in_signature="a{sv}", out_signature="o", sender_keyword="sender")
    def CreateSession(self, options, sender=None):
        sessions.append(f"/org/freedesktop/portal/desktop/session/{sender[1:].replace('.', '_')}/{options['session_handle_token']}")
        return self.answer(sender, options["handle_token"], {"session_handle": sessions[-1]})

    @dbus.service.method(SHORTCUTS, in_signature="oa(sa{sv})sa{sv}", out_signature="o", sender_keyword="sender")
    def BindShortcuts(self, session, shortcuts, parent, options, sender=None):
        say("shortcuts", str(session) == sessions[-1], [str(one[0]) for one in shortcuts])
        return self.answer(sender, options["handle_token"], {})

    @dbus.service.signal(SHORTCUTS, signature="osta{sv}")
    def Activated(self, session, name, time, options):
        pass


def look():
    item = dbus.Interface(bus.get_object(items[-1], "/StatusNotifierItem"), PROPERTIES)
    say("item", {str(k): str(v) for k, v in item.GetAll("org.kde.StatusNotifierItem").items()})
    say("title", str(item.Get("org.kde.StatusNotifierItem", "Title")))
    menu = dbus.Interface(bus.get_object(items[-1], "/MenuBar"), MENU)
    _revision, (_root, _what, rows) = menu.GetLayout(0, -1, dbus.Array([], signature="s"))
    say("menu", [(int(row[0]), str(row[1].get("label", row[1].get("type"))), int(row[1].get("toggle-state", -1))) for row in rows])
    menu.GetGroupProperties(dbus.Array([], signature="i"), dbus.Array([], signature="s"))


def press(source, condition):
    words = sys.stdin.readline().split()
    if not words:
        loop.quit()
        return False
    if words[0] == "key":
        portal.Activated(dbus.ObjectPath(sessions[-1]), words[1], dbus.UInt64(0), dbus.Dictionary({}, signature="sv"))
    elif words[0] == "icon":
        dbus.Interface(bus.get_object(items[-1], "/StatusNotifierItem"), "org.kde.StatusNotifierItem").Activate(0, 0)
    elif words[0] == "menu":
        look()
    else:
        row = {"show": 1, "streamer": 2, "quit": 4}[words[0]]
        dbus.Interface(bus.get_object(items[-1], "/MenuBar"), MENU).Event(row, "clicked", dbus.Int32(0), dbus.UInt32(0))
    say("did", *words)
    return True


watcher, portal = Watcher(bus, "/StatusNotifierWatcher"), Portal(bus, "/org/freedesktop/portal/desktop")
GLib.io_add_watch(sys.stdin, GLib.IO_IN | GLib.IO_HUP, press)
loop = GLib.MainLoop()
say("ready")
loop.run()
