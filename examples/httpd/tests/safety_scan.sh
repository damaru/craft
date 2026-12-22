#!/bin/sh
# Verify zero unsafe/cinclude/extern/raw-pointer use outside examples/httpd/ffi.
set -u
HERE=$(cd "$(dirname "$0")" && pwd)
ROOT=$(cd "$HERE/.." && pwd)
python3 - "$ROOT" <<'PY'
import os, re, sys
root = sys.argv[1]
bad = []
checked = []
pat = re.compile(r'\bunsafe\b|\bcinclude\b|extern\s+"C"|\braw_ptr\b|\bptr\s*\(|\bptr\s+const\b|\bnull\b|\bas\s+ptr\b')
def strip_comments(s):
    # remove /* ... */ and // ... comments (good enough for these sources)
    s = re.sub(r'/\*.*?\*/', '', s, flags=re.S)
    s = re.sub(r'//[^\n]*', '', s)
    return s
for dirpath, dirnames, filenames in os.walk(root):
    dirnames[:] = [d for d in dirnames if d not in ('build', 'ffi', 'tests', 'repros')]
    for fn in sorted(filenames):
        if not fn.endswith('.craft'):
            continue
        path = os.path.join(dirpath, fn)
        rel = os.path.relpath(path, root)
        checked.append(rel)
        text = strip_comments(open(path, encoding='utf-8').read())
        for i, line in enumerate(text.splitlines(), 1):
            m = pat.search(line)
            if m:
                bad.append(f'{rel}:{i}: forbidden token {m.group(0)!r}: {line.strip()}')
if bad:
    print('FAIL safety_scan: unsafe/FFI token outside ffi/:')
    for b in bad:
        print('  ' + b)
    sys.exit(1)
print(f'PASS safety_scan: {len(checked)} core files contain no unsafe/cinclude/extern/raw-pointer tokens')
PY
