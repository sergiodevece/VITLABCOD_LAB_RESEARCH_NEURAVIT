'use strict';
// Desde la raíz del repositorio, ejecutar node tests/dsp.cjs.
// Se comprueba el HTML congelado antes de cargar sus motores en memoria.
// Las pruebas del navegador cubren la interfaz y el grafo completo de Web Audio.
const fs = require('node:fs');
const path = require('node:path');
const assert = require('node:assert/strict');
const { createHash } = require('node:crypto');

const filename = 'NEURAVIT-Polar-UI01.html';
const bytes = fs.readFileSync(path.resolve(__dirname, '..', filename));
const digest = createHash('sha256').update(bytes).digest('hex');
assert.equal(digest, 'f4109ed6e34bd64278303642f91db425efe508b7c9df79f507ae72e3e2a2ed01',
  'El archivo no coincide con la versión congelada 01.7');
console.log('NEURAVIT Polar 01.7 | DSP | Node', process.version);
console.log(filename, 'SHA-256', digest);

const html = bytes.toString('utf8');
function section(first, after) {
  const start = html.indexOf(first);
  const end = html.indexOf(after, start + first.length);
  assert.ok(start !== -1 && end > start, 'No se encontró el bloque ' + first);
  return html.slice(start, end);
}
const source = [
  section('const sol=[', '\n'),
  section('class PolarArp {', 'const polarWorklet='),
  section('function chordPlan(', 'const replyWorklet='),
  section('const layerLimit=', 'const gen={')
].join('\n');

// Sustituimos únicamente el origen aleatorio del arpegio para que el ensayo sea repetible.
let seed = 127839;
const math = Object.create(Math);
math.random = () => ((seed = (Math.imul(seed, 1664525) + 1013904223) >>> 0) / 4294967296);
const { chordPlan, replyPlan, ChordReplies, PolarArp, arpBank, layerLimit } =
  Function('Math', '"use strict";\n' + source +
    '\nreturn {chordPlan, replyPlan, ChordReplies, PolarArp, arpBank, layerLimit};')(math);

const rates = [44100, 48000, 96000];
const tables = [{
  data: Float32Array.from({ length: 4097 }, (_, i) => Math.sin(Math.PI * i / 2048)),
  partials: 1
}];
const pitch = (n, tuning) => ({ n, f: tuning * 2 ** ((n - 69) / 12), level: 0.16, wave: 0 });
const numeric = (a, b) => a - b;
const near = (a, b, tol) => assert.ok(Math.abs(a - b) <= tol, a + ' frente a ' + b);

function harmony() {
  const patterns = [
    [[0, 4, 7],     [4, 7, 11, 12]],
    [[0, 3, 7],     [3, 7, 10, 12]],
    [[0, 4, 7, 11], [4, 7, 11, 12]],
    [[0, 3, 7, 10], [3, 7, 10, 12]],
    [[0, 4, 7, 10], [4, 7, 10, 12]],
    [[0, 3, 7, 11], [3, 7, 11, 12]]
  ];
  let count = 0;
  for (const [tones, steps] of patterns) {
    for (let root = 48; root < 60; root++) {
      for (let inv = 0; inv < tones.length; inv++) {
        const voicing = [...tones.slice(inv), ...tones.slice(0, inv).map(v => v + 12)]
          .map(v => v + root);
        const variants = [voicing, [...voicing].reverse(), [...voicing, ...voicing.map(n => n + 12)]];
        for (const n of voicing) variants.push([...voicing, n + 12], [...voicing, n].sort(numeric));
        for (const tuning of [432, 440]) {
          for (const pitches of variants) {
            const notes = Object.freeze(pitches.map(n => Object.freeze(pitch(n, tuning))));
            assert.equal(chordPlan(notes).root, root % 12);
            assert.deepEqual(replyPlan(notes), { steps });
            count++;
          }
        }
      }
    }
  }
  assert.equal(count, 5520);
  assert.deepEqual(replyPlan([{ n: null, f: 396 }, { n: null, f: 528 }]), { steps: [12] });
  console.log('PASS | Acordes |', count, 'casos de tríadas y séptimas en 12 tonos, inversiones y duplicados');
}

function solfeggio() {
  const reference = [174, 285, 396, 417, 528, 639, 741, 852, 963];
  const sr = 48000;
  let count = 0;
  for (const f of [528, 264, 432]) {
    const notes = [{ n: f === 528 ? null : f === 264 ? 60 : 69, f, wave: 0, level: 0.16 }];
    const plan = replyPlan(notes);
    assert.deepEqual(plan, { pivot: 528, steps: reference });
    const engine = new ChordReplies(sr, () => {});
    engine.receive({ tables, chords: [{ id: 1, notes, ...plan, hz: 16000, seed: 1 }] });
    const voice = engine.current[0];
    for (let s = 1; s <= 1000; s++) {
      voice.seed = (s * 48347) >>> 0;
      voice.left = voice.prev = 0;
      let last = 528;
      for (let cycle = 0; cycle < 20; cycle++) {
        const bag = [];
        for (let j = 0; j < reference.length; j++) {
          engine.trigger(voice);
          assert.notEqual(voice.prev, last);
          last = voice.prev;
          bag.push(last);
          // La tabla recorre 4096 posiciones por periodo.
          near(voice.notes[0].step * sr / 4096, f * last / 528, 1e-8);
          count++;
        }
        assert.deepEqual(bag.sort(numeric), reference);
      }
    }
  }
  assert.equal(count, 540000);
  console.log('PASS | Solfeggio |', count, 'sorteos en 60000 ciclos de nueve proporciones a 528, 264 y 432 Hz');
}

function replies(sr) {
  assert.equal(layerLimit, 16);
  const make = id => {
    const notes = [52, 55, 60].map(n => pitch(n + id, 432));
    return { id, seed: 12345 * id, notes, ...replyPlan(notes), hz: 3000 };
  };
  const events = {};
  const frame = 128;
  let sample = 0;
  const engine = new ChordReplies(sr, (id, step) => {
    const unit = engine.current.find(c => c.id === id);
    const original = make(id).notes;
    assert.equal(unit.notes.length, original.length);
    unit.notes.forEach((v, k) => near(v.step * sr / 4096, original[k].f * 2 ** (step / 12), 1e-8));
    (events[id] ??= []).push([sample, step]);
  });
  const samples = new Float32Array(frame);
  function until(t) {
    const target = Math.round(t * sr);
    let peak = 0;
    while (sample < target) {
      const out = samples.subarray(0, Math.min(target - sample, frame));
      engine.render(out);
      for (const x of out) peak = Math.max(peak, Math.abs(x));
      sample += out.length;
    }
    assert.ok(Number.isFinite(peak));
    return peak;
  }

  engine.receive({ tempo: 72, tables, chords: [make(1)] });
  assert.equal(until(1), 0);
  engine.receive({ chords: [make(1), make(2)] });
  assert.equal(until(2), 0);
  engine.receive({ tempo: 120 });
  assert.ok(until(4) > 0);
  // A los 2 s, las capas llevan 2,4 y 1,2 pulsos. Cada una conserva su fase.
  for (const [id, t] of [[1, 2.8], [2, 3.4]]) {
    assert.equal(events[id].length, 1);
    near(events[id][0][0], t * sr, frame);
  }
  engine.receive({ tempo: 240 });
  until(12);
  for (const [id, t] of [[1, 4.4], [2, 4.7]]) {
    const log = events[id];
    assert.equal(log.length, 9);
    for (let i = 1; i < 9; i++) {
      near(log[i][0], (t + i - 1) * sr, frame);
      assert.notEqual(log[i][1], log[i - 1][1]);
    }
    for (const i of [0, 4]) {
      assert.deepEqual(log.slice(i, i + 4).map(e => e[1]).sort(numeric), [4, 7, 11, 12]);
    }
  }
  const bank = Array.from({ length: layerLimit }, (_, i) => make(i + 2));
  engine.receive({ chords: bank });
  until(15.1);
  assert.equal(events[1].length, 9);
  assert.equal(events[2].length, 12);
  for (let id = 3; id <= 17; id++) assert.equal(events[id].length, 3);
  engine.receive({ chords: bank.slice(0, -1) });
  until(16.2);
  assert.equal(events[17].length, 3);
  engine.receive({ chords: [make(18)], tempo: 30 });
  until(24.2);
  assert.equal(events[18], undefined);
  until(24.21);
  assert.equal(events[18].length, 1);
  const saved = JSON.stringify(events);
  engine.receive({ stop: true });
  assert.ok(until(24.5) > 0);
  assert.equal(until(33), 0);
  assert.equal(JSON.stringify(events), saved);
  assert.equal(engine.tails.length + engine.current.length, 0);
  console.log('PASS |', sr, 'Hz | Acorde completo a 1/1 | 72 → 120 → 240 → 30 BPM | 16 capas, retirada, sustitución y STOP');
}

function arp(sr) {
  const bank = arpBank([{ notes: [{ f: 440 }, { f: 220 }] }]);
  assert.deepEqual(bank, [110, 220, 440, 880]);
  const unit = new PolarArp(sr);
  unit.receive({ bank, pan: 0, tempo: 120, space: 100, cents: 3 });
  const draw = [];
  const left = new Float32Array(sr / 4);
  const right = left.slice();
  for (let i = 0; i < 8; i++) {
    unit.render(left, right);
    assert.equal(unit.step, i + 1);
    draw.push(unit.lastPitch);
  }
  for (const i of [0, 4]) assert.deepEqual(draw.slice(i, i + 4).sort(numeric), bank);
  for (let pan = 0; pan <= 5; pan++) {
    unit.receive({ pan, tempo: 120 });
    near(unit.targetSpeed * sr, 2 ** pan / 2, 1e-10);
  }
  unit.receive({ stop: true });
  unit.render(left, right);
  assert.equal(unit.step, 8);
  assert.ok(left.some(x => Math.abs(x) > 0.0001));
  assert.ok(right.some(x => Math.abs(x) > 0.0001));
  console.log('PASS |', sr, 'Hz | Arpegio a corcheas, cuatro octavas, seis velocidades de PAN y cola tras STOP');
}

function delay(sr, bpm) {
  const engine = new PolarArp(sr);
  engine.setClock(bpm, 1);
  // Excitación unitaria en el punto de lectura del canal izquierdo.
  // Se integra cada eco para medir la ganancia a pesar del filtro de cada vuelta.
  engine.mix = engine.mixGoal = 1;
  engine.memL[0] = 1;
  const n = Math.round(sr * 90 / bpm);
  assert.equal(engine.delaySamples, n);
  const left = new Float32Array(n);
  const right = left.slice();
  const integral = a => a.subarray(0, 1000).reduce((x, y) => x + y, 0);
  for (let i = 0; i < 20; i++) {
    engine.render(left, right);
    const [main, bleed] = i % 2 ? [right, left] : [left, right];
    near(integral(main) / 0.97, 0.59 ** i, 1e-6);
    near(integral(bleed) / 0.19, 0.59 ** i, 1e-6);
    assert.ok(main.subarray(0, 200).some(x => x > 0));
    assert.ok(main.subarray(1000).every(x => x === 0));
  }
  console.log('PASS |', sr, 'Hz |', bpm, 'BPM | 3/8 |', n, 'muestras | feedback 59 % | alternancia L/R');
}

harmony();
solfeggio();
for (const sr of rates) {
  replies(sr);
  arp(sr);
  for (const bpm of [30, 72, 120, 240]) delay(sr, bpm);
}
console.log('PASS | Ensayos de los motores DSP completados');
