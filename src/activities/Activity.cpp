#include "Activity.h"

#include <I18n.h>
#include <Memory.h>

#include "ActivityManager.h"
#include "activities/util/ConfirmationActivity.h"
#include "activities/util/StatusPeekActivity.h"

void Activity::onEnter() { LOG_DBG("ACT", "Entering activity: %s", name.c_str()); }

void Activity::onExit() { LOG_DBG("ACT", "Exiting activity: %s", name.c_str()); }

void Activity::requestUpdate(bool immediate) { activityManager.requestUpdate(immediate); }

void Activity::requestUpdateAndWait() { activityManager.requestUpdateAndWait(); }

void Activity::onGoHome(HomeMenuItem item) { activityManager.goHome(item); }

void Activity::onSelectBook(const std::string& path) { activityManager.goToReader(path); }

void Activity::startActivityForResult(std::unique_ptr<Activity>&& activity, ActivityResultHandler resultHandler) {
  this->resultHandler = std::move(resultHandler);
  activityManager.pushActivity(std::move(activity));
}

void Activity::setResult(ActivityResult&& result) { this->result = std::move(result); }

void Activity::finish() { activityManager.popActivity(); }

bool Activity::handleHomeGesture() {
  // Leftmost quarter: the battery and clock band. The reader claims this
  // quarter itself (its band adds how far through the book you are, and it owns
  // a refresh cadence this has no equivalent of) and never reaches here, so
  // this is the version every other screen gets.
  if (mappedInput.wasStatusBarPeekSwipe()) {
    auto peek = makeUniqueNoThrow<StatusPeekActivity>(renderer, mappedInput);
    // DECLINE rather than claim a gesture that cannot be honoured: the manager
    // then takes the swipe as Home, which is what this quarter did before the
    // zones existed.
    if (!peek) {
      LOG_ERR("ACT", "OOM: status peek");
      return false;
    }
    mappedInput.resetHomeButtonInput();
    activityManager.pushActivity(std::move(peek));
    return true;
  }

  // Touch-only by construction: wasUsbTransferSwipe() needs a swipe, and it
  // self-guards on mass storage being built in, so a board without it leaves
  // this quarter to Home exactly as before.
  if (!mappedInput.wasUsbTransferSwipe()) return false;

  auto confirmation = makeUniqueNoThrow<ConfirmationActivity>(
      renderer, mappedInput, I18N.get(StrId::STR_USB_DRIVE), I18N.get(StrId::STR_USB_DRIVE_SWIPE_CONFIRM),
      I18N.get(StrId::STR_CANCEL), I18N.get(StrId::STR_USB_DRIVE));
  // DECLINE rather than claim a gesture that cannot be honoured: the manager
  // then takes the swipe as Home, which is what this quarter did before the
  // zones existed. Never silently swallow it.
  if (!confirmation) {
    LOG_ERR("ACT", "OOM: USB transfer confirmation");
    return false;
  }
  // The question must be answered, not tapped away: it was raised BY a swipe
  // whose own release lands near the edge. Back still closes it.
  confirmation->requireExplicitChoice();

  mappedInput.resetHomeButtonInput();
  startActivityForResult(std::move(confirmation), [](const ActivityResult& result) {
    // goToUsbDrive() self-guards on FREEINK_CAP_USB_MSC and defers through
    // replaceActivity(), so the screen underneath flushes its own state in
    // onExit() before the card is unmounted.
    if (!result.isCancelled) activityManager.goToUsbDrive();
  });
  return true;
}
