"""Prueba de audio del HTML congelado. Genera un WAV nuevo con una sola pulsación.

    python tests/una_nota.py "toma.wav"

Cada ejecución inicia una interpretación distinta. No se sobrescriben tomas.
"""
import argparse
import base64
import hashlib
import math
import os
import wave
from pathlib import Path

from playwright.sync_api import sync_playwright


ROOT = Path(__file__).resolve().parents[1]
HTML = ROOT / "NEURAVIT-Polar-UI01.html"
RATE = 48000
SECONDS = 60
RENDER = """
async ([rate, seconds]) => {
  const ctx = new OfflineAudioContext(2, rate * seconds, rate);
  const resume = ctx.resume.bind(ctx);
  // El navegador controla el avance de los eventos en el reloj de audio.
  window.AudioContext = class { constructor() { return ctx } };
  ctx.resume = () => Promise.resolve();
  loadPreset(10);
  change(6, 100);
  $('bloom').click();
  play('solo', 60);
  await Promise.all([ac.polarReady, ac.replyReady]);
  const events = [], replies = [];
  function at(t, fn) {
    events.push(ctx.suspend(t).then(async () => {
      try {
        await new Promise(resolve => setTimeout(resolve, 5));
        fn();
        await new Promise(resolve => setTimeout(resolve, 5));
      } finally { await resume() }
    }))
  }
  at(2, () => off('solo'));
  for (let i=1; i<=9; i++) {
    at(2 + 240 / 72 * i + .18, () => replies.push(gen.running.lastStep))
  }
  at(35, () => $('stopBloom').click());
  const audio = await ctx.startRendering();
  await Promise.all(events);
  const L=audio.getChannelData(0), R=audio.getChannelData(1);
  let peak=0;
  const levels=[];
  for (let i=0; i<L.length; i+=rate) {
    let v=0;
    for (let j=i; j<i+rate; j++) {
      v+=L[j]*L[j]+R[j]*R[j];
      peak=Math.max(peak,Math.abs(L[j]),Math.abs(R[j]));
    }
    levels.push(Math.sqrt(v/(2*rate)));
  }
  if (!(peak>0 && peak<1)) throw Error('Pico fuera de rango');
  // Un único ajuste de nivel para ambos canales y toda la toma.
  const pcm=new Uint8Array(L.length*6);
  const gain=.69*8388608/peak;
  let p=0;
  for (let j=0; j<L.length; j++) {
    for (const sample of [L[j],R[j]]) {
      const v=Math.round(gain*sample);
      pcm[p++]=v;pcm[p++]=v>>8;pcm[p++]=v>>16;
    }
  }
  window.take=pcm;
  return {replies,levels,peak};
}
"""
PACK = """i => {
  const b=window.take.subarray(i,i+1048576);
  let s='';
  for(let j=0;j<b.length;j+=32768)s+=String.fromCharCode(...b.subarray(j,j+32768));
  return btoa(s)
}"""


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("wav", type=Path)
    target = parser.parse_args().wav
    if target.exists():
        raise SystemExit("Elige otro nombre para el WAV.")
    if not __debug__:
        raise SystemExit("Ejecuta Python sin -O.")
    print("NEURAVIT Polar 01.7 | Una nota | SHA-256", hashlib.sha256(HTML.read_bytes()).hexdigest())
    with sync_playwright() as pw:
        browser = pw.chromium.launch(executable_path=os.environ.get("CHROMIUM_EXECUTABLE"))
        print("Chromium", browser.version)
        page = browser.new_page()
        page.goto(HTML.as_uri())
        data = page.evaluate(RENDER, [RATE, SECONDS])
        assert sorted(data["replies"]) == [174,285,396,417,528,639,741,852,963]
        levels = data["levels"]
        assert all(map(math.isfinite, levels))
        assert min(levels[1:35]) > 1e-5
        assert levels[35] > levels[45] > levels[59] and levels[-1] < 1e-5
        print("PASS | 9 respuestas | valores de referencia", *data["replies"])
        print("PASS | 35 s hasta STOP, 25 s de cola | pico previo %.3f dBFS" % (20*math.log10(data["peak"])))
        raw = b"".join(base64.b64decode(page.evaluate(PACK, offset))
                       for offset in range(0, SECONDS*RATE*6, 1048576))
        assert len(raw) == SECONDS*RATE*6
        browser.close()
    with target.open("xb") as file, wave.open(file, "wb") as w:
        w.setparams((2, 3, RATE, 0, "NONE", "NONE"))
        w.writeframes(raw)
    print("PASS | 60 s | 48 kHz | estéreo PCM 24 bits | SHA-256 WAV", hashlib.sha256(target.read_bytes()).hexdigest())


if __name__ == "__main__":
    main()
