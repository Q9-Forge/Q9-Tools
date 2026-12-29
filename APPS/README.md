# Applications

- [`fbrowse`](fbrowse/README.md) browses volumes and launches programs in WINMAN.
- [`qe`](qe/README.md): experimental terminal editor. A macOS build and a
  Q9/68k cross-build are available; target execution remains to be verified.
- [`md`](md/README.md): Markdown terminal viewer. Its renderer is shared with
  `man` in `UNIX/common/mdrender.h`; `md` is included in the command catalog.
`qe` has a standalone qmakefile but is not yet included in image or qmake
group builds. `APPS` is not yet a qmake group.
