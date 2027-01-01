"""Verifica los FLAC contra los WAV maestros. Con --wav, restaura copias locales."""
import argparse
import hashlib
import io
from pathlib import Path
import shutil
import subprocess
import wave

ROOT = Path(__file__).resolve().parents[1]
AUDIO = ROOT / "audio"
MASTERS = ROOT / "evidence" / "WAV-SHA256.txt"


def decode(path):
    # El bloque STREAMINFO de FLAC contiene tasa, canales, profundidad y muestras.
    with path.open("rb") as stream:
        info = stream.read(42)
    if info[:4] != b"fLaC" or info[4] & 127 or len(info) != 42:
        raise ValueError(f"{path.name} carece de STREAMINFO")
    fields = int.from_bytes(info[18:26], "big")
    rate = fields >> 44
    channels = ((fields >> 41) & 7) + 1
    bits = ((fields >> 36) & 31) + 1
    frames = fields & ((1 << 36) - 1)
    if (rate, channels, bits) != (48000, 2, 24) or not frames:
        raise ValueError(f"Formato incorrecto en {path.name}")
    pcm = subprocess.run(
        ["ffmpeg", "-v", "error", "-xerror", "-nostdin", "-i", str(path),
         "-map", "0:a:0", "-c:a", "pcm_s24le", "-f", "s24le", "pipe:1"],
        check=True, stdout=subprocess.PIPE,
    ).stdout
    if len(pcm) != frames * 6:
        raise ValueError(f"Muestras incompletas en {path.name}")
    out = io.BytesIO()
    with wave.open(out, "wb") as w:
        w.setparams((channels, bits // 8, rate, frames, "NONE", "NONE"))
        w.writeframes(pcm)
    return out.getvalue(), frames


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--wav", type=Path, help="Carpeta de salida para los WAV")
    args = parser.parse_args()
    if not shutil.which("ffmpeg"):
        raise SystemExit("Instala FFmpeg y comprueba que ffmpeg esté en PATH.")
    refs = {}
    for line in MASTERS.read_text(encoding="utf-8").splitlines():
        sha, name = line.split("  ", 1)
        if name in refs or Path(name).name != name or not name.endswith(".wav"):
            raise ValueError("Nombre ambiguo en el manifiesto de audio")
        refs[name] = sha
    paths = sorted(AUDIO.glob("*.flac"))
    if not paths or {p.with_suffix(".wav").name for p in paths} != set(refs):
        raise SystemExit("El listado de pistas no coincide con los másteres.")
    if args.wav:
        args.wav.mkdir(parents=True, exist_ok=True)
    total = 0
    for p in paths:
        name = p.with_suffix(".wav").name
        data, frames = decode(p)
        if hashlib.sha256(data).hexdigest() != refs[name]:
            raise ValueError(f"No coincide el WAV reconstruido de {p.name}")
        if args.wav:
            target = args.wav / name
            if target.exists():
                if target.read_bytes() != data:
                    raise FileExistsError(f"El archivo existente es distinto. Se conserva {target}")
            else:
                with target.open("xb") as file:
                    file.write(data)
        total += frames
        print(f"PASS | {p.name} | {frames / 48000:g} s | {frames} frames | SHA-256 WAV")
    print(f"PASS | {len(paths)} archivos | {total / 48000:g} s | estéreo PCM 24 bits a 48000 Hz")


if __name__ == "__main__":
    main()
