# The Adventures of Batman & Robin for Xbox 360

[Português](README.md) · **English** · [Español](README.es.md)

### [⬇️ Download the port for Xbox 360](../../releases/latest)

Free. Download `Batman360-Xbox360.zip` and follow the steps in [How to install](#how-to-install).

<p align="center"><img src="docs/img/caixa-en.png" alt="Xbox 360 case with the port's cover" width="300"></p>

An unofficial port of **The Adventures of Batman & Robin** (Sega Genesis / Mega Drive, 1995) to Xbox 360 consoles with RGH or JTAG.
Made by **Matherzin / Lil Matt** on top of [batmanrobin-pc](https://github.com/crabsmack/batmanrobin-pc) by crabsmack.

This isn't an emulator running the ROM: the game's code was rewritten in C and compiled for the 360's processor. The ROM only supplies
the graphics, sound and levels.

| | |
|---|---|
| ![A street fight in Gotham, in 16:9](docs/img/rua.jpg) | ![Fighting on top of the trucks](docs/img/desfile.jpg) |
| ![The mushroom forest](docs/img/cogumelos.jpg) | ![The card hall](docs/img/cartas.jpg) |
| ![A flying boss in the clouds](docs/img/nave.jpg) | ![The Mad Hatter's stage](docs/img/chapeleiro.jpg) |

*Captured on an Xbox 360, with the FPS counter on.*

> [!IMPORTANT]
> The port **does not include the ROM**. You need your own copy of the American cartridge. The game has **flashes and flickering lights**.

## Channels

Videos and news: [Lil Matt](https://www.youtube.com/@LilMattGaming) · [Matherzin](https://www.youtube.com/@matherzin) (in Portuguese) ·
[upcoming ports](https://port-goals.lilmatt.workers.dev/?lang=en)

## What the port offers

- **Real widescreen.** The game draws past the edges of 4:3. Play in extended 16:9, in 16:9 with the original's rules, or in 4:3. A
  few screens made for 4:3 keep black sides.
- **No sprite limit**, so characters don't flicker when the screen gets busy.
- **Three languages** in the menu and the game's text: Brazilian Portuguese, English and Spanish. They switch instantly, and the logo
  changes too.
- **Saved games.** Four slots, an automatic one and a quick save, with thumbnails. When you start the game, it asks whether to
  continue where you left off.
- **Rewind** up to 12 seconds by holding LT.
- **Picture.** Ready-made styles (crisp, tube TV, arcade, LCD and smooth) or manual settings: filters, square pixels, integer scaling,
  scanlines, mask, curvature and colours.
- **Sound.** Separate volume for music and effects. The music has channels of its own, so effects no longer cut its notes.
- **Adjustable difficulty.** Damage taken from 0 to 200% and the number of credits, up to infinite. The default is the original game.
- **Reduce flashes.** Dims sudden full-screen flashes, for people bothered by flickering light. It lessens them but does not remove
  them: **this is not medical protection**.
- **Game settings.** Starting stage, lives (up to infinite), weapon level and what losing a life does to it.
- **Controls.** Every button can be remapped, with rumble, autofire and two players. The game pauses if a controller disconnects.

| Language selection | Menu |
|---|---|
| ![Language selection screen](docs/img/language-en.jpg) | ![The menu's Video tab](docs/img/menu-en.jpg) |

*The two menu pictures were taken in an emulator.*

## How to install

**You need:**

- an Xbox 360 with **RGH or JTAG** and Aurora (it won't run on an unmodified console);
- your own **American (USA)** ROM of the game, 2 MB. The European and Japanese versions won't work.

### 1. Download the port

On the [download](../../releases/latest) page, get `Batman360-Xbox360.zip` and extract it. Inside there is a ready-made folder, `Batman360`.

### 2. Add your ROM

Copy the ROM into the `Batman360` folder. Any name works, as long as it ends in `.md`, `.bin`, `.gen` or `.smd`. It should look like this:

```
Batman360\
├── batman360.xex      from the download
└── batman.md          your ROM
```

### 3. Copy the folder to the console

| Way | How |
|---|---|
| **USB stick or external drive** | Format it as **FAT32**, copy the whole `Batman360` folder and plug it into the console. Then copy it to the internal drive with Aurora's file manager, or play straight from it. |
| **Network (FTP)** | On the PC, open [FileZilla](https://filezilla-project.org/). In **Host**, type the IP shown in Aurora; Aurora's default user and password are both `xboxftp`; port `21`. Drag the folder to `Hdd1`, for example into `Hdd1\Games`. |

### 4. Start and play

In Aurora, open the file manager, enter the folder and run `batman360.xex`. Choose your language, press **A** and that's it!

To see the game in the library: **Start** > **Settings** > **Content** > **Manage Paths**, add the folder where you keep your games and
**Scan**.

**Spanish in-game text (optional):** English and Portuguese are ready to use. For Spanish, put the
[Traducciones Wave](https://traduccioneswave.blogspot.com) patch in the same folder, named `batman_es.ips`. Don't apply it to the ROM.

### Controls

| Xbox 360 | In the game |
|---|---|
| D-pad or left stick | Move |
| X / A / B | Genesis A / B / C buttons |
| Start | Start (pause) |
| **Back** | Opens the port's menu |
| Hold **LT** | Rewind |
| **RT + RB** | Quick save |
| **RT + LB** | Load the quick save |

Everything can be changed in the Controls tab. LT and RT lose their shortcuts if you use those triggers as game buttons.

### If something goes wrong

| What happens | What to do |
|---|---|
| The game says it can't find the ROM | Check that the ROM is the American one ([see how](#check-the-rom)) and that it is in the same folder as the `.xex`. The subfolders `rom` and `roms` work too |
| The game's text isn't in Spanish | The patch must be named `batman_es.ips` and sit beside the `.xex` |
| Settings or saves aren't kept | The folder must be writable and the drive needs free space |
| The picture is stretched or cut off | In the menu's Video tab, change "Screen aspect" |
| You want the defaults back | Delete `batman360.ini`. Saved games are in `saves\` and aren't affected |
| The game closes or freezes | Open an [issue](../../issues) with the `batman360.log` file from the same folder |

### Check the ROM

The right SHA-1 is `1da4b3fc92a6572e70d748ebad346aeb291f89f3`. On Windows, open PowerShell in the ROM's folder and use your own file's name:

```powershell
Get-FileHash -Algorithm SHA1 "batman.md"
```

The port's Title ID is `42544D4E`: use it to apply the cover in Aurora.

## State of the port

- **Performance:** the goal is a constant 60 fps. All 23 starting points were measured on an Xbox 360 for five minutes each, and no
  frame was dropped during play. The slowest one is at the entrance of the last stage: 17.8 ms against a 16.7 ms limit, without
  repeating a picture on the TV. Loading screens hold the picture for a few frames. With two players, two stages were measured.
- **Still to check:** a complete playthrough, from the start to the credits, on the console.

### How accuracy was checked

The reference is [EZGames69's TAS](https://tasvideos.org/6248M), an input recording that finishes the whole game.

- **In the base project:** crabsmack used the TAS to compare the game's recompilation with a reference emulator on all of its
  **130,772 frames**. The hand-written C was then compared with that recompilation. The details are in
  [that repository](https://github.com/crabsmack/batmanrobin-pc).
- **In this port:** the same recording was played on the Xbox 360 code, in an emulator and in 4:3. Video memory followed the original
  for the first **5,114 frames**, with one isolated single-frame difference. After that the two runs drift apart. The TAS relies on the
  Genesis's slowdowns, which the port doesn't have and which had to be imitated for the comparison. So the complete game was **not**
  checked frame by frame on the 360.

## How to build

Use Linux or WSL (tested on Debian).

**1. Tools**

```bash
sudo apt install build-essential bison flex texinfo libgmp-dev libmpfr-dev libmpc-dev \
    curl xz-utils patch python3 cmake ninja-build git
```

**2. xsdk.** Install it in `~/xsdk` with the
[official guide](https://github.com/xenosworks/xsdk/blob/main/docs/GETTING_STARTED.md), through the glslang-xenon section, and build
it. The version used here is `2c4599b31066efcf67be099673287fbec786ef14`.

**3. The port**

```bash
git clone https://github.com/Matherzinho/Adventures-of-Batman-and-Robin-Xbox-360-port.git
cd Adventures-of-Batman-and-Robin-Xbox-360-port
./setup.sh    # downloads the right versions of the PC port and the engine and applies the patches
./build.sh    # makes ~/b360/build/batman360.xex
```

To use other folders, set `B360` (work) and `XSDK`. You don't need the ROM to build.

| Folder | Contents |
|---|---|
| `platform/xbox360/` | The Xbox 360 code: video, filters, menu, sound, controls, saves and shaders |
| `patches/` | The changes to the PC port and the engine |
| `tools/` | Generators for the menu's font and art |
| `LICENSES/` | The licenses of everything the port uses |

## Covers

| Portuguese cover | English cover | Spanish cover |
|---|---|---|
| ![](docs/capas/capa-pt.jpg) | ![](docs/capas/capa-en.jpg) | ![](docs/capas/capa-es.jpg) |

Ready to print. Click one to open it at full size.

## Credits

**Xbox 360 port:** Matherzin / Lil Matt, including the menu, filters, optimisation, Brazilian Portuguese text, logo and menu art.

This port only exists because of the work of these people:

| Who | What |
|---|---|
| **[crabsmack](https://github.com/crabsmack)** | [batmanrobin-pc](https://github.com/crabsmack/batmanrobin-pc), the base of everything: the decompilation, the native port, widescreen and the enhancements |
| **[Matthew Stan (mstan)](https://github.com/mstan)** | [segagenesisrecomp](https://github.com/mstan/segagenesisrecomp), the recompiler and engine, and the m68k-recomp-core and z80-recomp-core cores |
| **[xenosworks](https://github.com/xenosworks) / Mena** | [xsdk](https://github.com/xenosworks/xsdk), the SDK that makes Xbox 360 builds possible, and glslang-xenon |
| **[Aaron Giles](https://github.com/aaronsgiles)** | [ymfm](https://github.com/aaronsgiles/ymfm), the YM2612's sound |
| **[superzazu](https://github.com/superzazu)** | [z80](https://github.com/superzazu/z80), the sound processor |
| **[Clownacy](https://github.com/Clownacy)** | [clowncommon](https://github.com/Clownacy/clowncommon) |
| **[Eduardo Bart](https://github.com/edubart)** | [minicoro](https://github.com/edubart/minicoro), the design of the game's fiber |
| **EZGames69** and **[TASVideos](https://tasvideos.org/6248M)** | The TAS used as a reference |
| **Traducciones Wave** | The Spanish translation |
| **free60.org / libxenon** and **Xenia** | Xbox 360 code and research used in xsdk |
| **Google** | The Roboto font |
| **Clockwork Tortoise** and **Sega** | The original 1995 game |

## License and legal notice

The Xbox 360 code in this repository is [MIT](LICENSE). The engine is under the
[PolyForm Noncommercial](LICENSES/segagenesisrecomp-PolyForm-Noncommercial-1.0.0.md) license, so **the port may not be used
commercially**: don't sell the compiled game or consoles with it installed. The full list is in
[THIRD_PARTY_NOTICES.md](THIRD_PARTY_NOTICES.md).

Batman, Robin and all the characters belong to DC Comics and Warner Bros. This is a fan project, not affiliated with Sega, Warner Bros., DC
or Clockwork Tortoise.
