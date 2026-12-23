WUP STREAM PC 1.0.1
===================

Use a Wii U GamePad as your PC's screen and controller, or only as a controller. No Wii U needed while you play.

You need
- Windows 10 (1803) or 11, 64-bit.
- A Wii U GamePad with wup-homebrew (github.com/ravensclawx/wup-homebrew), on the same network as the PC.
- The ViGEmBus driver, which makes the virtual controller. If it is missing, the program asks before downloading it
  from its official page (github.com/nefarius/ViGEmBus) and installing it. Nothing works without it.

How to use it
1. Unzip the whole folder. Keep "WUP Stream PC.exe" and "wup_motor.exe" together.
2. On the GamePad, open Stream (- button in the Homebrew Menu), or the WUP Stream app if you have it.
3. Open "WUP Stream PC.exe" and choose a language. If Windows asks about the network, allow private networks only.
   The program is not signed, so Windows may warn that it does not know it.
4. When it says "GamePad found", choose the use and the controller, and press Connect.
   It is found automatically. If it ever is not, press "Enter the IP": it is on the GamePad, in
   Settings > Network > Wi-Fi, when you open your network.
5. To finish, press Disconnect or close the window.

Use
- Screen and controller: the GamePad shows the main monitor, with the PC's sound. The touch screen is the mouse.
- Controller only: the GamePad shows the controller's logo. A touch hides it; another one shows it again.

Controller
- Xbox 360, Xbox layout: by position. The GamePad's bottom button (B) is A.
- Xbox 360, Nintendo layout: by letter. The GamePad's A button is A.
- PS4: B is Cross, A is Circle, Y is Square, X is Triangle, TV is the touchpad and HOME is PS. With gyroscope:
  leave the GamePad still for a couple of seconds when it connects.
- In the Homebrew Menu's Stream, HOME opens the GamePad's own menu.

If something fails
- "WUP Stream PC.log", in this folder, has the details of the last connections.
- If a game does not respond, unplug other controllers: it may be using another one as player 1.

Free software, GPL-3.0-or-later. Source code: github.com/ImperioYoshi363/WUP-Stream-PC
Based on libwupstream by ravensclawx; contains x264 and ViGEmClient. See THIRD_PARTY_NOTICES.md.
