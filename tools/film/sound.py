# The film's sound (tools/film/make.sh): where each line of the voice starts, written to
# times.json for the pictures, and the mix of the voice with the game's music under it,
# softer while the voice speaks (16-bit mono at 44.1 kHz, as tools/trailer/encode_web.swift wants).
#   python3 sound.py <work dir> [telefoner|dator]
#   (voice/v1.wav …, musik44.wav, and the filmed game's times.json files there)
import array, json, subprocess, sys, wave
F = sys.argv[1]
FILM = sys.argv[2] if len(sys.argv) > 2 else 'telefoner'
R = 44100
# per film: the pauses before each line (a longer one where the scene changes), and the time
# after the last line (as the film page's T.end)
GAPS = {'telefoner': [2.2, 0.9, 0.9, 0.9, 0.9, 0.9, 1.6, 0.9, 1.0], 'dator': [2.4, 1.0, 0.9, 1.2, 0.9, 0.9, 1.2, 1.0]}[FILM]
TAIL = {'telefoner': 4.2, 'dator': 4.4}[FILM]
def read(p):
    w = wave.open(p, 'rb')
    assert w.getsampwidth() == 2 and w.getframerate() == R and w.getnchannels() == 1, p
    a = array.array('h'); a.frombytes(w.readframes(w.getnframes())); return a
voice = [read(f'{F}/voice/v{i}.wav') for i in range(1, len(GAPS) + 1)]
d = [len(v) / R for v in voice]
v, t = [], 0.0
for g, dd in zip(GAPS, d):
    t += g; v.append(round(t, 3)); t += dd
times = {'v': v, 'd': d}
if FILM == 'telefoner': times['gameTimes'] = json.load(open(f'{F}/tvimg/game/times.json'))
else: times['soloTimes'], times['duoTimes'] = json.load(open(f'{F}/img/solo/times.json')), json.load(open(f'{F}/tvimg/game/times.json'))
json.dump(times, open(f'{F}/times.json', 'w'))
end = v[-1] + d[-1] + TAIL
N = int(end * R)
music = read(f'{F}/musik44.wav')
off = int(57.6 * R)  # the round with all the found sounds
mix = [0.0] * N
speaking = bytearray(N)
for t0, a in zip(v, voice):
    s = int(t0 * R)
    for k in range(len(a)):
        if s + k < N: mix[s + k] += a[k] * 0.95
    speaking[max(0, s - int(0.3 * R)):min(N, s + len(a) + int(0.3 * R))] = b'\1' * (min(N, s + len(a) + int(0.3 * R)) - max(0, s - int(0.3 * R)))
out = array.array('h', [0] * N)
level = 0.0
for k in range(N):
    level += ((0.07 if speaking[k] else 0.2) - level) * 0.0004
    fade = min(1.0, k / (1.5 * R), (N - k) / (2.5 * R))
    out[k] = max(-32767, min(32767, int(mix[k] + music[(off + k) % len(music)] * level * fade)))
w = wave.open(f'{F}/audio.wav', 'wb'); w.setnchannels(1); w.setsampwidth(2); w.setframerate(R); w.writeframes(out.tobytes()); w.close()
print(f'ljud {end:.1f} s, repliker vid {v}')
