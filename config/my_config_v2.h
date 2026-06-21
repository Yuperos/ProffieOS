#ifdef CONFIG_TOP
#include "proffieboard_v2_config.h"
#define NUM_BLADES 2
// One physical strip on bladePin. Two logical blades overlap on pixels 0..8:
//   Blade 1: full strip (ignition / clashes) — default pixels 0..152
//   Blade 2: connector PCB wake accent only — pixels 0..8
// If your strip has fewer LEDs, lower KILL_SWITCH_BLADE_LED_LAST (last index = count - 1).
#ifndef KILL_SWITCH_CONNECTOR_LED_FIRST
#define KILL_SWITCH_CONNECTOR_LED_FIRST 0
#endif
#ifndef KILL_SWITCH_CONNECTOR_LED_COUNT
#define KILL_SWITCH_CONNECTOR_LED_COUNT 9
#endif
#ifndef KILL_SWITCH_CONNECTOR_LED_LAST
#define KILL_SWITCH_CONNECTOR_LED_LAST (KILL_SWITCH_CONNECTOR_LED_FIRST + KILL_SWITCH_CONNECTOR_LED_COUNT - 1)
#endif
#ifndef KILL_SWITCH_BLADE_LED_FIRST
#define KILL_SWITCH_BLADE_LED_FIRST 0
#endif
#ifndef KILL_SWITCH_BLADE_LED_LAST
#define KILL_SWITCH_BLADE_LED_LAST 152
#endif
#ifndef KILL_SWITCH_TOTAL_LEDS
#define KILL_SWITCH_TOTAL_LEDS (KILL_SWITCH_BLADE_LED_LAST + 1)
#endif
#define NUM_BUTTONS 2
#define VOLUME 1000
const unsigned int maxLedsPerStrip = KILL_SWITCH_TOTAL_LEDS;
#define CLASH_THRESHOLD_G 1.0
#define ENABLE_AUDIO
#define ENABLE_MOTION
#define ENABLE_WS2811
#define ENABLE_SD
// Blade off: hold PWR 1.5s (short click no longer retracts)
#define FETT263_HOLD_BUTTON_OFF
#define BUTTON_HELD_LONG_TIMEOUT 1500
// Gesture ignition (blade off, kill switch armed): swing, twist, stab — no Battle Mode
#define FETT263_SWING_ON
#define FETT263_SWING_ON_NO_BM
// Swing: Fett263 docs 250–500; edit menu allows 200–600 (step 50). Higher = stronger swing needed.
#define FETT263_SWING_ON_SPEED 550
// Twist: defaults gyro 200 / ratio 3x; was too strict at 400/4x — eased slightly above stock.
#define GESTURE_TWIST_GYRO_MIN 280.0f
#define GESTURE_TWIST_GYRO_AXIS_RATIO 3.0f
#define GESTURE_TWIST_STROKE_MIN_MS 90
#define GESTURE_TWIST_STROKE_MAX_MS 300
#define GESTURE_TWIST_MAX_SEPARATION_MS 200
#define FETT263_TWIST_ON
#define FETT263_TWIST_ON_NO_BM
#define FETT263_STAB_ON
#define FETT263_STAB_ON_NO_BM
#define FETT263_DISABLE_BM_TOGGLE
#define FETT263_SIMPLIFIED_PROP
#endif

#ifdef CONFIG_PRESETS
// Blade 2 (connector PCB): wake-only on overlap pixels 0..8.
// While blade 1 is on, kill_switch.h unsets this style (SyncConnectorRender).
#define MODULE_LED_WAKE_OVERLAY \
  TransitionEffectL<TrConcat<TrFade<300>, GREEN, TrFade<300>>, EFFECT_BOOT>
#define MODULE_LED_WAKE_STYLE \
  ChargingStylePtr<Layers<Black, MODULE_LED_WAKE_OVERLAY>>()

Preset presets[] = {
  // 1. Qui-Gon Green (главный)
  { "TthCrstl;common", "tracks/mars.wav",
    StylePtr<InOutHelper<EASYBLADE(OnSpark<GREEN>, WHITE), 300, 800> >(),
    MODULE_LED_WAKE_STYLE, "Qui-Gon Green" },

  // 2. Obi-Wan / Classic Jedi (SmthJedi)
  { "SmthJedi;common", "tracks/venus.wav",
    StylePtr<InOutSparkTip<EASYBLADE(BLUE, WHITE), 300, 800> >(),
    MODULE_LED_WAKE_STYLE, "Obi-Wan Blue" },

  // 3. Luke ANH
  { "SmthGrey;common", "tracks/mercury.wav",
    StyleNormalPtr<Gradient<DeepPink,Magenta,Magenta,Magenta>,Sparkle<Yellow,Red>,300,800>(),
    MODULE_LED_WAKE_STYLE, "Champion" },

  // 4. Yoda / Зелёный вариант
  { "SmthJedi;common", "tracks/uranus.wav",
    StyleNormalPtr<AudioFlicker<DarkOrange,Rgb16<65535,28268,0>>,LemonChiffon,300,600>(),
    MODULE_LED_WAKE_STYLE, "Templar" },

  // 5. Light Side (хороший универсальный)
  { "SmthFuzz;common", "tracks/mars.wav",
    StyleNormalPtr<RED, WHITE, 300, 800>(),
    MODULE_LED_WAKE_STYLE, "Red" },

};

BladeConfig blades[] = {
  { 0,
    SubBlade(KILL_SWITCH_BLADE_LED_FIRST, KILL_SWITCH_BLADE_LED_LAST,
      WS281XBladePtr<KILL_SWITCH_TOTAL_LEDS, bladePin, Color8::GRB,
        PowerPINS<bladePowerPin2, bladePowerPin3> >()),
    SubBlade(KILL_SWITCH_CONNECTOR_LED_FIRST, KILL_SWITCH_CONNECTOR_LED_LAST, NULL),
    CONFIGARRAY(presets) },
};
#endif

#ifdef CONFIG_PROP
#ifndef KILL_SWITCH_WRAPPED
#include "../props/saber_fett263_buttons.h"
#include "../props/kill_switch.h"
using PROP_TYPE_TMP = PROP_TYPE;
#undef PROP_TYPE
#define PROP_TYPE KillSwitch<PROP_TYPE_TMP>
#define KILL_SWITCH_WRAPPED
#endif
#endif

#ifdef CONFIG_BUTTONS
Button PowerButton(BUTTON_POWER, powerButtonPin, "pow");
Button AuxButton(BUTTON_AUX, auxPin, "aux");
#endif