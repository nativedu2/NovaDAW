#!/usr/bin/env bash
# Prueba rapida de compilacion nativa en Linux (para verificar el codigo).
# Requiere Qt5 de desarrollo: sudo apt install qtbase5-dev
set -e
g++ -std=c++17 -O2 -fPIC src/main.cpp \
  $(pkg-config --cflags --libs Qt5Widgets Qt5Gui Qt5Core) \
  -o NovaDAW3
echo "Generado binario Linux de prueba: ./NovaDAW3"
