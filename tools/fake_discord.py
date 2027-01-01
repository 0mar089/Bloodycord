#!/usr/bin/env python3
"""Loopback stand-in for Discord's remote-auth gateway, REST API and Gateway.

Test support only: python3 tools/fake_discord.py PORT DIRECTORY [--two|--pictures|--long|--voice|--captcha|--captcha-refused|--bad-fingerprint]
It creates a throwaway CA in DIRECTORY and never contacts Discord.
"""
import asyncio, base64, datetime, functools, hashlib, json, pathlib, struct, sys, zlib

from aiohttp import web, WSMsgType
from cryptography.hazmat.primitives import hashes, serialization
from cryptography.hazmat.primitives.asymmetric import padding

from loopback_tls import certificate

VOICE = None
if "--voice" in sys.argv:
    import fake_voice
    VOICE = fake_voice.Voice("1000000000000000002")

PORT, FOLDER, FLAGS = int(sys.argv[1]), pathlib.Path(sys.argv[2]), set(sys.argv[3:])
TOKEN, TICKET = "fake.session.token", "fake-ticket"
ME = {"id": "1000000000000000001", "username": "omar", "global_name": "Omar", "discriminator": "0", "avatar": "me0"}
MARA = {"id": "1000000000000000002", "username": "mara", "global_name": "Mara", "avatar": "mara0"}
NIKO = {"id": "1000000000000000003", "username": "niko", "global_name": "Niko"}
# With --two, every scan after the first one is this account.
SECOND = {"id": "1000000000000000009", "username": "omar.two", "global_name": "Omar Two", "discriminator": "0", "avatar": "two0"}
TOKENS = {TOKEN: ME, "fake.session.token.two": SECOND}
GUILD, LOUNGE = "2000000000000000001", "2000000000000000002"
GENERAL = "3000000000000000002"
CDN = f"https://localhost:{PORT}/cdn"
EMOJI, STICKER = "6000000000000000001", "7000000000000000001"
MOVING_EMOJI, MOVING_STICKER = "6000000000000000002", "7000000000000000002"
OAEP = padding.OAEP(mgf=padding.MGF1(hashes.SHA256()), algorithm=hashes.SHA256(), label=None)
# Field 11 of the settings: status "idle", a flag that must survive, and a part that is not the status.
SETTINGS = b"\x0a\x02\x08\x09" + b"\x5a\x0c" + b"\x0a\x06\x0a\x04idle" + b"\x1a\x02\x08\x01"
keys, state = {}, {"last": None, "beats": 0}


@functools.lru_cache(None)
def png(w, h, tint):
    """A diagonal gradient, so that a wrong size, crop or channel order shows."""
    rows = b"".join(b"\0" + b"".join(bytes((tint[0] * x // w, tint[1] * y // h, tint[2])) for x in range(w)) for y in range(h))
    def part(kind, data):
        return struct.pack(">I", len(data)) + kind + data + struct.pack(">I", zlib.crc32(kind + data))
    return b"\x89PNG\r\n\x1a\n" + part(b"IHDR", struct.pack(">IIBBBBB", w, h, 8, 2, 0, 0, 0)) + part(b"IDAT", zlib.compress(rows)) + part(b"IEND", b"")


@functools.lru_cache(None)
def apng(w, h, tints, ms, plays=0):
    """A plain color for each frame, so that a still picture and each frame differ."""
    def part(kind, data):
        return struct.pack(">I", len(data)) + kind + data + struct.pack(">I", zlib.crc32(kind + data))
    out = b"\x89PNG\r\n\x1a\n" + part(b"IHDR", struct.pack(">IIBBBBB", w, h, 8, 6, 0, 0, 0)) + part(b"acTL", struct.pack(">II", len(tints), plays))
    count = 0
    for i, tint in enumerate(tints):
        out += part(b"fcTL", struct.pack(">IIIIIHHBB", count, w, h, 0, 0, ms, 1000, 0, 0))
        body = zlib.compress((b"\0" + bytes(tint) * w) * h)
        count += 1
        if i:
            out += part(b"fdAT", struct.pack(">I", count) + body)
            count += 1
        else:
            out += part(b"IDAT", body)
    return out + part(b"IEND", b"")


async def picture(request):
    # The token must never reach the picture hosts.
    assert "Authorization" not in request.headers
    path = request.match_info["path"]
    state.setdefault("pictures", []).append(path)
    if path in state.get("files", {}):
        return web.Response(body=state["files"][path], content_type="image/png")
    sample = {"clip.mp4": "clip.mp4", "moving.gif": "moving.gif", "picker.webp": "picker.webp"}.get(path.rsplit("/", 1)[-1])
    if path.startswith("emojis/") and request.query.get("animated") == "true":
        sample = "emoji.webp"
    if path == f"stickers/{MOVING_STICKER}.png":
        sample = "sticker.png"
    if path.startswith("stickers/") and path.endswith(".json"):
        sample = "lottie.json"
    if sample and not (sample == "clip.mp4" and request.query.get("format") == "webp"):
        return web.FileResponse(pathlib.Path(__file__).parent / "samples" / sample)
    if path.startswith("media/v1/collectibles-shop/") and path.endswith("/animated") or path.startswith("assets/profile_effects/503/"):
        return web.Response(body=apng(90, 90, ((255, 0, 0, 120), (0, 255, 0, 120), (0, 0, 255, 120)), 100), content_type="image/png")
    tint = hashlib.sha256(path.encode()).digest()
    w, h = (400, 300) if path.startswith("attachments/") else (128, 128)
    return web.Response(body=png(w, h, (tint[0] | 128, tint[1] | 128, tint[2])), content_type="image/png")


async def sticker_packs(_request):
    return web.json_response({"sticker_packs": [{"id": "1", "name": "Wumpus", "stickers": [
        {"id": "7100000000000000001", "name": "Wave", "format_type": 1}, {"id": "7100000000000000002", "name": "Moving", "format_type": 3}]}]})


async def gifs(request):
    assert request.headers["Authorization"] in TOKENS and request.query["media_format"] == "tinywebp"
    what = request.match_info["what"]
    state.setdefault("gifs", []).append(f"{what} {request.query.get('q', '')}".strip())
    tile = {"src": f"{CDN}/picker.webp", "width": 220, "height": 140}
    if what == "trending":
        return web.json_response({"gifs": [tile], "categories": [{"name": n, "src": tile["src"]} for n in ("happy", "good night", "thank you")]})
    return web.json_response([tile | {"id": str(i), "url": f"https://gifs.example/{i}", "height": 140 + 40 * (i % 3)} for i in range(12)])


def clip_embed(page):
    return {"type": "gifv", "url": page, "provider": {"name": "Tenor"},
            "thumbnail": {"url": "https://gifs.example/a.png", "proxy_url": f"{CDN}/attachments/poster.png", "width": 220, "height": 140},
            "video": {"url": "https://gifs.example/a.mp4", "proxy_url": f"{CDN}/attachments/clip.mp4", "width": 220, "height": 140}}


def attachment(name, size, w=400, h=300, kind="image/png", folder="1"):
    url = f"{CDN}/attachments/{GENERAL}/{folder}/{name}"
    return {"id": folder, "filename": name, "size": size, "url": url, "proxy_url": url, "width": w, "height": h, "content_type": kind}


def snowflake(minutes_ago, n=0):
    now = datetime.datetime.now(datetime.timezone.utc).timestamp() - minutes_ago * 60
    return str((int(now * 1000) - 1420070400000 << 22) + n)


def seal(key, data):
    return base64.b64encode(key.encrypt(data, OAEP)).decode()


def b64url(data):
    return base64.urlsafe_b64encode(data).decode().rstrip("=")


async def remote_auth(request):
    assert request.headers["Origin"] == "https://discord.com" and request.query["v"] == "2"
    ws = web.WebSocketResponse()
    await ws.prepare(request)
    await ws.send_json({"op": "hello", "timeout_ms": 142637, "heartbeat_interval": 41250})
    init = await ws.receive_json()
    der = base64.b64decode(init["encoded_public_key"])
    key = serialization.load_der_public_key(der)
    assert init["op"] == "init" and key.key_size == 2048
    nonce = b"\x00\xffnonce-with-any-bytes"
    await ws.send_json({"op": "nonce_proof", "encrypted_nonce": seal(key, nonce)})
    answer = await ws.receive_json()
    if answer != {"op": "nonce_proof", "proof": b64url(hashlib.sha256(nonce).digest())}:
        await ws.close(code=4002)
        return ws
    fingerprint = b64url(hashlib.sha256(b"other" if "--bad-fingerprint" in FLAGS else der).digest())
    keys["current"] = key
    state["scans"] = state.get("scans", 0) + 1
    scanned = SECOND if "--two" in FLAGS and state["scans"] > 1 else ME
    keys["token"] = next(token for token, who in TOKENS.items() if who is scanned)
    await ws.send_json({"op": "pending_remote_init", "fingerprint": fingerprint})
    await asyncio.sleep(float(next((f[7:] for f in FLAGS if f.startswith("--scan=")), 1)))
    await ws.send_json({"op": "pending_ticket", "encrypted_user_payload": seal(key, f"{scanned['id']}:0:{scanned['avatar']}:{scanned['username']}".encode())})
    await asyncio.sleep(1.5)
    await ws.send_json({"op": "pending_login", "ticket": TICKET})
    await ws.close(code=1000)
    return ws


async def login(request):
    body = await request.json()
    solved = {"X-Captcha-Key": "answer-from-the-page", "X-Captcha-Rqtoken": "fake-rqtoken", "X-Captcha-Session-Id": "fake-session"}
    if "--captcha-refused" in FLAGS or "--captcha" in FLAGS and any(request.headers.get(k) != v for k, v in solved.items()):
        return web.json_response({"captcha_key": ["captcha-required"], "captcha_service": "hcaptcha", "captcha_sitekey": "fake-sitekey",
                                  "captcha_rqdata": "fake-rqdata", "captcha_rqtoken": "fake-rqtoken", "captcha_session_id": "fake-session"}, status=400)
    if body != {"ticket": TICKET}:
        return web.json_response({"message": "bad ticket"}, status=400)
    return web.json_response({"encrypted_token": seal(keys["current"], keys["token"].encode())})


def text_message(author, content, minutes, n=0, channel=GENERAL, **extra):
    return {"id": snowflake(minutes, n), "channel_id": channel, "author": author, "content": content, "type": 0, "mentions": [], "attachments": [], **extra}


async def history(request):
    if request.headers.get("Authorization") not in TOKENS:
        return web.json_response({"message": "401"}, status=401)
    channel = request.match_info["channel"]
    if channel == "3000000000000000006":
        return web.json_response({"message": "Missing Access"}, status=403)
    if channel != GENERAL:
        return web.json_response([text_message(MARA, "Hey! Are you around tonight?", 30, channel=channel)])
    if "--long" in FLAGS:
        # Two full pages, numbered, to try scrolling and older messages by hand.
        first = 51 if "before" not in request.query else 1
        base = 100 if "before" not in request.query else 300
        page = [text_message(MARA if i % 2 else NIKO, f"Message number {first + i}.", base - i, i) for i in range(50)]
        return web.json_response(page[::-1])
    if "before" in request.query:
        assert int(request.query["before"]) > 0
        return web.json_response([text_message(MARA, "Older two.", 200, 41), text_message(NIKO, "Older one.", 201, 40)])
    lines = [(MARA, "The new build is up."), (NIKO, "Trying it now."), (NIKO, "QR sign-in worked on the first try."),
             (ME, "Nice. Keep the logs, please."), (MARA, "**Reminder:** standup moves to 10:00 tomorrow."), (NIKO, "Works for me.")]
    found = [text_message(who, line, 60 - i * 7, i) for i, (who, line) in enumerate(lines)]
    found.append(text_message(MARA, "Here are the notes, <@1000000000000000001>", 5, 9, mentions=[ME], attachments=[{"filename": "notes.pdf"}]))
    if "--pictures" in FLAGS:
        gallery = [attachment(f"photo{i}.png", 90000, folder=str(i)) for i in range(2)]
        found.append(text_message(NIKO, f"Two photos <:spark:{EMOJI}> \U0001f44d", 4, 10, attachments=gallery))
        found.append(text_message(MARA, "", 3, 11, sticker_items=[{"id": STICKER, "name": "Drop", "format_type": 1}]))
        found.append(text_message(NIKO, "https://example.com/post", 2, 12, embeds=[{"type": "article", "url": "https://example.com/post", "title": "A post",
            "description": "What the page says about itself.", "thumbnail": {"url": "https://example.com/a.png", "proxy_url": f"{CDN}/attachments/external.png", "width": 400, "height": 300}}]))
        found.append(text_message(NIKO, f"<a:spin:{MOVING_EMOJI}> moves in a line", 2, 14))
        found.append(text_message(MARA, "https://gifs.example/1", 1, 15, embeds=[clip_embed("https://gifs.example/1")]))
        found.append(text_message(NIKO, "", 1, 16, attachments=[attachment("moving.gif", 9000, 220, 140, "image/gif", "7")]))
        found.append(text_message(MARA, "", 1, 17, sticker_items=[{"id": MOVING_STICKER, "name": "Ball", "format_type": 2}, {"id": "7100000000000000002", "name": "Moving", "format_type": 3}]))
        found.append(text_message(MARA, "\U0001f525\u2764\ufe0f\U0001f602", 1, 13))
    return web.json_response(found[::-1])


def ready():
    everyone = {"id": GUILD, "name": "@everyone", "permissions": str((1 << 20 | 1 << 21 if VOICE else 0) | 1 << 10 | 1 << 11 | 1 << 6 | 1 << 51)}
    hidden = [{"id": GUILD, "type": 0, "allow": "0", "deny": "1024"}]
    def channel(n, name, kind, position, parent=None, rules=()):
        return {"id": f"30000000000000000{n:02}", "name": name, "type": kind, "position": position, "parent_id": parent, "permission_overwrites": list(rules)}
    top, voice = "3000000000000000001", "3000000000000000007"
    channels = [channel(1, "Text channels", 4, 0), channel(2, "general", 0, 0, top), channel(3, "design", 0, 1, top), channel(4, "releases", 5, 2, top),
                channel(5, "staff-only", 0, 3, top, hidden), channel(6, "archive", 0, 4, top), channel(7, "Voice channels", 4, 1), channel(8, "Lobby", 2, 0, voice), *([channel(9, "Studio", 2, 1, voice)] if VOICE else [])]
    member = {"user": ME, "roles": []}
    return {"v": 9, "user": ME, "session_id": "s", "resume_gateway_url": "", "guilds": [
        {"id": GUILD, "name": "Night Shift", "icon": "night0", "owner_id": "9",
         "emojis": [{"id": EMOJI, "name": "spark", "animated": False}, {"id": MOVING_EMOJI, "name": "spin", "animated": True}], "stickers": [{"id": STICKER, "name": "Drop", "format_type": 1}, {"id": MOVING_STICKER, "name": "Ball", "format_type": 2}], "roles": [everyone], "members": [member], "channels": channels,
         **({"voice_states": [seat(MARA, LOBBY, "m")]} if VOICE else {})},
        {"id": LOUNGE, "name": "Lounge", "owner_id": ME["id"], "roles": [], "members": [member], "channels": [{"id": "3100000000000000001", "name": "welcome", "type": 0, "position": 0}]}],
        "private_channels": [{"id": "4000000000000000001", "type": 1, "last_message_id": snowflake(30), "recipients": [MARA]},
                             {"id": "4000000000000000002", "type": 3, "name": None, "recipients": [MARA, NIKO]}],
        "relationships": [{"id": MARA["id"], "type": 1, "user": MARA}, {"id": NIKO["id"], "type": 3, "user": NIKO}]}


def ready_two():
    """An account that shares nothing with the first one."""
    home = "2000000000000000009"
    return {"v": 9, "user": SECOND, "session_id": "t", "resume_gateway_url": "", "private_channels": [], "relationships": [], "guilds": [
        {"id": home, "name": "Second Home", "owner_id": SECOND["id"], "roles": [], "members": [{"user": SECOND, "roles": []}],
         "channels": [{"id": "3200000000000000001", "name": "quiet", "type": 0, "position": 0}]}]}


async def send_message(request):
    if request.headers.get("Authorization") not in TOKENS:
        return web.json_response({"message": "401"}, status=401)
    channel = request.match_info["channel"]
    uploaded = []
    if request.content_type == "multipart/form-data":
        body, folder = None, str(900 + state.get("sent", 0))
        async for part in await request.multipart():
            data = await part.read()
            if part.name == "payload_json":
                body = json.loads(data)
            else:
                assert part.name == f"files[{len(uploaded)}]"
                state.setdefault("files", {})[f"attachments/{GENERAL}/{folder}/{part.filename}"] = data
                uploaded.append(attachment(part.filename, len(data), folder=folder, kind=part.headers["Content-Type"]))
        assert [a["filename"] for a in body["attachments"]] == [a["filename"] for a in uploaded]
    else:
        assert request.content_type == "application/json"
        body = await request.json()
        assert body["content"] or body.get("sticker_ids") or body["message_reference"]["type"] == 1
    assert body["tts"] is False
    if channel == "3000000000000000006":
        return web.json_response({"message": "Missing Permissions"}, status=403)
    extra = {"attachments": uploaded}
    if "sticker_ids" in body:
        extra["sticker_items"] = [{"id": i, "name": "Drop", "format_type": 1} for i in body["sticker_ids"]]
    if "message_reference" in body:
        extra |= {"type": 19, "message_reference": {"message_id": body["message_reference"]["message_id"]}}
    if body.get("message_reference", {}).get("type") == 1:
        state.setdefault("deeds", []).append(["POST", f"/channels/{channel}/messages", {"forward": True, "content": body["content"]}])
        extra = {"message_reference": body["message_reference"], "message_snapshots": [{"message": {"content": "What was forwarded"}}]}
    state["sent"] = state.get("sent", 0) + 1
    message = {**text_message(ME, body["content"], 0, 30 + state["sent"], channel=channel), **extra}
    state.setdefault("known", {})[message["id"]] = message
    if state.get("socket") is not None and not state["socket"].closed:
        state["sequence"] += 1
        await state["socket"].send_json({"op": 0, "s": state["sequence"], "t": "MESSAGE_CREATE", "d": message})
    return web.json_response(message)


async def deeds(request):
    """Edits, deletions, reactions, pins and read marks. The answer comes first and then the Gateway says the same."""
    if request.headers.get("Authorization") not in TOKENS:
        return web.json_response({"message": "401"}, status=401)
    path, body = request.path.removeprefix("/api/v9"), await request.text()
    sent = json.loads(body) if body else None
    channel, message = request.match_info.get("channel"), request.match_info.get("message")
    if path.endswith("/messages/pins"):
        return web.json_response({"items": [{"pinned_at": "2026-01-01T00:00:00Z", "message": text_message(MARA, "The pinned one.", 300, 3, pinned=True)}], "has_more": False})
    state.setdefault("deeds", []).append([request.method, path.replace(message or "?", "MESSAGE"), sent])
    known = state.setdefault("known", {}).get(message)
    async def say(name, data):
        state["sequence"] += 1
        await state["socket"].send_json({"op": 0, "s": state["sequence"], "t": name, "d": data})
    if path.endswith("/ack") or path.endswith("ack-bulk"):
        return web.json_response({"token": None})
    if "/reactions/" in path:
        emoji = request.match_info["emoji"]
        if emoji == "\U0001f525":
            return web.json_response({"message": "Reaction blocked", "code": 90001}, status=403)
        name, _, ident = emoji.partition(":")
        added = "ADD" if request.method == "PUT" else "REMOVE"
        await say(f"MESSAGE_REACTION_{added}", {"channel_id": channel, "message_id": message, "user_id": ME["id"], "emoji": {"name": name, "id": ident or None}})
        return web.Response(status=204)
    if "/pins/" in path:
        await say("CHANNEL_PINS_UPDATE", {"channel_id": channel})
        return web.Response(status=204)
    if request.method == "PATCH":
        if known is None or known["author"]["id"] != ME["id"]:
            return web.json_response({"message": "Cannot edit a message authored by another user", "code": 50005}, status=403)
        known |= {"content": sent["content"], "edited_timestamp": "2026-01-01T00:00:00Z"}
        await say("MESSAGE_UPDATE", known)
        return web.json_response(known)
    if known is None:
        return web.json_response({"message": "Unknown Message", "code": 10008}, status=404)
    del state["known"][message]
    await say("MESSAGE_DELETE", {"id": message, "channel_id": channel})
    return web.Response(status=204)


async def settings(request):
    if request.headers.get("Authorization") not in TOKENS:
        return web.json_response({"message": "401"}, status=401)
    if request.method == "PATCH":
        sent = base64.b64decode((await request.json())["settings"])
        # Only the status part, with the flag still inside.
        assert sent[0] == 0x5A and b"\x1a\x02\x08\x01" in sent
        state["settings"] = sent
        state.setdefault("changes", []).append(sent.decode("latin-1"))
    return web.json_response({"settings": base64.b64encode(state.get("settings", SETTINGS)).decode()})


async def typing(request):
    if request.headers.get("Authorization") not in TOKENS:
        return web.json_response({"message": "401"}, status=401)
    state.setdefault("typing", []).append(request.match_info["channel"])
    return web.Response(status=204)


async def people(request):
    """Friendships, notes, profiles and linked accounts. Keeps what it was told, so that the next answer shows it."""
    if request.headers.get("Authorization") not in TOKENS:
        return web.json_response({"message": "401"}, status=401)
    path, body = request.path.removeprefix("/api/v9"), await request.text()
    sent = json.loads(body) if body else None
    # Pictures travel inside the JSON. Their hash is enough to compare them.
    shown = {k: "sha256:" + hashlib.sha256(base64.b64decode(v.split(",", 1)[1])).hexdigest() if str(v).startswith("data:image/") else v for k, v in (sent or {}).items()}
    if request.method != "GET":
        state.setdefault("people", []).append([request.method, path, shown])
    mine = state.setdefault("mine", {"global_name": "Omar", "bio": "Before", "pronouns": ""})
    done = web.Response(status=204)
    if path == "/users/@me/relationships":
        if sent["username"] == "captcha":
            return web.json_response({"captcha_key": ["captcha-required"], "captcha_sitekey": "fake-sitekey", "captcha_service": "hcaptcha"}, status=400)
        return done if sent["username"] == "vera" else web.json_response({"code": 80004, "message": "No users with DiscordTag exist"}, status=400)
    if path.startswith("/users/@me/notes/"):
        notes = state.setdefault("notes", {})
        if request.method == "PUT":
            notes[path] = sent["note"]
            return done
        return web.json_response({"note": notes[path]}) if path in notes else web.json_response({"code": 10013, "message": "Unknown User"}, status=404)
    if path.endswith("/profile") and request.method == "GET":
        who = path.split("/")[2]
        assert who in (ME["id"], MARA["id"], NIKO["id"]) and request.query["with_mutual_friends"] == "true"
        if who == ME["id"]:
            return web.json_response({"user": ME | {"global_name": mine["global_name"]}, "user_profile": {"bio": mine["bio"], "pronouns": mine["pronouns"]}, "premium_type": 0})
        if who == NIKO["id"]:
            worn = {"avatar_decoration_data": {"asset": "a_ring", "sku_id": "501"}, "primary_guild": {"identity_guild_id": GUILD, "identity_enabled": True, "tag": "NITE", "badge": "tag0"},
                    "collectibles": {"nameplate": {"sku_id": "502", "asset": "nameplates/night/", "palette": "cobalt"}}}
            return web.json_response({"user": NIKO | worn, "user_profile": {"bio": "", "pronouns": "", "theme_colors": [0x101040, 0x204060], "profile_effect": {"sku_id": "503"}},
                                      "mutual_guilds": [{"id": GUILD, "nick": None}], "mutual_friends": [], "wishlist_settings": {"600": {"visibility": 1}},
                                      "widgets": [{"id": "1", "data": {"type": "favorite_games", "games": [{"game_id": "701", "comment": "Every night", "tags": ["chill_vibes"]}]}}, {"id": "2", "data": {"type": "application", "application_id": "801"}}]})
        return web.json_response({"user": MARA, "user_profile": {"bio": "Night shift", "pronouns": "she/her"}, "mutual_guilds": [{"id": GUILD, "nick": None}], "mutual_friends": [NIKO],
                                  "badges": [{"id": "b", "description": "Tester", "icon": "badge0"}], "connected_accounts": [{"type": "github", "id": "1", "name": "mara", "verified": True}]})
    if path == "/games":
        assert request.query.getall("game_ids") == ["701"]
        return web.json_response([{"id": "701", "name": "Night Drive", "media": {"cover": {"type": "hash", "value": "cover0"}}}])
    if path == "/applications/public":
        assert request.query.getall("application_ids") == ["801"]
        return web.json_response([{"id": "801", "name": "Lamp"}])
    if path == "/wishlists/600":
        assert request.query["source"] == "user_profile"
        return web.json_response({"id": "600", "wishlist_items": [{"sku_id": "504", "sku": {"id": "504", "name": "Lantern", "product_line": 7}, "collectibles_item": {"type": 0, "asset": "a_lantern"}}]})
    if path == "/collectibles-products/503":
        return web.json_response({"sku_id": "503", "items": [{"type": 1, "staticFrameSrc": "/assets/profile_effects/night.png", "effects": [
            {"src": "/assets/profile_effects/503/loop.png", "loop": True, "start": 500, "duration": 900, "loopDelay": 300, "position": {"x": 0, "y": 20}, "zIndex": 2},
            {"src": "/assets/profile_effects/503/intro.png", "loop": False, "start": 0, "duration": 500, "position": {"x": 0, "y": 0}, "zIndex": 1}]}]})
    if path in ("/users/@me", "/users/@me/profile"):
        mine.update({k: v for k, v in sent.items() if k in mine})
        return web.json_response({})
    if path == "/users/@me/connections":
        return web.json_response([{"type": "github", "id": "77", "name": "omar", "verified": True, "visibility": 1}])
    if path == "/connections/github/authorize":
        return web.json_response({"url": "https://github.example/authorize"})
    if path == "/oauth2/tokens":
        return web.json_response([{"id": "88", "scopes": ["identify"], "application": {"id": "9", "name": "Night Bot", "description": "", "icon": None}}])
    return done


def member_list():
    def row(who, status, **more):
        return {"member": {"user": who, "roles": [], "presence": {"status": status, "activities": [], **more}}}
    note = [{"type": 4, "name": "Custom Status", "state": "on the night shift", "emoji": {"name": "\U0001f319"}}]
    items = [{"group": {"id": "online", "count": 2}}, row(MARA, "online", activities=note), row(ME, "idle"), {"group": {"id": "offline", "count": 1}}, row(NIKO, "offline")]
    return {"guild_id": GUILD, "id": "everyone", "groups": [{"id": "online", "count": 2}, {"id": "offline", "count": 1}],
            "ops": [{"op": "SYNC", "range": [0, 99], "items": items}]}


async def open_dm(request):
    if request.headers.get("Authorization") not in TOKENS:
        return web.json_response({"message": "401"}, status=401)
    assert (await request.json()) == {"recipients": [MARA["id"]]}
    return web.json_response({"id": "4000000000000000001", "type": 1, "last_message_id": snowflake(30), "recipients": [MARA]})


async def later(ws):
    await asyncio.sleep(2)
    if not ws.closed:
        await ws.send_json({"op": 0, "s": 2, "t": "SOMETHING_NEW", "d": {"odd": True}})
        await ws.send_json({"op": 0, "s": 3, "t": "MESSAGE_CREATE", "d": text_message(NIKO, "This one arrived live.", 0, 20)})


async def gateway(request):
    ws = web.WebSocketResponse(max_msg_size=0)
    await ws.prepare(request)
    await ws.send_json({"op": 10, "s": None, "t": None, "d": {"heartbeat_interval": 1000}})
    async for raw in ws:
        if raw.type != WSMsgType.TEXT:
            break
        packet = json.loads(raw.data)
        if packet["op"] == 1:
            state["beats"] += 1
            await ws.send_json({"op": 11})
        elif packet["op"] == 37:
            state.setdefault("watched", []).extend(packet["d"]["subscriptions"])
            asked = packet["d"]["subscriptions"].get(GUILD, {}).get("channels", {})
            if asked:
                assert list(asked.values()) == [[[0, 99]]]
                await ws.send_json({"op": 0, "s": 3, "t": "GUILD_MEMBER_LIST_UPDATE", "d": member_list()})
        elif packet["op"] == 4 and VOICE:
            await voice_state(packet["d"])
        elif packet["op"] == 3:
            state.setdefault("presence", []).append(packet["d"])
        elif packet["op"] == 2:
            if packet["d"]["token"] not in TOKENS or "--revoked" in FLAGS:
                await ws.close(code=4004)
                break
            await ws.send_json({"op": 0, "s": 1, "t": "READY", "d": ready() if packet["d"]["token"] == TOKEN else ready_two()})
            if packet["d"]["token"] != TOKEN:
                continue
            state["socket"], state["sequence"] = ws, 3
            await ws.send_json({"op": 0, "s": 1, "t": "PRESENCE_UPDATE", "d": {"user": {"id": MARA["id"]}, "status": "dnd", "client_status": {"desktop": "dnd"}, "activities": []}})
            for channel in (GENERAL, "4000000000000000001"):
                await ws.send_json({"op": 0, "s": 1, "t": "TYPING_START", "d": {"channel_id": channel, "user_id": MARA["id"], "timestamp": 0}})
            # In its own task, so that what the client sends meanwhile gets an answer.
            state["later"] = asyncio.create_task(later(ws))
    return ws


DIRECT, LOBBY, STUDIO = "4000000000000000001", "3000000000000000008", "3000000000000000009"
DISCORD_VOICE = {"asks": [], "at": None, "server": 0, "rings": [], "muted": False}


async def tell(name, data):
    await state["socket"].send_json({"op": 0, "s": 9, "t": name, "d": data})


def seat(who, channel, session, **more):
    return {"guild_id": None if channel == DIRECT else GUILD, "channel_id": channel, "user_id": who["id"], "session_id": session, "mute": False, "deaf": False,
            "self_mute": False, "self_deaf": False, "self_video": False, "suppress": False, "request_to_speak_timestamp": None, "member": {"user": who, "roles": []}, **more}


async def assign(guild, channel):
    """Gives out a voice server. Each one has a token of its own."""
    DISCORD_VOICE["server"] += 1
    token = f"voice-token-{DISCORD_VOICE['server']}"
    VOICE.expected = {"token": token, "session": "s", "server": guild or channel, "channel": channel, "present": DISCORD_VOICE.get("present", True), "plain": DISCORD_VOICE.get("plain")}
    await tell("VOICE_SERVER_UPDATE", {"token": token, "guild_id": guild, **({} if guild else {"channel_id": channel}), "endpoint": None})
    await tell("VOICE_SERVER_UPDATE", {"token": token, "guild_id": guild, **({} if guild else {"channel_id": channel}), "endpoint": f"localhost:{PORT}"})


async def voice_state(ask):
    """Op 4: where this account wants to be."""
    v = DISCORD_VOICE
    v["asks"].append(ask)
    before, channel = v["at"], ask["channel_id"]
    v["at"] = channel
    if v.get("deaf_gateway"):
        return
    mine = seat(ME, channel, "s", self_mute=ask["self_mute"], self_deaf=ask["self_deaf"], mute=v["muted"])
    if channel is None:
        mine["guild_id"] = None if before == DIRECT else GUILD
    await tell("VOICE_STATE_UPDATE", mine)
    if channel and channel != before:
        if channel == DIRECT and not v.get("ringing"):
            v["present"] = False
            await tell("CALL_CREATE", {"channel_id": DIRECT, "ringing": [], "voice_states": []})
        v["ringing"] = False
        await assign(ask["guild_id"], channel)
    if before == DIRECT and channel is None:
        await tell("CALL_DELETE", {"channel_id": DIRECT})


async def ring_call(request):
    if request.method == "GET":
        return web.json_response({"ringable": not DISCORD_VOICE.get("unringable")})
    DISCORD_VOICE["rings"].append([request.path.rsplit("/", 1)[-1], await request.json()])
    return web.Response(status=204)


async def control(request):
    """What Discord or another person does to the call, from scripts/check-voice.sh."""
    what, v = request.match_info["what"], DISCORD_VOICE
    if what == "report":
        return web.json_response({**{k: v[k] for k in ("asks", "at", "rings")}, "calls": VOICE.report()})
    if what == "set":
        for key, value in request.query.items():
            (VOICE.options if key in ("refuse", "forget", "forget_first", "no_udp", "quiet", "mute_hello", "steady", "track", "drift", "stall", "words") else v)[key] = json.loads(value)
    if what == "drop":
        await VOICE.close(int(request.query["code"]))
    if what == "arrive":
        await tell("VOICE_STATE_UPDATE", seat(MARA, v["at"], "m"))
        await VOICE.arrive(VOICE.calls[-1])
    if what == "ring":
        v["ringing"], v["present"] = True, True
        await tell("CALL_CREATE", {"channel_id": DIRECT, "ringing": [ME["id"]], "voice_states": [seat(MARA, DIRECT, "m")]})
    if what == "cancel":
        v["ringing"] = False
        await tell("CALL_DELETE", {"channel_id": DIRECT})
    if what == "kick":
        v["at"] = None
        await tell("VOICE_STATE_UPDATE", {**seat(ME, None, "s"), "guild_id": GUILD})
        await VOICE.close(4014)
    if what == "move":
        v["at"] = STUDIO
        await tell("VOICE_STATE_UPDATE", seat(ME, STUDIO, "s"))
        await VOICE.close(4014)
        await assign(GUILD, STUDIO)
    if what == "silence":
        v["muted"] = request.query["on"] == "1"
        await tell("VOICE_STATE_UPDATE", seat(ME, v["at"], "s", mute=v["muted"]))
    if what == "gateway":
        # A place in voice belongs to the connection, and ends with it.
        v["at"] = None
        await state["socket"].close(code=4000)
    return web.Response(text="ok")


async def stats(_request):
    return web.json_response({"beats": state["beats"], "sent": state.get("sent", 0), "pictures": state.get("pictures", []), "gifs": state.get("gifs", []),
                              "files": {k: hashlib.sha256(v).hexdigest() for k, v in state.get("files", {}).items()}, "watched": state.get("watched", []),
                              "presence": state.get("presence", []), "typing": state.get("typing", []), "changes": state.get("changes", []), "deeds": state.get("deeds", []), "people": state.get("people", [])})


context = certificate(FOLDER)
app = web.Application(client_max_size=64 << 20)
app.add_routes([web.get("/remote-auth/", remote_auth), web.post("/api/v9/users/@me/remote-auth/login", login),
                web.get("/api/v9/channels/{channel}/messages", history),
                web.post("/api/v9/channels/{channel}/messages", send_message),
                web.get("/api/v9/users/@me/settings-proto/1", settings), web.patch("/api/v9/users/@me/settings-proto/1", settings),
                web.post("/api/v9/channels/{channel}/typing", typing),
                *(web.route("*", "/api/v9" + path, deeds) for path in ("/channels/{channel}/messages/pins", "/channels/{channel}/messages/pins/{message}", "/channels/{channel}/messages/{message}",
                    "/channels/{channel}/messages/{message}/ack", "/channels/{channel}/messages/{message}/reactions/{emoji}/@me", "/read-states/ack-bulk")),
                web.post("/api/v9/users/@me/channels", open_dm), web.get("/gateway/", gateway), web.get("/stats", stats),
                web.get("/cdn/{path:.+}", picture), *(web.route("*", "/api/v9" + path, people) for path in (
                    "/users/@me", "/users/@me/profile", "/users/@me/relationships", "/users/@me/relationships/{id}", "/users/@me/notes/{id}", "/users/{id}/profile",
                    "/users/@me/connections", "/users/@me/connections/{kind}/{id}", "/connections/{kind}/authorize", "/games", "/applications/public", "/wishlists/{id}", "/collectibles-products/{id}", "/oauth2/tokens", "/oauth2/tokens/{id}", "/channels/{id}/recipients/@me")), web.get("/api/v9/sticker-packs", sticker_packs), web.get("/api/v9/gifs/{what}", gifs)])
if VOICE:
    app.add_routes([web.get("/", VOICE.handle), web.get("/voice/{what}", control), web.get("/api/v9/channels/{channel}/call", ring_call),
                    web.post("/api/v9/channels/{channel}/call/ring", ring_call), web.post("/api/v9/channels/{channel}/call/stop-ringing", ring_call)])
web.run_app(app, host="127.0.0.1", port=PORT, ssl_context=context, print=None)
