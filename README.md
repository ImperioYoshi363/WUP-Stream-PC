# WUP Stream PC

Use a **Wii U GamePad** as your Windows PC's wireless screen and controller, or only as a controller.
[Léeme en español](LEEME.md)

![WUP Stream PC's window](docs/window.png)

- **Screen and controller**: your main monitor on the GamePad at 60 frames a second, with the PC's sound. The touch screen
  is the mouse.
- **Controller only**: the GamePad shows the controller's logo. Touch the screen to hide or show it.
- Your games see an **Xbox 360** controller (Xbox or Nintendo button layout) or a **PS4** one with **gyroscope**.
- Finds the GamePad by itself. If your network does not allow it, you can also enter its IP (on the GamePad:
  Settings > Network > Wi-Fi, open your network).
- In English, Spanish, Portuguese and French.

## What you need

- Windows 10 (1803) or 11, 64-bit, and a DirectX 11 graphics chip (an integrated one is enough).
- A Wii U GamePad with [wup-homebrew](https://github.com/ravensclawx/wup-homebrew), on the same network as the PC. The
  Wii U can stay off.
- [ViGEmBus](https://github.com/nefarius/ViGEmBus), the driver that makes the virtual controller. If it is missing, the
  program asks for your permission, downloads the official setup, checks its SHA-256 and runs it. Its author retired it
  in 2023; it works on today's Windows 11.

## How to use it

1. Download the zip from [Releases](https://github.com/ImperioYoshi363/WUP-Stream-PC/releases) and unzip the whole folder.
2. On the GamePad, open **Stream** (**−** in the Homebrew Menu), or the older WUP Stream app if you have it.
3. Open `WUP Stream PC.exe`, choose the use and the controller, and press **Connect**.

The program is not signed, so Windows may warn that it does not know it. The first time, allow it on private networks.

## Tested so far

On one PC (Ryzen 5 5600X, RTX 3060, Windows 11) and a real GamePad:

- The Homebrew Menu's **Stream** (wup-homebrew 2.10.1): screen and PS4 controller, 59.7 frames a second, with every button
  and the touch screen. Controller only and the Xbox 360 controller have not been tried there yet.
- The older WUP Stream app: both uses, Xbox 360 and PS4, 59.9 frames a second.

Laptops with two graphics chips have not been tried. Reports are welcome; `WUP Stream PC.log` has the details of each connection.

## Building it

In an MSYS2 UCRT64 shell (`pacman -S git make nasm mingw-w64-ucrt-x86_64-gcc`):

```
sh build.sh        # -> build/WUP Stream PC/
```

`app/` is the window (C#, WPF) and `wup_motor.exe`, the engine (capture, sound, controller). `lib/` is libwupstream with a
low-latency engine. `tests/` has a simulated GamePad and the tests of the buttons, the languages and ViGEmBus.

## Credits and licence

GPL-3.0-or-later ([LICENSE](LICENSE)). Built on **libwupstream** and **wup-homebrew** by
[ravensclawx](https://github.com/ravensclawx/wup-homebrew), who made all this possible, with x264 (VideoLAN) and ViGEmClient
(Benjamin Höglinger-Stelzer). Details in [THIRD_PARTY_NOTICES.md](THIRD_PARTY_NOTICES.md).

Unofficial: not affiliated with Nintendo, Microsoft, Sony or ravensclawx.
