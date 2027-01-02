"""Exercise the bundle and the PE module independently on a Windows runner."""
import ctypes
from pathlib import Path
import tempfile
import shutil
import sys
import host

bundle = Path(sys.argv[1]).resolve()
binary = bundle / "Contents" / "x86_64-win" / "NEURAVIT.vst3"
print("Extension", binary, binary.stat().st_size)
dll = ctypes.WinDLL(str(binary))
for symbol in ["GetPluginFactory","InitDll","ExitDll"]:
    assert getattr(dll, symbol)
print("PASS Windows loader, factory, entry points")
with tempfile.TemporaryDirectory(ignore_cleanup_errors=True) as root:
    copy = Path(root) / 'NEURAVIT.vst3'
    shutil.copyfile(binary, copy)
    loaded=[]
    for path in [bundle, binary, copy]:
        try:
            print("Testing", path)
            host.test(path)
        except ImportError as exc:
            print(exc)
            continue
        loaded.append(path)
    if not loaded:
        raise RuntimeError("The VST3 module was not scanned by this host")
    print("Validated", [str(p) for p in loaded])
