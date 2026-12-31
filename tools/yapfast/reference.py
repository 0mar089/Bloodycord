#!/usr/bin/env python3
"""Runs Yapfast on a private Weston 13 display with made-up data, to compare it with Bloodycord.

  reference.py start [--size 1280x800] [--discord ["--servers 3 ..."]] [-- YAPFAST_ARGS...]
  reference.py do 'click X Y' 'shot NAME' ...     commands of Yapfast's testing/ui_session.py
  reference.py stop

Yapfast's own scripts/ui-session needs Nix and a newer Weston. This starts the same driver with the
tools that scripts/yapfast-reference.sh prepares. It never reaches the desktop, a real account or
the network: Yapfast runs with --preview or against its own fake server on the loopback.
"""
import json
import os
import shlex
import signal
import subprocess
import sys
import time
import uuid
from pathlib import Path

REF = Path(os.environ.get('YAPFAST_REFERENCE', Path.home() / '.cache/bloodycord/yapfast')).resolve()
STATE = REF / 'state'
LIBS = REF / 'root/usr/lib/x86_64-linux-gnu'
SOCKET = 'wayland-yapfast-frameworks'


def inside(size, fake, rest):
    """The process that owns the display, the bus and Yapfast. It ends with them."""
    width, height = size.split('x')
    runtime = Path(f'/tmp/yapfast-framework-display-{uuid.uuid4().hex[:8]}')
    runtime.mkdir(mode=0o700)
    (runtime / 'bus.conf').write_text('''<busconfig><type>session</type><listen>unix:tmpdir=/tmp</listen><auth>EXTERNAL</auth>
<policy context="default"><allow own="*"/><allow send_destination="*" eavesdrop="true"/><allow eavesdrop="true"/></policy></busconfig>''')
    modules = [f'{path.name}={path}' for folder in ('libweston-13', 'weston') for path in (LIBS / folder).glob('*.so')]
    # Only what the programs need: nothing that leads to the desktop, its bus or its keyring.
    home = runtime / 'home'
    home.mkdir()
    env = dict(PATH=f'{REF}/bun:{REF}/root/usr/bin:/usr/bin:/bin', HOME=str(home), LANG='C.UTF-8', TZ='UTC',
               LD_LIBRARY_PATH=f'{LIBS}:{LIBS}/weston', XDG_RUNTIME_DIR=str(runtime), XDG_CONFIG_HOME=str(home / 'config'),
               XDG_CACHE_HOME=str(home / 'cache'), XDG_DATA_HOME=str(home / 'data'), WAYLAND_DISPLAY=SOCKET,
               WINIT_UNIX_BACKEND='wayland', WESTON_MODULE_MAP=';'.join(modules), YAPFAST_FRAMEWORK_ISOLATED_DISPLAY='1',
               XKB_CONFIG_ROOT='/usr/share/X11/xkb', YAPFAST_FRAMEWORK_COMPOSITOR_LOG=str(STATE / 'weston.log'),
               # Calls need a sound server. Give one with null devices, never the desktop's.
               **{name: os.environ[name] for name in ('PULSE_SERVER', 'YAPFAST_SOUND') if name in os.environ})
    weston = subprocess.Popen([f'{REF}/root/usr/bin/weston', '--backend=headless-backend.so', '--renderer=pixman', '--shell=kiosk-shell.so',
                               f'--width={width}', f'--height={height}', f'--socket={SOCKET}', '--no-config', '--idle-time=0', '--debug',
                               f'--modules={REF}/seat.so', f'--log={STATE / "weston.log"}'], env=env,
                              stdout=(STATE / 'weston.out').open('wb'), stderr=subprocess.STDOUT)
    try:
        for _ in range(150):
            if (runtime / SOCKET).exists() or weston.poll() is not None:
                break
            time.sleep(.1)
        time.sleep(.3)
        driver = ['python3', str(REF / 'yapfast/testing/ui_session.py'), '--state', str(STATE), '--bin', str(REF / 'yapfast-bin'), '--size', size]
        driver += ['--discord', '--fake-args', fake] if fake is not None else []
        driver += ['--', *([] if fake is not None else ['--preview']), *rest]
        subprocess.run(['dbus-run-session', '--config-file', str(runtime / 'bus.conf'), '--', *driver], env=env)
    finally:
        weston.terminate()
        weston.wait()
        subprocess.run(['rm', '-rf', str(runtime)])


def alive():
    try:
        pid = int((STATE / 'session.pid').read_text())
        os.kill(pid, 0)
        return pid
    except (OSError, ValueError):
        return None


def stop():
    pid = alive()
    if pid:
        send(['quit'], quiet=True)
        for _ in range(100):
            if not alive():
                return
            time.sleep(.1)
        os.killpg(pid, signal.SIGTERM)


def send(commands, quiet=False):
    results = STATE / 'results'
    for command in commands:
        mark = uuid.uuid4().hex[:8]
        with (STATE / 'commands').open('a') as pending:
            pending.write(f'{mark}\t{command}\n')
        deadline = time.monotonic() + 60
        answer = None
        while answer is None:
            if not alive() or time.monotonic() > deadline:
                if quiet:
                    return
                raise SystemExit(f'no answer to {command!r}; see {STATE}')
            lines = results.read_text().splitlines() if results.exists() else []
            answer = next((line.split('\t', 2) for line in lines if line.startswith(mark)), None)
            time.sleep(.03)
        if answer[1] != 'ok':
            raise SystemExit(f'{command}: {json.loads(answer[2])}')
        if not quiet and json.loads(answer[2]):
            print(f'{command}: {json.loads(answer[2])}')


def start(args):
    stop()
    size, fake, rest = '1280x800', None, []
    while args:
        word = args.pop(0)
        if word == '--size':
            size = args.pop(0)
        elif word == '--discord':
            fake = args.pop(0) if args and args[0] != '--' and not args[0].startswith('--size') else ''
        elif word == '--':
            rest, args = args, []
        else:
            raise SystemExit(__doc__)
    STATE.mkdir(parents=True, exist_ok=True)
    for entry in STATE.iterdir():
        if entry.name != 'shots':
            subprocess.run(['rm', '-rf', str(entry)])
    child = subprocess.Popen([sys.executable, __file__, 'inside', size, json.dumps(fake), *rest], start_new_session=True,
                             stdin=subprocess.DEVNULL, stdout=(STATE / 'session.log').open('wb'), stderr=subprocess.STDOUT)
    (STATE / 'session.pid').write_text(str(child.pid))
    for _ in range(300):
        if (STATE / 'ready').exists():
            print(f'Yapfast is running at {size}')
            return
        if child.poll() is not None:
            break
        time.sleep(.1)
    raise SystemExit(f'Yapfast did not start; see {STATE}: {shlex.quote((STATE / "session.log").read_text()[-600:])}')


if __name__ == '__main__':
    verb, args = (sys.argv[1] if len(sys.argv) > 1 else ''), sys.argv[2:]
    if verb == 'start':
        start(args)
    elif verb == 'do':
        send(args)
    elif verb == 'stop':
        stop()
    elif verb == 'inside':
        inside(args[0], json.loads(args[1]), args[2:])
    else:
        raise SystemExit(__doc__)
