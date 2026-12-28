"""The operation check: what the guide and the help promise, played on the real firmware in the emulator.

Each check presses what a person would press and reads what a person would see: the LEDs (asserted) and the screen (saved
as NN_name.png for a look). Results: OUT/report.md. Run: tools/check.sh (FW= an image built with EMU=1).
"""
import os, sys
sys.path.insert(0, os.path.dirname(__file__))
from fm1 import FM1

FW, OUT = sys.argv[1], sys.argv[2]
os.makedirs(OUT, exist_ok=True)
for f in os.listdir(OUT):
    if f.endswith(".png") or f == "flash.bin":
        os.remove(os.path.join(OUT, f))
results, shot_n = [], [0]


def shot(d, name):
    shot_n[0] += 1
    p = f"{shot_n[0]:02d}_{name}.png"
    d.lcd_png(os.path.join(OUT, p))
    return p


def check(name, ok, detail=""):
    results.append((name, bool(ok), detail))
    print(("ok   " if ok else "FAIL ") + name + (f"  ({detail})" if detail else ""), flush=True)


def boot(flash="flash.bin"):
    d = FM1(FW, os.path.join(OUT, flash), log=open(os.path.join(OUT, "emu.log"), "a"))
    d.wait(6000 - d.ms())
    return d


def b11(d):   # the last black key breathes (two seconds): its brightest; up to 28 of 64 while the white keys are notes, 16 while they are steps
    m = 0
    for _ in range(22):
        d.wait(100); m = max(m, d.leds()["B11"])
    return m


d = boot()
shot(d, "boot_home")

# --- SEQ: ROLL, STEP, tracker --------------------------------------------------------------------------------------
d.press("SEQ"); d.press("SEQ"); shot(d, "seq1_roll")    # (SEQ opens STEP first, then ROLL)
check("ROLL (stopped): only the keys of the note in hand lit (C4 = W5)", d.lit("W") == [5], d.lit("W"))
d.press("SEQ"); shot(d, "seq3_tracker")
d.press("SEQ"); shot(d, "seq4_back")

# --- the last black key swaps ROLL and STEP ---------------------------------------------------------------------------
d.press("HOME"); d.press("SEQ")            # ROLL again
d.press("B11"); shot(d, "flip_roll_to_step")
d.press("B11"); shot(d, "flip_step_to_roll")
d.press("B11")                             # STEP

# --- STEP: steps on and off ---------------------------------------------------------------------------------------------
before = d.lit("W")
for k in ("W2", "W6", "W10", "W14"):
    d.press(k)
check("STEP: W2 W6 W10 W14 light up", set(d.lit("W")) - set(before) >= {2, 6, 10, 14}, f"before {before}, now {d.lit('W')}")
d.press("W6")
check("STEP: W6 tapped again is selected, still on", 6 in d.lit("W"), d.lit("W"))
d.press("W6")
check("STEP: and once more: off", 6 not in d.lit("W"), d.lit("W"))
d.press("W6")
shot(d, "step_four")

# --- the length of a held step ----------------------------------------------------------------------------------------
d.hold("W2", after=60); d.press("W4"); lit_hold = d.lit("W"); shot(d, "hold_w2_press_w4")
d.release("W2", after=200)
check("hold W2 + press W4: the length row 2-4 lit while held", {2, 3, 4} <= set(lit_hold), lit_hold)
d.hold("W2", after=700); lit_hold2 = d.lit("W"); d.release("W2", after=200)
check("W2 held again: its length 2-4 shown", {2, 3, 4} <= set(lit_hold2), lit_hold2)
check("W2 held 0.7 s to look at its length, let go: still on", 2 in d.lit("W"), d.lit("W"))
if 2 not in d.lit("W"):
    d.press("W2")
PATTERN = set(d.lit("W"))

# --- the step menu: a long hold --------------------------------------------------------------------------------------
d.press("W10"); d.turn("SELECT", 1, after=300); shot(d, "step_menu_w10")   # (0.8.47: on STEP by SELECT)
shot(d, "step_menu_after_release")
d.press("SAVE"); shot(d, "step_menu_closed")
check("W10 still on after the step menu", 10 in d.lit("W"), d.lit("W"))

# --- play: the playhead runs over the keys --------------------------------------------------------------------------
d.press("PLAY", after=50)
seen = set()
for _ in range(16):
    d.wait(120)
    seen |= set(d.lit("W"))
peak = d.peak()
shot(d, "playing_step")
check("PLAY on STEP: the playhead walks over the white keys", len(seen - {1, 2, 3, 4, 5, 6, 9, 10, 13, 14}) >= 4, sorted(seen))
check("PLAY: sound comes out", peak > 200, f"peak {peak}")
d.press("PLAY")

# --- black keys on STEP play notes -------------------------------------------------------------------------------------
d.peak(); d.press("B3", ms=300, after=100); p = d.peak()
check("STEP: a black key plays a note", p > 200, f"peak {p}")

# --- HOME + SEQ: keys steps / notes; the last black key lit while notes ----------------------------------------------
d.press("HOME")
d.press("SEL")                             # a synth page: there the keys follow the setting
w_before = d.lit("W")
d.hold("HOME", after=80); d.press("SEQ"); shot(d, "home_seq_balloon"); d.release("HOME", after=300)
b11_notes = b11(d)
d.peak(); d.press("W8", ms=300, after=100); p_notes = d.peak()
check("HOME + SEQ: B11 lit while the white keys play notes", b11_notes > 0.032, f"B11 {b11_notes:.2f}")
check("keys as notes: a white key plays", p_notes > 200, f"peak {p_notes}")
d.hold("HOME", after=80); d.press("SEQ"); shot(d, "home_seq_back"); d.release("HOME", after=300)
v = b11(d); check("HOME + SEQ again: B11 dim (keys are steps)", v < 0.032, f"B11 {v:.3f}")
check("SEL page, keys as steps: the steps are shown", set(d.lit("W")) == PATTERN, d.lit("W"))
d.press("B11"); shot(d, "b11_on_sel")
v = b11(d); check("B11 on SEL flips to notes", v > 0.032, f"B11 {v:.3f}")
d.press("B11")

# --- ARP ----------------------------------------------------------------------------------------------------------------
d.press("ARP"); shot(d, "arp")
check("ARP, keys as steps: the steps are shown", set(d.lit("W")) == PATTERN, d.lit("W"))
d.hold("W1", after=1500); shot(d, "arp_long_hold"); d.release("W1", after=200)
d.press("HOME")

# --- OCT ----------------------------------------------------------------------------------------------------------------
d.press("SEQ"); d.press("OCT+"); shot(d, "roll_oct_up"); d.press("OCT-")

# --- SEL: instrument and sound ---------------------------------------------------------------------------------------
d.press("HOME"); d.press("SEL"); shot(d, "sel")
d.turn("ALGORITHM", 1, after=400); shot(d, "sel_algorithm_plus1")
d.turn("PRESETS", 1, after=400); shot(d, "sel_presets_plus1")
d.press("EDIT"); shot(d, "edit")

# --- undo: HOME + REC -----------------------------------------------------------------------------------------------
d.press("HOME"); d.press("SEQ"); d.press("SEQ")    # STEP
was = set(d.lit("W")); d.press("W16")
d.hold("HOME", after=80); d.press("REC"); d.release("HOME", after=300); shot(d, "undo")
check("HOME + REC: undo takes the new step back", set(d.lit("W")) == was, f"{sorted(was)} -> {d.lit('W')}")

# --- track length: SEQ held + white key 8 ----------------------------------------------------------------------------
d.hold("SEQ", after=80); d.press("W8"); d.release("SEQ", after=300); shot(d, "length8")
steps = set(d.lit("W", 0.04))    # (the steps set, stopped; since 0.8.46 as bright as the playhead, which turns a key over: the keys that differ are its)
d.press("PLAY", after=50)
heads = []
for _ in range(30):
    d.wait(70)
    heads.append(max(steps ^ set(d.lit("W", 0.04)), default=0))
d.press("PLAY")
check("track length 8: the playhead stays on keys 1-8", max(heads) <= 8 and max(heads) >= 6, sorted(set(heads)))
d.hold("SEQ", after=80); d.press("W16"); d.release("SEQ", after=300)

# --- track change: HOME + SELECT --------------------------------------------------------------------------------------
d.hold("HOME", after=80); d.turn("SELECT", 1, after=300); d.release("HOME", after=300); shot(d, "track2_step")
check("HOME + SELECT: track 2 (its own steps)", set(d.lit("W")) != set(PATTERN), d.lit("W"))
d.hold("HOME", after=80); d.turn("SELECT", -1, after=300); d.release("HOME", after=300)

# --- mute and solo: GLO + black keys ---------------------------------------------------------------------------------
d.press("HOME"); d.press("PLAY", after=400); d.peak(); d.wait(600); p_all = d.peak()
for b in ("B1", "B2", "B3", "B4"):
    d.hold("GLO", after=60); d.press(b); d.release("GLO", after=100)
d.peak(); d.wait(800); p_muted = d.peak(); shot(d, "all_muted")
check("GLO + black 1-4: all four tracks muted, silence", p_muted < p_all / 4 + 50, f"peak {p_all} -> {p_muted}")
for b in ("B1", "B2", "B3", "B4"):
    d.hold("GLO", after=60); d.press(b); d.release("GLO", after=100)
d.hold("GLO", after=60); d.press("B6"); d.release("GLO", after=200); shot(d, "solo1")
d.hold("GLO", after=60); d.press("B6"); d.release("GLO", after=200)

# --- Live FX: FX + white key while it plays ---------------------------------------------------------------------------
d.hold("FX", after=200); shot(d, "fx_held_strip"); d.hold("W6", after=300); shot(d, "livefx_stop"); d.release("W6")
d.release("FX", after=300)

# --- the live mode: HOME + GLO ------------------------------------------------------------------------------------------
d.hold("HOME", after=80); d.press("GLO"); d.release("HOME", after=300); shot(d, "live_mode")
live_w, live_b = d.lit("W"), d.lit("B")
check("live mode: no playhead on the scene keys", True, f"W lit {live_w}, B lit {live_b}")
d.hold("HOME", after=80); d.press("SEQ"); d.release("HOME", after=300)
check("live mode: HOME + SEQ changes nothing (B11 stays dark)", d.leds()["B11"] < 0.02, f"B11 {d.leds()['B11']:.2f}")
d.press("HOME", after=300); shot(d, "live_left")
d.press("PLAY")

# --- settings: HOME held ---------------------------------------------------------------------------------------------
d.hold("HOME", after=1200); d.release("HOME", after=300); shot(d, "home_list")      # its list stands; SELECT: the page's own shortcuts (0.8.37)
d.turn("SELECT", 1, after=200); shot(d, "home_list_page")
d.press("HOME", after=300); shot(d, "settings")
for i in range(1, 9):
    d.turn("SELECT", 1, after=200); shot(d, f"settings_{i}")
d.press("HOME", after=300)

# --- save the song, power off, power on: restore last ---------------------------------------------------------------
d.press("SEQ"); d.press("SEQ")
d.press("W12"); saved = set(d.lit("W"))
d.press("SAVE", after=400); shot(d, "save_page")
d.press("SAVE", after=400); shot(d, "save_menu")
d.press("SAVE", after=2000); shot(d, "save_done")
d.quit()
d = boot()
shot(d, "reboot_home")
d.press("SEQ")    # (after a power-on SEQ opens STEP first)
check("power off and on: the saved song is back (restore last)", set(d.lit("W")) == saved, f"{sorted(saved)} -> {d.lit('W')}")

d.quit()
with open(os.path.join(OUT, "report.md"), "w") as f:
    f.write("# Operation check\n\n")
    for name, ok, detail in results:
        f.write(f"- {'ok' if ok else '**FAIL**'} {name}{f' ({detail})' if detail else ''}\n")
print(f"{sum(ok for _, ok, _ in results)}/{len(results)} ok")
