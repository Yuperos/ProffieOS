#ifndef FUNCTIONS_MAIN_BLADE_HIDE_H
#define FUNCTIONS_MAIN_BLADE_HIDE_H

#include "../common/saber_base.h"

// Returns 32768 when main blade (blade 0) is off, 0 when it is on.
// Use on connector SubBlade layers so overlap pixels 0..N stay transparent
// while the saber blade is ignited.
class MainBladeHide {
public:
  void run(BladeBase* blade) {}
  int getInteger(int led) {
    return SaberBase::BladeIsOn(0) ? 0 : 32768;
  }
};

#endif