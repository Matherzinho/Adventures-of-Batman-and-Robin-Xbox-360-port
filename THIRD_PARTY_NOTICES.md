# Third-party notices

The full license texts are in [LICENSES/](LICENSES/).

| Component | Author | Role in this port | License |
|---|---|---|---|
| [batmanrobin-pc](https://github.com/crabsmack/batmanrobin-pc) | crabsmack | The native PC port this one is built on: the game's C code, the native machine, widescreen and the other enhancements | MIT |
| [segagenesisrecomp](https://github.com/mstan/segagenesisrecomp), [crabsmack's fork](https://github.com/crabsmack/segagenesisrecomp) | Matthew Stan (mstan), crabsmack | Recompiler and engine: the video model, the Z80 and the sound chips | PolyForm Noncommercial 1.0.0 |
| [m68k-recomp-core](https://github.com/mstan/m68k-recomp-core), [z80-recomp-core](https://github.com/mstan/z80-recomp-core) | Matthew Stan (mstan) | Recompiler cores used in the recompilation that came before the hand-written C. Not compiled into this port | their own |
| [ymfm](https://github.com/aaronsgiles/ymfm) | Aaron Giles | YM2612 sound synthesis | BSD-3-Clause |
| [z80](https://github.com/superzazu/z80) | superzazu | Z80 sound CPU | MIT |
| [clowncommon](https://github.com/Clownacy/clowncommon) | Clownacy | Helper header | ISC |
| [minicoro](https://github.com/edubart/minicoro) | Eduardo Bart | Design of the game's fiber; the Xbox 360 version is this port's own | Unlicense or MIT-0 |
| [xsdk](https://github.com/xenosworks/xsdk) | Mena, xenosworks | Xbox 360 SDK and toolchain. Includes code from libxenon (free60.org) and Xenia (Ben Vanik), both BSD-3-Clause | MIT |
| [glslang-xenon](https://github.com/xenosworks/glslang-xenon) | Khronos Group, xenosworks | Compiles the shaders at build time. Not part of the `.xex` | see the repository |
| [Roboto](https://github.com/googlefonts/roboto) | Google | Menu font, stored as an image in `ui_atlas.h` | Apache-2.0 |
| [TAS 6248M](https://tasvideos.org/6248M) | EZGames69 | Reference recording used for verification. Not included | TASVideos' terms |
| Spanish translation v1.0 (2021) | Traducciones Wave | Optional patch the player supplies. Not included | its author's |

*The Adventures of Batman & Robin* was developed by Clockwork Tortoise and published by Sega in 1995. Batman, Robin and
every related character and element belong to DC Comics and Warner Bros. This is an unofficial fan project, not affiliated with
or endorsed by any of them. It contains no ROM, music, level or graphics file from the game.
