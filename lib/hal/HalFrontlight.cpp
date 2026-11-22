#include "HalFrontlight.h"

#include <Logging.h>

HalFrontlight HalFrontlight::instance;

void HalFrontlight::begin(const uint8_t brightness, const uint8_t warmth, const bool on) {
  // begin() runs the hardware probe (EEGO A4: an I2C ACK from the LM3630A at
  // 0x36) that decides present(), so it must come FIRST. Guarding on present()
  // before begin() would skip the probe forever and hide the light on units
  // that actually have one. begin() is inert on boards without a frontlight.
  manager.begin();
  if (!manager.present()) return;

  lastBrightness = brightness > 100 ? 100 : brightness;
  lit = on;
  // Brightness first: warmth applied at brightness 0 is an off write, which
  // puts the Picco LED driver in standby right before the on write.
  manager.setBrightness(lit ? lastBrightness : 0);
  manager.setColorTemperature(warmth > 100 ? 100 : warmth);
  LOG_INF("LIGHT", "Frontlight up: %u%% warm=%u%% %s", lastBrightness, manager.colorTemperature(), lit ? "on" : "off");
}

void HalFrontlight::setBrightness(const uint8_t percent) {
  lastBrightness = percent > 100 ? 100 : percent;
  if (lit) manager.setBrightness(lastBrightness);
}

void HalFrontlight::setWarmth(const uint8_t warmPercent) {
  manager.setColorTemperature(warmPercent > 100 ? 100 : warmPercent);
}

void HalFrontlight::setOn(const bool on) {
  if (on == lit) return;
  lit = on;
  manager.setBrightness(lit ? lastBrightness : 0);
}

void HalFrontlight::prepareForDeepSleep() {
  // Why a zero duty is not enough, and what this covers per board: see the
  // declaration, and FrontlightManager::prepareForDeepSleep() behind it.
  //
  // Deliberately NOT guarded on present(): that is an I2C probe result on EEGO
  // A4, unrelated to what a pad does in sleep, and the SDK call already gates
  // itself per board.
  manager.prepareForDeepSleep();
  // Keep the HAL's live state honest about hardware that is now parked. Nothing
  // runs after this today -- startDeepSleep() ends in a [[noreturn]] sleep -- but
  // isOn() must not report a light that can no longer be lit.
  lit = false;
}
