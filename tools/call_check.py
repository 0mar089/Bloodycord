#!/usr/bin/env python3
"""Calls between the app's own code and tools/fake_voice.py, with made-up sound devices.

  call_check.py CHECK_PROGRAM LIBRARIES FOLDER [ROUND...]     scripts/check-voice.sh builds and starts it

The microphone plays 1000 Hz into the app and the other person sends 440 Hz, so each check says which part works:
signalling, media negotiation, capture, transmission, reception or playback. PulseAudio runs with null devices in a
folder of its own. No real microphone, account or person takes part, and none of this shows that Discord accepts it.
"""
import atexit, json, os, pathlib, re, shutil, signal, ssl, subprocess, sys, time, urllib.request

program, libraries, folder, only = sys.argv[1], sys.argv[2], pathlib.Path(sys.argv[3]), sys.argv[4:]
LOBBY, STUDIO, DIRECT, ME, MARA = "3000000000000000008", "3000000000000000009", "4000000000000000001", "1000000000000000001", "1000000000000000002"
here = pathlib.Path(__file__).parent
from fake_pitch import breaks, pitch, speech
import numpy

passed, everything = [], []


@atexit.register
def end_all():
    """A round that failed to start has no end of its own."""
    for child in (c for running in everything for c in running):
        if child.poll() is None:
            child.kill()


class Round:
    def __init__(self, name, port, flags=()):
        self.name, self.port = name, port
        self.folder = folder / name
        self.folder.mkdir(parents=True, mode=0o700)
        env = {"PATH": os.environ["PATH"], "HOME": str(self.folder), "XDG_RUNTIME_DIR": str(self.folder), "LD_LIBRARY_PATH": os.environ.get("LD_LIBRARY_PATH", ""),
               "PULSE_SERVER": f"unix:{self.folder}/sound", "CHECK_LIBRARIES": libraries, "DBUS_SESSION_BUS_ADDRESS": "disabled:"}
        self.env, self.running = env, []
        everything.append(self.running)
        modules = [["module-null-sink", f"sink_name={d}", "rate=48000"] for d in ("room", "spare", "out", "headset")]
        # What plays in a room is what its microphone hears.
        modules += [["module-remap-source", "master=room.monitor", "source_name=mic"], ["module-remap-source", "master=spare.monitor", "source_name=othermic"]]
        if os.environ.get("CHECK_SOUND") == "pipewire":
            # What most desktops have now. It moves sound in other lengths than PulseAudio does.
            env.update(PULSE_SERVER=f"unix:{self.folder}/pulse/native", PIPEWIRE_RUNTIME_DIR=str(self.folder), PULSE_RUNTIME_PATH=f"{self.folder}/pulse", XDG_STATE_HOME=str(self.folder), XDG_CONFIG_HOME=str(self.folder))
            # WirePlumber ends without a bus. This one can start nothing.
            (self.folder / "bus.conf").write_text(f'<busconfig><type>session</type><listen>unix:path={self.folder}/bus</listen><auth>EXTERNAL</auth><policy context="default"><allow send_destination="*" eavesdrop="true"/><allow eavesdrop="true"/><allow own="*"/></policy></busconfig>')
            env.update(DBUS_SESSION_BUS_ADDRESS=f"unix:path={self.folder}/bus", DBUS_SYSTEM_BUS_ADDRESS=f"unix:path={self.folder}/none")
            self.start(["dbus-daemon", f"--config-file={self.folder}/bus.conf", "--nofork"], "bus.log")
            self.until(lambda: (self.folder / "bus").exists(), "the bus starts")
            self.start(["pipewire"], "pipewire.log")
            self.until(lambda: (self.folder / "pipewire-0").exists(), "PipeWire starts")
            # Without the parts that look for this computer's own sound cards, Bluetooth and cameras.
            rules = self.folder / "wireplumber"
            shutil.copytree("/usr/share/wireplumber", rules)
            for file, unwanted in (("wireplumber.conf", "bluetooth.lua"), ("main.lua.d/90-enable-all.lua", "monitor.enable")):
                part = rules / file
                part.write_text("".join(line for line in part.read_text().splitlines(True) if unwanted not in line))
            env.update(WIREPLUMBER_CONFIG_DIR=str(rules), WIREPLUMBER_DATA_DIR=str(rules))
            self.start(["wireplumber"], "wireplumber.log")
            self.start(["pipewire-pulse"], "pulse.log")
            self.until(lambda: subprocess.run(["pactl", "info"], env=env, capture_output=True).returncode == 0, "the sound server starts")
            for module in modules:
                subprocess.run(["pactl", "load-module", *module], env=env, check=True, capture_output=True)
            time.sleep(1)
        else:
            self.start(["pulseaudio", "-n", "--daemonize=no", "--exit-idle-time=-1", "--disallow-exit", "--use-pid-file=no", "-L", f"module-native-protocol-unix auth-anonymous=1 socket={self.folder}/sound",
                        *(x for module in modules for x in ("-L", " ".join(module)))], "pulse.log")
            self.until(lambda: subprocess.run(["pactl", "info"], env=env, capture_output=True).returncode == 0, "the sound server starts")
        if self.running:
            for order in (["set-default-source", "mic"], ["set-default-sink", "out"]):
                self.until(lambda: subprocess.run(["pactl", *order], env=env, capture_output=True).returncode == 0, "the sound server takes " + " ".join(order))
            if name != "home":
                self.play("room", 1000)
        self.start([sys.executable, str(here / "fake_discord.py"), str(port), str(self.folder / "server"), "--voice", "--scan=0.1"], "server.log")
        self.until(lambda: (self.folder / "server/ca.pem").exists() and self.web("report"), "the server starts")
        self.orders = self.folder / "orders"
        # A steady tone is what noise suppression takes away.
        self.orders.write_text("set call_sounds 0\n" if name == "home" else "" if name == "sounds" else "set voice_noise 0\nset voice_echo 0\nset call_sounds 0\n")
        self.app = self.start([program, str(port), str(self.folder / "server/ca.pem"), str(self.orders)], "app.log")
        self.wait("linked=true", "online=true")

    def start(self, command, log):
        child = subprocess.Popen(command, env=self.env, stdout=(self.folder / log).open("wb"), stderr=subprocess.STDOUT)
        self.running.append(child)
        return child

    def play(self, sink, hertz):
        return self.start(["sh", "-c", f"ffmpeg -v error -f lavfi -i sine=f={hertz}:r=48000 -af volume=6dB -ac 2 -f s16le - | pacat -p -d {sink} --rate=48000 --channels=2 --latency-msec=40"], f"play-{sink}.log")

    def web(self, what):
        trust = ssl.create_default_context(cafile=str(self.folder / "server/ca.pem"))
        # The throwaway certificate leaves out what the strictest reading asks for.
        trust.verify_flags &= ~ssl.VERIFY_X509_STRICT
        try:
            with urllib.request.urlopen(f"https://localhost:{self.port}/voice/{what}", context=trust, timeout=5) as answer:
                text = answer.read().decode()
                return json.loads(text) if text != "ok" else True
        except OSError:
            return None

    def do(self, *lines):
        with self.orders.open("a") as file:
            file.write("".join(line + "\n" for line in lines))

    def log(self):
        return (self.folder / "app.log").read_text(errors="replace")

    def state(self):
        lines = [line for line in self.log().split("\n")[:-1] if line.startswith("phase=")]
        return lines[-1] if lines else ""

    def until(self, test, what, seconds=12):
        end = time.monotonic() + seconds
        while time.monotonic() < end:
            if test():
                return
            time.sleep(.05)
        raise AssertionError(f"{self.name}: not in time: {what}\n  state: {self.state() if hasattr(self, 'orders') else ''}\n  calls: {[(c['closed'], c['resumes'], c['last']) for c in (self.web('report') or {'calls': []})['calls']]}")

    def wait(self, *parts, seconds=12):
        self.until(lambda: all(part in self.state() for part in parts), " ".join(parts), seconds)

    def call(self):
        return self.web("report")["calls"][-1]

    def good(self, what, test, seen=""):
        assert test, f"{self.name}: {what}: {seen}"
        passed.append(f"{self.name}: {what}")
        print(f"  ok  {what}", flush=True)

    def streams(self):
        """The app's open microphones and speakers, as the sound server counts them."""
        def count(kind):
            text = subprocess.run(["pactl", "list", kind], env=self.env, capture_output=True, text=True).stdout
            return len(re.findall(r'application\.name = "Bloodycord"', text))
        return count("source-outputs"), count("sink-inputs")

    def played(self, sink="out", seconds=1.0):
        data = subprocess.run(["timeout", str(seconds + .3), "parec", "-d", f"{sink}.monitor", "--rate=48000", "--channels=1", "--format=s16le", "--latency-msec=20"], env=self.env, capture_output=True).stdout
        return pitch(data)

    def quiet(self):
        """No sound leaves the app: nothing new arrives for half a second."""
        before = self.call()["packets"]
        time.sleep(.5)
        return self.call()["packets"] == before

    def both_ways(self, channel, seconds=12):
        self.wait("phase=CallPhase.Connected", f"at={channel}", "secured=true", seconds=seconds)
        self.good("signalling: Discord gave a session and a voice server, and the app is in the call", True)
        self.until(lambda: self.call()["secured"] and len(self.call()["heard"] if "heard" in self.call() else [1]) and self.call()["loud"] > .05, "the other person hears the app")
        call = self.call()
        self.good("media negotiation: UDP address, AES-256-GCM and a DAVE group with the other person", call["selected"]["protocol"] == "udp" and call["joined"] and call["secured"], call)
        self.good("capture and transmission: the other person decrypts and hears the microphone's 1000 Hz", abs(call["pitch"] - 1000) < 15 and call["bad"] == 0 and call["clear"] == 0, call)
        self.wait(f"{MARA}", seconds=5)
        self.until(lambda: MARA in self.state().split("speaking=")[1].split(" ")[0], "the other person lights up")
        self.good("reception: the other person's packets decrypt and decode, and they show as speaking", True)
        self.until(lambda: abs(self.played()[0] - 440) < 15 and self.played()[1] > .05, "the speakers play")
        self.good("playback: the speakers play their 440 Hz", True)

    def gone(self, what="after leaving"):
        self.until(lambda: self.streams() == (0, 0), "the devices close", 5)
        self.until(lambda: all(c["closed"] for c in self.web("report")["calls"]), "the voice connection closes", 5)
        self.good(f"{what} the microphone, the speakers and the voice connection are closed, and nothing is sent", self.quiet(), self.call())

    def close(self):
        self.do("quit")
        try:
            code = self.app.wait(8)
        finally:
            for child in self.running:
                if child.poll() is None:
                    child.send_signal(signal.SIGTERM)
            for child in self.running:
                try: child.wait(3)
                except subprocess.TimeoutExpired: child.kill()
        self.good("the app ends cleanly, with both of its tasks", code == 0 and "ended by themselves: 2 of 2" in self.log(), self.log()[-400:])
        secrets = [word for word in ("voice-token", "fake.session.token") if word in self.log()]
        self.good("no token was printed", not secrets, secrets)
        server = (self.folder / "server.log").read_text(errors="replace")
        self.good("the servers saw nothing against the protocol", "Traceback" not in server, server[-2500:])


def server_round(r):
    r.do(f"join {LOBBY}")
    r.both_ways(LOBBY)
    ask = r.web("report")["asks"][0]
    r.good("op 4 has the server, the channel and no video", ask == {"guild_id": "2000000000000000001", "channel_id": LOBBY, "self_mute": False, "self_deaf": False, "self_video": False}, ask)
    r.good("one microphone and one pair of speakers are open", r.streams() == (1, 1), r.streams())
    r.do("mute")
    r.until(lambda: r.streams() == (0, 1), "the microphone closes when muted")
    r.until(r.quiet, "nothing is sent while muted", 4)
    call = r.call()
    r.good("muted: the microphone is closed, five silent frames end the sentence, and nothing else is sent", call["silences"] >= 5 and call["spoke"][-1] == 0, call)
    r.until(lambda: r.web("report")["asks"][-1]["self_mute"], "the others see the mute")
    r.good("muted: the other person is still heard", abs(r.played()[0] - 440) < 15)
    r.do("mute", "deafen")
    r.until(lambda: r.streams() == (0, 0) and r.web("report")["asks"][-1]["self_deaf"], "deafen closes both devices")
    r.good("deafened: no device is open and nothing is sent", r.quiet())
    r.do("deafen")
    r.until(lambda: r.streams() == (1, 1), "both devices open again")
    before = r.call()["packets"]
    r.until(lambda: r.call()["packets"] > before + 20, "the voice goes out again")
    r.good("undeafened: the voice goes out again", True)
    r.web("silence?on=1")
    r.wait("silenced=true")
    r.until(lambda: r.streams() == (0, 1), "a moderator's mute closes the microphone")
    r.until(r.quiet, "nothing is sent", 4)
    r.good("muted by a moderator: the microphone is closed and nothing is sent", True)
    r.web("silence?on=0")
    r.until(lambda: r.streams() == (1, 1), "the microphone opens again")
    r.do("leave")
    r.wait("phase=CallPhase.Off")
    r.gone()
    r.good("Discord was told", r.web("report")["asks"][-1]["channel_id"] is None)


def direct_round(r):
    r.do(f"join {DIRECT}")
    r.wait("Connected", f"at={DIRECT}")
    r.until(lambda: r.web("report")["rings"], "the other person's phone rings")
    r.good("outgoing: the call exists and rings the other person once", r.web("report")["rings"] == [["ring", {"recipients": None}]], r.web("report")["rings"])
    time.sleep(.6)
    call = r.call()
    r.good("outgoing: before they answer, no sound leaves in the clear", call["clear"] == 0 and call["loud"] == 0, call)
    r.web("arrive")
    r.both_ways(DIRECT)
    r.good("outgoing: the app let the other person into its own group", r.call()["joined"] == "commit", r.call())
    r.do("leave")
    r.gone("after hanging up")
    r.do(f"join {DIRECT}")
    r.until(lambda: len(r.web("report")["asks"]) >= 3, "the second call starts")
    r.do("leave")
    r.until(lambda: r.web("report")["asks"][-1]["channel_id"] is None, "a call can be cancelled before they answer")
    r.gone("after cancelling")
    r.web("ring")
    r.wait(f"rings={DIRECT}")
    r.good("incoming: it shows, and no device is open", r.streams() == (0, 0))
    r.web("cancel")
    r.wait("rings=0")
    r.good("incoming: it goes away when the caller cancels", r.streams() == (0, 0))
    r.web("ring")
    r.wait(f"rings={DIRECT}")
    r.do(f"decline {DIRECT}")
    r.until(lambda: r.web("report")["rings"][-1] == ["stop-ringing", {"recipients": [ME]}], "declining reaches Discord")
    r.good("incoming: declining stops only this account's ringing, and opens nothing", r.streams() == (0, 0) and "rings=0" in r.state())
    r.web("ring")
    r.wait(f"rings={DIRECT}")
    rings = len(r.web("report")["rings"])
    r.do(f"accept {DIRECT}")
    r.both_ways(DIRECT)
    r.good("incoming: accepting rings nobody", len(r.web("report")["rings"]) == rings)


def moves_round(r):
    r.do(f"join {LOBBY}")
    r.both_ways(LOBBY)
    r.do(f"join {STUDIO}")
    r.wait(f"asks={STUDIO}", f"at={LOBBY}")
    r.do("switch")
    r.both_ways(STUDIO)
    report = r.web("report")
    r.good("changing channels: the first connection is closed and one is left", [bool(c["closed"]) for c in report["calls"]] == [True, False] and [a["channel_id"] for a in report["asks"]] == [LOBBY, None, STUDIO], report)
    r.good("changing channels: one microphone and one pair of speakers", r.streams() == (1, 1), r.streams())
    r.do("leave")
    r.gone()
    r.do(f"join {LOBBY}")
    r.wait("Connected", "secured=true")
    r.web("move")
    r.both_ways(STUDIO)
    r.good("moved by a moderator: the call goes on in the other channel", True)
    r.do("output headset")
    r.until(lambda: abs(r.played("headset")[0] - 440) < 15, "the chosen speakers play")
    r.good("the chosen speakers play during the call, and only those", r.played("out")[1] < .001 and r.streams() == (1, 1), r.played("out"))
    r.play("spare", 700)
    r.do("input othermic")
    r.until(lambda: abs(r.call()["pitch"] - 700) < 15, "the chosen microphone is heard")
    r.good("the chosen microphone is heard during the call", True)
    r.web("kick")
    r.wait("Failed", "error=You were disconnected from the call.")
    r.gone("after being disconnected")
    r.do("dismiss", f"join {LOBBY}")
    r.wait("Connected", "secured=true")
    r.do("sign-out")
    r.wait("linked=false", "phase=CallPhase.Off")
    r.gone("after signing out")


def failures_round(r):
    r.do(f"join {LOBBY}")
    r.both_ways(LOBBY)
    r.web("drop?code=4015")
    r.until(lambda: r.call()["resumes"] == 1, "the app resumes")
    r.both_ways(LOBBY)
    r.good("the voice server restarts: the same session goes on", len(r.web("report")["calls"]) == 1)
    r.web("set?forget=true")
    r.web("drop?code=4015")
    r.until(lambda: len(r.web("report")["calls"]) == 2, "a new session starts")
    r.both_ways(LOBBY)
    r.good("a forgotten session: the app asked the main Gateway for another one", [a["channel_id"] for a in r.web("report")["asks"]] == [LOBBY, None, LOBBY], r.web("report")["asks"])
    r.web("gateway")
    r.wait("online=false")
    r.until(lambda: len(r.web("report")["calls"]) == 3, "the app joins again", 20)
    r.both_ways(LOBBY)
    r.good("the main Gateway drops: the call is there again after it comes back", True)
    r.web("drop?code=4022")
    r.wait("Failed", "error=The call ended.")
    r.gone("after the server ended the call")
    calls = len(r.web("report")["calls"])
    r.web("set?refuse=true")
    r.do("dismiss", f"join {LOBBY}")
    r.wait("Failed", "error=Discord refused the voice session.")
    time.sleep(1.5)
    r.good("a refused session is not tried again", len(r.web("report")["calls"]) == calls and r.streams() == (0, 0))
    r.web("set?deaf_gateway=true")
    r.do("dismiss", f"join {LOBBY}")
    r.wait("Joining")
    r.do("leave")
    r.wait("Off")
    r.good("leaving while Discord doesn't answer stops the wait", r.streams() == (0, 0))
    r.web("set?deaf_gateway=false&no_udp=true")
    r.do(f"join {LOBBY}")
    r.until(lambda: len(r.web("report")["calls"]) > calls, "the voice server answers without UDP")
    r.good("without UDP it is not connected and no device opens", "CallPhase.Connected" not in r.state() and r.streams() == (0, 0), r.state())
    r.wait("Failed", "UDP", seconds=9)
    r.gone("after UDP failed")


def devices_round(r):
    r.do(f"join {LOBBY}", )
    r.both_ways(LOBBY)
    r.do("output headset")
    r.until(lambda: abs(r.played("headset")[0] - 440) < 15, "the chosen speakers play")
    modules = subprocess.run(["pactl", "list", "short", "modules"], env=r.env, capture_output=True, text=True).stdout
    number = next(line.split("\t")[0] for line in modules.split("\n") if "sink_name=headset" in line)
    subprocess.run(["pactl", "unload-module", number], env=r.env, check=True)
    r.wait("trouble=Your speakers are not connected. Using the system's.")
    r.until(lambda: abs(r.played("out")[0] - 440) < 15, "the system's speakers take over")
    r.good("unplugging the chosen speakers: the app says so and goes on with the system's", True)
    subprocess.run(["pactl", "load-module", "module-null-sink", "sink_name=headset", "rate=48000"], env=r.env, check=True, capture_output=True)
    r.wait("trouble= ")
    r.until(lambda: abs(r.played("headset")[0] - 440) < 15, "they are used again")
    r.good("plugging them in again: they are used again", True)
    r.running[0].send_signal(signal.SIGKILL)
    r.wait("trouble=No sound server is running")
    r.good("without a sound server the call goes on and says that nobody hears", "Connected" in r.state(), r.state())


def smooth_round(r, busy=0):
    """Twelve seconds of steady sound both ways, with each packet up to 30 ms late. A cut is a mistake of the app."""
    r.web("set?steady=30")
    r.do(f"join {LOBBY}")
    r.both_ways(LOBBY)
    time.sleep(2)
    for _ in range(busy):
        r.start(["sh", "-c", "while :; do :; done"], "busy.log")
    r.web("set?track=1")
    steps = r.call()["steps"]
    data = subprocess.run(["timeout", "12", "parec", "-d", "out.monitor", "--rate=48000", "--channels=1", "--format=s16le", "--latency-msec=40"], env=r.env, capture_output=True).stdout
    heard = breaks(numpy.frombuffer(data[9600:len(data) // 2 * 2], "<i2"), 440)
    call = r.call()
    r.web("set?steady=false&track=false")
    print(f"      cuts: playback {len(heard)} {heard[:12]}, microphone {len(call['breaks'])} {call['breaks'][:12]}, jumps {call['steps'] - steps}", flush=True)
    most = 1 if busy else 0
    r.good("the other person is heard without cuts", len(heard) <= most, heard)
    r.good("the microphone is sent without cuts", len(call["breaks"]) <= most and call["steps"] - steps <= most, call["breaks"])


def network_round(r):
    """The other person's clock is a little fast or slow, and the network stops now and then."""
    r.web("set?steady=30")
    r.do(f"join {LOBBY}")
    r.both_ways(LOBBY)
    for what, options, most in (("a slow clock", "drift=2000", 2), ("a fast clock", "drift=-2000", 2), ("a network that stops for 120 ms every 4 s", "drift=0&stall=120", 1)):
        r.web(f"set?{options}")
        time.sleep(5)
        data = subprocess.run(["timeout", "12", "parec", "-d", "out.monitor", "--rate=48000", "--channels=1", "--format=s16le", "--latency-msec=40"], env=r.env, capture_output=True).stdout
        heard = breaks(numpy.frombuffer(data[9600:len(data) // 2 * 2], "<i2"), 440)
        print(f"      {what}: {len(heard)} {heard[:12]}", flush=True)
        r.good(f"{what}: the other person is heard without cuts", len(heard) <= most, heard)


def home_round(r):
    """A laptop in a room with a fan: its microphone hears the room, and the other person through the speakers."""
    chance = numpy.random.default_rng(3)
    fan = numpy.convolve(chance.normal(0, 1, 48000 * 60), numpy.ones(12) / 12, "same")
    (r.folder / "fan.raw").write_bytes((fan / fan.std() * 190).astype("<i2").tobytes())
    (r.folder / "words.raw").write_bytes(speech(20, 210, seed=5).tobytes())
    def sound(file):
        return r.start(["sh", "-c", f"exec pacat -p -d room --rate=48000 --channels=1 --format=s16le --latency-msec=40 {r.folder}/{file}.raw"], f"{file}.log")
    def share(who, seconds):
        seen = []
        end = time.monotonic() + seconds
        while time.monotonic() < end:
            seen.append(who in r.state().split("speaking=")[1].split(" ")[0])
            time.sleep(.04)
        return round(sum(seen) / len(seen), 2)
    sound("fan")
    subprocess.run(["pactl", "load-module", "module-loopback", "source=out.monitor", "sink=room", "latency_msec=40"], env=r.env, check=True, capture_output=True)
    for line in subprocess.run(["pactl", "list", "short", "sink-inputs"], env=r.env, capture_output=True, text=True).stdout.split("\n"):
        if "loopback" in line:
            subprocess.run(["pactl", "set-sink-input-volume", line.split("\t")[0], "-14dB"], env=r.env, check=True)
    r.web("set?quiet=true&words=true&steady=20")
    r.do(f"join {DIRECT}")
    r.wait("Connected", f"at={DIRECT}")
    r.web("arrive")
    r.wait("secured=true")
    time.sleep(3)
    lit = share(ME, 5)
    print(f"      nobody talks: lit {lit}", flush=True)
    r.good("with only a fan in the room, this account doesn't show as speaking", lit <= .02, lit)
    r.web("set?quiet=false")
    time.sleep(3)
    lit = share(ME, 10)
    print(f"      they talk: lit {lit}", flush=True)
    r.good("the other person through the speakers doesn't light this account", lit <= .05, lit)
    r.good("the other person lights up while they talk", share(MARA, 4) > .5)
    sent = r.call()["packets"]
    voice = sound("words")
    time.sleep(1)
    lit = share(ME, 8)
    print(f"      both talk: lit {lit}, packets {r.call()['packets'] - sent}", flush=True)
    r.good("this account lights up while they both talk", lit > .5, lit)
    voice.kill()
    r.until(lambda: ME not in r.state().split("speaking=")[1].split(" ")[0], "the light goes off", 1.5)
    time.sleep(1)
    lit = share(ME, 4)
    r.good("the light goes off when this account stops talking", lit <= .05, lit)


def sounds_round(r):
    """The app's own sounds: what they are, and that the speakers close after them."""
    def heard(seconds=1.2):
        data = subprocess.run(["timeout", str(seconds), "parec", "-d", "out.monitor", "--rate=48000", "--channels=1", "--format=s16le", "--latency-msec=20"], env=r.env, capture_output=True).stdout
        samples = numpy.frombuffer(data[:len(data) // 2 * 2], "<i2").astype(float)
        return float(numpy.abs(samples).max()) if len(samples) else 0.0
    def during(order, seconds=2):
        recorder = subprocess.Popen(["timeout", str(seconds), "parec", "-d", "out.monitor", "--rate=48000", "--channels=1", "--format=s16le", "--latency-msec=20"], env=r.env, stdout=subprocess.PIPE)
        time.sleep(.2)
        order()
        samples = numpy.frombuffer(recorder.communicate()[0], "<i2").astype(float)
        return float(numpy.abs(samples).max()) if len(samples) else 0.0
    # A made-up sink that nothing plays on also stops its recording.
    r.start(["pacat", "-p", "-d", "out", "--rate=48000", "--channels=2", "--latency-msec=40", "/dev/zero"], "nothing.log")
    r.good("starting the app is silent", r.streams() == (0, 0))
    for what in ("mute", "mute", "deafen", "deafen"):
        loud = during(lambda: r.do(what))
        r.good(f"{what} without a call makes a soft sound", 500 < loud < 14000, loud)
    r.until(lambda: r.streams() == (0, 0), "the speakers close after it", 4)
    r.web("ring")
    r.wait(f"rings={DIRECT}")
    time.sleep(.3)
    r.good("an incoming call rings", heard(3.3) > 1000)
    r.good("ringing opens no microphone", r.streams()[0] == 0)
    r.do(f"decline {DIRECT}")
    r.until(lambda: r.streams() == (0, 0), "declining stops the ringing", 4)
    r.web("cancel")
    r.web("set?quiet=true")
    r.do(f"join {DIRECT}")
    r.wait("Connected", f"at={DIRECT}")
    time.sleep(1)
    r.until(lambda: heard(3.3) > 500, "an outgoing call sounds")
    r.good("an outgoing call sounds while their phone rings", True)
    r.web("arrive")
    r.wait("secured=true")
    time.sleep(2)
    loud = heard(3.3)
    r.good("it stops when they answer", loud < 50, loud)
    loud = during(lambda: r.do("deafen"))
    r.good("deafening sounds although it closes the speakers of the call", loud > 500, loud)


def busy_round(r):
    smooth_round(r, (os.cpu_count() or 2) * 2)


rounds = {"smooth": smooth_round, "busy": busy_round, "network": network_round, "home": home_round, "sounds": sounds_round, "server": server_round, "direct": direct_round, "moves": moves_round, "failures": failures_round, "devices": devices_round}
failed = 0
for index, (name, check) in enumerate(rounds.items()):
    if only and name not in only:
        continue
    print(f"== {name}", flush=True)
    r = None
    try:
        r = Round(name, int(os.environ.get("CHECK_PORT", 18820)) + index)
        check(r)
    except AssertionError as why:
        failed += 1
        print(f"  FAILED {why}", flush=True)
    finally:
        if r:
            try: r.close()
            except (AssertionError, subprocess.TimeoutExpired) as why:
                failed += 1
                print(f"  FAILED {why}", flush=True)
print(f"{len(passed)} checks passed, {failed} rounds failed")
sys.exit(1 if failed else 0)
