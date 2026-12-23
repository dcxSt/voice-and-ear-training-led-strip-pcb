"""Write fab/jlc-bom.csv and fab/jlc-cpl.csv for JLCPCB assembly.

KiCad's footprints and JLC's are often rotated differently (e.g. TSOT-23-6:
KiCad has the pins in columns, JLC in rows), and some JLC parts number their
pads differently (the LED's pad 1 is the anode at JLC, the cathode in KiCad).
So instead of trusting KiCad's rotation, this fetches JLC's own footprint for
each LCSC part, overlays it on the real pads in every rotation, and keeps the
one where every pin lands on the right pad. Diodes/LEDs are matched by anode/
cathode, not pad number. It refuses to write a part that doesn't fit.

Only parts with an LCSC field are written; everything else (and DNP parts) is
left for you to solder.

Run with KiCad's Python, from hardware/:
  Linux: python3 make_jlc_files.py
  Mac:   /Applications/KiCad/KiCad.app/Contents/Frameworks/Python.framework/Versions/Current/bin/python3 make_jlc_files.py
"""
import csv
import json
import math
import os
import subprocess
import sys
import urllib.error
import urllib.request

import pcbnew

HERE = os.path.dirname(os.path.abspath(__file__))
PCB = os.path.join(HERE, 'voice-trainer.kicad_pcb')
CACHE = os.path.join(HERE, 'fab', '.jlc-footprints')
U = 0.254  # EasyEDA unit (10 mil) in mm
# KiCad pad number -> function for parts whose JLC pads are named A/K.
KICAD_DIODE = {'1': 'K', '2': 'A'}
# JLC rotation minus KiCad rotation, for parts already checked, so they need no download.
# KiCad and JLC share the same centre for all of these.
KNOWN = {
    # Checked on the ventilation board; U1, D1, D2 and L1 checked again here
    'C14663': 0, 'C167874': 0, 'C8678': 0, 'C2297': 0, 'C25804': 0, 'C22775': 0, 'C4190': 0,
    'C2071056': -90,
    # Unpolarised two-pad parts: either way round is fine
    'C12891': 0, 'C25803': 0, 'C15849': 0, 'C31850': 0,
    # Fitted against JLC's footprints on 2026-12-22 (Q1-Q3, Q4/Q5, D3-D5)
    'C20917': 180, 'C16072': -90, 'C8598': 0,
}


def jlc_part(lcsc):
    os.makedirs(CACHE, exist_ok=True)
    path = os.path.join(CACHE, lcsc + '.json')
    if not os.path.exists(path):
        url = f'https://lceda.cn/api/products/{lcsc}/components'
        try:
            with urllib.request.urlopen(url, timeout=30) as r:
                data = r.read()
        except urllib.error.URLError:
            # KiCad's bundled Python may not trust the system certificates; curl does.
            data = subprocess.run(['curl', '-sSf', '-m', '30', url], capture_output=True, check=True).stdout
        open(path, 'wb').write(data)
    d = json.load(open(path))['result']
    ds = d['packageDetail']['dataStr']
    hx, hy = float(ds['head']['x']), float(ds['head']['y'])
    pads = {}
    for s in ds['shape']:
        if s.startswith('PAD~'):
            f = s.split('~')
            pads.setdefault(f[8], ((float(f[2]) - hx) * U, -(float(f[3]) - hy) * U))  # mm, y up
    names = {}
    for s in d['dataStr']['shape']:
        if s.startswith('P~'):
            parts = s.split('^^')
            names[parts[0].split('~')[3]] = parts[3].split('~')[4] if len(parts) > 3 else ''
    return pads, names, d['title']


def fit(fp, lcsc):
    jp, names, title = jlc_part(lcsc)
    pads = list(fp.Pads())
    # The button has two pads numbered 1 and two numbered 2 in KiCad; JLC numbers them 1-4 in the same order.
    repeats = len({p.GetNumber() for p in pads}) < len(pads)
    kp = {str(i) if repeats else p.GetNumber(): (pcbnew.ToMM(p.GetPosition().x), -pcbnew.ToMM(p.GetPosition().y))
          for i, p in enumerate(pads, 1)}
    # Which JLC pad must land on which KiCad pad.
    if set(names.values()) >= {'A', 'K'}:
        by_func = {f: n for n, f in KICAD_DIODE.items()}
        pairs = [(jn, by_func[names[jn]]) for jn in jp if names.get(jn) in by_func]
    else:
        pairs = [(n, n) for n in jp if n in kp]
    fits = []
    for th in (0, 90, 180, 270):
        c, s = math.cos(math.radians(th)), math.sin(math.radians(th))
        d = []
        for jn, kn in pairs:
            jx, jy = jp[jn]
            d.append((kp[kn][0] - (jx * c - jy * s), kp[kn][1] - (jx * s + jy * c)))
        tx = sum(p[0] for p in d) / len(d)
        ty = sum(p[1] for p in d) / len(d)
        err = max(math.hypot(p[0] - tx, p[1] - ty) for p in d)
        fits.append((err, th, tx, ty))
    fits.sort()
    # The winner must fit, and every other rotation (e.g. the reversed one) must clearly not.
    margin = fits[1][0] - fits[0][0] if len(fits) > 1 else 99
    return fits[0], margin, title


def symmetric(fp):
    """Unpolarised two-pad parts (R, C, L) fit equally well both ways round."""
    return fp.GetPadCount() == 2 and fp.GetReference()[0] in 'RCL' and not fp.GetReference().startswith('C1')


def main():
    board = pcbnew.LoadBoard(PCB)
    bom = {}
    cpl = []
    for fp in sorted(board.GetFootprints(), key=lambda f: f.GetReference()):
        ref = fp.GetReference()
        lcsc = fp.GetFieldText('LCSC') if fp.HasField('LCSC') else ''
        if not lcsc or fp.IsDNP():
            continue
        if lcsc in KNOWN:
            pos = fp.GetPosition()
            th = round(fp.GetOrientationDegrees() + KNOWN[lcsc]) % 360
            err, margin, title = 0, 99, 'known'
            tx, ty = pcbnew.ToMM(pos.x), -pcbnew.ToMM(pos.y)
        else:
            (err, th, tx, ty), margin, title = fit(fp, lcsc)
        # JLC's land patterns differ slightly from KiCad's (SMA pads are 0.2 mm wider apart),
        # so allow 0.3 mm, but insist the orientation is unambiguous.
        if err > 0.3 or (margin < 0.5 and fp.GetPadCount() > 1 and not symmetric(fp)):
            sys.exit(f'{ref} ({lcsc} {title}): JLC footprint does not fit the pads '
                     f'(off by {err:.2f} mm, margin {margin:.2f} mm)')
        cpl.append([ref, f'{tx:.4f}mm', f'{ty:.4f}mm', 'Top', str(th)])
        key = (fp.GetValue(), str(fp.GetFPID().GetLibItemName()), lcsc)
        bom.setdefault(key, []).append(ref)
        print(f'{ref:4s} {lcsc:9s} {title[:30]:30s} rotation {th:3d}  fit {err:.3f} mm')
    os.makedirs(os.path.join(HERE, 'fab'), exist_ok=True)
    with open(os.path.join(HERE, 'fab', 'jlc-bom.csv'), 'w', newline='') as f:
        w = csv.writer(f)
        w.writerow(['Comment', 'Designator', 'Footprint', 'LCSC Part #'])
        for (value, footprint, lcsc), refs in sorted(bom.items(), key=lambda kv: kv[1][0]):
            w.writerow([value, ','.join(refs), footprint, lcsc])
    with open(os.path.join(HERE, 'fab', 'jlc-cpl.csv'), 'w', newline='') as f:
        w = csv.writer(f)
        w.writerow(['Designator', 'Mid X', 'Mid Y', 'Layer', 'Rotation'])
        w.writerows(cpl)
    print('wrote fab/jlc-bom.csv and fab/jlc-cpl.csv')


main()
