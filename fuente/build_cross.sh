#!/usr/bin/env bash
# NovaDAW3 - compilacion cruzada a Windows .exe (MinGW-w64 + Qt 5.15.2).
#   pip install aqtinstall
#   python3 -m aqt install-qt windows desktop 5.15.2 win64_mingw81 --archives qtbase -O "$HOME/qt"
set -e
QTB="${QTB:-$HOME/qt/5.15.2/mingw81_64}"
CXX=x86_64-w64-mingw32-g++ ; CC=x86_64-w64-mingw32-gcc
CLAP_INC="third_party/clap-include"
VST3_INC="third_party/vst3-sdk"
RB_INC="third_party/rubberband"

# nucleo de audio en C
for f in nova_core nova_sampler nova_synth nova_fx nova_audio_win nova_midi_win; do
  $CC -std=c11 -O2 -w -c src/$f.c -o $f.o
done
# host CLAP
$CXX -std=c++17 -O2 -w -I"$CLAP_INC" -c src/nova_clap.cpp -o nova_clap.o
# host VST3 (+ base del SDK + IIDs de las interfaces Vst)
$CXX -std=c++17 -O2 -w -I"$VST3_INC" -c src/nova_vst3.cpp -o nova_vst3.o
$CXX -std=c++17 -O2 -w -I"$VST3_INC" -c src/nova_vst3_iids.cpp -o nova_vst3_iids.o
$CXX -std=c++17 -O2 -w -I"$VST3_INC" -c "$VST3_INC/pluginterfaces/base/funknown.cpp" -o vst3_funknown.o
$CXX -std=c++17 -O2 -w -I"$VST3_INC" -c "$VST3_INC/pluginterfaces/base/coreiids.cpp" -o vst3_coreiids.o
# warp (Rubber Band, single-file)
$CXX -std=c++17 -O2 -w -I"$RB_INC" -c "$RB_INC/single/RubberBandSingle.cpp" -o rbsingle.o
$CXX -std=c++17 -O2 -w -I"$RB_INC" -c src/nova_warp.cpp -o nova_warp.o
# host ASIO (driver nativo de la interfaz: Focusrite, ASIO4ALL, etc.)
$CXX -std=c++17 -O2 -w -c src/nova_asio.cpp -o nova_asio.o

# recursos (icono de ventana y de archivo)
x86_64-w64-mingw32-windres app.rc -O coff -o app_res.o || true
if command -v rcc >/dev/null 2>&1; then
  rcc resources.qrc -o qrc_res.cpp
  $CXX -std=c++17 -O2 -w -I"$QTB/include" -I"$QTB/include/QtCore" -I"$QTB/include/QtGui" -c qrc_res.cpp -o qrc_res.o
fi

# interfaz (C++/Qt)
$CXX -std=c++17 -O2 -w -DUNICODE -D_UNICODE -I"$CLAP_INC" -I"$VST3_INC" \
  -I"$CLAP_INC" -I"$VST3_INC" -I"$RB_INC" \
  -I"$QTB/include" -I"$QTB/include/QtCore" -I"$QTB/include/QtGui" -I"$QTB/include/QtWidgets" \
  -c src/main.cpp -o main.o

# runtime de C++ ESTATICA: evita depender de la version de libstdc++-6.dll
# (el compilador MinGW es GCC 13; sin esto, en Windows da "No se encuentra el
#  punto de entrada ... ios_base_library_init"). Qt sigue usando sus DLLs.
$CXX -static -static-libgcc -static-libstdc++ \
  main.o nova_core.o nova_sampler.o nova_synth.o nova_fx.o nova_audio_win.o nova_midi_win.o nova_clap.o \
  nova_vst3.o nova_vst3_iids.o vst3_funknown.o vst3_coreiids.o nova_warp.o rbsingle.o nova_asio.o \
  $( [ -f qrc_res.o ] && echo qrc_res.o ) $( [ -f app_res.o ] && echo app_res.o ) \
  -L"$QTB/lib" -lQt5Widgets -lQt5Gui -lQt5Core -lwinmm -lole32 -loleaut32 -ladvapi32 -lgdi32 -luser32 -mwindows -o NovaDAW3.exe
echo "Generado: NovaDAW3.exe"
