#ifndef PROPS_KILL_SWITCH_H
#define PROPS_KILL_SWITCH_H

#include "../common/blade_config.h"

// Transport-safe mode: saber ignores buttons and gestures until armed.
// Hold PWR + AUX for 3 seconds to arm ("power on").
// When armed and blade off: hold PWR + AUX for 2 seconds -> volume mode.
// PWR click = louder, AUX click = quieter (voice prompt may still be playing).
// Release both, then brief tap both (< 0.5s) to exit volume mode.
// Disarm (blade off): hold PWR + AUX for 8 seconds total from first press, or — if volume
// mode is already active and buttons were released — hold both for the remaining
// (KILL_SWITCH_DISARM_MS - KILL_SWITCH_VOLUME_MS) milliseconds.
//
// Button handling uses InputState (press/release edges) instead of current_modifiers,
// which PropBase clears whenever Event2() handles an event.

#ifndef KILL_SWITCH_ARM_MS
#define KILL_SWITCH_ARM_MS 3000
#endif

#ifndef KILL_SWITCH_VOLUME_MS
#define KILL_SWITCH_VOLUME_MS 2000
#endif

#ifndef KILL_SWITCH_DISARM_MS
#define KILL_SWITCH_DISARM_MS 8000
#endif

// Wait for blade-1 retract animation before blade-2 wake style repaints overlap LEDs.
#ifndef KILL_SWITCH_CONNECTOR_RESTORE_MS
#define KILL_SWITCH_CONNECTOR_RESTORE_MS 1050
#endif

#ifndef KILL_SWITCH_STAB_LATERAL_RATIO
#define KILL_SWITCH_STAB_LATERAL_RATIO 1.0f
#endif

#ifndef KILL_SWITCH_STAB_MAX_SWING_SPEED
#define KILL_SWITCH_STAB_MAX_SWING_SPEED 200
#endif

// Block re-ignition after Off() until retract out-time elapses (see preset out ms) + buffer.
#ifndef KILL_SWITCH_REIGNITE_DELAY_MS
#define KILL_SWITCH_REIGNITE_DELAY_MS 1000
#endif

template<class BASE>
class KillSwitch : public PROP_INHERIT_PREFIX BASE {
public:
  const char* name() override { return "KillSwitch"; }

  void Setup() override {
    BASE::Setup();
    ApplyGestureDefaults();
    armed_ = false;
    volume_mode_ = false;
    input_.Reset();
    dual_hold_start_ = 0;
    disarm_hold_need_ms_ = KILL_SWITCH_DISARM_MS;
    arm_hold_fired_ = false;
    volume_hold_fired_ = false;
    disarm_hold_fired_ = false;
    dual_hold_started_armed_ = false;
    pending_disarm_sound_ = false;
    volume_dual_released_once_ = false;
    volume_both_prev_ = false;
    volume_exit_dual_start_ = 0;
    connector_saved_style_ = nullptr;
    connector_restore_at_ = 0;
    blade_off_ms_ = 0;
  }

  // Override Event(), not Event2(): PropBase::Event() zeroes current_modifiers when
  // Event2() returns true. Dual-hold timing uses InputState instead.
  bool Event(enum BUTTON button, EVENT event) override {
    if (button == BUTTON_POWER || button == BUTTON_AUX) {
      if (IsPressEdge(event)) this->IgnoreClash(50);
      input_.OnButtonEvent(button, event);
    }

    if (button == BUTTON_NONE) {
      return HandleGestureEvent(event);
    }

    if (!armed_) return true;

    if (volume_mode_) {
      return HandleVolumeButton(button, event);
    }

    if (input_.BothHeld()) return true;

    if (SaberBase::IsOn()) {
      return HandleBladeOnButton(button, event);
    }

    return HandleBladeOffButton(button, event);
  }

  void Clash(bool stab, float strength) override {
    if (!armed_ || volume_mode_) return;
    BASE::Clash(stab, strength);
  }

  void Clash2(bool stab, float strength) override {
    if (!armed_ || volume_mode_) return;
    if (!SaberBase::IsOn()) {
      const Vec3 diff = fusor.clash_mss();
      const float lateral = sqrtf(diff.y * diff.y + diff.z * diff.z);
      // This hilt: thrust away from body = +X (stock ProffieOS uses -X).
      stab = diff.x > KILL_SWITCH_STAB_LATERAL_RATIO * lateral &&
             fusor.swing_speed() < KILL_SWITCH_STAB_MAX_SWING_SPEED;
    }
    BASE::Clash2(stab, strength);
  }

  void On(EffectLocation location = EffectLocation()) override {
    if (!armed_ || !IgnitionReady()) return;
    BASE::On(location);
  }

  void FastOn(EffectLocation location = EffectLocation()) {
    if (!armed_ || !IgnitionReady()) return;
    BASE::FastOn(location);
  }

  void Off(SaberBase::OffType off_type = SaberBase::OFF_NORMAL,
           EffectLocation location = EffectLocation()) override {
    if (SaberBase::IsOn() || this->on_pending_) {
      blade_off_ms_ = millis();
    }
    BASE::Off(off_type, location);
  }

  void Loop() override {
    SyncConnectorRender();
    BASE::Loop();
    if (input_.BothHeld()) this->IgnoreClash(100);
    PollDualHold();
    if (pending_disarm_sound_ && !input_.BothHeld()) PlayDisarmSound();
  }

private:
  static bool IsPressEdge(EVENT event) {
    switch (event) {
      case EVENT_PRESSED:
      case EVENT_FIRST_PRESSED:
      case EVENT_SECOND_PRESSED:
      case EVENT_THIRD_PRESSED:
      case EVENT_FOURTH_PRESSED:
        return true;
      default:
        return false;
    }
  }

  static bool IsReleaseEdge(EVENT event) {
    switch (event) {
      case EVENT_RELEASED:
      case EVENT_FIRST_RELEASED:
      case EVENT_SECOND_RELEASED:
      case EVENT_THIRD_RELEASED:
      case EVENT_FOURTH_RELEASED:
        return true;
      default:
        return false;
    }
  }

  static bool IsImmediateClickShort(EVENT event) {
    switch (event) {
      case EVENT_CLICK_SHORT:
      case EVENT_FIRST_CLICK_SHORT:
      case EVENT_SECOND_CLICK_SHORT:
      case EVENT_THIRD_CLICK_SHORT:
      case EVENT_FOURTH_CLICK_SHORT:
        return true;
      default:
        return false;
    }
  }

  static bool IsHeldLong(EVENT event) {
    switch (event) {
      case EVENT_HELD_LONG:
      case EVENT_FIRST_HELD_LONG:
      case EVENT_SECOND_HELD_LONG:
      case EVENT_THIRD_HELD_LONG:
      case EVENT_FOURTH_HELD_LONG:
        return true;
      default:
        return false;
    }
  }

  struct InputState {
    bool pwr_down_ = false;
    bool aux_down_ = false;

    void Reset() {
      pwr_down_ = false;
      aux_down_ = false;
    }

    void OnButtonEvent(enum BUTTON button, EVENT event) {
      if (IsPressEdge(event)) {
        if (button == BUTTON_POWER) pwr_down_ = true;
        if (button == BUTTON_AUX) aux_down_ = true;
      }
      if (IsReleaseEdge(event)) {
        if (button == BUTTON_POWER) pwr_down_ = false;
        if (button == BUTTON_AUX) aux_down_ = false;
      }
    }

    bool BothHeld() const { return pwr_down_ && aux_down_; }
  };

  bool armed_ = false;
  bool volume_mode_ = false;
  InputState input_;
  bool pending_disarm_sound_ = false;
  bool volume_dual_released_once_ = false;
  bool volume_both_prev_ = false;
  uint32_t volume_exit_dual_start_ = 0;
  uint32_t dual_hold_start_ = 0;
  uint32_t disarm_hold_need_ms_ = KILL_SWITCH_DISARM_MS;
  bool arm_hold_fired_ = false;
  bool volume_hold_fired_ = false;
  bool disarm_hold_fired_ = false;
  bool dual_hold_started_armed_ = false;
  BladeStyle* connector_saved_style_ = nullptr;
  uint32_t connector_restore_at_ = 0;
  uint32_t blade_off_ms_ = 0;

  static bool IsIgnitionGesture(EVENT event) {
    switch (event) {
      case EVENT_SWING:
      case EVENT_TWIST:
      case EVENT_STAB:
      case EVENT_THRUST:
        return true;
      default:
        return false;
    }
  }

  bool IgnitionReady() const {
    if (SaberBase::IsOn() || this->on_pending_) return false;
    if (blade_off_ms_ &&
        (int32_t)(millis() - blade_off_ms_) < (int32_t)KILL_SWITCH_REIGNITE_DELAY_MS) {
      return false;
    }
    return true;
  }

  bool HandleGestureEvent(EVENT event) {
    if (!armed_ || volume_mode_) return true;

    // Button press can trigger false stab/clash; PWR+clash toggles gesture sleep in Fett263.
    if (input_.pwr_down_ || input_.aux_down_) {
      if (event == EVENT_CLASH || IsIgnitionGesture(event)) return true;
    }

    if (SaberBase::IsOn()) {
      if (event == EVENT_TWIST) return true;
      return BASE::Event(BUTTON_NONE, event);
    }

    if (event == EVENT_CLASH) return true;

    if (!IgnitionReady() && IsIgnitionGesture(event)) return true;

    if (event == EVENT_SWING && fusor.swing_speed() < FETT263_SWING_ON_SPEED) {
      return true;
    }

    return BASE::Event(BUTTON_NONE, event);
  }

  bool HandleVolumeButton(enum BUTTON button, EVENT event) {
    if (!IsImmediateClickShort(event) || SaberBase::IsOn()) return true;
    if (button == BUTTON_POWER && !input_.aux_down_) {
      AdjustVolume(1);
      return true;
    }
    if (button == BUTTON_AUX && !input_.pwr_down_) {
      AdjustVolume(-1);
      return true;
    }
    return true;
  }

  bool HandleBladeOffButton(enum BUTTON button, EVENT event) {
    if (button == BUTTON_POWER && !input_.aux_down_ && IsImmediateClickShort(event)) {
      if (!IgnitionReady()) return true;
      return BASE::Event(button, event);
    }
    if (button == BUTTON_AUX && !input_.pwr_down_ && IsImmediateClickShort(event)) {
      if (fusor.angle1() < -M_PI / 4) {
        this->previous_preset();
      } else {
        this->next_preset();
      }
      return true;
    }
    return true;
  }

  bool HandleBladeOnButton(enum BUTTON button, EVENT event) {
    if (button == BUTTON_POWER && !input_.aux_down_ && IsHeldLong(event)) {
      return BASE::Event(button, event);
    }
    if (button == BUTTON_AUX && !input_.pwr_down_ && IsImmediateClickShort(event)) {
      return BASE::Event(button, event);
    }
    return true;
  }

  static uint32_t DisarmHoldNeedMs(bool volume_already_active) {
    return volume_already_active
        ? (KILL_SWITCH_DISARM_MS - KILL_SWITCH_VOLUME_MS)
        : KILL_SWITCH_DISARM_MS;
  }

  void PollDualHold() {
    if (input_.BothHeld()) {
      if (!dual_hold_start_) {
        dual_hold_start_ = millis();
        dual_hold_started_armed_ = armed_;
        disarm_hold_need_ms_ = DisarmHoldNeedMs(
            armed_ && volume_mode_ && !SaberBase::IsOn());
      }
      const uint32_t held = millis() - dual_hold_start_;
      const uint32_t volume_ms = dual_hold_started_armed_
          ? KILL_SWITCH_VOLUME_MS
          : (KILL_SWITCH_ARM_MS + KILL_SWITCH_VOLUME_MS);

      if (armed_ && !SaberBase::IsOn() && held >= disarm_hold_need_ms_) {
        if (!disarm_hold_fired_) {
          disarm_hold_fired_ = true;
          Disarm();
        }
        return;
      }

      // Same hold past disarm: do not immediately re-arm at the 3s threshold.
      if (disarm_hold_fired_) return;

      if (volume_mode_) {
        if (volume_dual_released_once_ && !volume_both_prev_) {
          volume_exit_dual_start_ = millis();
        }
        volume_both_prev_ = true;
        return;
      }

      if (!armed_ && held >= KILL_SWITCH_ARM_MS) {
        if (!arm_hold_fired_) {
          arm_hold_fired_ = true;
          Arm();
        }
      } else if (armed_ && !SaberBase::IsOn() && held >= volume_ms) {
        if (!volume_hold_fired_) {
          volume_hold_fired_ = true;
          EnterVolumeMode();
        }
      }
    } else {
      dual_hold_start_ = 0;
      arm_hold_fired_ = false;
      volume_hold_fired_ = false;
      disarm_hold_fired_ = false;
      if (volume_mode_) {
        volume_dual_released_once_ = true;
        if (volume_both_prev_ && volume_exit_dual_start_ &&
            millis() - volume_exit_dual_start_ < 500) {
          ExitVolumeMode();
        }
        volume_exit_dual_start_ = 0;
        volume_both_prev_ = false;
      }
    }
  }

  void Arm() {
    armed_ = true;
    SaberBase::RequestMotion();
    PlayArmWakeBlink();
#ifdef ENABLE_AUDIO
    if (SFX_boot) {
      hybrid_font.PlayPolyphonic(&SFX_boot);
    } else {
      sound_library_.SayUp();
    }
#endif
  }

  void PlayArmWakeBlink() {
#if NUM_BLADES >= 2
    SaberBase::DoEffect(EFFECT_BOOT, EffectLocation(0, EffectLocation::BLADE2));
#endif
  }

  // Overlap pixels 0..8: detach blade-2 while blade 1 is on (or retracting) so it
  // cannot paint black over the hilt before the retract wave finishes.
  void SyncConnectorRender() {
#if NUM_BLADES >= 2
    if (!current_config || !current_config->blade2) return;
    if (SaberBase::IsOn()) {
      connector_restore_at_ = 0;
      if (current_config->blade2->current_style()) {
        connector_saved_style_ = current_config->blade2->UnSetStyle();
      }
    } else if (connector_saved_style_) {
      if (!connector_restore_at_) {
        connector_restore_at_ = millis() + KILL_SWITCH_CONNECTOR_RESTORE_MS;
      }
      if ((int32_t)(millis() - connector_restore_at_) >= 0) {
        current_config->blade2->SetStyle(connector_saved_style_);
        connector_saved_style_ = nullptr;
        connector_restore_at_ = 0;
      }
    }
#endif
  }

  void Disarm() {
    armed_ = false;
    arm_hold_fired_ = true;
    volume_mode_ = false;
    volume_dual_released_once_ = false;
    volume_both_prev_ = false;
    volume_exit_dual_start_ = 0;
    if (SaberBase::IsOn() || this->on_pending_) Off();
    SafeStopMusic();
    pending_disarm_sound_ = true;
  }

  void PlayDisarmSound() {
    pending_disarm_sound_ = false;
#ifdef ENABLE_AUDIO
    sound_library_.SayDown();
#endif
  }

  void EnterVolumeMode() {
    volume_mode_ = true;
    volume_dual_released_once_ = false;
    volume_both_prev_ = input_.BothHeld();
    volume_exit_dual_start_ = 0;
    SafeStopMusic();
#ifdef ENABLE_AUDIO
    if (SFX_vmbegin) {
      sound_library_.SayEnterVolumeMenu();
    } else {
      sound_library_.SayEditVolume();
    }
#endif
  }

  void ExitVolumeMode() {
    volume_mode_ = false;
    volume_dual_released_once_ = false;
    volume_both_prev_ = false;
    volume_exit_dual_start_ = 0;
#ifdef ENABLE_AUDIO
    if (SFX_vmend) {
      sound_library_.SayVolumeMenuEnd();
    } else {
      sound_library_.SayExit();
    }
#endif
  }

  void AdjustVolume(int direction) {
#ifdef ENABLE_AUDIO
    float current_volume = dynamic_mixer.get_volume();
    float volume = current_volume + (VOLUME * (direction * 0.1f));
    if (volume > VOLUME) {
      volume = VOLUME;
      beeper.Beep(0.5, 3000.0f);
    } else if (volume < (VOLUME * 0.1f)) {
      volume = VOLUME * 0.1f;
      beeper.Beep(0.5, 1000.0f);
    } else {
      beeper.Beep(0.5, 2000.0f);
    }
    dynamic_mixer.set_volume(volume);
    SaberBase::DoEffect(EFFECT_VOLUME_LEVEL, 0);
#endif
  }

  void SafeStopMusic() {
    BASE::StopTrackPlayer();
  }

  void ApplyGestureDefaults() {
    this->Parse("set_gesture", "gestureon=1");
    this->Parse("set_gesture", "swingon=1");
    this->Parse("set_gesture", "twiston=1");
    this->Parse("set_gesture", "stabon=1");
    this->Parse("set_gesture", "twistoff=0");
    char buf[24];
    snprintf(buf, sizeof(buf), "swingonspeed=%d", FETT263_SWING_ON_SPEED);
    this->Parse("set_gesture", buf);
  }
};

#endif