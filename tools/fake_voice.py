"""A voice server on the loopback, and one made-up person in the call, for tools/fake_discord.py.

The transport's encryption here is the `cryptography` package's, the codec is libopus and the end-to-end
encryption is Discord's own libdave, so both sides of the app's code meet another implementation.
The person sends a tone of 440 Hz, loses and swaps some packets, and measures what arrives.
Only a check: it follows the public protocol, and says nothing about what Discord's servers do beyond it.
"""
import asyncio, collections, ctypes, ctypes.util, json, math, os, random, secrets, socket, struct, time, traceback

import numpy
from aiohttp import web, WSMsgType
from fake_pitch import breaks, speech
from cryptography.exceptions import InvalidTag
from cryptography.hazmat.primitives.ciphers.aead import AESGCM

RATE, FRAME = 48000, 960
WORDS = speech(20, 130)
FOLDER = os.environ.get("CHECK_LIBRARIES", "")
opus = ctypes.CDLL(ctypes.util.find_library("opus"))
opus.opus_encoder_create.restype = opus.opus_decoder_create.restype = ctypes.c_void_p
opus.opus_encode.argtypes = [ctypes.c_void_p, ctypes.c_char_p, ctypes.c_int, ctypes.c_char_p, ctypes.c_int]
opus.opus_decode.argtypes = [ctypes.c_void_p, ctypes.c_char_p, ctypes.c_int, ctypes.c_char_p, ctypes.c_int, ctypes.c_int]
dave = ctypes.CDLL(os.path.join(FOLDER, "libdave.so"))
helper = ctypes.CDLL(os.path.join(FOLDER, "libsender.so"))
H, B, N = ctypes.c_void_p, ctypes.c_char_p, ctypes.c_size_t
OUT, LEN = ctypes.POINTER(ctypes.POINTER(ctypes.c_uint8)), ctypes.POINTER(N)
for name, back, takes in (
    ("daveSessionCreate", H, [H, B, H, H]), ("daveSessionInit", None, [H, ctypes.c_uint16, ctypes.c_uint64, B]),
    ("daveSessionSetExternalSender", None, [H, B, N]), ("daveSessionAddRecognizedUser", None, [H, B]),
    ("daveSessionGetMarshalledKeyPackage", None, [H, OUT, LEN]), ("daveSessionProcessProposals", None, [H, B, N, OUT, LEN]),
    ("daveSessionProcessCommit", H, [H, B, N]), ("daveSessionProcessWelcome", H, [H, B, N]), ("daveCommitResultIsFailed", ctypes.c_bool, [H]),
    ("daveSessionGetKeyRatchet", H, [H, B]), ("daveEncryptorCreate", H, []), ("daveDecryptorCreate", H, []),
    ("daveEncryptorSetKeyRatchet", None, [H, H]), ("daveEncryptorAssignSsrcToCodec", None, [H, ctypes.c_uint32, ctypes.c_int]),
    ("daveEncryptorSetPassthroughMode", None, [H, ctypes.c_bool]), ("daveDecryptorTransitionToKeyRatchet", None, [H, H]),
    ("daveEncryptorEncrypt", ctypes.c_int, [H, ctypes.c_int, ctypes.c_uint32, B, N, B, N, LEN]),
    ("daveDecryptorDecrypt", ctypes.c_int, [H, ctypes.c_int, B, N, B, N, LEN]), ("daveFree", None, [H])):
    getattr(dave, name).restype, getattr(dave, name).argtypes = back, takes
helper.sender_new.restype, helper.sender_new.argtypes = H, [ctypes.c_uint64]
helper.sender_package.argtypes = [H, B, N]
helper.sender_add.argtypes = [H, ctypes.c_uint32, B, N, B, N]
helper.sender_split.argtypes = [H, B, N, B, B, N, ctypes.POINTER(ctypes.c_int32)]


def taken(call, *args):
    """The bytes that a libdave call gives, or nothing."""
    data, size = ctypes.POINTER(ctypes.c_uint8)(), N()
    call(*args, ctypes.byref(data), ctypes.byref(size))
    if not data:
        return b""
    out = bytes(data[:size.value])
    dave.daveFree(ctypes.cast(data, H))
    return out


class Person:
    """Somebody else in the call: their place in the group, their voice and their ears."""

    def __init__(self, user, group, sender):
        self.user, self.ssrc = user, 5000 + int(user) % 1000
        self.session = dave.daveSessionCreate(None, b"", None, None)
        dave.daveSessionInit(self.session, 1, group, user.encode())
        dave.daveSessionSetExternalSender(self.session, sender, len(sender))
        self.encryptor, self.decryptor = dave.daveEncryptorCreate(), dave.daveDecryptorCreate()
        self.keyed = False
        problem = ctypes.c_int()
        self.encoder = opus.opus_encoder_create(RATE, 2, 2048, ctypes.byref(problem))
        self.decoder = opus.opus_decoder_create(RATE, 2, ctypes.byref(problem))
        self.sequence, self.stamp, self.phase, self.says = 65500, 1000, 0, None

    def key(self, other):
        dave.daveEncryptorAssignSsrcToCodec(self.encryptor, self.ssrc, 1)
        dave.daveEncryptorSetKeyRatchet(self.encryptor, dave.daveSessionGetKeyRatchet(self.session, self.user.encode()))
        dave.daveEncryptorSetPassthroughMode(self.encryptor, False)
        dave.daveDecryptorTransitionToKeyRatchet(self.decryptor, dave.daveSessionGetKeyRatchet(self.session, other.encode()))
        self.keyed = True

    def frame(self, hidden=True):
        t = (numpy.arange(FRAME) + self.phase) * 2 * math.pi * 440 / RATE
        self.phase += FRAME
        tone = (numpy.sin(t) * 12000).astype("<i2")
        if self.says is not None:
            tone = self.says[self.phase % len(self.says):][:FRAME]
        pcm = numpy.repeat(tone, 2).tobytes()
        room = ctypes.create_string_buffer(1400)
        size = opus.opus_encode(self.encoder, pcm, FRAME, room, 1400)
        if not hidden:
            return room.raw[:size]
        out, wrote = ctypes.create_string_buffer(2000), N()
        assert dave.daveEncryptorEncrypt(self.encryptor, 0, self.ssrc, room.raw[:size], size, out, 2000, ctypes.byref(wrote)) == 0
        return out.raw[:wrote.value]

    def hear(self, data, hidden=True):
        if data == b"\xf8\xff\xfe":
            return "silence"
        if hidden:
            out, wrote = ctypes.create_string_buffer(2000), N()
            if dave.daveDecryptorDecrypt(self.decryptor, 0, data, len(data), out, 2000, ctypes.byref(wrote)):
                return None
            data = out.raw[:wrote.value]
            if data == b"\xf8\xff\xfe":
                return "silence"
        room = ctypes.create_string_buffer(FRAME * 4 * 6)
        count = opus.opus_decode(self.decoder, data, len(data), room, FRAME * 6, 0)
        return numpy.frombuffer(room.raw[:count * 4], "<i2").astype(float)[::2] if count > 0 else None


def pitch(samples):
    """The strongest frequency, and how loud everything is from 0 to 1."""
    if len(samples) < 4800:
        return 0, 0.0
    samples = numpy.asarray(samples[-24000:], float)
    power = numpy.abs(numpy.fft.rfft(samples * numpy.hanning(len(samples))))
    return int(round(numpy.argmax(power) * RATE / len(samples))), float(numpy.sqrt(numpy.mean(samples ** 2)) / 32768)


class Voice:
    """Every connection to the voice server, and what happened on each of them."""

    def __init__(self, other):
        # `expected` is what the main Gateway gave out last: who may come in, to where, with which words.
        self.other, self.expected, self.calls, self.options, self.sockets = other, {}, [], {}, []

    def report(self):
        keep = ("server", "identifies", "resumes", "refused", "closed", "packets", "clear", "bad", "silences", "spoke", "joined", "secured", "epoch", "heartbeats", "selected", "ready", "late")
        return [{**{k: c[k] for k in keep}, "pitch": pitch(c["heard"])[0], "loud": round(pitch(c["heard"])[1], 3), "breaks": self.steady(c), "steps": c["steps"], "last": round(time.monotonic() - c["last"], 2) if c["last"] else None} for c in self.calls]

    def steady(self, call):
        """The cuts of the microphone's tone in what was heard since the check asked for it."""
        return breaks(numpy.concatenate(call["track"]), 1000)[:40] if self.options.get("track") and call["track"] else None

    async def binary(self, call, kind, body, transition=None):
        call["seq"] += 1
        await call["ws"].send_bytes(struct.pack(">HB", call["seq"], kind) + (struct.pack(">H", transition) if transition is not None else b"") + body)

    async def say(self, call, op, d, counted=True):
        if counted:
            call["seq"] += 1
        await call["ws"].send_json({"op": op, "d": d, **({"seq": call["seq"]} if counted else {})})

    async def handle(self, request):
        ws = web.WebSocketResponse(max_msg_size=0)
        # The app must not look like another program here.
        assert request.headers["User-Agent"].startswith("Bloodycord/") and request.query["v"] == "8", request.headers
        assert "Authorization" not in request.headers
        await ws.prepare(request)
        self.sockets.append(ws)
        call = None
        if self.options.pop("mute_hello", None):
            await asyncio.sleep(30)
        await ws.send_json({"op": 8, "d": {"v": 8, "heartbeat_interval": 500}})
        try:
            async for raw in ws:
                if raw.type == WSMsgType.BINARY and call:
                    await self.group(call, raw.data)
                    continue
                if raw.type != WSMsgType.TEXT:
                    break
                packet = json.loads(raw.data)
                op, d = packet["op"], packet.get("d")
                if op == 0:
                    call = await self.identify(ws, d)
                    if not call:
                        break
                elif op == 7:
                    call = next((c for c in self.calls if c["token"] == d["token"] and c["session"] == d["session_id"]), None)
                    if not call or self.options.get("forget"):
                        self.options.pop("forget", None)
                        await ws.close(code=4006)
                        break
                    assert d["seq_ack"] <= call["seq"], d
                    call["ws"], call["closed"] = ws, None
                    call["resumes"] += 1
                    await ws.send_json({"op": 9, "d": None})
                elif op == 3:
                    call["heartbeats"] += 1
                    await ws.send_json({"op": 6, "d": {"t": d["t"]}})
                elif op == 1:
                    call["selected"] = d
                    await self.start(call)
                elif op == 5:
                    call["spoke"].append(d["speaking"])
                    assert d["ssrc"] == call["ssrc"]
                elif op == 23:
                    call["ready"].append(d["transition_id"])
                    call["other"].key(call["user"])
                    await self.say(call, 22, {"transition_id": d["transition_id"]})
                    call["secured"] = True
                elif op == 31:
                    call["refused"] += 1
        finally:
            if call and call["ws"] is ws:
                call["closed"] = ws.close_code or 1006
        return ws

    async def identify(self, ws, d):
        wanted = self.expected
        if d["token"] != wanted.get("token") or d["session_id"] != wanted.get("session") or d["server_id"] != wanted.get("server") or self.options.pop("refuse", None):
            await ws.close(code=4004)
            return None
        assert d["max_dave_protocol_version"] == 1, d
        if self.options.pop("forget_first", None):
            await ws.close(code=4006)
            return None
        udp = socket.socket(socket.AF_INET, socket.SOCK_DGRAM)
        udp.bind(("127.0.0.1", 0))
        udp.setblocking(False)
        call = {"server": d["server_id"], "user": d["user_id"], "token": d["token"], "session": d["session_id"], "ws": ws, "seq": 0, "udp": udp, "to": None,
                "identifies": 1, "resumes": 0, "refused": 0, "closed": None, "packets": 0, "clear": 0, "bad": 0, "silences": 0, "late": 0, "spoke": [], "joined": "",
                "secured": False, "epoch": 0, "heartbeats": 0, "selected": None, "ready": [], "heard": [], "track": collections.deque(maxlen=1500), "steps": 0, "stamp": None, "last": 0, "ssrc": secrets.randbelow(1 << 31), "dave": 0 if wanted.get("plain") else 1}
        self.calls.append(call)
        asyncio.get_running_loop().add_reader(udp, self.packet, call)
        await self.say(call, 2, {"ssrc": call["ssrc"], "ip": "127.0.0.1", "port": udp.getsockname()[1], "modes": ["aead_aes256_gcm_rtpsize", "aead_xchacha20_poly1305_rtpsize"], "heartbeat_interval": 1})
        return call

    async def start(self, call):
        call["key"] = secrets.token_bytes(32)
        call["aes"], call["counter"] = AESGCM(call["key"]), 0
        group = int(self.expected["channel"])
        call["sender"] = helper.sender_new(group)
        room = ctypes.create_string_buffer(4000)
        size = helper.sender_package(call["sender"], room, 4000)
        package = room.raw[:size]
        call["other"] = Person(self.other, group, package)
        dave.daveSessionAddRecognizedUser(call["other"].session, call["user"].encode())
        await self.say(call, 4, {"mode": call["selected"]["data"]["mode"], "secret_key": list(call["key"]), "dave_protocol_version": call["dave"], "audio_codec": "opus"})
        if call["dave"]:
            await self.binary(call, 25, package)
        if self.expected.get("present"):
            await self.arrive(call)

    async def arrive(self, call):
        """The other person is in the call from now on."""
        call["present"] = True
        await self.say(call, 11, {"user_ids": [self.other]})
        await self.say(call, 5, {"user_id": self.other, "ssrc": call["other"].ssrc, "speaking": 1})
        if call["dave"] and call.get("package") and not call["joined"]:
            # The app is alone in its group, so it is the one who lets the other person in.
            await self.propose(call, taken(dave.daveSessionGetMarshalledKeyPackage, call["other"].session))
        call["task"] = asyncio.create_task(self.talk(call))
        # A mistake here must fail the check instead of passing for silence.
        call["task"].add_done_callback(lambda task: task.cancelled() or not task.exception() or traceback.print_exception(task.exception()))

    async def propose(self, call, package):
        room = ctypes.create_string_buffer(60000)
        size = helper.sender_add(call["sender"], call["epoch"], package, len(package), room, 60000)
        assert size > 0
        proposals = room.raw[:size]
        await self.binary(call, 27, proposals)
        return proposals

    async def group(self, call, data):
        kind, body = data[0], data[1:]
        if kind == 26:
            first, call["package"] = "package" not in call, body
            if first and call.get("present"):
                # The other person was here first: they let the app in, which gets a welcome.
                proposals = await self.propose(call, body)
                answer = taken(dave.daveSessionProcessProposals, call["other"].session, proposals, len(proposals))
                commit, welcome = self.split(call, answer)
                assert not dave.daveCommitResultIsFailed(dave.daveSessionProcessCommit(call["other"].session, commit, len(commit)))
                call["joined"], call["epoch"] = "welcome", 1
                await self.binary(call, 30, welcome, 7)
        elif kind == 28:
            if call["joined"] == "welcome":
                # Both answered the same proposals, and the other person's answer won.
                call["late"] += 1
                return
            commit, welcome = self.split(call, body)
            assert dave.daveSessionProcessWelcome(call["other"].session, welcome, len(welcome))
            call["joined"], call["epoch"] = "commit", call["epoch"] + 1
            await self.binary(call, 29, commit, 9)

    def split(self, call, both):
        commit, welcome, rest = ctypes.create_string_buffer(60000), ctypes.create_string_buffer(60000), ctypes.c_int32()
        size = helper.sender_split(call["sender"], both, len(both), commit, welcome, 60000, ctypes.byref(rest))
        assert size > 0
        return commit.raw[:size], welcome.raw[:max(rest.value, 0)]

    async def talk(self, call):
        other, due, held, count = call["other"], time.monotonic(), None, 0
        while not call.get("over"):
            # `drift` makes this person's clock that many parts in a million slower than the app's.
            due += 0.02 * (1 + float(self.options.get("drift") or 0) / 1e6)
            await asyncio.sleep(max(due - time.monotonic(), 0))
            other.stamp += FRAME
            other.sequence = (other.sequence + 1) & 65535
            if not call["to"] or (call["dave"] and not call["secured"]) or self.options.get("quiet"):
                continue
            count += 1
            other.says = WORDS if self.options.get("words") else None
            packet = self.seal(call, other, other.frame(bool(call["dave"])))
            if self.options.get("steady"):
                # A good network: every packet comes, up to `steady` milliseconds late.
                late = random.random() * float(self.options["steady"]) / 1000
                # `stall` stops the network for that many milliseconds every four seconds, and everything comes at once after it.
                if self.options.get("stall"):
                    into = time.monotonic() % 4
                    late = max(late, float(self.options["stall"]) / 1000 - into)
                asyncio.get_running_loop().call_later(late, self.out, call, packet)
                continue
            # One in 17 never arrives, and one in 23 comes after the next one.
            if count % 17 == 0:
                continue
            if count % 23 == 0:
                held = packet
                continue
            call["udp"].sendto(packet, call["to"])
            if held:
                call["udp"].sendto(held, call["to"])
                held = None

    def out(self, call, packet):
        if not call.get("over"):
            call["udp"].sendto(packet, call["to"])

    def seal(self, call, other, body):
        # With a header extension, whose start is readable and whose content is not, as Discord's apps send it.
        clear = struct.pack(">BBHII", 0x90, 0x78, other.sequence, other.stamp, other.ssrc) + b"\xbe\xde\x00\x01"
        call["counter"] += 1
        nonce = struct.pack(">I", call["counter"])
        return clear + call["aes"].encrypt(nonce + bytes(8), b"\x10\x20\x00\x00" + body, clear) + nonce

    def packet(self, call):
        data, address = call["udp"].recvfrom(4096)
        if len(data) == 74 and data[:4] == b"\x00\x01\x00\x46":
            if self.options.get("no_udp"):
                return
            call["to"] = address
            call["udp"].sendto(b"\x00\x02\x00\x46" + data[4:8] + address[0].encode().ljust(64, b"\0") + struct.pack(">H", address[1]), address)
            return
        if len(data) == 8:
            return
        assert data[0] == 0x80 and data[1] & 127 == 0x78 and struct.unpack(">I", data[8:12])[0] == call["ssrc"], data[:12]
        call["packets"] += 1
        call["last"] = time.monotonic()
        try:
            body = call["aes"].decrypt(data[-4:] + bytes(8), data[12:-4], data[:12])
        except InvalidTag:
            call["bad"] += 1
            return
        heard = call["other"].hear(body, bool(call["dave"]))
        if heard is None:
            # Not readable for the person: either not encrypted for them, or with a wrong key.
            call["clear"] += 1
        elif isinstance(heard, str):
            call["silences"] += 1
        else:
            # Consecutive packets whose sound isn't consecutive leave a hole.
            number, stamp = struct.unpack(">HI", data[2:8])
            if call["stamp"] and number == (call["stamp"][0] + 1) & 65535 and stamp != (call["stamp"][1] + FRAME) & 0xffffffff:
                call["steps"] += 1
            call["stamp"] = number, stamp
            if self.options.get("track"):
                call["track"].append(heard)
            call["heard"] = (call["heard"] + list(heard))[-48000:]

    async def close(self, code):
        for call in self.calls:
            if call["closed"] is None:
                # aiohttp's own close sends 1000 instead when its handler is reading.
                await call["ws"]._writer.close(code)

    def end(self):
        for call in self.calls:
            if not call.get("over"):
                call["over"] = True
                asyncio.get_running_loop().remove_reader(call["udp"])
                call["udp"].close()
