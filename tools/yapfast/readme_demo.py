#!/usr/bin/env python3
"""Makes the README's pictures: a made-up community for Yapfast's fake server, and Bloodycord's real window showing it.

  readme_demo.py FOLDER            makes FOLDER/env.json and its drawings. Pass it on with window.py's --fake "--env FOLDER/env.json",
                                   where FOLDER is a full path
  readme_demo.py FOLDER --shots    also opens window.py at 1280x800 and replaces docs/demo. The clicks go to fixed places,
                                   so look at the pictures after a change of the layout

Needs Pillow, and with --shots what window.py needs. The people, the conversations and the drawings are invented, and nothing leaves the computer.
"""
import json, math, pathlib, random, shutil, subprocess, sys
from PIL import Image, ImageDraw, ImageFilter

out = pathlib.Path(sys.argv[1]).resolve()
out.mkdir(parents=True, exist_ok=True)
rgb = lambda text: tuple(int(text[i:i + 2], 16) for i in (1, 3, 5))


def sky(w, h, top, end):
    a, b = rgb(top), rgb(end)
    strip = Image.new('RGB', (1, h))
    for y in range(h):
        strip.putpixel((0, y), tuple(round(p + (q - p) * y / h) for p, q in zip(a, b)))
    return strip.resize((w, h))


def hills(name, w, h, colors, sun, seed, stars=0):
    """Layers of hills under a sun or a moon."""
    k, at = 2, random.Random(seed)
    image = sky(w * k, h * k, colors[0], colors[1])
    draw = ImageDraw.Draw(image)
    for _ in range(stars):
        x, y, r = at.random() * w * k, at.random() * h * k * .55, at.choice((1, 1, 2, 3))
        draw.ellipse((x - r, y - r, x + r, y + r), fill='#ffffff')
    x, y, r = sun[0] * w * k, sun[1] * h * k, sun[2] * h * k
    glow = Image.new('L', image.size)
    ImageDraw.Draw(glow).ellipse((x - 2 * r, y - 2 * r, x + 2 * r, y + 2 * r), fill=110)
    image.paste(Image.new('RGB', image.size, sun[3]), mask=glow.filter(ImageFilter.GaussianBlur(r * .7)))
    ImageDraw.Draw(image).ellipse((x - r, y - r, x + r, y + r), fill=sun[3])
    for i, color in enumerate(colors[2:]):
        base, waves = h * k * (.55 + .13 * i), [(at.uniform(.6, 1.6) * 2 ** n, at.uniform(0, 6.3), .07 / 1.8 ** n) for n in range(5)]
        line = [(x, base - h * k * sum(a * math.sin(f * 6.3 * x / (w * k) + p) for f, p, a in waves)) for x in range(0, w * k + 8, 8)]
        ImageDraw.Draw(image).polygon([(0, h * k), *line, (w * k, h * k)], fill=color)
    image.resize((w, h), Image.LANCZOS).save(out / name)
    return name


def face(name, top, end, shape, ink='#ffffff'):
    """An avatar: a simple drawing on a gradient."""
    image = sky(512, 512, top, end)
    d = ImageDraw.Draw(image)
    if shape == 'moon':
        part = Image.new('L', image.size)
        ImageDraw.Draw(part).ellipse((126, 126, 386, 386), fill=255)
        ImageDraw.Draw(part).ellipse((206, 86, 436, 316), fill=0)
        image.paste(Image.new('RGB', image.size, ink), mask=part)
    elif shape == 'cat':
        d.polygon([(136, 250), (146, 106), (246, 186)], fill=ink)
        d.polygon([(376, 250), (366, 106), (266, 186)], fill=ink)
        d.ellipse((126, 156, 386, 396), fill=ink)
        for x in (206, 306):
            d.ellipse((x - 16, 246, x + 16, 290), fill=end)
        d.polygon([(242, 312), (270, 312), (256, 328)], fill=end)
    elif shape == 'peak':
        d.polygon([(66, 392), (216, 132), (366, 392)], fill=ink)
        d.polygon([(246, 392), (346, 222), (446, 392)], fill=ink)
        d.ellipse((346, 96, 416, 166), fill=ink)
    elif shape == 'wave':
        for y in (166, 256, 346):
            for x in range(106, 408):
                d.ellipse((x - 17, y + 34 * math.sin(x / 42) - 17, x + 17, y + 34 * math.sin(x / 42) + 17), fill=ink)
    elif shape == 'bot':
        d.line((256, 96, 256, 170), fill=ink, width=18)
        d.ellipse((234, 76, 278, 120), fill=ink)
        d.rounded_rectangle((116, 166, 396, 386), 56, fill=ink)
        for x in (206, 306):
            d.ellipse((x - 28, 236, x + 28, 292), fill=end)
        d.rounded_rectangle((196, 326, 316, 344), 9, fill=end)
    elif shape == 'drop':
        d.polygon([(256, 76), (152, 256), (360, 256)], fill=ink)
        d.ellipse((136, 196, 376, 436), fill=ink)
    image.resize((256, 256), Image.LANCZOS).save(out / name)
    return name


dusk = hills('ridge-at-dusk.png', 1280, 800, ['#2b1b4d', '#ff9a76', '#a4527a', '#6b3a6e', '#3f2756', '#21173a'], (.68, .40, .075, '#ffe3b0'), 4)
night = hills('banner.png', 1200, 480, ['#0b1030', '#3a3f8f', '#30367a', '#222861', '#151a45'], (.50, .30, .10, '#f4f1ff'), 9, 90)
say = lambda who, text='', **more: {'from': who, 'text': text, **more}
react = lambda emoji, *by: {'emoji': emoji, 'by': list(by)}

env = {
    'me': {'username': 'alex', 'name': 'Alex', 'avatar': face('alex.png', '#ff5f6d', '#a3123f', 'drop'), 'email': 'alex@example.org', 'status': 'online',
           'customStatus': {'text': 'Writing Blood', 'emoji': '🩸'}},
    'people': [
        {'key': 'nora', 'name': 'Nora', 'avatar': face('nora.png', '#5b6cff', '#251a6b', 'moon'), 'relationship': 'friend', 'status': 'online', 'playing': 'Night Train',
         'bio': 'Night owl. I draw **maps** of places that do not exist.\nCoffee first ☕', 'pronouns': 'she/her', 'banner': night},
        {'key': 'teo', 'name': 'Teo', 'avatar': face('teo.png', '#ffb347', '#c2410c', 'cat'), 'relationship': 'friend', 'status': 'idle',
         'customStatus': {'text': 'back after lunch', 'emoji': '🥪'}},
        {'key': 'mei', 'name': '小美 Mei', 'username': 'mei', 'avatar': face('mei.png', '#34d399', '#0f766e', 'wave'), 'relationship': 'friend', 'status': 'online',
         'customStatus': {'text': 'Listening to the rain', 'emoji': '🌧️'}},
        {'key': 'ivo', 'name': 'Ivo', 'avatar': face('ivo.png', '#38bdf8', '#1e3a8a', 'peak'), 'relationship': 'friend', 'status': 'dnd', 'playing': 'Chess'},
        {'key': 'lucia', 'name': 'Lucía', 'username': 'lucia', 'avatar': face('lucia.png', '#f472b6', '#86198f', 'moon'), 'relationship': 'incoming', 'status': 'online', 'mobile': True},
        {'key': 'sam', 'name': 'Sam', 'avatar': face('sam.png', '#a3e635', '#3f6212', 'cat'), 'status': 'offline'},
        {'key': 'pip', 'name': 'Pip', 'avatar': face('pip.png', '#94a3b8', '#334155', 'bot'), 'bot': True},
    ],
    'dms': [
        {'with': 'nora', 'messages': [
            say('nora', 'Are you still coming on Saturday?', at='3h ago'),
            say('me', 'Of course! I will bring the *big* thermos ☕'),
            say('nora', 'This is where we stopped last time', files=[dusk], at='48m ago', reactions=[react('😍', 'me')]),
            say('me', 'Same place, one hour earlier?', id='where'),
            say('nora', 'Deal. I will send you the map tonight', reply='where')]},
        {'with': 'mei', 'unread': 1, 'messages': [say('mei', '周六见！🎉', at='20m ago')]},
        {'with': 'teo', 'messages': [say('teo', '¡Gracias por la ayuda!', at='1d ago')]},
        {'with': 'ivo', 'messages': [say('ivo', 'Rematch?', at='2d ago')]},
    ],
    'groups': [{'name': 'Saturday hike', 'with': ['nora', 'teo', 'mei'], 'messages': [say('teo', 'I have the snacks', at='5h ago')]}],
    'servers': [
        {
            'name': 'Blood Workshop', 'icon': face('workshop.png', '#7f1d1d', '#1c0a0f', 'drop', '#ff5f6d'), 'owner': 'nora',
            'roles': [{'name': 'Maintainers', 'color': '#ff6b81', 'hoist': True}, {'name': 'Makers', 'color': '#60a5fa', 'hoist': True}, {'name': 'Newcomers', 'color': '#34d399'}],
            'members': [{'who': 'nora', 'roles': ['Maintainers']}, {'who': 'me', 'roles': ['Maintainers']}, {'who': 'teo', 'roles': ['Makers']}, {'who': 'mei', 'roles': ['Makers']},
                        {'who': 'ivo', 'roles': ['Makers']}, {'who': 'lucia', 'roles': ['Newcomers']}, 'sam', 'pip'],
            'categories': [
                {'name': 'Welcome', 'channels': [
                    {'name': 'rules', 'messages': [say('nora', 'Be kind, and share what you make.', at='9d ago')]},
                    {'name': 'news', 'unread': 1, 'messages': [say('nora', 'The meetup has a date!', at='6h ago')]}]},
                {'name': 'Workshop', 'channels': [
                    {'name': 'general', 'topic': 'Small tools, big ideas. Every language is welcome.', 'messages': [
                        say('lucia', '¡Hola a todos! Acabo de llegar 👋', at='1h ago', reactions=[react('👋', 'nora', 'teo', 'me')]),
                        say('mei', '欢迎！Welcome, <@lucia>'),
                        say('teo', 'Look at the view from yesterday\'s walk', files=[dusk], at='32m ago', reactions=[react('🌄', 'nora', 'mei', 'me'), react('❤️', 'ivo')]),
                        say('nora', 'Beautiful. Is that the *north* ridge?', id='ridge'),
                        say('teo', 'Yes! **40 minutes** from the station', reply='ridge', at='9m ago')]},
                    {'name': 'code', 'topic': 'Snippets, questions and reviews', 'messages': [
                        say('ivo', '## Weekly challenge\nCount the words of a line. Rules:\n- no libraries\n- it has to be `readable`\n- share it here before **Sunday**', at='2h ago', pinned=True, reactions=[react('🔥', 'nora', 'me', 'teo')]),
                        say('me', 'My first try:\n```rust\nfn words(line: &str) -> usize {\n    line.split_whitespace().count()\n}\n```', at='40m ago', id='try', reactions=[react('👏', 'ivo', 'mei')]),
                        say('ivo', '> it has to be readable\nThis one is. ~~Too easy~~ Well done!', reply='try'),
                        say('mei', 'The answer to the bonus question is ||forty-two||', at='12m ago')]},
                    {'name': 'pictures', 'messages': [say('mei', 'Night version', files=[night], at='1d ago')]},
                    {'name': 'help', 'unread': 2, 'mentions': 1, 'messages': [say('sam', 'Anyone here?', at='3h ago'), say('lucia', '<@me> can you help me with the setup?', at='15m ago')]}]},
            ],
        },
        {'name': 'Trail Club', 'icon': face('trail.png', '#22c55e', '#14532d', 'peak'), 'owner': 'teo', 'members': ['nora', 'me'], 'channels': [{'name': 'routes', 'unread': 1, 'messages': [say('teo', 'North ridge, 14 km', at='1d ago')]}]},
        {'name': 'Chess Corner', 'icon': face('chess.png', '#64748b', '#0f172a', 'cat'), 'owner': 'ivo', 'members': ['me'], 'channels': [{'name': 'games', 'messages': [say('ivo', 'e4', at='4d ago')]}]},
    ],
}
(out / 'env.json').write_text(json.dumps(env, ensure_ascii=False, indent=1))

if '--shots' in sys.argv:
    here = pathlib.Path(__file__).resolve()
    root, window = here.parents[2], [sys.executable, str(here.with_name('window.py'))]
    shots = {
        'server': ['click 948 752', 'click 142 254', 'sleep 3', 'move 700 780'],
        'profile': ['click 1092 190', 'sleep 2'],
        'formatting': ['key Escape', 'click 134 288', 'sleep 2', 'move 700 780'],
        'emoji': ['click 983 763', 'sleep 2'],
        'friends': ['key Escape', 'sleep .5', 'click 36 60', 'sleep 2', 'move 900 700'],
        'direct': ['click 142 280', 'sleep 3', 'move 700 780'],
        'switcher': ['key Control_L+k', 'sleep 1'],
        'themes': ['key Escape', 'sleep .5', 'click 346 765', 'sleep 1', 'move 200 600', 'scroll 10', 'sleep 1', 'click 160 334', 'sleep 1', 'move 1240 700'],
        'light': ['click 1022 330', 'sleep 1', 'click 1186 96', 'sleep 1', 'click 36 117', 'sleep 1', 'click 142 254', 'sleep 2', 'move 700 780'],
    }
    subprocess.run([*window, 'start', '--fake', f'--env {out}/env.json'], check=True)
    try:
        subprocess.run([*window, 'do', 'click 456 520', 'sleep 5'], check=True)
        (root / 'docs/demo').mkdir(exist_ok=True)
        for name, steps in shots.items():
            subprocess.run([*window, 'do', *steps, 'sleep 1', f'shot {name}'], check=True)
            shutil.copy(root / f'target/window/shots/{name}.png', root / 'docs/demo')
    finally:
        subprocess.run([*window, 'stop'])
