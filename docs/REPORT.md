# dRally-64: porting report

Version 1.1, developed between 26 and 31 December 2026 by Enzo45s.

## Starting point

dRally is a C reconstruction of the Death Rally engine, derived from the PC executable and
written for Linux with SDL2. The goal was to run it on the Nintendo 64 with libdragon.
The code took three things for granted that do not hold on the N64: little-endian byte
order, memory reads at any address, and plenty of memory.

Before starting, the two ways of drawing a 320x200 8-bit image were measured on real
hardware: 3.2 ms with the RDP against 15.8 ms with the CPU. This settled the basic choices:
the game keeps drawing in 8 bits, the RDP presents the image, sound goes through libdragon's
RSP mixer and the Expansion Pak is required.

## Stages

1. **Endianness and alignment.** The memory access macros were made independent of the
   processor, and the structures read from files are now converted consistently.
2. **N64 layer** (`n64/platform/`): video, controller, files, saves and the subset of SDL2
   the engine expects.
3. **First races.** FPU errors and the accesses that stopped the console were fixed.
4. **Performance.** A sampling profiler, readable directly on the TV, guided the work:
   race frames drawn from the RDP, sprites four pixels at a time, fewer copies.
5. **Console interface.** PC menu entries and texts were replaced, including those inside
   the original artwork; name entry with the C buttons; remappable controls; zoom for CRTs.
6. **Audio.** Effects and music on the RSP mixer, with samples streamed from the cartridge
   or kept in RAM depending on their use.
7. **Memory.** A dedicated area for the game, and menus unloaded and reloaded around the
   videos.
8. **Finishing touches.** DEATH RALLY 64 logo, credits, startup logos, hidden check screen.
9. **Version 1.1.** The race picture now fills the 4:3 screen: the 320x200 framebuffer is
   stretched by the video output, as VGA monitors did, instead of being shown with black
   bars. The status bar toggle of the PC game (TAB) is now a remappable control. The video memory is now reserved once at startup and
   reused by menus, races and videos: switching screen mode no longer allocates or frees
   framebuffers.

## Main problems and solutions

| Problem | Solution |
|---|---|
| Crash at the green light and at the finish line | race data converted to the right byte order, FPU exceptions handled |
| Low frame rate in the first races | optimisations guided by the profiler |
| Freeze in See Hall Of Fame | ranking always stored little-endian |
| Choppy audio in the menus and while loading | audio queue also refilled during decompression |
| Out of memory after the videos | menus unloaded before a video and reloaded afterwards |
| Out of memory at the end of a race, on a fragmented heap | one permanent video memory area, handed to libdragon by wrapping `surface_alloc` and `surface_free` |
| Error in Configure Controls after a restart | fixed |
| Crash when Credits stayed open for more than 30 seconds | the black screen watchdog now checks that the screen really is black |
| L+R+Z (mine, turbo and gun) stopped the race | the diagnostic screen only answers in the abort window |

## Testing

**On a real N64:** complete races, shop, underground market, rankings, saves, Show Preview,
sessions of more than an hour and a half. After the first optimisations races ran at
26-32 fps; later versions run smoothly.

**In the ares emulator only:** the two end of championship videos, reached with a test build
that granted the points, and backing out of the final challenge.

## Open points

- Seeing a championship ending on console, reached by actually playing.
- Translations (Italian, French, Spanish, German, Portuguese) are not implemented.
- Multiplayer is disabled.
