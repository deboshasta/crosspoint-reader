#pragma once
#include <functional>
#include <string>

#include "activities/Activity.h"
#include "components/OptionPopup.h"

class ConfirmationActivity : public Activity {
 private:
  // Input data
  std::string heading;
  std::string body;
  std::string cancelLabel;
  std::string confirmLabel;

  OptionPopup confirmPopup;

 public:
  ConfirmationActivity(GfxRenderer& renderer, MappedInputManager& mappedInput, const std::string& heading,
                       const std::string& body, const std::string& cancelLabel = {},
                       const std::string& confirmLabel = {});

  // Forwarded to the popup; see OptionPopup::requireExplicitChoice(). Set it
  // BEFORE the activity is started: onEnter() shows the popup, and activate()
  // does not reset the flag. Only the bottom-edge USB prompt uses it, because
  // that one is raised by a swipe; the delete confirmations keep tap-away.
  void requireExplicitChoice() { confirmPopup.requireExplicitChoice(); }

  void onEnter() override;
  void loop() override;
  void render(RenderLock&& lock) override;
};
