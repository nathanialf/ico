# Targets

What differs between the mainland China build this branch rebuilds and the
Korean build it was seeded from. The tree is the `kor` branch's (SCPS-56001),
with this build's differences written into the same files: this branch
carries one target and no `VERSION_` blocks. Each line names where the
difference lives; the comment at that place has the detail.

## Mainland China retail (`chn`): how the build differs from the Korean one

The debug menu's `DISC VER.` line (`debug.c`) dates this build `Oct 27 2003
16:54:44` (Korean `Jan  9 2002 19:03:40`); the version string in `gamesys.c`
reads `09/17/03 15:59:46` (Korean `10/23/01 17:47:13`). Of the 5727 functions
the census (`tools/correlate_elf.py`) pairs with the Korean build's, 5483 have
equal bodies. Of the 244 others, three differ in structure (`boot`,
`debug_Assert`, `kanbanBootMain`, below), one is the census's pairing of
`_set_sreg` in `sifcmd.o`, whose object is the Korean one, and 240 differ only
in the numbers that follow the tables' new rows. The census masks call
targets, so it does not show the two print calls named below. Everything not named here is as in
the Korean build, including every difference the `kor` branch's
`docs/TARGETS.md` lists for it.

Start-up:

- `boot` (`main.c`) calls `fontRomCheck` after `CheckPoint` and calls itself
  again when the check returns 0: on a console without the Chinese font ROM
  the program goes no further.
- `kanbanBootMain` (`kanbanBoot.c`) shows sign 4, the start-up warning
  (`Tex_menu01/cn_warning.tm2`), for five seconds before the memory card
  check: three new steps, so the Korean steps 2 to 7 are 5 to 10.
- `kanbanInit` (`kanban.c`) loads the textures of five signs for four.

Ids and numbers:

- The disc is `SCCS_400.05` (`cdvd.c`) and the memory card directory
  `BISCCS-40005ico` (`mcard.c`); the staff roll's copyright line reads 2003
  (the generated `staffroll_dat`).
- `texture-layout` has 77 rows for 76: the new sign's layout is row 4, so
  every layout id from 4 on is one higher (`lt_switch_layout` calls and
  `current_layout_id` tests throughout `ico2/script/src`, `layout_action.c`,
  `layout_texture.c` and six other files).
- `tex-property` has 413 rows, the Japanese build's 412 and a new row 1, so
  the property ids the code names are seven higher than the Korean ones and
  one higher than the Japanese ones (`layout_action.c`, `layout_texture.c`,
  `kanbanBootMcCheck`'s item 12, `jimakuDisp`'s 411 and 412).
- `model-path` has 1624 rows for 1621 (`MAX_CHARS` in `charFileName.h`), the
  new ones, empty, at 1535 to 1537, so the empty model is 1551 for 1548 (`DObj.c`,
  `box.c`, `enemy.c`, `enemyKind.c`).

Prints and assertions:

- `debug_Assert` (`debug.c`) keeps its first assertion pair, line 1389, and
  has no second one, line 1390. Its literal `"0"` is still in `.sdata`, now
  after the file's log handles, so a disabled assertion that follows them
  brings it: the source has it in `debug_openLog`, a derived place. The later
  line numbers `debug.c` passes to its allocator are the Korean ones.
- `actBossCtrlStart` and `InitBossCtrlGeo` (`itou_boss.c`) print with
  `debug_StdPrintfDummy`, as the Japanese build does (Korean `printf`).

Code only this build has: the font library, `sce/libgb18030/fontlib.c`,
between `libsndn2` and `libm` in the link. It turns a GB18030 code into a
glyph of the console's font ROM (`rom2:GB18030`, `rom2:FNTHANCH`) and keeps
glyphs in memory or in a cache; the game calls only its `fontRomCheck`. The
disc names nothing of it, so the directory, the file and the names of its 68
functions, its records and its fields are derived.

The library is the one archive built by another compiler, SCE's ee-gcc
2.96-ee-001003-1, with the SDK archives' flags and assembler
(`tools/compile_c.sh`). Two things in the ELF show it. The library's functions
save registers in 8-byte stack slots, where ee-gcc 2.9-991111, which built
everything else, uses 16-byte ones. And the ELF has an empty section that no
other build has, `.mdebug.eabi64`: 2.96 opens every file it writes with that
section's directive, 2.9-991111 has none, and the library's object brings it to
the link.

Link order. The Korean link's, with the font library added; `libscf` is
absent and `texture-path` is in `.rodata`, as there. `DObj.c`'s `.rodata`
starts 16-aligned after eight bytes of fill (`config/link_order.chn.txt`). The
five constant-address VU overlays are zero-filled, as on the Korean disc.
