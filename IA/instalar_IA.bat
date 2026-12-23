@echo off
REM ============================================================
REM  Instalador del backend de IA de NovaDAW3
REM  - Separacion de stems (Demucs)
REM  - Audio a MIDI polifonico (basic-pitch de Spotify)
REM  Requiere: Python 3.9-3.11 instalado (https://www.python.org)
REM ============================================================
setlocal
cd /d "%~dp0"

where python >nul 2>nul
if errorlevel 1 (
  echo [ERROR] No se encuentra Python. Instala Python 3.10 desde python.org
  echo         y marca "Add Python to PATH" durante la instalacion.
  pause
  exit /b 1
)

echo === 1/4  Creando entorno virtual (venv_ia) ===
python -m venv venv_ia
call venv_ia\Scripts\activate.bat

echo === 2/4  Actualizando pip ===
python -m pip install --upgrade pip

echo === 3/4  Instalando PyTorch ===
echo     Si tienes GPU NVIDIA (RTX) se usa CUDA 12.1; si no, la version CPU.
nvidia-smi >nul 2>nul
if errorlevel 1 (
  echo     -^> Sin GPU NVIDIA detectada: instalando PyTorch CPU
  pip install torch torchaudio
) else (
  echo     -^> GPU NVIDIA detectada: instalando PyTorch CUDA 12.1
  pip install torch torchaudio --index-url https://download.pytorch.org/whl/cu121
)

echo === 4/4  Instalando Demucs y basic-pitch ===
pip install -r requirements.txt

echo.
echo ============================================================
echo  LISTO. Ejemplos de uso (desde esta carpeta):
echo.
echo   Separar stems:
echo     venv_ia\Scripts\python separar_stems.py "C:\ruta\cancion.wav"
echo.
echo   Audio a MIDI:
echo     venv_ia\Scripts\python transcribir_a_midi.py "C:\ruta\audio.wav"
echo.
echo  (La primera vez, cada herramienta descarga su modelo automaticamente.)
echo ============================================================
pause
