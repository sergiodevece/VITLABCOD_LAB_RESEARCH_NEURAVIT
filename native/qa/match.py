"""Combine the frozen web take and Take.cpp using one fixed gain per take."""
import hashlib
from pathlib import Path
import numpy as np
import subprocess
import sys
import wave
web, raw, target = map(Path, sys.argv[1:])
assert not target.exists()
pcm=subprocess.check_output(['ffmpeg','-v','error','-i',str(web),'-f','f32le','-'])
a=np.frombuffer(pcm,'<f4').astype(float).reshape(-1,2)
b=np.fromfile(raw,'<f4').astype(float).reshape(-1,2)
assert a.shape==b.shape==(60*48000,2)
rms=lambda v: np.sqrt(np.mean(v**2))
db=lambda v: 20*np.log10(v)
window=slice(2*48000,35*48000)
ab=np.stack([s/rms(s[window]) for s in (a,b)])
ab*=.69/np.max(np.abs(ab))
for name,s in zip(("Web","Native"),ab):
    print(name, "peak %.2f dBFS, sustained RMS %.2f dBFS" % (db(np.max(np.abs(s))),db(rms(s[window]))))
with wave.open(str(target),"wb") as w:
    w.setparams((2,3,48000,0,"NONE","NONE"))
    v=(ab*8388607).round().astype("<i4")
    w.writeframes(v.view("u1").reshape(-1,4)[:,:3].tobytes())
print(hashlib.sha256(target.read_bytes()).hexdigest())
