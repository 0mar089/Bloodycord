#!/usr/bin/env python3
"""Runs Bloodycord's real window against Yapfast's own fake Discord, so that both programs show the same data.

  window.py start [--size 1280x800] [--fake "--servers 3 ..."]     needs target/check and tools/yapfast/reference.py's folder
  window.py do 'move X Y' 'click X Y' 'rightclick X Y' 'scroll N' 'type TEXT' 'key Escape' 'sleep S' 'shot NAME' 'post /_control/...'
  window.py stop
  window.py show [--fake "..."]     opens the window on your own screen, to use by hand. Closing it, or Ctrl+C, ends everything

Except with show, the window is on a private X display. It always has a throwaway home, keyring and bus. Everything it reaches is on the loopback:
a TLS server that passes what it gets to the fake one. Pictures go to target/window.
"""
import asyncio, base64, ctypes, hashlib, json, os, pathlib, shlex, shutil, signal, subprocess, sys, tempfile, time, uuid

ROOT = pathlib.Path(__file__).resolve().parents[2]
REF = pathlib.Path(os.environ.get('YAPFAST_REFERENCE', pathlib.Path.home() / '.cache/bloodycord/yapfast')).resolve()
STATE = ROOT / 'target/window'
sys.path.insert(0, str(ROOT / 'tools'))


async def bridge(port, upstream, folder, ready):
    """TLS in front of the fake server, with its addresses changed to this one's."""
    from aiohttp import ClientSession, DummyCookieJar, WSMsgType, web
    from loopback_tls import certificate
    behind, here = f'http://127.0.0.1:{upstream}', f'https://localhost:{port}/cdn'
    changed = lambda text: text.replace(behind, here).replace(f'http://localhost:{upstream}', here)
    client = ClientSession(cookie_jar=DummyCookieJar(), auto_decompress=True)

    async def socket(request):
        path = '/remote-auth/' if request.path.startswith('/remote-auth') else '/'
        front = web.WebSocketResponse(max_msg_size=0)
        await front.prepare(request)
        async with client.ws_connect(behind + path + '?' + request.query_string, origin='https://discord.com', max_msg_size=0) as back:
            key = {}
            async def pump(source, to, change):
                async for message in source:
                    if message.type != WSMsgType.TEXT:
                        break
                    text = message.data
                    if '"encoded_public_key"' in text:
                        key['print'] = base64.urlsafe_b64encode(hashlib.sha256(base64.b64decode(json.loads(text)['encoded_public_key'])).digest()).decode().rstrip('=')
                    if '"pending_remote_init"' in text:
                        # Yapfast's server makes one up, and Bloodycord takes only the one of its own key, as Discord sends it.
                        text = json.dumps({'op': 'pending_remote_init', 'fingerprint': key['print']})
                        asyncio.get_running_loop().create_task(accept())
                    await to.send_str(change(text))
                await to.close(code=source.close_code or 1000)
            async def accept():
                for step in ('scan', 'confirm'):
                    await asyncio.sleep(.3)
                    await client.post(f'{behind}/_control/qr-{step}')
            await asyncio.gather(pump(front, back, str), pump(back, front, changed))
        return front

    async def passed(request):
        path = request.raw_path[4:] if request.path.startswith('/cdn/') else request.raw_path
        # Discord converts the pictures of people and servers, and Yapfast's server only has them as PNG.
        if path.split('/')[1] in ('avatars', 'icons', 'banners', 'guilds', 'app-icons', 'channel-icons', 'splashes'):
            path = path.replace('.webp', '.png')
        headers = {k: v for k, v in request.headers.items() if k.lower() not in ('host', 'content-length', 'accept-encoding', 'connection')}
        from yarl import URL
        async with client.request(request.method, URL(behind + path, encoded=True), headers=headers, data=await request.read()) as reply:
            body = await reply.read()
            kind = reply.headers.get('Content-Type', 'application/octet-stream')
            if 'json' in kind:
                body = changed(body.decode()).encode()
            with (STATE / 'requests.log').open('a') as log:
                log.write(f'{reply.status} {request.method} {request.raw_path}\n')
            kept = {k: v for k, v in reply.headers.items() if k.lower() in ('retry-after', 'x-ratelimit-remaining', 'x-ratelimit-reset-after')}
            return web.Response(status=reply.status, body=body, headers=kept | {'Content-Type': kind})

    app = web.Application(client_max_size=64 << 20)
    app.add_routes([web.get('/remote-auth/', socket), web.get('/gateway/', socket), web.route('*', '/{path:.*}', passed)])
    runner = web.AppRunner(app)
    await runner.setup()
    await web.TCPSite(runner, '127.0.0.1', port, ssl_context=certificate(folder)).start()
    ready.set()
    await asyncio.Event().wait()


class Pointer:
    """Input through XTEST, as from a real mouse and keyboard."""
    def __init__(self, display):
        self.x, self.t = ctypes.CDLL('libX11.so.6'), ctypes.CDLL('libXtst.so.6')
        self.x.XOpenDisplay.restype = ctypes.c_void_p
        self.x.XStringToKeysym.restype = ctypes.c_ulong
        self.d = ctypes.c_void_p(self.x.XOpenDisplay(display.encode()))
        self.x.XKeysymToKeycode.argtypes = [ctypes.c_void_p, ctypes.c_ulong]

    def done(self):
        self.x.XSync(self.d, 0)

    def move(self, x, y):
        self.t.XTestFakeMotionEvent(self.d, 0, int(x), int(y), 0)
        self.done()

    def press(self, button, times=1):
        for _ in range(times):
            self.t.XTestFakeButtonEvent(self.d, button, 1, 0)
            self.done()
            time.sleep(.03)
            self.t.XTestFakeButtonEvent(self.d, button, 0, 0)
            self.done()
            time.sleep(.03)

    def key(self, names):
        codes = [self.x.XKeysymToKeycode(self.d, self.x.XStringToKeysym(name.encode())) for name in names.split('+')]
        for down, order in ((1, codes), (0, codes[::-1])):
            for code in order:
                self.t.XTestFakeKeyEvent(self.d, code, down, 0)
                self.done()
        time.sleep(.02)

    def type(self, text):
        names = {' ': 'space', '/': 'slash', ':': 'colon', '@': 'at', '.': 'period', '-': 'minus', '#': 'numbersign', '\n': 'Return', '*': 'asterisk', '_': 'underscore', '!': 'exclam', '`': 'grave', '|': 'bar', '>': 'greater'}
        for letter in text:
            name = names.get(letter, letter)
            shifted = letter.isupper() or letter in ':@#*_!|>'
            self.key(('Shift_L+' if shifted else '') + name)


def inside(size, fake_args, shown=False):
    """Owns the display, the servers and the window. They end with it. `shown` uses the screen of whoever runs it."""
    import socket as net
    import threading
    import urllib.request
    width, height = size.split('x')
    if shown and not os.environ.get('DISPLAY'):
        raise SystemExit('There is no X display here. Run it from a terminal of your desktop.')
    home = pathlib.Path(tempfile.mkdtemp(prefix='bloodycord-window-'))
    for part in ('run', 'data'):
        (home / part).mkdir(mode=0o700)
    def free():
        with net.socket() as s:
            s.bind(('127.0.0.1', 0))
            return s.getsockname()[1]
    upstream, port, screen = free(), free(), f':{90 + os.getpid() % 900}'
    started, window = [], None
    signal.signal(signal.SIGTERM, lambda *_: sys.exit(0))
    def run(command, log, **more):
        started.append(subprocess.Popen(command, stdout=(STATE / log).open('wb'), stderr=subprocess.STDOUT, **more))
        return started[-1]
    try:
        run([str(REF / 'bun/bun'), str(REF / 'yapfast/testing/fake_discord.ts'), '--port', str(upstream), *shlex.split(fake_args)], 'fake.log', cwd=REF / 'yapfast')
        if not shown:
            run(['Xvfb', screen, '-screen', '0', f'{width}x{height}x24', '-nolisten', 'tcp'], 'display.log')
        ready = threading.Event()
        threading.Thread(target=lambda: asyncio.run(bridge(port, upstream, home / 'tls', ready)), daemon=True).start()
        ready.wait(10)
        for _ in range(100):
            try:
                net.create_connection(('127.0.0.1', upstream), .2).close()
                break
            except OSError:
                time.sleep(.1)
        env = {k: v for k, v in os.environ.items() if k not in ('WAYLAND_DISPLAY', 'DBUS_SESSION_BUS_ADDRESS', 'XAUTHORITY')}
        env.update(HOME=str(home), XDG_RUNTIME_DIR=str(home / 'run'), XDG_DATA_HOME=str(home / 'data'), XDG_SESSION_TYPE='x11')
        for name in ('XDG_CONFIG_HOME', 'XDG_CACHE_HOME', 'XDG_STATE_HOME'):
            env.pop(name, None)
        if shown:
            # The home changes, so the key of the display has to be named.
            env['XAUTHORITY'] = os.environ.get('XAUTHORITY') or str(pathlib.Path.home() / '.Xauthority')
        else:
            env.update(DISPLAY=screen, TZ='UTC', VK_DRIVER_FILES=os.environ.get('VK_DRIVER_FILES', '/usr/share/vulkan/icd.d/lvp_icd.json'))
        script = 'printf test | gnome-keyring-daemon --unlock --components=secrets >/dev/null 2>&1; exec "$0" "$@"'
        window = run(['dbus-run-session', '--', 'sh', '-c', script, str(ROOT / 'target/check'), str(port), str(home / 'tls/ca.pem'), 'window'], 'app.log', env=env, start_new_session=True)
        if shown:
            print('Bloodycord is open with made-up data. Close its window, or press Ctrl+C here, to end.', flush=True)
            code = window.wait()
            if code:
                raise SystemExit(f'It ended with code {code}; see {STATE / "app.log"}')
            return
        time.sleep(1.5)
        hand = Pointer(screen)
        resize(hand, int(width), int(height))
        (STATE / 'ready').write_text(f'{port} {upstream} {screen}')
        done = 0
        while window.poll() is None:
            lines = (STATE / 'commands').read_text().splitlines() if (STATE / 'commands').exists() else []
            for line in lines[done:]:
                done += 1
                mark, command = line.split('\t', 1)
                verb, _, rest = command.partition(' ')
                answer = 'ok'
                try:
                    if verb == 'quit':
                        return
                    if verb == 'sleep':
                        time.sleep(float(rest))
                    elif verb == 'move':
                        hand.move(*rest.split())
                    elif verb in ('click', 'rightclick', 'doubleclick'):
                        hand.move(*rest.split())
                        time.sleep(.08)
                        hand.press(3 if verb == 'rightclick' else 1, 2 if verb == 'doubleclick' else 1)
                    elif verb == 'scroll':
                        hand.press(5 if int(rest) > 0 else 4, abs(int(rest)))
                    elif verb == 'type':
                        hand.type(rest)
                    elif verb == 'key':
                        hand.key(rest)
                    elif verb == 'shot':
                        subprocess.run(['import', '-display', screen, '-window', 'root', str(STATE / f'shots/{rest}.png')], check=True)
                    elif verb == 'post':
                        path, _, body = rest.partition(' ')
                        answer = urllib.request.urlopen(urllib.request.Request(f'http://127.0.0.1:{upstream}{path}', data=body.encode(), method='POST')).read().decode()[:400]
                    else:
                        answer = f'unknown command {verb}'
                except Exception as problem:
                    answer = f'failed: {problem}'
                with (STATE / 'results').open('a') as results:
                    results.write(f'{mark}\t{json.dumps(answer)}\n')
            time.sleep(.02)
    finally:
        for process in started[::-1]:
            try:
                # The helpers of the window's bus outlive it, in its group.
                os.killpg(process.pid, signal.SIGTERM) if process is window else process.terminate()
            except ProcessLookupError:
                pass
            process.wait(5)
        # The bus's helpers have folders mounted there until they end.
        for _ in range(30):
            shutil.rmtree(home, ignore_errors=True)
            if not home.exists():
                break
            time.sleep(.1)


def resize(hand, width, height):
    """There is no window manager, so the window goes to the corner and gets its size here."""
    x, root = hand.x, ctypes.c_ulong(hand.x.XDefaultRootWindow(hand.d))
    x.XQueryTree.argtypes = [ctypes.c_void_p, ctypes.c_ulong] + [ctypes.c_void_p] * 4
    a, b, count, kids = ctypes.c_ulong(), ctypes.c_ulong(), ctypes.c_uint(), ctypes.POINTER(ctypes.c_ulong)()
    x.XQueryTree(hand.d, root, ctypes.byref(a), ctypes.byref(b), ctypes.byref(kids), ctypes.byref(count))
    for i in range(count.value):
        x.XMoveResizeWindow(hand.d, ctypes.c_ulong(kids[i]), 0, 0, width, height)
    hand.done()


def alive():
    try:
        pid = int((STATE / 'session.pid').read_text())
        os.kill(pid, 0)
        return pid
    except (OSError, ValueError):
        return None


def send(commands, quiet=False):
    for command in commands:
        mark = uuid.uuid4().hex[:8]
        with (STATE / 'commands').open('a') as pending:
            pending.write(f'{mark}\t{command}\n')
        deadline = time.monotonic() + 40
        while True:
            lines = (STATE / 'results').read_text().splitlines() if (STATE / 'results').exists() else []
            answer = next((line.split('\t', 1)[1] for line in lines if line.startswith(mark)), None)
            if answer is not None:
                if answer != '"ok"' and not quiet:
                    print(f'{command}: {json.loads(answer)}')
                break
            if not alive() or time.monotonic() > deadline:
                if quiet:
                    return
                raise SystemExit(f'no answer to {command!r}; see {STATE}')
            time.sleep(.02)


def stop():
    if alive():
        send(['quit'], quiet=True)
        for _ in range(50):
            if not alive():
                return
            time.sleep(.1)


def start(args):
    stop()
    size, fake = '1280x800', ''
    while args:
        word = args.pop(0)
        if word == '--size':
            size = args.pop(0)
        elif word == '--fake':
            fake = args.pop(0)
        else:
            raise SystemExit(__doc__)
    (STATE / 'shots').mkdir(parents=True, exist_ok=True)
    for name in ('commands', 'results', 'ready', 'requests.log'):
        (STATE / name).unlink(missing_ok=True)
    child = subprocess.Popen([sys.executable, __file__, 'inside', size, fake], start_new_session=True, stdin=subprocess.DEVNULL, stdout=(STATE / 'session.log').open('wb'), stderr=subprocess.STDOUT)
    (STATE / 'session.pid').write_text(str(child.pid))
    for _ in range(300):
        if (STATE / 'ready').exists():
            print(f'Bloodycord is running at {size}')
            return
        if child.poll() is not None:
            break
        time.sleep(.1)
    raise SystemExit(f'It did not start; see {STATE}')


if __name__ == '__main__':
    verb, args = (sys.argv[1] if len(sys.argv) > 1 else ''), sys.argv[2:]
    if verb == 'start':
        start(args)
    elif verb == 'do':
        send(args)
    elif verb == 'stop':
        stop()
    elif verb == 'show':
        if args and (len(args) != 2 or args[0] != '--fake'):
            raise SystemExit(__doc__)
        stop()
        STATE.mkdir(parents=True, exist_ok=True)
        try:
            inside('1280x800', args[1] if args else '', shown=True)
        except KeyboardInterrupt:
            pass
    elif verb == 'inside':
        inside(*args)
    else:
        raise SystemExit(__doc__)
