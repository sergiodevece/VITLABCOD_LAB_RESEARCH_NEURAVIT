#!/usr/bin/env bash
# Linux, GCC and Ninja. Reuse the exact flags and archive of the plug-in under test.
set -euo pipefail
native=$(cd "$(dirname "$0")/.." && pwd)
build=$(cd "${1:?Indica el directorio de compilación de CMake}" && pwd)
cmake --build "$build" --target Neuravit
python3 - "$native" "$build" <<'PY'
from pathlib import Path
import json,shlex,subprocess,sys
native,build=map(Path,sys.argv[1:])
db=json.loads(subprocess.check_output(['ninja','-C',str(build),'-t','compdb']))
obj=next(x for x in db if x['file'].endswith('/Source/Editor.cpp') and 'Neuravit.dir/' in x['output'])
flags=shlex.split(obj['command'])
flags=flags[:flags.index('-MD')]
cmd=flags+['-I'+str(native/'Source'),str(native/'qa/Editor.cpp'),
    str(build/'Neuravit_artefacts/Release/libNEURAVIT_SharedCode.a'),'-lrt','-ldl','-lpthread']
cmd+=shlex.split(subprocess.check_output(['pkg-config','--libs','fontconfig','freetype2'],text=True))
subprocess.run(cmd+['-o','EditorChecks'],cwd=build,check=True)
subprocess.run([str(build/'EditorChecks')],cwd=build,check=True)
PY
