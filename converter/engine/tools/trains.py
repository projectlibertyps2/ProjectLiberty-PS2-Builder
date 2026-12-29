"""The tracks of the elevated line (common/data/paths/Tracks*.dat of the player's copy) -> TRAINS.DAT. Use: trains.py <GTA IV folder> <output>
TRAINS.DAT: 'TRAK', u32 tracks; per track u32 points, u32 closed; points f32 x, y, z in the axes of the engine, u32 station (0 none, 1 or 2 the side of the platform)."""
import math, os, struct, sys
g, out = sys.argv[1:3]; b = b''; names = ('TracksBronx', 'TracksBronx2', 'TracksBronxMission', 'TracksQueens', 'TracksQueens2')
for n in names:
    P = []
    for l in open(os.path.join(g, 'common', 'data', 'paths', n + '.dat'), encoding='latin1').read().splitlines()[1:]:
        c = l.split()
        if len(c) >= 3: P.append((float(c[0]), float(c[1]), float(c[2]), int(c[3]) if len(c) > 3 and c[3].isdigit() else 0))
    closed = math.dist(P[0][:3], P[-1][:3]) < 20
    if closed and math.dist(P[0][:3], P[-1][:3]) < .5: P.pop()
    b += struct.pack('<2I', len(P), closed) + b''.join(struct.pack('<3fI', x + 150, z, 575 - y, s) for x, y, z, s in P); print(n, len(P), 'points, closed' if closed else 'points')
open(os.path.join(out, 'TRAINS.DAT'), 'wb').write(b'TRAK' + struct.pack('<I', len(names)) + b); print('TRAINS.DAT', len(b) // 1024, 'KB')
