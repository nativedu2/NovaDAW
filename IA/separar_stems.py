#!/usr/bin/env python3
# Separacion de stems con Demucs (htdemucs): drums / bass / vocals / other.
import sys, os, subprocess
def main():
    if len(sys.argv) < 2:
        print("Uso: python separar_stems.py <archivo_audio> [carpeta_salida]")
        sys.exit(1)
    audio = sys.argv[1]
    if not os.path.isfile(audio):
        print("No existe el archivo:", audio); sys.exit(1)
    out = sys.argv[2] if len(sys.argv) > 2 else os.path.join(os.path.dirname(os.path.abspath(audio)), "stems")
    os.makedirs(out, exist_ok=True)
    print("Separando stems de:", audio)
    print("Salida en:", out)
    # -n htdemucs: modelo por defecto; --mp3 opcional. Usa GPU si torch ve CUDA.
    r = subprocess.run([sys.executable, "-m", "demucs", "-o", out, audio])
    sys.exit(r.returncode)
if __name__ == "__main__":
    main()
