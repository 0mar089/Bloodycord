#!/usr/bin/env python3
"""Loopback stand-in for Discord's remote-auth gateway, REST API and Gateway.

Test support only: python3 tools/fake_discord.py PORT DIRECTORY [--captcha|--captcha-refused|--bad-fingerprint]
It creates a throwaway CA in DIRECTORY and never contacts Discord.
"""
import asyncio, base64, datetime, hashlib, ipaddress, json, pathlib, ssl, sys

from aiohttp import web, WSMsgType
from cryptography import x509
from cryptography.hazmat.primitives import hashes, serialization
from cryptography.hazmat.primitives.asymmetric import ec, padding
from cryptography.x509.oid import NameOID, ExtendedKeyUsageOID

PORT, FOLDER, FLAGS = int(sys.argv[1]), pathlib.Path(sys.argv[2]), set(sys.argv[3:])
TOKEN, TICKET = "fake.session.token", "fake-ticket"
ME = {"id": "1000000000000000001", "username": "omar", "global_name": "Omar", "discriminator": "0", "avatar": None}
MARA = {"id": "1000000000000000002", "username": "mara", "global_name": "Mara"}
NIKO = {"id": "1000000000000000003", "username": "niko", "global_name": "Niko"}
GUILD, LOUNGE = "2000000000000000001", "2000000000000000002"
GENERAL = "3000000000000000002"
OAEP = padding.OAEP(mgf=padding.MGF1(hashes.SHA256()), algorithm=hashes.SHA256(), label=None)
keys, state = {}, {"last": None, "beats": 0}


def snowflake(minutes_ago, n=0):
    now = datetime.datetime.now(datetime.timezone.utc).timestamp() - minutes_ago * 60
    return str((int(now * 1000) - 1420070400000 << 22) + n)


def certificate():
    now = datetime.datetime.now(datetime.timezone.utc)
    def build(subject, issuer, public, signer, ca):
        b = (x509.CertificateBuilder().subject_name(subject).issuer_name(issuer).public_key(public)
             .serial_number(x509.random_serial_number()).not_valid_before(now - datetime.timedelta(days=1))
             .not_valid_after(now + datetime.timedelta(days=7))
             .add_extension(x509.BasicConstraints(ca=ca, path_length=None), critical=True)
             .add_extension(x509.KeyUsage(True, False, False, False, False, ca, ca, False, False), critical=True))
        if not ca:
            b = b.add_extension(x509.SubjectAlternativeName([x509.DNSName("localhost"), x509.IPAddress(ipaddress.ip_address("127.0.0.1"))]), critical=False)
            b = b.add_extension(x509.ExtendedKeyUsage([ExtendedKeyUsageOID.SERVER_AUTH]), critical=False)
        return b.sign(signer, hashes.SHA256())
    ca_key, key = ec.generate_private_key(ec.SECP256R1()), ec.generate_private_key(ec.SECP256R1())
    ca_name = x509.Name([x509.NameAttribute(NameOID.COMMON_NAME, "Bloodycord test CA")])
    name = x509.Name([x509.NameAttribute(NameOID.COMMON_NAME, "localhost")])
    ca = build(ca_name, ca_name, ca_key.public_key(), ca_key, True)
    leaf = build(name, ca_name, key.public_key(), ca_key, False)
    pem = serialization.Encoding.PEM
    (FOLDER / "ca.pem").write_bytes(ca.public_bytes(pem))
    (FOLDER / "leaf.pem").write_bytes(leaf.public_bytes(pem))
    (FOLDER / "leaf.key").write_bytes(key.private_bytes(pem, serialization.PrivateFormat.PKCS8, serialization.NoEncryption()))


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
    await ws.send_json({"op": "pending_remote_init", "fingerprint": fingerprint})
    await asyncio.sleep(float(next((f[7:] for f in FLAGS if f.startswith("--scan=")), 1)))
    await ws.send_json({"op": "pending_ticket", "encrypted_user_payload": seal(key, b"1000000000000000001:0:0:omar")})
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
    return web.json_response({"encrypted_token": seal(keys["current"], TOKEN.encode())})


def text_message(author, content, minutes, n=0, channel=GENERAL, **extra):
    return {"id": snowflake(minutes, n), "channel_id": channel, "author": author, "content": content, "type": 0, "mentions": [], "attachments": [], **extra}


async def history(request):
    if request.headers.get("Authorization") != TOKEN:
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
    return web.json_response(found[::-1])


def ready():
    everyone = {"id": GUILD, "name": "@everyone", "permissions": "1024"}
    hidden = [{"id": GUILD, "type": 0, "allow": "0", "deny": "1024"}]
    def channel(n, name, kind, position, parent=None, rules=()):
        return {"id": f"30000000000000000{n:02}", "name": name, "type": kind, "position": position, "parent_id": parent, "permission_overwrites": list(rules)}
    top, voice = "3000000000000000001", "3000000000000000007"
    channels = [channel(1, "Text channels", 4, 0), channel(2, "general", 0, 0, top), channel(3, "design", 0, 1, top), channel(4, "releases", 5, 2, top),
                channel(5, "staff-only", 0, 3, top, hidden), channel(6, "archive", 0, 4, top), channel(7, "Voice channels", 4, 1), channel(8, "Lobby", 2, 0, voice)]
    member = {"user": ME, "roles": []}
    return {"v": 9, "user": ME, "session_id": "s", "resume_gateway_url": "", "guilds": [
        {"id": GUILD, "name": "Night Shift", "owner_id": "9", "roles": [everyone], "members": [member], "channels": channels},
        {"id": LOUNGE, "name": "Lounge", "owner_id": ME["id"], "roles": [], "members": [member], "channels": [{"id": "3100000000000000001", "name": "welcome", "type": 0, "position": 0}]}],
        "private_channels": [{"id": "4000000000000000001", "type": 1, "last_message_id": snowflake(30), "recipients": [MARA]},
                             {"id": "4000000000000000002", "type": 3, "name": None, "recipients": [MARA, NIKO]}],
        "relationships": [{"id": MARA["id"], "type": 1, "user": MARA}, {"id": NIKO["id"], "type": 3, "user": NIKO}]}


async def send_message(request):
    if request.headers.get("Authorization") != TOKEN:
        return web.json_response({"message": "401"}, status=401)
    channel = request.match_info["channel"]
    body = await request.json()
    assert request.content_type == "application/json" and body["content"] and body["tts"] is False
    if channel == "3000000000000000006":
        return web.json_response({"message": "Missing Permissions"}, status=403)
    extra = {}
    if "message_reference" in body:
        extra = {"type": 19, "message_reference": {"message_id": body["message_reference"]["message_id"]}}
    state["sent"] = state.get("sent", 0) + 1
    message = {**text_message(ME, body["content"], 0, 30 + state["sent"], channel=channel), **extra}
    if state.get("socket") is not None and not state["socket"].closed:
        state["sequence"] += 1
        await state["socket"].send_json({"op": 0, "s": state["sequence"], "t": "MESSAGE_CREATE", "d": message})
    return web.json_response(message)


async def open_dm(request):
    if request.headers.get("Authorization") != TOKEN:
        return web.json_response({"message": "401"}, status=401)
    assert (await request.json()) == {"recipients": [MARA["id"]]}
    return web.json_response({"id": "4000000000000000001", "type": 1, "last_message_id": snowflake(30), "recipients": [MARA]})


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
        elif packet["op"] == 2:
            if packet["d"]["token"] != TOKEN or "--revoked" in FLAGS:
                await ws.close(code=4004)
                break
            await ws.send_json({"op": 0, "s": 1, "t": "READY", "d": ready()})
            state["socket"], state["sequence"] = ws, 3
            await asyncio.sleep(2)
            live = text_message(NIKO, "This one arrived live.", 0, 20)
            await ws.send_json({"op": 0, "s": 2, "t": "SOMETHING_NEW", "d": {"odd": True}})
            await ws.send_json({"op": 0, "s": 3, "t": "MESSAGE_CREATE", "d": live})
    return ws


async def stats(_request):
    return web.json_response({"beats": state["beats"], "sent": state.get("sent", 0), "watched": state.get("watched", [])})


FOLDER.mkdir(parents=True, exist_ok=True)
certificate()
context = ssl.SSLContext(ssl.PROTOCOL_TLS_SERVER)
context.minimum_version = ssl.TLSVersion.TLSv1_3
context.load_cert_chain(FOLDER / "leaf.pem", FOLDER / "leaf.key")
app = web.Application()
app.add_routes([web.get("/remote-auth/", remote_auth), web.post("/api/v9/users/@me/remote-auth/login", login),
                web.get("/api/v9/channels/{channel}/messages", history),
                web.post("/api/v9/channels/{channel}/messages", send_message),
                web.post("/api/v9/users/@me/channels", open_dm), web.get("/gateway/", gateway), web.get("/stats", stats)])
web.run_app(app, host="127.0.0.1", port=PORT, ssl_context=context, print=None)
