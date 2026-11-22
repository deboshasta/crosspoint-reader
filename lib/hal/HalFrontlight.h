#pragma once

#include <FrontlightManager.h>

// Thin firmware HAL over the SDK frontlight manager. It is inert on boards
// without a frontlight, so callers do not need board-specific conditionals.
class HalFrontlight {
 public:
  static HalFrontlight& getInstance() { return instance; }

  void begin(uint8_t brightness, uint8_t warmth, bool on);

  bool present() const { return manager.present(); }
  bool hasColorTemperature() const { return manager.hasColorTemperature(); }

  void setBrightness(uint8_t percent);
  void setWarmth(uint8_t warmPercent);
  void setOn(bool on);

  // Park the light for deep sleep: hand the PWM pads back from LEDC to plain
  // GPIO, drive them at the LED's inactive level and LATCH them so the level
  // survives the sleep. Deep sleep powers the digital IO domain down, so an
  // unlatched pad floats and an external pull decides what the light does.
  // Terminal: a latched pad silently ignores every later write until the next
  // boot's begin() releases the hold, so nothing may light up after this.
  //
  // Coverage is narrower than every board, and a caller should not assume it:
  //   LEDC pads (X4 Pro)  both channels parked -- the case this exists for.
  //   Paper Mono          no pad; writes the M5PM1 PWM duty to 0 over I2C, so
  //                       it needs that bus alive where it is called.
  //   I2C LED drivers     nothing. Picco has no enable pad at all; EEGO A4's
  //                       LM3630A HWEN (GPIO12) is driven low but never
  //                       latched, so it still floats through sleep. Latching
  //                       it belongs in the SDK and is an open item.
  //   no frontlight       empty body.
  void prepareForDeepSleep();

  uint8_t brightness() const { return lastBrightness; }
  uint8_t warmth() const { return manager.colorTemperature(); }
  bool isOn() const { return lit; }

 private:
  HalFrontlight() = default;

  FrontlightManager manager;
  // The SDK represents off as brightness 0. Keep the selected brightness so
  // toggling back on restores it.
  uint8_t lastBrightness = 60;
  bool lit = false;

  static HalFrontlight instance;
};

#define Frontlight HalFrontlight::getInstance()
