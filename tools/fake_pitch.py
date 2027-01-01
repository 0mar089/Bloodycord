"""The strongest frequency of a recording, for tools/call_check.py."""
import numpy


def pitch(data, rate=48000):
    samples = numpy.frombuffer(data[:len(data) // 2 * 2], "<i2").astype(float)[-rate // 2:]
    if len(samples) < rate // 10:
        return 0, 0.0
    power = numpy.abs(numpy.fft.rfft(samples * numpy.hanning(len(samples))))
    return int(round(numpy.argmax(power) * rate / len(samples))), float(numpy.sqrt(numpy.mean(samples ** 2)) / 32768)


def breaks(samples, hertz, rate=48000, block=240):
    """Where a steady tone stops being steady, in seconds: a cut, a repeat or a hole moves its phase or its loudness."""
    samples = numpy.asarray(samples, float)
    count = len(samples) // block
    if count < 20:
        return [0.0]
    turned = samples[:count * block] * numpy.exp(-2j * numpy.pi * hertz * numpy.arange(count * block) / rate)
    # Whole periods of the tone in each block keep its other half out of the sum.
    parts = turned.reshape(count, block).mean(axis=1)
    loud = numpy.abs(parts)
    usual = numpy.median(loud)
    if usual < 30:
        return [0.0]
    turns = numpy.abs(numpy.angle(parts[1:] * numpy.conj(parts[:-1])))
    bad = (turns > .35) | (loud[1:] < usual * .6)
    out, last = [], -9
    for at in numpy.nonzero(bad)[0]:
        if at - last > 6:
            out.append(round(float(at) * block / rate, 2))
        last = at
    return out


def speech(seconds, hertz, rate=48000, seed=1):
    """Something with the rhythm of a voice: syllables with changing pitch and colour, and gaps between words."""
    chance, out = numpy.random.default_rng(seed), numpy.zeros(int(seconds * rate))
    at = 0
    while at < len(out):
        for _ in range(chance.integers(3, 9)):
            count = int(chance.uniform(.1, .24) * rate)
            t = numpy.arange(count) / rate
            tone = hertz * chance.uniform(.85, 1.2) * (1 + .06 * numpy.sin(2 * numpy.pi * 3 * t))
            turn, low, high = 2 * numpy.pi * numpy.cumsum(tone) / rate, chance.uniform(300, 800), chance.uniform(1000, 2400)
            sound = sum(numpy.sin(k * turn) * (numpy.exp(-((k * hertz - low) / 200) ** 2) + .5 * numpy.exp(-((k * hertz - high) / 300) ** 2) + .1 / k) for k in range(1, 24))
            part = (sound * numpy.hanning(count) ** .5)[:max(len(out) - at, 0)]
            out[at:at + len(part)] += part
            at += int(count * .9)
        at += int(chance.uniform(.25, .7) * rate)
    return (out / numpy.abs(out).max() * 12000).astype("<i2")
