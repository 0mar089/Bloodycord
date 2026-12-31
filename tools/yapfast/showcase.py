#!/usr/bin/env python3
"""Writes a made-up conversation with every kind of text and attachment, for Yapfast's fake server.

  showcase.py FOLDER    makes FOLDER/env.json and its pictures. Pass it on with --fake "--env FOLDER/env.json".

Needs ffmpeg. Nothing here is a real person, and nothing leaves the computer.
"""
import json, pathlib, subprocess, sys

out = pathlib.Path(sys.argv[1]).resolve()
out.mkdir(parents=True, exist_ok=True)


def made(name, source, *more):
    subprocess.run(['ffmpeg', '-v', 'error', '-y', '-f', 'lavfi', '-i', source, *more, str(out / name)], check=True)
    return name


wide = made('wide.png', 'testsrc2=s=1280x720', '-frames:v', '1')
tall = made('tall.png', 'testsrc=s=400x900', '-frames:v', '1')
small = made('small.png', 'smptebars=s=120x80', '-frames:v', '1')
moving = made('moving.gif', 'testsrc2=s=320x240:r=10:d=2')
clip = made('clip.mp4', 'testsrc=s=640x360:r=15:d=3', '-pix_fmt', 'yuv420p')
(out / 'notes.txt').write_text('one\ntwo\n')

say = lambda who, text='', **more: {'from': who, 'text': text, **more}
text = [
    say('ada', '# Large title\n## Middle title\n### Small title\n-# quiet words under it\nplain again', at='3h ago'),
    say('ada', '> a quote with **bold** words\n> and a second line\nafter it'),
    say('bo', '>>> everything after this\nis quoted\n- even a list'),
    say('bo', '- one\n- two\n  - inside\n- three\n1. first\n2. second'),
    say('ada', '**bold** *italic* ***both*** __under__ ~~gone~~ `code` ||a secret|| **bold with `code` and *italic***'),
    say('ada', 'Look <@bo>, <@&Pilots> in <#pictures> at <t:1791295500:f>, <t:1791295500:t>, <t:1791295500:d> and @everyone'),
    say('bo', 'https://example.com/a_b_c?x=1, [masked words](https://example.com/hidden) and <https://example.com/quiet>.'),
    say('bo', '```rust\nfn main() {\n    println!("hi");\n}\n```\nand `one` more'),
    say('ada', 'snake_case_word 2 * 3 * 4 \\*not italic\\* ¯\\_(ツ)_/¯ ** nothing'),
    say('ada', 'A long address https://example.com/' + 'verylongpathwithoutanybreaks' * 6),
    say('bo', '🎉'), say('bo', '🎉 with words 👍🏽 and 👨‍👩‍👧'),
    say('ada', 'Привет, как дела? Γειά σου. שלום עולם. مرحبا بالعالم. สวัสดี. नमस्ते दुनिया. 日本語のテキスト 中文 한국어 ▲ ● → ✓ ∞ ½ “x”', at='5m ago'),
    say('ada', 'Which one?', id='ask', pinned=True),
    say('bo', 'The first 🎲', reply='ask', reactions=[{'emoji': '👍', 'by': ['ada', 'me']}, {'emoji': '🔥', 'by': ['ada']}]),
]
pictures = [
    say('ada', 'A wide one', files=[wide], at='2h ago'), say('ada', '', files=[tall]), say('bo', 'Small', files=[small]),
    say('bo', 'It moves', files=[moving]), say('ada', 'A clip', files=[clip]), say('ada', 'Notes', files=['notes.txt']),
    say('bo', 'Two', files=[wide, tall]), say('bo', 'Three', files=[wide, tall, small]), say('ada', 'Four', files=[wide, tall, small, moving]),
    say('ada', 'Covered', files=[{'path': wide, 'spoiler': True}]),
]
env = {
    'me': {'username': 'robin', 'name': 'Robin', 'status': 'online'},
    'people': [
        {'key': 'ada', 'name': 'Ada', 'relationship': 'friend', 'status': 'online', 'playing': 'Pixel Painter', 'bio': 'Draws **tiny** worlds.\nhttps://example.com'},
        {'key': 'bo', 'name': 'Bo', 'relationship': 'friend', 'status': 'idle', 'customStatus': {'text': 'back after lunch', 'emoji': '🥪'}},
    ],
    'dms': [{'with': 'ada', 'unread': 1, 'messages': [say('me', 'Hello'), say('ada', '- a list\n- in a chat')]}],
    'servers': [{
        'name': 'Hangar', 'owner': 'ada', 'roles': [{'name': 'Pilots', 'color': '#e91e63', 'hoist': True}, {'name': 'Crew', 'color': '#2ecc71'}],
        'members': [{'who': 'ada', 'roles': ['Pilots']}, {'who': 'bo', 'roles': ['Crew'], 'nick': 'Bo the pilot'}, 'me'],
        'categories': [{'name': 'Разговоры', 'channels': [{'name': 'общий-чат'}]}],
        'channels': [{'name': 'text', 'topic': 'Words of every kind', 'messages': text}, {'name': 'pictures', 'messages': pictures}],
    }],
}
(out / 'env.json').write_text(json.dumps(env, ensure_ascii=False, indent=1))
