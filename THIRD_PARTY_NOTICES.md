# Third-party notices

WUP Stream PC is free software under the GNU General Public License, version 3 or later ([LICENSE](LICENSE)). It is an
unofficial project: not affiliated with, or endorsed by, Nintendo, Microsoft, Sony, Nefarius or ravensclawx. Wii U, Xbox,
PlayStation and their logos belong to their owners; the controllers in the window are this project's own drawings.

| What | Where | Licence |
|---|---|---|
| **libwupstream** by [ravensclawx](https://github.com/ravensclawx/wup-homebrew), from wup-stream 1.0.2; modified here into a low-latency engine | `lib/wupstream_ll.c` (modified), `lib/wupstream.h` and `lib/x264-drh-mode.patch` (unchanged) | GPL-3.0-or-later |
| **WUP Stream's icon**, by the same project | `app/wup_stream.ico` | GPL-3.0-or-later |
| **x264** by VideoLAN and the x264 project, commit `b35605ace3ddf7c1a5d67a2eb553f034aef41d55` with `lib/x264-drh-mode.patch`; `build.sh` fetches it from https://code.videolan.org/videolan/x264 | inside `wup_motor.exe` | GPL-2.0-or-later ([text](licenses/x264-GPL-2.0.txt)) |
| **ViGEmClient** by Benjamin Höglinger-Stelzer | `third_party/ViGEmClient`, inside `wup_motor.exe` | MIT ([text](licenses/ViGEmClient-MIT.txt)) |
| **GCC's libgcc and libstdc++** | inside `wup_motor.exe` | GPL-3.0 with the [GCC Runtime Library Exception](licenses/gcc-runtime-exception.txt) |
| **mingw-w64 runtime and winpthreads** | inside `wup_motor.exe` | [runtime](licenses/mingw-w64-runtime.txt), [winpthreads](licenses/winpthreads.txt) |

**ViGEmBus** (BSD-3-Clause, Nefarius Software Solutions e.U.) is not included. When it is missing, the program asks first,
and then downloads the official 1.22.0 setup from https://github.com/nefarius/ViGEmBus and checks its SHA-256.
