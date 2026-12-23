# WUP Stream PC

Usa el **GamePad de Wii U** como pantalla y mando inalámbricos de tu PC con Windows, o solo como mando.
[Read me in English](README.md)

![La ventana de WUP Stream PC](docs/ventana.png)

- **Pantalla y mando**: tu monitor principal en el GamePad a 60 imágenes por segundo, con el sonido de la PC. La pantalla
  táctil es el ratón.
- **Solo mando**: el GamePad muestra el logo del mando. Toca la pantalla para ocultarlo o mostrarlo.
- Tus juegos ven un mando de **Xbox 360** (botones como en Xbox o como en Nintendo) o uno de **PS4** con **giroscopio**.
- Encuentra el GamePad solo. Si tu red no lo permite, también puedes escribir su IP (en el GamePad: Settings > Network > Wi-Fi, abre
  tu red).
- En español, inglés, portugués y francés.

## Qué necesitas

- Windows 10 (1803) u 11 de 64 bits y una gráfica compatible con DirectX 11 (sirve la integrada).
- Un GamePad de Wii U con [wup-homebrew](https://github.com/ravensclawx/wup-homebrew), en la misma red que la PC. La Wii U
  puede estar apagada.
- [ViGEmBus](https://github.com/nefarius/ViGEmBus), el controlador que crea el mando virtual. Si falta, el programa te pide
  permiso, descarga el instalador oficial, comprueba su SHA-256 y lo abre. Su autor lo retiró en 2023; funciona en el
  Windows 11 actual.

## Cómo se usa

1. Descarga el zip de [Releases](https://github.com/ImperioYoshi363/WUP-Stream-PC/releases) y descomprime la carpeta completa.
2. En el GamePad, abre **Stream** (botón **−** del Homebrew Menu), o la app WUP Stream anterior si la tienes.
3. Abre `WUP Stream PC.exe`, elige el uso y el mando, y pulsa **Conectar**.

El programa no está firmado, así que Windows puede avisar de que no lo conoce. La primera vez, permítelo en redes privadas.

## Qué se ha probado

En una PC (Ryzen 5 5600X, RTX 3060, Windows 11) y un GamePad real:

- **Stream** del Homebrew Menu (wup-homebrew 2.10.1): pantalla y mando de PS4, 59.7 imágenes por segundo, con todos los
  botones y la pantalla táctil. Solo mando y el mando de Xbox 360 aún no se han probado ahí.
- La app WUP Stream anterior: los dos usos, Xbox 360 y PS4, a 59.9 imágenes por segundo.

Los portátiles con dos gráficas no se han probado. Si algo falla, `WUP Stream PC.log` guarda el detalle de cada conexión.

## Cómo compilarlo

En una consola MSYS2 UCRT64 (`pacman -S git make nasm mingw-w64-ucrt-x86_64-gcc`):

```
sh build.sh        # -> build/WUP Stream PC/
```

`app/` es la ventana (C#, WPF) y `wup_motor.exe`, el motor (captura, sonido y mando). `lib/` es libwupstream con un motor de
baja latencia. `tests/` tiene un GamePad simulado y las pruebas de los botones, los idiomas y ViGEmBus.

## Créditos y licencia

GPL-3.0 o posterior ([LICENSE](LICENSE)). Basado en **libwupstream** y **wup-homebrew**, de
[ravensclawx](https://github.com/ravensclawx/wup-homebrew), que hizo posible todo esto, con x264 (VideoLAN) y ViGEmClient
(Benjamin Höglinger-Stelzer). Más en [THIRD_PARTY_NOTICES.md](THIRD_PARTY_NOTICES.md).

No oficial: sin relación con Nintendo, Microsoft, Sony ni ravensclawx.
