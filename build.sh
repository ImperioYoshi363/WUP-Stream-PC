#!/bin/sh
# Builds everything from its sources -> build/WUP Stream PC/ (Windows, in an MSYS2 UCRT64 shell).
# Needs: pacman -S git make nasm mingw-w64-ucrt-x86_64-gcc, and the .NET Framework 4.8 that Windows brings.
# x264 is fetched from VideoLAN at the pinned commit; X264_GIT=folder takes it from a local clone instead.
set -e
cd "$(dirname "$0")"
export PATH=/ucrt64/bin:$PATH
O=build/obj; X=build/x264; D="${DESTINO:-build/WUP Stream PC}"      # (tests: DESTINO=folder EXTRA=/define:PRUEBA)
mkdir -p $O "$D"
if [ ! -f $X/libx264.a ]; then
  if [ ! -d $X/.git ]; then
    git init -q $X
    git -C $X config core.autocrlf false
    git -C $X fetch -q --depth 1 "${X264_GIT:-https://code.videolan.org/videolan/x264.git}" b35605ace3ddf7c1a5d67a2eb553f034aef41d55
    git -C $X checkout -q FETCH_HEAD
    git -C $X apply "$PWD/lib/x264-drh-mode.patch"
  fi
  (cd $X && CC=gcc ./configure --host=x86_64-w64-mingw32 --enable-static --disable-cli --disable-opencl --bit-depth=8 >/dev/null && make -j${JOBS:-4} libx264.a >/dev/null 2>&1)
fi
C="-O2 -Wall -Ilib -Iapp -isystem third_party/ViGEmClient/include"
gcc $C -I$X -c lib/wupstream_ll.c -o $O/wupstream.o
gcc $C -Wextra -c app/motor.c -o $O/motor.o
for f in mandos wup_x360_bridge wup_ll_dxgi_area; do g++ $C -c app/$f.cpp -o $O/$f.o; done
g++ -O2 -w -Ithird_party/ViGEmClient/include -c third_party/ViGEmClient/src/ViGEmClient.cpp -o $O/vigem.o
windres -Iapp app/icono.rc $O/icono.o
g++ -static -s $O/motor.o $O/mandos.o $O/wup_x360_bridge.o $O/wup_ll_dxgi_area.o $O/icono.o $O/wupstream.o $X/libx264.a $O/vigem.o -o "$D/wup_motor.exe" \
    -ld3d11 -ldxgi -ldxguid -ld3dcompiler -lgdi32 -luser32 -lws2_32 -lwinmm -lsetupapi -lole32 -lpthread
F=C:/Windows/Microsoft.NET/Framework64/v4.0.30319
MSYS2_ARG_CONV_EXCL='*' "$F/csc.exe" /nologo /utf8output /codepage:65001 /optimize+ /target:winexe /platform:x64 "/out:$D/WUP Stream PC.exe" \
    /win32icon:app/wup_stream.ico /win32manifest:app/app.manifest /resource:app/ventana.xaml,ventana.xaml /resource:app/wup_stream.ico,icono.ico \
    /r:$F/WPF/PresentationFramework.dll /r:$F/WPF/PresentationCore.dll /r:$F/WPF/WindowsBase.dll /r:$F/System.Xaml.dll \
    'app\App.cs' 'app\Dibujos.cs' 'app\Instalador.cs' 'app\Textos.cs' $EXTRA
for f in README.txt LEEME.txt; do sed "s/\r*$/\r/" app/$f > "$D/$f"; done
cp LICENSE "$D/LICENSE.txt"; cp THIRD_PARTY_NOTICES.md "$D/"; mkdir -p "$D/licenses"; cp licenses/* "$D/licenses/"
ls -la "$D"
