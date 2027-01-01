"""Pruebas locales de NEURAVIT. Solo se simulan las entradas y los votos.

    python -m pip install playwright
    python -m playwright install chromium webkit
    python tests/browser.py --browser both

Opcionalmente, CHROMIUM_EXECUTABLE y WEBKIT_EXECUTABLE pueden apuntar
a binarios compatibles con Playwright. No se necesita un controlador MIDI.
"""
import argparse
import hashlib
import math
import os
import platform
import time
from importlib.metadata import version
from pathlib import Path

from playwright.sync_api import sync_playwright


HTML = Path(__file__).resolve().parents[1] / "NEURAVIT-Polar-UI01.html"
PADS = [174, 285, 396, 417, 528, 639, 741, 852, 963]


def notes(page):
    return page.evaluate("gen.layers.map(l => l.notes.map(v => v.n ?? v.f))")


def keyboard(page):
    assert page.locator("#preset option").count() == 14
    assert page.locator("#shape option").count() == 5
    assert page.locator(".pot input").count() == 8
    page.keyboard.down("h")
    page.wait_for_function("ac.state === 'running'")
    page.evaluate("""() => {
        const v = [...voices.values()][0];
        window.saved = {fx, v, osc: v.os[0], start: v.start};
    }""")
    page.click("#plus")
    assert page.evaluate("""() => {
        const v = [...voices.values()][0];
        return oct === 1 && v === saved.v && v.os[0] === saved.osc &&
               v.start === saved.start && v.f === 432 && fx === saved.fx;
    }""")
    page.keyboard.down("d")
    assert page.evaluate("[...voices.values()].map(v => v.n)") == [69, 76]
    page.keyboard.up("h")
    page.keyboard.up("d")
    page.click("#minus")
    assert page.evaluate("oct === 0 && !voices.size && !gen.layers.length")
    page.click("#hold")
    for key in "awsedftgyh":
        page.keyboard.press(key)
    assert page.evaluate("hold && voices.size === 8")
    page.keyboard.press("Escape")
    assert page.evaluate("!hold && !voices.size && !down.size")
    return "14 programas, 5 ondas, 8 potes, octava sin reinicio, Hold y Esc"


def abx(page):
    page.keyboard.press("a")
    page.click("#blind")
    assert page.evaluate("$('abx').open && pairs.length === 6")
    buffers = page.evaluate("""pairs.flatMap(pair => pair.slice(2).map(s => {
        const b = makeTest(ac, s), a = b.getChannelData(0);
        return [Math.sqrt(a.reduce((sum, n) => sum + n*n, 0) / a.length), b.duration];
    }))""")
    assert len(buffers) == 12
    assert all(abs(rms - .105) < 1e-6 and sec == 3 for rms, sec in buffers)
    for i in range(3):
        assert page.locator("#prefer button").first.is_disabled()
        page.locator(".listen button").nth(i).click()
        page.wait_for_function("i => heard.has(i)", arg=i)
    page.click("#abort")
    assert page.evaluate("testSrc === null")
    page.locator("#prefer button").last.click()
    # Respuesta sintética con la clave interna. Solo comprueba el registro.
    answer = page.evaluate("lookup[2] === lookup[0] ? 0 : 1")
    page.locator("#identify button").nth(answer).click()
    assert page.evaluate("rows.length === 1 && rows[0][6] === 1 && rows[0][7] === 2")
    return "6 pares, 12 señales de 3 s a RMS 0,105 y 1 respuesta simulada"


def touch(page):
    page.select_option("#preset", "4")
    page.tap("#bloom")
    for hz in PADS:
        page.tap(f"#pad{hz}")
    assert notes(page) == [[n] for n in PADS]
    assert page.evaluate("gen.layers.every(l => l.reply.pivot === 528)")
    page.tap("#hold")
    page.tap("#pad396")
    page.tap("#pad528")
    assert len(notes(page)) == 9
    page.tap("#hold")
    assert notes(page)[-1] == [396, 528]
    assert page.evaluate("!gen.running.reply.pivot")
    page.tap("#undoChord")
    assert notes(page)[-1] == [963]
    page.tap("#reseed")
    page.tap("#pad528")
    assert notes(page) == [[528]]
    assert page.evaluate("document.documentElement.scrollWidth <= innerWidth + 1")
    page.tap("#panic")
    return "320 px, 9 pads, Hold, deshacer y sustituir"


def midi(page):
    # Se usa el manejador MIDI del instrumento sin pedir acceso a hardware.
    page.evaluate("""() => {
        const device = {id: 'sim', name: 'Virtual'};
        Object.defineProperty(navigator, 'requestMIDIAccess', {
            value: async () => ({inputs: new Map([[device.id, device]])})
        });
        window.send = (data, timeStamp = performance.now()) =>
            device.onmidimessage({data: new Uint8Array(data), timeStamp});
        window.ready = () => typeof device.onmidimessage === 'function';
    }""")
    page.click("#midi")
    page.wait_for_function("ready()")
    page.click("#bloom")
    history = []
    for i in range(36):
        n = 35 + i
        keys = ([n], [n, n + 7], [n, n + 3, n + 7])[i % 3]
        page.evaluate("""keys => {
            keys.forEach(n => send([144, n, 96]));
            keys.slice(1).forEach(n => send([128, n, 0]));
        }""", keys)
        assert notes(page) == history, "Captura antes de soltar la última nota"
        page.evaluate("n => send([144, n, 0])", n)
        history = (history + [keys])[-16:]
        assert notes(page) == history
    assert page.evaluate("gen.layers.map(l => l.number)") == list(range(21, 37))
    page.evaluate("""() => {
        const t = performance.now();
        send([250], t);
        for (let i = 0; i < 49; i++) send([248], t + 500 * i / 24);
    }""")
    assert page.evaluate("sync.bpm === 120")
    page.evaluate("send([176, 123, 0])")
    assert notes(page) == history
    page.evaluate("send([176, 120, 0])")
    assert page.evaluate("!gen.enabled && !gen.layers.length && !voices.size")
    return "MIDI simulado, 36 capturas, capas 21–36, reloj a 120 BPM y CC 123/120"


def bloom(page):
    page.select_option("#preset", "4")
    page.locator("#p6").fill("100")
    page.click("#bloom")
    page.click("#pad528")
    assert page.locator("#blind").is_disabled()
    for key in "adg":
        page.keyboard.down(key)
    for key in "gd":
        page.keyboard.up(key)
    assert notes(page) == [[528]]
    page.keyboard.up("a")
    assert notes(page) == [[528], [60, 64, 67]]
    assert page.evaluate("gen.layers[0].reply.steps") == PADS
    assert page.evaluate("gen.running.reply.steps") == [4, 7, 11, 12]
    page.evaluate("""() => {
        window.firstSession = gen.session;
        const probe = ac.createAnalyser();
        probe.fftSize = 4096;
        main.connect(probe);
        const a = new Float32Array(probe.fftSize);
        window.rms = () => {
            probe.getFloatTimeDomainData(a);
            return Math.sqrt(a.reduce((s, x) => s + x*x, 0) / a.length);
        };
    }""")
    page.locator("#genPan").fill("5")
    page.locator("#genCut").fill("715")
    assert page.evaluate("gen.pan === 5 && gen.cut < 4000 && pars[6] === 100")
    page.locator("#genCut").fill("1000")
    page.wait_for_function("gen.layers.every(l => l.lastStep !== undefined)")
    assert page.evaluate("gen.layers.every(l => l.reply.steps.includes(l.lastStep))")
    assert page.evaluate("$('replyStep').textContent === '+' + gen.running.lastStep")
    kind = page.evaluate("gen.session.replies.source.constructor.name")
    page.click("#undoChord")
    assert page.evaluate("$('replyStep').textContent === gen.running.lastStep + ' Hz'")
    assert page.evaluate("rms() > 1e-5")
    page.click("#stopBloom")
    stop = page.evaluate("ac.currentTime")
    page.wait_for_function("t => ac.currentTime >= t + .55", arg=stop)
    tail = page.evaluate("rms()")
    assert math.isfinite(tail) and tail > 1e-7
    page.click("#bloom")
    page.keyboard.press("s")
    assert page.evaluate("gen.session !== firstSession && gen.tails.has(firstSession)")
    page.click("#panic")
    page.wait_for_function("!gen.tails.size && rms() < 1e-7")
    assert page.evaluate("!gen.session && !gen.enabled && !voices.size")
    return f"Solfeggio y acorde a 1/1, {kind}, PAN, filtro, cola tras STOP, rearme y PANIC"


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--browser", choices=("chromium", "webkit", "both"), default="both")
    selected = parser.parse_args().browser
    if not __debug__:
        raise SystemExit("Ejecuta Python sin -O para habilitar las aserciones.")
    print("NEURAVIT Polar 01.7 | SHA-256", hashlib.sha256(HTML.read_bytes()).hexdigest())
    print("Python", platform.python_version(), "| Playwright", version("playwright"))
    tests = [keyboard, abx, touch, midi, bloom]
    engines = ["chromium", "webkit"] if selected == "both" else [selected]
    with sync_playwright() as pw:
        for engine in engines:
            binary = os.environ.get(engine.upper() + "_EXECUTABLE")
            browser = getattr(pw, engine).launch(executable_path=binary)
            print(engine, browser.version)
            for test in tests:
                start = time.monotonic()
                mobile = test == touch
                page = browser.new_page(
                    viewport={"width": 320 if mobile else 1280, "height": 800},
                    is_mobile=mobile, has_touch=mobile,
                )
                errors = []
                # El modo offline de WebKit bloquea también el acceso local.
                page.route("http://**/*", lambda route: route.abort())
                page.route("https://**/*", lambda route: route.abort())
                page.on("pageerror", lambda exc: errors.append(str(exc)))
                page.on("request", lambda r: errors.append("HTTP") if r.url.startswith(("http:", "https:")) else None)
                try:
                    page.goto(HTML.as_uri())
                    page.evaluate("document.fonts.ready")
                    summary = test(page)
                    assert not errors, errors
                    print(f"PASS {test.__name__} ({time.monotonic() - start:.2f} s) | {summary}")
                finally:
                    page.close()
            browser.close()
    print(f"PASS {len(engines)*len(tests)} casos, sin red ni hardware MIDI.")


if __name__ == "__main__":
    main()
