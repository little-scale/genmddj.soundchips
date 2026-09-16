#!/usr/bin/env python3
"""Publish the factory bank as editable GMI files, plus the one startup fallback."""
from pathlib import Path
import re
root=Path(__file__).resolve().parents[1]
dest=root/'presets/ym2612/factory'
dest.mkdir(parents=True,exist_ok=True)
records=[]
for slot,path in enumerate(sorted((root/'reference/genmddj/instrument-patches').glob('*.gmi'))):
 data=path.read_bytes()
 if len(data)!=72 or data[:8]!=b'GMDJINS1':
  raise ValueError(f'Invalid factory GMI: {path}')
 record=bytearray(data[8:])
 name=re.sub(r'^\s*\d+\s+','',path.stem)
 name=re.sub(r'[^A-Za-z0-9.]','',name).upper()[:8]
 record[54:62]=name.ljust(8).encode('ascii')
 (dest/f'{slot:03d} {name}.gmi').write_bytes(b'GMDJINS1'+record)
 records.append(record)
if len(records)!=32:
 raise ValueError('Expected 32 factory instruments')
(root/'src/StartupInstrument.hpp').write_text('// SPDX-License-Identifier: MIT\n// Only PIANO1 is retained as the silent startup fallback; the bank lives in presets/.\n#pragma once\n#include <array>\n#include <cstdint>\nnamespace genmddj::soundchips {\ninline constexpr std::array<uint8_t,64> startupPiano={{'+','.join(str(b) for b in records[0])+'}};\n}\n')
