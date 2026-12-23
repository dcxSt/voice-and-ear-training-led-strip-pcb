#!/bin/sh
# Check the design, then regenerate everything in fab/ and docs/. Needs KiCad 10.
set -e
cd "$(dirname "$0")"
n=voice-trainer
mkdir -p fab docs
kicad-cli sch erc --severity-all --exit-code-violations -o /tmp/$n-erc.rpt $n.kicad_sch
kicad-cli pcb drc --schematic-parity --severity-all --exit-code-violations -o /tmp/$n-drc.rpt "$PWD/$n.kicad_pcb"
rm -rf fab/gerbers fab/$n-jlcpcb.zip
kicad-cli pcb export gerbers --check-zones --subtract-soldermask \
  -l F.Cu,B.Cu,F.Paste,B.Paste,F.Mask,B.Mask,F.Silkscreen,B.Silkscreen,Edge.Cuts \
  -o fab/gerbers/ $n.kicad_pcb
kicad-cli pcb export drill --format excellon --excellon-units mm --excellon-separate-th \
  --excellon-oval-format alternate -o fab/gerbers/ $n.kicad_pcb
python3 -c "import shutil; shutil.make_archive('fab/$n-jlcpcb', 'zip', 'fab/gerbers')"
kicad-cli sch export pdf -o docs/schematic.pdf $n.kicad_sch
# Pictures for the READMEs. Needs rsvg-convert (librsvg).
t=$(mktemp -d)
kicad-cli sch export svg -o "$t" $n.kicad_sch
rsvg-convert -w 2000 -b white "$t/$n.svg" -o docs/schematic.png
kicad-cli pcb export svg --mode-single --page-size-mode 2 --exclude-drawing-sheet -l F.Cu,F.Mask,F.Silkscreen,Edge.Cuts -o "$t/top.svg" $n.kicad_pcb
kicad-cli pcb export svg --mode-single --page-size-mode 2 --exclude-drawing-sheet -l B.Cu,B.Mask,Edge.Cuts -o "$t/bottom.svg" $n.kicad_pcb
rsvg-convert -w 1400 -b white "$t/top.svg" -o docs/layout-top.png
rsvg-convert -w 1400 -b white "$t/bottom.svg" -o docs/layout-bottom.png
rm -r "$t"
kicad-cli pcb export pdf --mode-single --black-and-white --drill-shape-opt 2 \
  -l F.Cu,F.Silkscreen,F.Courtyard,Edge.Cuts -o fab/fit-check-print-at-100pct.pdf $n.kicad_pcb
kicad-cli sch export bom --fields 'Reference,Value,QUANTITY,Part,LCSC,Footprint' --labels 'Refs,Value,Qty,Part,LCSC,Footprint' \
  --group-by 'Value,Footprint,LCSC' --exclude-dnp -o fab/bom.csv $n.kicad_sch
kicad-cli pcb render --side top --quality high -w 1600 --height 1200 --zoom 1.25 -o docs/render-top.png $n.kicad_pcb
kicad-cli pcb render --side bottom --quality high -w 1600 --height 1200 --zoom 1.25 -o docs/render-bottom.png $n.kicad_pcb
kicad-cli pcb render --perspective --rotate '-40,0,20' --quality high -w 1600 --height 1200 --zoom 1.15 -o docs/render-3d.png $n.kicad_pcb
python3 make_jlc_files.py
