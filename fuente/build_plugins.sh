#!/bin/bash
# Reconstruye los 10 plugins VST3 originales de NovaDAW (Windows, cross-compile
# con mingw) y, si está NSIS, el instalador unificado. Ejecutar desde la raíz
# del proyecto (donde está la carpeta src/ y third_party/).
set -e
VST3="third_party/vst3-sdk"
CXX="x86_64-w64-mingw32-g++ -std=c++17 -O2 -w -DUNICODE -D_UNICODE -I$VST3 -Isrc"
LINK="x86_64-w64-mingw32-g++ -shared -static-libgcc -static-libstdc++"
OBJ=build_plug; OUT=VST3
mkdir -p "$OBJ"; rm -rf "$OUT"

# --- objetos compartidos (una vez) ---
$CXX -c "$VST3/pluginterfaces/base/funknown.cpp" -o "$OBJ/funknown.o"
$CXX -c "$VST3/pluginterfaces/base/coreiids.cpp" -o "$OBJ/coreiids.o"
$CXX -c src/nova_plug_iids.cpp  -o "$OBJ/iids.o"
$CXX -c src/nova_vst3plug.cpp   -o "$OBJ/frame.o"

# --- un .vst3 por plugin ---
# mapa fichero -> Nombre
names="comp:NovaComp eq:NovaEQ verb:NovaVerb delay:NovaDelay drive:NovaDrive \
gate:NovaGate limiter:NovaLimiter deesser:NovaDeEsser chorus:NovaChorus flanger:NovaFlanger"
for pair in $names; do
  P="${pair%%:*}"; N="${pair##*:}"
  $CXX -c "src/plugins/nova_$P.cpp" -o "$OBJ/$P.o"
  D="$OUT/$N.vst3/Contents/x86_64-win"; mkdir -p "$D"
  $LINK "$OBJ/$P.o" "$OBJ/frame.o" "$OBJ/iids.o" "$OBJ/funknown.o" "$OBJ/coreiids.o" \
        -lole32 -loleaut32 -o "$D/$N.vst3"
  echo "  construido $N.vst3"
done
echo "Plugins en: $OUT/"

# --- instalador unificado (opcional, requiere makensis / NSIS) ---
if command -v makensis >/dev/null 2>&1 && [ -f installer.nsi ]; then
  makensis installer.nsi && echo "Instalador: NovaDAW3-Instalador.exe"
else
  echo "(NSIS no encontrado: omito el instalador. Instala 'nsis' para generarlo.)"
fi
