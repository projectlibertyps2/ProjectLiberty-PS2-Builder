"""r85: moving parts of the car wash and of the paint shops -> LAVA.DAT. Usage: service_props.py <GTA IV folder> <output folder>
u32 count, u32 offset[count], u32 end; each one starts on a 2048 byte sector and is a small room file made by interiors.py: 0/1 rollers, 2/3 sliding frames, 4..6 garage doors."""
import os, shutil, struct, subprocess, sys, tempfile
NAMES = ['car_wash_roller_l', 'car_wash_roller_r', 'car_wash_slide_1', 'car_wash_slide_2', 'pspray_gdoor1_mh3', 'pspray_gdoor1_mh5', 'bs3respraydoor']
def main():
    g, out = sys.argv[1:3]; here = os.path.dirname(os.path.abspath(__file__)); tmp = tempfile.mkdtemp(); parts = []
    try:
        for i in range(0, len(NAMES), 4):
            run = []
            for n in NAMES[i:i + 4]: d = os.path.join(tmp, n); os.makedirs(d); run.append((n, d, subprocess.Popen([sys.executable, '-B', os.path.join(here, 'interiors.py'), g, d, 'banca'], env=dict(os.environ, OBJETO=n), stdout=subprocess.PIPE, stderr=subprocess.STDOUT, text=True)))
            for n, d, p in run:
                t = p.communicate()[0]
                if p.returncode or not os.path.exists(os.path.join(d, 'INT33.DAT')): sys.exit(n + ':\n' + t[-1500:])
                b = open(os.path.join(d, 'INT33.DAT'), 'rb').read(); parts.append(b + b'\0' * (-len(b) % 2048)); print(n, len(b))
        off = 2048; head = [len(parts)]
        for b in parts: head.append(off); off += len(b)
        open(os.path.join(out, 'LAVA.DAT'), 'wb').write(struct.pack('<16I', *head, off, *[0] * (15 - len(head))).ljust(2048, b'\0') + b''.join(parts))
    finally: shutil.rmtree(tmp, ignore_errors=True)
if __name__ == '__main__': main()
