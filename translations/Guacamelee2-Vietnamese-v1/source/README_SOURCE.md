# Source of the Guacamelee! 2 Vietnamese pack

Python 3 with `numpy` and `Pillow`. Run from `source/py`:

```
python build_vi.py <vanilla misc.dat> <out misc.dat>            # text + fonts
python patch_exe64.py <vanilla Game64.exe> <out Game64.exe>     # 10th language entry (adds section .viet)
python package_vi.py --vanilla-dir <game folder>                # deltas, round trips, pack folder, zip (paths inside are for the author's PC)
```

- `arc.py`: ARCV archive reader/writer (`misc.dat`, `levels.dat`, `resources.dat`). A raw rebuild is byte identical.
- `gfont.py`, `fontgen.py`, `graft.py`: GFONT v2 `.fnt` fonts of Guacamelee! 2 and the composited Vietnamese glyphs.
- `langio.py`, `build_vi.py`: UTF-16 language tables; Vietnamese fills the `ChineseTraditional` column (language id 7).
- `patch_exe64.py`: exe patch (documented at the top of the file). Vanilla SHA-256 is checked.
- `data/chunks`: English input (`chunk_NN.in.json`) and Vietnamese output (`chunk_NN.out.json`); `data/reuse.json`: strings reused
  from the Guacamelee! STCE Vietnamese pack; `data/TRANSLATION_GUIDE.md`: glossary and rules.
