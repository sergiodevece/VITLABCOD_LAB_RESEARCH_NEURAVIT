"""Load a built VST3 in Pedalboard and verify its audio. Optional stereo 24-bit example."""
import argparse
import math
from pathlib import Path
import wave
import numpy as np
from pedalboard import load_plugin

def check(ok, text):
    if not ok:
        raise RuntimeError(text)
    print("PASS", text)

def pcm24(path, a):
    with wave.open(str(path), "wb") as w:
        w.setparams((2, 3, 48000, 0, "NONE", "NONE"))
        v = (a.T.copy() * 8388607).round().astype("<i4")
        w.writeframes(v.view("u1").reshape(-1,4)[:, :3].tobytes())

def rms(a):
    return float(np.mean(a.astype("float64")**2)**.5)

def configure(p):
    # Direct normalized values avoid rounding in host text parsers.
    def dial(k, value, low, high, mid=None):
        skew = 1 if mid is None else math.log(.5)/math.log((mid-low)/(high-low))
        p.parameters[k].raw_value = ((value-low)/(high-low)) ** skew
        assert abs(float(getattr(p,k))-value)<.0001, (k,getattr(p,k),value)
    p.onda = 'Cuerda'
    dial("brillo_hz",1750,120,16000,math.sqrt(120*16000))
    dial("doble_ct",6.5,0,15)
    dial("ataque_s",.82,.005,2,.1)
    dial("release_s",3.8,.04,5,math.sqrt(.2))
    dial("velocidad_am_hz",.29,0,60)
    dial("profundidad",19,0,90)
    p.espacio = 100
    p.volumen = 30
    p.pan_arp = '1/2'
    p.bloom = True

def test(path, output=None):
    p = load_plugin(str(path.resolve()))
    check(p.is_instrument and p.name=="NEURAVIT" and p.manufacturer_name=="VITLABCOD", "VST3 instrument and vendor")
    check(len(p.parameters["program"].valid_values)==14, "14 program names")
    check(p.reported_latency_samples==0, "zero reported latency")
    p.onda="Seno"
    p.espacio=0
    for sr, size in [(44100,64),(48000,256),(96000,1024)]:
        audio=p([([144,69,105],.25),([128,69,0],1.75)],duration=2,sample_rate=sr,buffer_size=size)
        assert audio.shape==(2,2*sr) and np.isfinite(audio).all()
        assert np.all(audio[:,:sr//4-1]==0)
        freq=np.argmax(np.abs(np.fft.rfft(audio[0,sr//2:sr//2+sr])))
        check(freq==432, f"MIDI A4 432 Hz, {sr} Hz, block {size}")
    configure(p)
    memory=p.raw_state
    p.espacio=0
    p.bloom=False
    p.raw_state=memory
    check(p.espacio==100 and p.bloom and p.onda=='Cuerda', "state recall")
    first=p([([144,60,109],0.),([128,60,0],2.)],duration=35,sample_rate=48000,buffer_size=256)
    p.bloom=False
    tail=p([],duration=25,sample_rate=48000,buffer_size=256,reset=False)
    take=np.concatenate((first,tail),axis=1)
    check(take.shape==(2,2880000) and np.isfinite(take).all() and np.abs(take).max()<=.981, "60 s stereo, finite, peak below ceiling")
    check(rms(first[:,-96000:])>.001 and rms(first[0]-first[1])>.0001, "stereo BLOOM after key release")
    check(rms(tail[:,:48000])>.0001 and rms(tail[:,-48000:])<rms(tail[:,:48000])*.1, "STOP preserves a fading tail")
    print("Peak %.2f dBFS" % (20*math.log10(np.max(np.abs(take)))))
    for start,end in ((0,2),(2,35),(35,40),(55,60)):
        print("%02d-%02d s RMS L/R" % (start,end),*(round(20*math.log10(max(1.e-15,rms(ch[start*48000:end*48000]))),2) for ch in take))
    if output:
        pcm24(output,take)

if __name__=="__main__":
    cli=argparse.ArgumentParser()
    cli.add_argument("vst3", type=Path)
    cli.add_argument("--wav", type=Path)
    args=cli.parse_args()
    test(args.vst3,args.wav)
