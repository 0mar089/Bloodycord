"""The strongest frequency of a recording, for tools/call_check.py."""
import numpy


def pitch(data, rate=48000):
    samples = numpy.frombuffer(data[:len(data) // 2 * 2], "<i2").astype(float)[-rate // 2:]
    if len(samples) < rate // 10:
        return 0, 0.0
    power = numpy.abs(numpy.fft.rfft(samples * numpy.hanning(len(samples))))
    return int(round(numpy.argmax(power) * rate / len(samples))), float(numpy.sqrt(numpy.mean(samples ** 2)) / 32768)
