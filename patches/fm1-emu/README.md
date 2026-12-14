# Patches for fm1-emu (tools/fm1-emu, a submodule)

MuckeFM's own changes to the emulator, kept here, not in the submodule. Apply with
`git -C tools/fm1-emu apply ../../patches/fm1-emu/*.patch`, then `cargo build --release -p fm1-live`.

- `0001-host-records-usb-audio-2.0.patch`: the emulated host records a USB Audio Class 2.0 device too (GET RANGE and GET CUR
  of its clock source's sampling frequency, the 2.0 descriptors' channels and sample size), and `FM1_USB_CONF=1` prints the
  device and configuration descriptors. Used to check MuckeFM's USB audio 2.0 (13 Dec 2026): the clock answers 44100 Hz, the
  bench triangle (FELUCCA_UAC_TONE) comes through without a frame lost or repeated, MIDI is found.
  Also a vendor interface (class 0xFF) with an isochronous IN endpoint, taken as 16-bit stereo 44.1 kHz: MuckeFM's Companion
  stream (setting USB audio: Companion, 14 Dec), checked the same way.
