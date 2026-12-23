#!/usr/bin/env python3
# Audio -> MIDI polifonico con basic-pitch (Spotify). Genera un .mid junto al audio.
import sys, os
def main():
    if len(sys.argv) < 2:
        print("Uso: python transcribir_a_midi.py <archivo_audio> [carpeta_salida]")
        sys.exit(1)
    audio = sys.argv[1]
    if not os.path.isfile(audio):
        print("No existe el archivo:", audio); sys.exit(1)
    out = sys.argv[2] if len(sys.argv) > 2 else (os.path.dirname(os.path.abspath(audio)) or ".")
    os.makedirs(out, exist_ok=True)
    from basic_pitch.inference import predict_and_save
    from basic_pitch import ICASSP_2022_MODEL_PATH
    print("Transcribiendo a MIDI:", audio)
    predict_and_save([audio], out, save_midi=True, sonify_midi=False,
                     save_model_outputs=False, save_notes=False,
                     model_or_model_path=ICASSP_2022_MODEL_PATH)
    print("MIDI generado en:", out)
if __name__ == "__main__":
    main()
