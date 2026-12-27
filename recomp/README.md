# PokePark 2: static recompilation

This translates the game's PowerPC code in `main.dol` into C that compiles
for the host (x86-64 today; any 64-bit target in principle). It is a
stepping stone toward the native port, separate from the decomp: it needs
no matching source, and decompiled functions can replace generated ones
over time.

Nothing here contains game data. The generated code is written to
`build/` (not committed), and the runtime loads `main.dol` from your own
copy at startup.

## Use

```
python tools/recomp/recomp.py          # main.dol -> build/recomp_S2LE01/gen/*.c (~4 s)
python tools/recomp/build.py --run test # compile (~25 s with MSVC) and run the tests
python tools/recomp/build.py --release # optimized across files (~70 s, a few % faster)
```

`recomp.py` needs `orig/S2LE01/sys/main.dol` and dtk's
`config/S2LE01/symbols.txt` (for function boundaries). `build.py` uses
MSVC on Windows and `cc`/`c++` elsewhere.

## The game

This builds PokePark 2: Wonders Beyond (`S2LE01`) alone, into
`build/recomp_S2LE01`. The recompiler, runtime, renderers and hardware
patches are in `recomp/`; the game's own patches, hook list and addresses in
`recomp/patches/S2LE01/`. It began as a fork of PokePark Wii's recomp, whose
code was removed from here; that game is built from its own repository.

`config/S2LE01/symbols.txt` comes from dtk (`dtk dol split
config/S2LE01/config.yml build/S2LE01`). `config/S2LE01/symbols_ported.txt`
holds names carried over from the first game: those with the same body are
reliable; the ones paired by call order or vtable slot are hints for reading
traces, so check a function's code before hooking it.

Patches name game functions as `F_<name>` and other addresses as `A_<name>`,
defined per game in `addrs.h`. A game's `hooks.txt` lists what it replaces.

### Controls

They follow the first game: the same keys and settings, the mouse turning the
camera and B setting it back, and Q and E (LB and RB) by turns for shaking.
Outside the attractions the pointer is on in menus and while B is held, for
aiming photos. The four attractions (`recomp/patches/S2LE01/minigames.h`):

| Attraction | Controls |
|---|---|
| Cake Contraption | mouse or right stick to aim, A to shoot |
| Dance Inferno | each move's key, drawn on its icon (W A S D, E, Space; the d-pad, RB, A): pressed as it comes up, held to its bar's end (`hle_dance.c`) |
| Power Bash | the shake keys by turns to swing; A drops a bomb through the floor |
| Flight of Fancy | left, right, up and down to tilt, 2 to fly faster |

`RECOMP_ATTRACTION=<1-4>,<seconds>` goes from the park to an attraction's lobby
that many seconds after reaching it, for testing. `RECOMP_MOUSE=<dx>,<dy>`
moves the camera that many pixels every update, also for testing.
`RECOMP_BOOT_SCREENS=1` keeps the full wrist strap screen, as in the first game.

The Pad's Options tab works as in the first game (right on the Pad's main
page), its book drawn in the Pad's colors since this game keeps the Pad's art
in layouts. The dash's blur around the screen's borders is left off, and the
turned camera is held inside walls and above the ground.

The instructions are rewritten for the PC's and phone's controls
(`hle_text.c`): the attractions' How to Play pages, the partners' moves, the
moves taught in the field, the portals' charge, the photo and rumble lines.
Each names the keyboard key, the controller button or the touch control,
whichever was used last. The How to Play pictures still show a Wii Remote, and
the pause screen has no PC changes.

## What works

- **Every function translates.** All 14,407 functions, plus 30 extra entry
  points such as `_savegpr_25`: 766,002 instructions with none
  untranslated. That covers integer, branch, condition-register, FPU,
  paired-single and quantized load/store instructions. The output compiles
  cleanly.
- **The output is checked against references** by
  `recomp/tests/test_recomp.cpp`: 2.8 million checks, all passing.
  - `UnicodeToSJIS`, `EncodeCodepoint` and `Demangle_FName` are compared
    against the decompiled source in `src/flib/`, compiled natively. They
    agree exactly on every input tried (1.1M, 1.5M and 200K inputs).
  - The game's MSL C library (`strlen`, `strcmp`, `atoi`, `sprintf` with
    integer, string and `%f` formats) is compared against the host C
    library.
  - The game's math library (`sin`, `cos`, `tan`, `atan`, `atan2`, `pow`,
    `fmod`, `sqrt`) is within 1 ulp of the host's libm. That difference is
    expected rounding between fdlibm and the host library.
- **Hooks.** A function listed in `recomp/patches/hooks.txt` is
  recompiled as `f_<addr>_orig`, and the patch defines `f_<addr>`. Every
  direct and indirect call in the game then goes through the patch.
  `example_hook.c` wraps `strlen`, and the tests confirm that a call from
  inside the game's `sprintf` reaches it. Difficulty options, a
  stick-driven camera and other mods would use this mechanism, once the
  relevant game functions are identified.

## How it works

- `tools/recomp/translate.py` turns each instruction into C that works on
  a `ppc_t` register file (`recomp/runtime/ppc.h`).
- Branches inside a function become `goto`s. Direct calls are C calls.
  `bctr` uses a `switch` over jump-table targets, which are found by
  scanning data for pointers into the function. Other indirect calls go
  through `ppc_icall`, which binary-searches the generated address table.
- Guest memory is one reserved 1 GB block indexed by
  `address & 0x3FFFFFFF`. That folds the cached (0x8...) and uncached
  (0xC...) views together, and keeps MEM2 and the locked cache separate.
  Loads and stores byte-swap.

## Booting

```
python tools/recomp/build.py --run boot          # boots main.dol (10 s watchdog)
RECOMP_HLE_LOG=1 build/recomp_S2LE01/boot.exe orig/S2LE01/sys/main.dol 20
```

The boot harness (`recomp/boot/boot.c`) sets up low memory the way the
system menu and apploader leave it, then runs the game's own `__start`.

It needs the disc's files in `orig/S2LE01/disc` (git-ignored), extracted
from your copy with dtk:
- `sys/boot.bin`, `bi2.bin`, `apploader.img` and `fst.bin`;
- `tmd.bin`;
- the `files/` tree.

The movies are needed from the title screen on.

Save data (the console's NAND) lives in `orig/S2LE01/nand`, also
git-ignored, and is created on first run.

**Where it gets to:**
1. OS init: memory, caches, interrupts, alarms, threads.
2. IOS: STM, ES and FS requests are answered.
3. The game runs six threads.
4. It loads its data through its own DVD library.
5. It draws in a window through OpenGL or Vulkan. The wrist strap safety screen
   is cut short and "Hold Wii Remote Horizontally" shown for its usual
   few seconds (see `hle_game.c`), so the title comes up about 7 s after
   start instead of about 28 s.
6. It creates its save files and copies the Pokémon resources into a
   cache on the NAND.
7. It reaches the title screen, with its THP movie background.
8. A Wii Remote held sideways connects about a second in, driven by the
   keyboard or an Xbox-style controller. Pressing 2 leads to the save
   slots, picture choice and the following menus.

Sound plays through WASAPI (`recomp/boot/audio_win32.c`, about 85 ms
buffered), on the default output device, following it when it changes;
waveOut is used if WASAPI can't start. It covers the title movie's
soundtrack, menu music and sound effects.
The aux buses that feed the game's own effects (such as reverb) are
mixed, though no area tested so far uses them; the Wii Remote speaker is
silent.

The title, menus and the movie intro run at a steady 60 fps (the window
title shows the frame rate and the slowest frame of the last second).
A Wii's NTSC video runs at 59.94 Hz; here the refresh and the game's
frame timing run at 60 Hz by default, to match PC displays
(`RECOMP_VI_HZ=59.94` restores the original). The console is set up
for a 16:9 TV by default, so the game draws its widescreen pictures and
layouts. It squeezes them into the EFB's 640 columns for a TV to
stretch out; the EFB is rendered 4/3 as wide as it is scaled tall, so
the stretched picture is at full resolution. Frames are shown at the
shape they have on a TV, with black bars filling the rest of the
window.

Texture packs (`recomp/boot/texpack.c`) are Dolphin's: PNGs named
`tex1_<w>x<h>[_m]_<hash>[_<palette hash>]_<format>`, found anywhere
under the `textures` folder. A texture made for the first time (or
changed) is hashed as Dolphin does (XXH64 of its first level, and of a
colour-indexed one's palette entries in use) and, if the pack has its
picture, that picture is used instead, with its mipmaps made from it.
Pictures are read when first needed (WIC on Windows, `AImageDecoder` on
Android) and kept in a 256 MB cache. THP movie frames are
decoded natively (`hle_thp.c`). EFB copies are converted to their copy
format, and the EFB depth is stored reversed in a float buffer, for the
precision GX scenes need near the far plane.

The Aspect ratio setting picks that shape. 4:3 sets the console up for
a 4:3 TV, from the next start, and the game draws its own 4:3 layouts.
16:10 and 21:9 (64:27) widen the 16:9 picture into a canvas
(`gx_canvas`, `gx_frames.c`) with margins above and below or at the
sides: the EFB is made that much larger, and each draw is placed on it
(`gx_canvas_draw`). A draw of the world (a perspective projection whose
far plane is past 2000) over the whole picture has its viewport grown to
the canvas and its clip space shrunk as much (the vertex shader's
`canvas`), so what was in the picture stays put and more of the world
shows around it. The HUD's layouts are drawn with a perspective camera
too (45 degrees, also seeing to 10000), on the plane at z -579.4 where
480 units fill the picture's height; those are told apart and stay 2D
(`canvas_kind`, `gx_fifo.c`): grown as the world, the black bars the
HUD keeps just past the picture's top and bottom showed on the margins.
A draw covering the whole picture otherwise (2D, or the glow's copies
of the picture laid back over it) is stretched over the canvas; other
2D stays where it is, in the middle, and the menus show at 16:9 with
the PokePark Pad's background filling the margins. EFB copies and the
presented picture of the whole picture take in the margins; a copy
written back to memory (the game's photos) is the picture's part of
it. An EFB copy reads only the pixels wholly inside its rectangle, as
filtering past its edges at a scale that isn't whole showed the sky's
blue along the glow's edges.

**Controls** (`recomp/boot/input_win32.c`; remote 0, held sideways), by
default:

| Wii Remote | In the park | Keyboard and mouse | Controller |
|---|---|---|---|
| d-pad | move | WASD / arrows | d-pad / left stick |
| 2 | jump, talk | Space / X | A |
| 1 | dash | left click / Z | X |
| A | Thunderbolt | right click / Enter | B |
| B | recenter the camera | V / Left Ctrl | Y / right trigger |
| (none) | turn the camera | mouse | |
| + / - | | P / M | Start / Back |
| HOME | | Home / H | right stick click |
| shake | Iron Tail | Q / Left Shift (hold) | LB (hold) |
| shake, in minigames | (Bulbasaur's dash and the like) | Q and E by turns | LB and RB by turns |

**Minigames** (`hle_motion.c`) get the remote held and moved as their
instructions ask, from the same keys:

| Minigame | Keyboard / mouse | Controller |
|---|---|---|
| Absol's Hurdle Bounce, Bulbasaur's Daring Dash, Dusknoir's Speed Slam | run: shake keys by turns (Q, E) | LB, RB by turns |
| Venusaur's Vine Swing, Tangrowth's Swing-Along | held upright; swing: Q, E by turns, in time; jump: 2 (Space) | LB, RB; A |
| Blaziken's Boulder Bash | held upright; bat swing: 1 or 2 (left click, Space); recover: Q, E by turns | X or A; LB, RB |
| Gyarados' Aqua Dash, Empoleon's Snow Slide | steer: left/right (A/D) | left stick |
| Pelipper's Circle Circuit, Salamence's Air Race, Rhyperior's Bumper Burn | steer: left/right; climb/dive: up/down (W tilts back) | left stick |
| Rayquaza's Balloon Panic | as flying, then the pointer: mouse | left stick; right stick |
| Rotom's Spooky Shoot-'em-Up | pointer: mouse | right stick |
| Bastiodon's Panel Crush | buttons, as on the Wii | |

Tilting eases to 90 degrees (left/right) or 50 (forward/back), and the
stick tilts in proportion. With both keys of a pair held, the one pressed
last tilts it. Directions follow the remote's axes as the
game reads them; `RECOMP_TILT_FLIP=lr`, `fb` or `lrfb` and
`RECOMP_POINTER_FLIP=y` turn them round, if a minigame turns out to
expect them the other way. The pointer is calibrated against the game's
own (KPAD's) pointer position.

**Button prompts** (`hle_prompts.c`, `boot/prompts.c`): the game's
text shows Wii Remote buttons as glyphs of its font (U+E040 + n: the
d-pad, A, B, HOME, +, -, 1, 2). Those glyphs are redrawn in the font as
icons of what is bound to each button, on the keyboard and mouse or the
controller, whichever was used last, and again whenever the bindings or
the device change. The icons are PNGs in `recomp/assets/prompts`, copied
beside the program (Icons8's; see the README there); a key with none
keeps the game's glyph, as does the d-pad on the keyboard. Prompts drawn
as pictures in a screen's layout (the save screen's footer) are not text
and stay as they are, except two, found as the game binds them with
`TPLBind`, whose 2 is redrawn as the bound button: the field's action
bubble ("Talk", "Check": `ActionWin.tpl`) and the title's "Please Press"
(`StartButtonTwo.tpl`). A controller's button goes in the game's grey
disc; a key (Space, say) is drawn on its own, the disc wiped: on the
bubble's white, or on the title white with a grey edge like the words.

The keyboard counts only while the game window has focus. While it has
focus the mouse is captured for the camera: Esc lets it go, and a click
in the window captures it again (that click isn't a dash). The mouse
turns the player camera (moving it down looks down on Pikachu);
cutscene and dialogue cameras are the game's. Rumble goes to the controller.

**Updates** (`recomp/boot/update.c`): at start, unless the Updates setting is
off, a thread asks GitHub for the latest release and compares its tag with
`recomp/runtime/version.h`; Options shows the answer and opens the release
page. `RECOMP_UPDATE_VERSION=0.0.9` checks as if this were an older build.

**Settings** (`recomp/boot/settings.c`) are changed in Options in the
pause menu (`options.c`). Builds other than public ones
(`build.py --public`) also have a plain settings menu for testing:
Backspace, or Back+Start on a controller, opens it over the game, which
keeps running but gets no input. It has:
- fullscreen (borderless, on the window's monitor; Alt+Enter also
  toggles it). In 16:9 the picture is shown at 16:9, as the game's
  cameras project it, so it fills a 16:9 screen;
- the internal resolution: fit the window (the multiple of the 456-line
  picture nearest the window's height), or 1x to 6x;
- anti-aliasing: off, or 2x, 4x or 8x MSAA;
- frame rate: 30 fps (the game's own in the park), 60 fps, which has
  the game draw after every update, or 120, 144, 165 or 240 fps, which
  add interpolated frames between the game's (see Graphics). The updates
  (movement, physics, animation) run at 60 a second whatever the
  setting, so nothing speeds up. No more frames are drawn than the
  window's monitor refreshes (`RECOMP_IGNORE_REFRESH=1` draws them
  anyway, for measuring);
- field of view: 80% to 150% of the game's, for the park's cameras
  (close-ups and the 2D screens' models keep theirs); culling follows it;
- camera sensitivity and inverted tilt for the mouse;
- the bindings above, two keys or mouse buttons and two controller
  buttons for each Wii Remote button (Enter, then press the new one; a
  key or button bound elsewhere moves);
- a minigame to start, from the park.

Up/Down choose, Left/Right change, Enter rebinds, Delete clears; on a
controller, the d-pad, A, X to clear and B to close. Changes apply at
once and are saved in `settings.ini` beside `boot.exe`
(`RECOMP_SETTINGS=<file>` uses another file).

The game's own `OSReport` output, including the SDK banners and the
heap sizes, is printed to stderr.

When the watchdog stops a run, it prints:
- the last 200 functions entered;
- a backtrace of the running thread;
- where every other thread is waiting.

Diagnostics:
- `RECOMP_HLE_LOG=1` logs device requests, disc reads and large
  allocations; `2` adds every thread switch with a backtrace; `3` adds a
  backtrace for each large allocation.
- `RECOMP_WATCH=<address>[,<length>]` stops on the first write to a guest
  memory range, with a trace and backtrace.
- `RECOMP_PEEK=<address>,<length>` dumps guest memory when the watchdog
  stops a run.
- `RECOMP_GX_LOG=1` logs every presented frame with draw counts.
- `RECOMP_GX_DEBUG_FRAME=<n>` prints each draw of frame n: viewport, TEV
  stages and the first vertices.
- Started by a double click, the Windows game writes all this to `log.txt`
  beside the program (the last start's is kept as `log_previous.txt`), and
  names that file when it has to close on an error. A graphics error also
  sets the other renderer for the next start (`gpu_fatal`).
- `RECOMP_GYRO_FIX=0` (Android) leaves the gyroscope's readings as they come, and
  `1` takes the AYN Thor's driver's corrections back on any handheld
  (`boot/gyro_sh5001.h`); otherwise that is for the Thor alone.
- `RECOMP_POINTER_SWEEP=<x>,<y>,<x2>,<y2>,<seconds>` moves the pointer from one
  place to the other and back in that many seconds (the screen is -1 to 1).
- `RECOMP_SYSTEM_LANGUAGE=<code>` (`ja`, `fr`, `de`, `it`, `es`, `en`) sets
  the language of setting up from a disc image, over the system's.
- `RECOMP_VK_FAIL=<n>` acts as if the GPU were lost at frame n, to test
  that.
- `RECOMP_GL_PRESENT=swapbuffers` or `dxgi` presents OpenGL's picture that
  way; otherwise it's DXGI, and SwapBuffers on Intel's driver.
- `RECOMP_GX_DUMP=<dir>` writes every 30th presented frame as a BMP;
  `RECOMP_GX_DUMP_EVERY=<n>` changes the interval.
- `RECOMP_GX_HIDDEN=1` keeps the window hidden.
- `RECOMP_GX_SCALE=<n>` sets the internal resolution multiplier, over
  the settings. The game shows 456 lines, so the picture is 456n lines
  tall; at 3 in 16:9 it is 2560x1368, pixel for pixel across a 1440p
  display.
- `RECOMP_WIDESCREEN=0` sets the console up for a 4:3 TV instead of
  16:9 (`1` for 16:9), over the Aspect ratio setting.
- `RECOMP_PAD_SCRIPT="<seconds>:<buttons> ..."` presses buttons at set
  times, for unattended runs: `"10:2 10.3: 22:right 22.3:"` presses 2 at
  10 s and right at 22 s. Buttons: up down left right a b 1 2 plus minus
  home shake, joined with `+`; times count from the remote's first
  report.
- `RECOMP_AUDIO=0` turns sound off, and `RECOMP_AUDIO=waveout` plays it
  through waveOut instead of WASAPI; `RECOMP_AUDIO_DUMP=<file.wav>` also
  records the mix.
- `RECOMP_CALLS=<n>` lists the n functions called most in the last 5 s
  before the watchdog stops a run (for finding what a stuck game is
  polling).
- `RECOMP_FPS=1` prints the frame rate, the slowest frame and how busy
  the game thread was every second, with OpenGL calls and time per
  entry point.
- `RECOMP_GX_SKIP=<first>-<last>` drops those draws (numbered from 0 in
  each frame), to find which draws make up something on screen;
  `RECOMP_GX_COPY_LOG=1` logs each new EFB copy target.
- `RECOMP_GX_DUMP_TEX=<address>` saves the texture at that address, as
  decoded, to `tex_<address>.bmp` the first time it is loaded.
- `RECOMP_TEXTURES=<dir>` reads texture packs from there instead of the
  `textures` folder; `RECOMP_TEXTURES_LOG=1` prints each texture's
  Dolphin name as it's looked for.
- `RECOMP_SD_DIR=<dir>` saves photos copied to the SD card there,
  without asking for a folder.
- `RECOMP_WATCH_LOG=1`, with `RECOMP_WATCH`, logs every function that
  writes the watched range instead of stopping at the first.
- `RECOMP_DUMP_MEM=<file>` saves MEM1 and MEM2 when the watchdog stops a
  run.
- `RECOMP_SKIP_MOVIES=1` ends movies that don't loop after about a
  second, as holding + does, for tests.
- `RECOMP_VI_HZ=<rate>` sets the video refresh and frame rate (default
  60; 59.94 is the Wii's).
- `RECOMP_THP=orig` decodes THP movies with the game's own decoder;
  `RECOMP_THP=check` runs both and reports how far they differ.
- `RECOMP_PROFILE=<seconds>` samples the game's host thread about once a
  millisecond from that point until the watchdog stops the run, then
  lists the host functions it was in most; recompiled functions show
  with their guest names. `ZwDelayExecution` is idle time.
- `RECOMP_GL_DEBUG=1` uses a debug GL context and prints the driver's
  messages about errors and misuse as each call makes them.
- `RECOMP_GPU=vulkan` or `opengl` draws with that, over the Renderer
  setting; `RECOMP_VK_VALIDATE=1` turns on the Vulkan validation layers
  (from the Vulkan SDK) and prints what they find; `RECOMP_VK_GENERAL=1`
  draws with only the general TEV shader, none made for a setup.
- `RECOMP_MINIDUMP=<file>` writes a minidump when the run ends on a
  host fault (`RECOMP_MINIDUMP_FULL=1`: with all memory), for a
  debugger. Host backtraces name the module and offset of each frame,
  as a driver without symbols shows only its nearest export.

**How the hardware is replaced** (`recomp/patches/`, all through
`hooks.txt`):

| File | Replaces |
|---|---|
| `hle_thread.c` | Thread switching. Each guest thread is a host fiber. `OSSaveContext` and `OSLoadContext` become fiber switches. Interrupts run on the interrupted thread and return to it. |
| `hle_irq.c` | Interrupt delivery: device completions, the decrementer (`OSAlarm`), and a 59.94 Hz VI retrace. These are taken when the game enables interrupts, and the idle loop sleeps until the next one. |
| `hle_ios.c` | IOS (`__ios_Ipc2`): devices answered on the host. There is no Bluetooth adapter. |
| `hle_sd.c` | The SD card, answered above `/dev/sdio` at the SDK's FA file calls (PrFILE2's): a card kept in memory, always in the slot and empty at start. A photo the album copies to it is saved in a folder the player picks, asked once per copy (`host_sdcard.h`: the shell's folder picker in `sdcard_win32.c`, the system's in `sdcard_android.c`). |
| `hle_autosave.c` | Autosave (Options > Gameplay, off by default): when a friend is made (a Pokemon's friendship points reaching 100) or another area entered (the save data's area and zone changing), the save the PokePark Pad's Save makes (`fn_80185A20`): the game held busy (`fn_8002EAB0`), the play time brought up to date (`fn_802161D0`) and the slot the game was loaded from written (`fn_802165A0`, polled with `fn_802166A0` and `fn_80216750`). Watched from the minimap's drawing, so in the park; it waits until no event script has run for half a second (the script interface's `+0x248`, `0x804B04F0`). |
| `hle_nand.c` | The NAND file system (`/dev/fs` and NAND file descriptors), stored in a host directory. It also provides what a US console's system menu leaves there: `SYSCONF` (English, stereo, Wii Remote settings) and `setting.txt` (region USA). `SCGetAspectRatio` reports a 16:9 TV unless `RECOMP_WIDESCREEN=0`. |
| `hle_dvd.c` | The disc. `/dev/di` reads are mapped to the extracted files through the FST. |
| `hle_exi.c` | EXI: no devices. |
| `hle_bt.c` | Bluetooth: reported ready, with no adapter behind it. |
| `hle_text.c` | The instructions for the PC's and phone's controls. A hook on the message lookup (`fn_803D7670`) swaps the text of the lines that describe the Wii Remote for new text, written into a block reserved at the top of the arena. Button tags in the new text (`[A]`, `[-]`, ...) become the game's own button tags, so they draw as the bound key's prompt. |
| `hle_wpad.c` | The Wii Remote (WPAD). Remote 0, sideways with no extension, connects a second after the game sets its connect callback; a 200 Hz timer stands in for its reports, read from the host's controls (`host_input.h`). KPAD runs unchanged on top. Remotes 1-3 are absent; the speaker is accepted and silent. |
| `hle_audio.c` | Audio. The DSP start-up is skipped and the DSP takes mail at once. A timer stands in for the AI DMA interrupt, at the buffer length the game sets (3 ms). Each tick mixes the voices of the last command list, as the DSP would (DSP-ADPCM, PCM16 and PCM8 decoding, linear resampling, envelope and mixer volumes, the low-pass filter, loops and ends), sends the mix to the host (`host_audio.h`), hands back to AX through its resume callback, and runs AX's AI callback, which starts the next frame. The aux (effects) buses go out to the game's effect callbacks and come back in at their return volumes. Volume ramps and the remote speaker are not mixed. |
| `hle_gx.c` | `GXDrawDone` decodes the pending FIFO and returns. |
| `hle_os.c` | `OSReport`/`OSPanic` print to stderr; failed `MEMAllocFromAllocator` calls are logged. |
| `hle_font.c` | The Wii system font, which `OSInitFont` reads from the boot ROM: `ReadFont` builds the ANSI font from host glyphs (`host_font.h`; GDI's Segoe UI Semibold in `recomp/boot/font_win32.c`), in the ROM font's format, and the SDK expands it as usual. |
| `hle_camera.c` | Mouse camera: the mouse turns the player camera's (`CameraPlayer`) yaw and its easing target, and swings the eye the game rebuilds that yaw from while Pikachu moves (so turning works while running and steers the run), so the game's own follow, distance and wall collision carry the turn on; up and down tilt it as an offset on the pitch the game picks from the slope ahead, kept off while the game works that pitch out. B recenters as on the Wii and clears the tilt. |
| `hle_thp.c` | THP movie video: `THPVideoDecode` decoded natively (baseline JPEG without byte stuffing, written as I8 tiles). The game's decoder took ~12 ms a frame in recompiled code. The output matches it to within a few levels on under 0.5% of bytes (IDCT rounding). |
| `hle_game.c` | Not hardware: game changes. The game's four frame-step constants (1/59.94 s and 2/59.94 s) follow `RECOMP_VI_HZ`, chosen so the 30 Hz alarm's period is exactly twice the 60 Hz one (otherwise the two drift apart and the game can settle at 15 fps). The boot cuts the Strap (safety) screen short: it hands over to Hold (sideways) as soon as the park data has loaded, about 1 s in, instead of after its 21 s timer. Hold runs its course (about 4 s): skipping it sent the first new game of a session back to the title after the opening. `RECOMP_BOOT_SCREENS=1` keeps the Strap timer. Holding + for half a second skips a movie that doesn't loop (the story's movies; the title's background loops): `CMovieManager`'s state (+0x35) is set to finished, as it is after the last frame. |

**Memory differences from a Wii:**
- **MEM2:** the game also gets the top of MEM2 that IOS normally keeps
  (`0x933E0000` up). The IPC buffer moves to the very top.
  - Without this, the game's 21 MB `ParkPrepare` heap doesn't fit, on
    the sizes from its own tables.
  - On hardware it must fit, so some earlier allocation probably differs.
    That is still to be found.
- **Locked-cache DMA:** writing `DMAL` completes at once. nw4r uses it to
  move matrices out of the locked cache.

## Graphics (`recomp/gpu`)

The GPU is replaced at its command stream, so the game's GX and nw4r code
runs unchanged.

- **Capture.** Stores to the write-gather pipe (`0xCC008000`, the whole
  32-byte window) go to a FIFO instead of memory. Each command is decoded
  as soon as it is complete, the way the GPU trails the CPU.
  - This matters because indexed matrix loads, vertex arrays and textures
    are read from memory that the game soon reuses.
- **Decoding** (`gx_fifo.c`):
  - CP (vertex formats and arrays), XF (matrices, projection, viewport,
    color channels, texture coordinate generation including
    post-transform) and BP (TEV, textures, palettes, blending, depth,
    scissor, EFB copies) registers.
  - Display lists.
  - All seven primitive types are decoded. Quads, triangles, strips and
    fans are drawn; lines and points are skipped.
  - Each vertex is decoded once, straight into the current batch, an
    attribute at a time across the draw; primitives become indices.
    Vertex formats and the draw state are worked out again only when
    their registers change (the park sends 22,000 draws a frame).
  - Vertices are transformed on the GPU, from the XF state, as the
    console's transform unit does.
  - The pixel-engine draw-done and token commands raise the GX
    interrupts. Each token is delivered with its own value.
- **Textures** (`gx_texture.c`): every GX format (I4, I8, IA4, IA8,
  RGB565, RGB5A3, RGBA8, C4, C8, C14X2, CMPR) and the palette formats,
  cached by address and content hash.
- **Backend**: `gx_frames.c` takes the decoder's calls, records frames
  and paces the ones between the game's, and hands the drawing to a
  device (`gx_device.h`) in a window (`window_win32.c`). There are two,
  picked by the Renderer setting (Options, Display; Vulkan unless set
  otherwise) from the next start;
  if the one picked can't start, the other draws. The OpenGL one,
  `gl_backend.c`, OpenGL 3.3:
  - The EFB is an offscreen framebuffer at the settings' internal
    resolution, multisampled if anti-aliasing is on (resolved before each
    copy reads it).
  - TEV runs in one uber-shader driven by uniforms: up to 16 stages with
    every input, bias, scale, clamp and compare mode, konst colors, swap
    tables and alpha test.
  - EFB-to-texture copies become textures.
  - Copies to the XFB are presented in the window, without waiting for
    the display (the game paces itself; a display whose refresh stalled
    held the game at 7 fps).
  - Presenting goes through a DXGI swapchain of the backend's own (flip
    model, tearing allowed), the picture handed from GL in a shared D3D11
    texture (`WGL_NV_DX_interop2`), not through `SwapBuffers`. NVIDIA's
    driver presents a GL window through a DXGI swapchain it keeps itself,
    and that path crashed about once in 40 minutes of play, just after
    slow scene-change frames: on some rare path the driver calls
    `ID3D11DeviceContext4::Wait` with a fence it never made (a read of
    address 0 in `d3d11.dll`). The GL context lives on a hidden window
    of its own, so the driver never presents. Without the extension, or
    with `RECOMP_GL_PRESENT=swapbuffers`, `SwapBuffers` presents as
    before.
  - Each draw changes only the GL state that differs from the last.
  - Above 60 fps, the newest frame is recorded (its draws with their
    state and XF state, clears, EFB copies) and drawn again while the
    game waits, each draw's matrices (position, normal, texture,
    post-transform, projection, lights) blended from those of the same
    draw in the frame before. Draws are matched by their display lists
    and their place in them, and draws alike (a row of crates) by where
    they stand once the camera's motion is taken out; a matrix that
    changed too much to be the same object moving is shown as it is.
    Shown frames run one game frame (16.7 ms) behind. The
    in-between frames are drawn only while the game
    waits, so at 240 fps their spacing varies (4-12 ms); a render thread
    would even it out.

  The Vulkan one, `vk_backend.c`, Vulkan 1.3, draws the same pictures
  from the same shaders, ported (`vk_shaders/`, compiled to SPIR-V by
  the build when the Vulkan SDK is installed; without it the game is
  built without the device). It loads `vulkan-1.dll` itself:
  - Textures are places in one array the shaders index, so a draw binds
    nothing; its XF and TEV state go into the frame's data buffer, only
    when they changed, and the shaders read them where the push
    constants say.
  - Pipelines differ in blending, color mask and whether there is an
    alpha test; depth, culling, viewport and scissor are set per draw.
  - TEV's shader is general, but each TEV setup also gets a pipeline of
    its own, the shader specialized for it (its stages and choices as
    specialization constants, so the driver leaves out the rest). They
    are made on a thread of their own while the general one draws, and
    kept in `vk_pipelines.bin` beside `settings.ini` for the next start.
    On a phone the general shader took 5 times the GPU time.
  - Two frames are in flight. The recorded frame's vertices are written
    straight into video memory where the CPU can write it (resizable
    BAR), else copied there.
  - Presenting never waits for the display (immediate, else mailbox).
  On an RTX 5070, in the park at 240 fps, it runs at about 225 fps
  where OpenGL runs at about 135, with fewer slow frames.

Not implemented yet:
- logic ops;
- z-textures;
- lines and points;
- copy pixel formats (copies keep RGBA).

## Android

```
python tools/recomp/build.py --android            # build/recomp_S2LE01/android/PokePark2.apk
python tools/recomp/build.py --android --install  # ...and install it with adb
```

The same recompiled game, built for arm64 phones with the NDK's clang
(NDK r30 and the SDK's build tools; no Gradle) and packaged as a
NativeActivity with one small Java class (`recomp/android/java`), which
asks for the disc image (`recomp/android/AndroidManifest.xml`). It needs
Android 11 and a GPU with Vulkan 1.3. The build also needs Rust (cargo and
rustup): it fetches [nod](https://github.com/encounter/nod) at a pinned
commit into `build/recomp_S2LE01/nod` and builds its C library for arm64 once.

The APK is signed with the release key when the machine building it has
one: `~/.android/pokepark2-release` (or the folder `RECOMP_ANDROID_KEY`
names), with a `release.properties` naming its keystore, alias and
password. Elsewhere it is signed with the SDK's debug key. Android installs
an update over a copy only if both were signed with the same key, so
releases are always signed with the release key, which is kept out of the
repository and backed up. Moving a device from one key to the other means
uninstalling, which deletes the app's files, saves included: copy
`/sdcard/Android/data/io.github.pokeparkrecomp2/files` and the private
files (`run-as`, on a debuggable build) off first, and back as the app
(`run-as`) after; the disc image is chosen again.

The game is the player's own. On first start the app asks for it, a disc
image (RVZ, ISO, WBFS, CISO, WIA, ...) chosen with Android's file picker,
and plays straight from it: nod reads the data partition, decrypted and
decompressed, at the offsets the game's DVD reads ask for
(`boot/disc_image_android.c`, `hle_dvd_init_image`), and main.dol comes
from the partition's header, so nothing is extracted. The app keeps
permission to read the file and remembers it; if it is moved, the app asks
again. nod's license and its libraries' are in
`recomp/assets/nod_license.txt`, also in the APK (`assets/licenses`).

An extracted game, as for Windows, in the app's folder on shared storage
is used instead when it is there:

```
adb push orig/S2LE01/sys /sdcard/Android/data/io.github.pokeparkrecomp2/files/S2LE01/sys
adb push orig/S2LE01/disc /sdcard/Android/data/io.github.pokeparkrecomp2/files/S2LE01/disc
```

(or `S2LE01/disc/sys/main.dol`, as dtk extracts a disc). Saves go in
`S2LE01/nand` beside it, settings in the app's private files. Output goes
to logcat (`adb logcat -s PokePark`). From a disc image the saves go in
the same place.

What is different from Windows:
- **Platform layer:** `gpu/window_android.c` (the activity, the window,
  the game's thread), `boot/disc_image_android.c` (the disc image), `boot/input_android.c`, `boot/audio_android.c`
  (AAudio) and `boot/font_android.c` (the system font, drawn by
  android.graphics through JNI). Threads are fibers of the recompiler's
  own (a stack each and a small assembly switch, `hle_thread.c`), as
  Android has no ucontext.
- **Vulkan only**, so there is no Renderer setting; the game always fills
  the screen, so there is no Fullscreen setting; and there is no keyboard,
  so no Keyboard section in Options.
- **Controls:** a controller, bound in Options as on Windows, or controls
  on the touch screen, drawn over the game while it was touched last: a
  stick on the left, 2, 1, A, B, Shake and Shake 2 on the right, - and +
  at the top left (no HOME); dragging elsewhere turns the camera. A tap on the Pad's Options tab, or the save file screen's
  Options button (or -, there), opens Options, which taps then work; a
  tap off the book closes it. Touch controls (first in Controller) off
  never shows them, for a controller alone; taps still work Options.
- **In the background** the game stops, and the time base with it, so it
  carries on where it was.
- Not yet: rumble, the debug settings menu, the RECOMP_* environment
  variables (Android has no way to set them), the crash reports and
  watchdog of `boot.c`.

## Not done yet

- **Input extras.** No pointer (IR) and no Nunchuk; PokePark is played
  sideways, so neither is needed for the main game. Analog movement
  would need a game-side change, since the game reads the d-pad.
- **Sound extras.** Volume ramps, polyphase resampling (linear is used for all
  voices), the biquad filter and the Wii Remote speaker.
- **Graphics features.** See the list above.
- **`setjmp`/`longjmp`.** Not supported across recompiled frames.
- **FPU fidelity.**
  - Fused multiply-add is not fused.
  - `fres` and `frsqrte` return exact results instead of the Gekko's
    estimates.
  - FPSCR rounding modes and exception bits don't affect host arithmetic.
  - `Rc=1` on FP instructions and integer `OE` overflow are ignored.

  This matters for bit-exact physics and replays; none of the current
  tests showed a difference.
- **Performance.** Movies and menus hold 60 fps with frames on time
  even with other programs loading the machine; the park's opening runs
  at its 30 fps target with the game thread about 40% busy. Gameplay
  further in has not been measured yet. In general every register lives in memory (`c->r[n]`), and
  caching registers in locals per function is the usual next step.
  Gameplay has not been profiled yet.
