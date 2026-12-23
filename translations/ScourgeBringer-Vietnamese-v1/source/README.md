# Source notes

This folder keeps the reproducible pieces of the pack:

- `EN.json` - the original English catalog, decoded.
- `VI.json` - the final Vietnamese catalog, decoded.
- `baked-menu-vi.json` - rectangles and Vietnamese text for the 23 baked labels in `common_2.xnb`.
- `controls-vi.json` - rectangles, colours and Vietnamese text for the 9 baked labels in `common_3.xnb`.
- `feedback-vi.json` - layout and Vietnamese text for the 11 labels in the F1 feedback overlay (`feedback.xnb`).
- `TRANSLATION_GUIDE.md` - terminology and translation rules.
- `REVERSE_ENGINEERING_NOTES.md` - engine, file format, atlas, font and language-slot findings.
- `tools/loc-tool.js` - self-contained catalog codec (decode / encode / stats).

Rebuild the exact catalog payload from `VI.json`:

```powershell
node .\tools\loc-tool.js encode .\VI.json ..\payload\IT --gzip
```

That writes the 23,456-byte gzip catalog with SHA-256
`7A9943C0D983622AC8AB463B96686A8383E5B406101DE3458FBD21C3552DA740`
(the decoded catalog is `C83DA48AD3E32F39C4DCCB8A79C5BA26A07F7B26E1ABC6828A56C447B797E335`).

In the development workspace, `tools/build-package.js` rebuilds `payload/IT`, copies the three patched atlases (`common_2.xnb`, `common_3.xnb`, `feedback.xnb`) into `payload/`, refreshes the six source files and ten tools in this folder, then writes `patch.json` and `SHA256SUMS.txt`.

The atlas tools and their prerequisites:

- `tools/patch-menu-atlas.js` - patches the 23 labels in `common_2.xnb`.
- `tools/patch-controls-atlas.js` - patches the 9 labels in `common_3.xnb`.
- `tools/patch-feedback-atlas.js` - rebuilds the 11 labels in the `feedback.xnb` mask.
- `tools/render-gdi-words.ps1` - renders the GDI-hinted Vietnamese word sheets used by the three atlas tools.
- `tools/xnb.js` - XNB texture decode/encode (LZ4 via `lz4js`).

`tools/validate-translation.js`, `tools/build-package.js`, `tools/check-font.js`,
`tools/bmfont-render.js`, `tools/xnb.js`, `tools/render-gdi-words.ps1` and the three
`tools/patch-*-atlas.js` scripts are the development-workspace scripts used during the build.
They contain absolute paths and need the `pngjs` and `lz4js` packages plus the original vanilla
XNBs (`work/real-common_2.original.xnb`, `work/real-common_3.original.xnb`,
`work/real-feedback.original.xnb`), so adjust the paths and install those dependencies before
running them elsewhere. `loc-tool.js` alone is enough to rebuild the localization payload.
