# ProffieOS

The open source operating system. Proffie OS is supported on various platforms ranging from Teensy 3.2 development boards to its own dedicated ProffieBoard reference hardware.

Proffie OS supports:
- :fire: SmoothSwing V1/V2 Algorithm
- :fire: NEC styled lightsaber sound fonts (polyphonic)
- :fire: Plecter styled lightsaber sound fonts ( monophonic)
- :fire: Driving Adressable LED strips
- :fire: Driving Segmented LED strips
- :fire: Quad/Tri LED stars.

### Getting started  
* ProffieOS Documentation: https://pod.hubbe.net/
* ProffieOS: https://fredrik.hubbe.net/lightsaber/proffieos.html
* Proffieboard v1.5: https://fredrik.hubbe.net/lightsaber/v4
* Proffieboard v2.2: https://fredrik.hubbe.net/lightsaber/v5
* Proffieboard v3.9: https://fredrik.hubbe.net/lightsaber/v6
* TeensySaber: http://fredrik.hubbe.net/lightsaber/v3/
* Support forum: http://crucible.hubbe.net

---

## Acknowledgments

This fork is based on [ProffieOS](https://github.com/proffieboard/ProffieOS) by Fredrik Hubinette and the ProffieOS community. Thank you for the firmware, documentation, and years of development that made custom lightsabers possible.

---

## Fork: Armed / Disarmed (Kill Switch)

This repository adds a **transport-safe** control layer for a two-button hilt (`props/kill_switch.h`, enabled from `config/my_config_v2.h`). Stock Fett263 menus and most button shortcuts are disabled; only the actions below are available.

### Disarmed (default after boot)

The saber is fully inactive: **no** button response, **no** gesture ignition, **no** clashes or blade effects. Safe for carrying and storage.

### Arm

Hold **PWR + AUX** for **3 seconds** → armed (boot sound; optional green blink on connector PCB LEDs, blade 2).

### Disarm

While **armed** and blade **off**: hold **PWR + AUX** for **8 seconds** → disarmed (voice prompt after buttons are released). Volume mode enters at **2 s** on the same hold; you can keep holding to **8 s** to disarm without releasing.

If you **release** after volume mode is active, hold **PWR + AUX** again for the remaining **6 seconds** (8 − 2 s) to disarm. If the blade is on, disarm retracts it first.

### Armed — blade off

| Action | Result |
|--------|--------|
| **PWR** short click | Ignite blade |
| **AUX** short click | Next preset (point hilt **down** → previous preset) |
| Swing / twist / stab | Gesture ignition (no Battle Mode) |
| **PWR + AUX** hold **2 s** | Enter volume mode |

Re-ignition is blocked briefly after retract (retract animation + cooldown, see `KILL_SWITCH_REIGNITE_DELAY_MS` in `kill_switch.h`).

### Armed — blade on

| Action | Result |
|--------|--------|
| **PWR** hold **1.5 s** | Retract blade |
| **AUX** short click | Blast |
| Motion | Clashes and stab effects (standard) |

Not available in this fork: color/style/font menus, preset scroll menus, tracks, force/quote player, Battle Mode toggle, twist-off, lockup via buttons.

### Volume mode (armed, blade off)

Entered with **PWR + AUX** hold **2 s**.

| Action | Result |
|--------|--------|
| **PWR** click | Louder |
| **AUX** click | Quieter |
| Release both, then brief **tap both** (< 0.5 s) | Exit volume mode |

### Hardware notes

- Two logical blades on one LED strip: main blade + connector wake accent (pixels 0–8).
- Config example: `config/my_config_v2.h` (Qui-Gon preset set, gesture thresholds, `FETT263_HOLD_BUTTON_OFF`).

Timing constants (`KILL_SWITCH_ARM_MS`, `KILL_SWITCH_VOLUME_MS`, `KILL_SWITCH_DISARM_MS`, etc.) can be overridden in the config or in `kill_switch.h`.