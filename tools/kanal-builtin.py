#!/usr/bin/env python3
"""KANAL, the channel strip, is built into MuckeFM's Fune (effect type 16): dsp/kanal/kanal.c is its source, written here as
build/fune-src/src/fx_kanal.c (+ fx_kanal_tables.h). Run after a change to dsp/kanal, then commit in build/fune-src and export."""
import pathlib
R = pathlib.Path(__file__).resolve().parent.parent
s = (R / "dsp/kanal/kanal.c").read_text()
s = s.replace('#include "kreisel_sdk.h"\n', '#include "kreisel_plugin.h"\n#include "kreisel_plugin_ui.h"\n', 1)
s = s.replace('#include "kanal_tables.h"', '#include "fx_kanal_tables.h"', 1)
s = s.replace('KREISEL_PLUGIN_EXPORT const KPlugin *kreisel_plugin(void) { return &KANAL; }',
              'const KPlugin *k_fx_kanal(void) { return &KANAL; }   /* (built in: effect type K_FX_BUILTINS + 1, pagedefs.c) */', 1)
s = s.replace('kanal_draw, 0, 0, "Kanalzug"};', 'kanal_draw, 0, 0, "Kanalzug", 0};', 1)
assert "k_fx_kanal" in s
i = s.index("*/") + 3
s = s[:i] + ("/* (MuckeFM) the channel strip KANAL built into the firmware: made from MuckeFM's dsp/kanal/kanal.c by tools/kanal-builtin.py\n"
             " * (do not edit here), so every song finds it at one effect type, on every device, without an install. */\n") + s[i:]
(R / "build/fune-src/src/fx_kanal.c").write_text(s)
(R / "build/fune-src/src/fx_kanal_tables.h").write_text((R / "dsp/kanal/kanal_tables.h").read_text())
print("build/fune-src/src/fx_kanal.c written")
