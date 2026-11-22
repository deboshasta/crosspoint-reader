#pragma once

#include <HalGPIO.h>

#include "util/HomeButtonInput.h"
#include "util/RemoteButtonInput.h"

class GfxRenderer;
namespace freeink {
namespace ui {
enum class ScreenEdge : uint8_t;
}
}  // namespace freeink

class MappedInputManager {
 public:
  enum class Button {
    Back,
    Confirm,
    Left,
    Right,
    Up,
    Down,
    Power,
    PageBack,
    PageForward,
    NavNext,
    NavPrevious,
    ScreenLeft,
    ScreenRight,
    ScreenUp,
    ScreenDown
  };
  enum class SwipeDir { None, Left, Right, Up, Down };

  struct Labels {
    const char* btn1;
    const char* btn2;
    const char* btn3;
    const char* btn4;
  };

  MappedInputManager(HalGPIO& gpio, const GfxRenderer& renderer) : gpio(gpio), renderer(renderer) {}

  // Blocking transfer loops pump physical input themselves. Defer configured
  // Home-key actions so the next main-loop pass can dispatch them, while the
  // current action remains available for immediate Home cancellation.
  // sideDoubleTapEnabled: whether a left side-button double-tap may be decoded
  // this pass. A parameter rather than stored state because update() has six
  // callers -- this loop plus five blocking transfer pumps -- and the value is
  // known on the line above the call, so the pumps default to off instead of
  // inheriting the main loop's last value. The main loop owns the policy
  // because it needs the activity state, which this class cannot ask for
  // without a cycle; the decode is here so no early return can swallow a
  // release edge.
  void update(bool deferHomeButtonAction = false, bool sideDoubleTapEnabled = false) const;
#if FREEINK_CAP_TOUCH
  // X4 Pro delays a single power click until its frontlight double-click window
  // expires. The main loop supplies that one-frame event here.
  void setPowerConfirmClickFrame(const bool clicked) { powerConfirmClickFrame = clicked; }
#endif
  bool injectRemoteClick(RemoteButton button);
  bool hasRemoteClick() const { return remoteInput.button != RemoteButton::None; }
  bool wasPressed(Button button) const;
  bool wasReleased(Button button) const;
  // Release edge of a side button assigned `action` (CrossPointSettings::
  // SIDE_*). For actions mapButton cannot carry, such as Sleep; shares the
  // Left/Right-to-contact resolution with page mapping.
  bool wasSideButtonActionReleased(uint8_t action) const;
  // One-shot threshold event while the button is down; consumes its release.
  bool wasLongPressed(Button button, unsigned long thresholdMs) const;
  bool consumeSuppressedRelease() const;
  bool isPressed(Button button) const;
  bool hasTouch() const;
  bool wasScreenTapped(int& x, int& y) const;
  // Immediate press edge for drag handles, without the row-selection dwell.
  bool wasScreenTouchPressed(int& x, int& y) const;
  bool wasScreenTouchDown(int& x, int& y) const;
  // One-shot long-press from the SDK touch classifier, fired WHILE the finger
  // is still down (stationary contact held past the SDK threshold). Consuming
  // it suppresses the remainder of the contact — its continued hold and its
  // release edge — so the ensuing finger lift can't also tap-dismiss the popup
  // the long-press opened. The SDK owns that latch and self-clears it once the
  // contact ends.
  // keepContact leaves the contact live instead, so the same finger can carry
  // straight on into a drag (reader word selection). The caller then owns the
  // rest of the contact and must call suppressScreenTouchContact() on any path
  // that does not consume it.
  bool wasScreenLongPress(int& x, int& y, bool keepContact = false) const;
  bool isScreenTouchHeld(int& x, int& y) const;
  // Drop the remainder of the current contact (see wasScreenLongPress).
  void suppressScreenTouchContact() const;
  // Raw release edge, also true when the contact ended in a swipe or drag-off
  // (which wasScreenTapped never reports). InputSnapshot builders forward it
  // off-target so FreeInkUI routing clears its pressed-element state.
  bool wasScreenTouchReleased() const;

  // Combined touch interaction for a band of equal rows with caller-supplied
  // geometry — the shared hit-test for lists the theme helpers above do not
  // cover (custom row heights, option prompts, menus). Down = a held
  // tap-candidate is on a row (update the selection highlight); Tap = a tap
  // released on one (activate). rowHeight limits the hit to the top rowHeight
  // px of each step (0 = the full step, no gap band).
  enum class RowTouch : uint8_t { None, Down, Tap };
  RowTouch rowTouch(int& row, int top, int rowStep, int rowCount, int xStart = 0, int xEnd = INT32_MAX,
                    int rowHeight = 0) const;
  // Horizontal variant for side-by-side button pairs (confirmation prompts).
  RowTouch colTouch(int& col, int left, int colStep, int colCount, int yStart, int yEnd, int colWidth = 0) const;

  SwipeDir wasSwipe(int* startX = nullptr, int* startY = nullptr) const;
  // Back = left-to-right swipe anchored at the left edge. Public so swipe-mode
  // page turns (reader) can exclude it from a plain SwipeDir::Right.
  bool wasBackGesture() const;
  // EVERY touch board uses the WHOLE bottom edge for Home -- a home-key board
  // answers to its key as well -- and the two tests below only ever REFINE
  // that: each reports that a swipe started in its quarter, and a caller that
  // declines leaves the swipe as Home. Deliberate -- this predicate has
  // several consumers, so a quarter no screen claims has to keep going Home
  // rather than become a dead strip of the edge.
  bool wasHomeGesture() const;
  // Did a bottom-edge up swipe start in the leftmost quarter? On a board with no
  // home key this is the ONLY route to the status bar reading, since the Home
  // Button settings rows are not emitted there; on a home-key board it is a
  // second route beside the ShowStatusBar key action. Answered by
  // EpubReaderActivity::handleHomeGesture(), which declines when it cannot
  // paint, so Home still runs.
  bool wasStatusBarPeekSwipe() const;
  // Did a bottom-edge up swipe start in the rightmost quarter? False on builds
  // with no USB mass storage, where nothing could claim it. Answered by EpubReaderActivity::handleHomeGesture() and nowhere
  // else: entering USB Drive unmounts the SD card and leaving it reboots, so
  // it asks first, and the reader is the only screen that can both ask and
  // put the reader back where it was on a cancel. Every other screen leaves
  // this quarter as plain Home.
  bool wasUsbTransferSwipe() const;
  // Configured one-frame action, independent of the gesture that triggered it.
  HomeButtonAction homeButtonAction() const { return homeAction; }
  void resetHomeButtonInput() const {
    homeButtonInput.reset();
    // The side decoder is a sibling of the same type: clearing one and not the
    // other would leave the class inconsistent. update()'s ineligible branch
    // covers it in practice, so this is for the reader, not for a live bug.
    leftSideInput.reset();
    deferredHomeAction = HomeButtonAction::Ignore;
  }
  bool wasMenuGesture() const;
  // Bottom-edge up-swipe as the reader-menu gesture (SHOW_READER_MENU's Swipe
  // Up option). UNREACHABLE as of the three-way bottom-edge split: the edge is
  // the Home gesture on every touch board now, and ActivityManager::loop() acts
  // on that and returns before the reader's loop runs, which is where ReaderUtils
  // reads this. The settings row still exists and now does nothing. Kept so the
  // dead path stays visible rather than deleted from under a live setting.
  bool wasReaderMenuSwipeUp() const;
  // Top-edge down-swipe opens the control center on touch boards.
  // ActivityManager consumes it before activity input.
  bool wasLightPanelGesture() const;
  unsigned long getHeldTime() const;
  const GfxRenderer& getRenderer() const { return renderer; }
  Labels mapLabels(const char* back, const char* confirm, const char* previous, const char* next) const;
  // Maps four screen-direction labels onto the two physical front-button roles
  // using the same live-orientation transform as ScreenLeft/Right/Up/Down.
  Labels mapDirectionalLabels(const char* back, const char* confirm, const char* left, const char* right,
                              const char* up, const char* down) const;
  // Returns the raw front button index that was pressed this frame (or -1 if none).
  int getPressedFrontButton() const;

  // True when the control axis is flipped relative to the physical buttons: always on touch boards,
  // or when button-only boards opt in, while the screen is currently INVERTED / LANDSCAPE_CCW.
  [[nodiscard]] bool isNavDirectionSwapped() const;

 private:
  HalGPIO& gpio;
  // Logical-to-physical button mapping depends on what the user is actually looking at: when the
  // screen is rendered rotated, the directional buttons must flip to match. The renderer is the only
  // authority on the *live* orientation (the reader rotates it and restores portrait on exit), so we
  // read it here instead of CrossPointSettings.orientation, which is just the persisted reader
  // preference and stays "rotated" even while portrait UI like home/settings is on screen.
  const GfxRenderer& renderer;

  Button mapScreenDirection(Button button) const;
  Labels mapFrontLabels(const char* back, const char* confirm, const char* left, const char* right) const;
  bool mapButton(Button button, bool (HalGPIO::*fn)(uint8_t) const) const;
  // True when a side button assigned `action` satisfies `fn`. Either or both
  // buttons may carry the same action, and which contact is "Left" follows the
  // orientation policy.
  bool sideButtonFor(uint8_t action, bool (HalGPIO::*fn)(uint8_t) const) const;
  // Which contact is "Left"/"Right" under the live orientation policy, as a
  // BUTTON index (HalGPIO::BTN_*), not a GPIO pin. Shared so page turns and the
  // left double-tap can never disagree about it; the swap itself lives in
  // leftSideButton() alone.
  uint8_t leftSideButton() const;
  uint8_t rightSideButton() const;
  // SDK edge classification (fui::edgeSwipe) + the shared decode/held-time
  // bookkeeping; the wrappers below give each edge its board meaning. startX
  // optionally reports where the swipe began, for callers that divide one edge
  // into zones; same spelling as wasSwipe() above.
  bool wasEdgeSwipe(freeink::ui::ScreenEdge edge, int* startX = nullptr) const;
  bool wasTopEdgeDownSwipe() const;
  bool wasBottomEdgeUpSwipe() const;
  // Fetch the pending swipe (if any) and map both endpoints to logical screen coords
  bool decodeSwipe(int& sx, int& sy, int& ex, int& ey) const;
#if FREEINK_CAP_TOUCH
  bool wasPowerConfirmClick() const;
#endif
  void rememberTouchHeldTime() const;
  void suppressNextRelease(Button button) const;

  mutable RemoteButtonInput remoteInput;
  mutable HomeButtonInput homeButtonInput;
  // Same decoder as the Home key, on the left side contact. Its tap and
  // long-press actions are always Ignore, so only the double tap resolves.
  mutable HomeButtonInput leftSideInput;
  mutable HomeButtonAction homeAction = HomeButtonAction::Ignore;
  mutable HomeButtonAction deferredHomeAction = HomeButtonAction::Ignore;
  mutable bool touchHeldOverrideValid = false;
  mutable unsigned long touchHeldOverrideMs = 0;
  mutable unsigned long touchHeldOverrideAt = 0;
  mutable uint16_t longPressFiredButtons = 0;
  mutable uint16_t suppressedReleaseButtons = 0;
#if FREEINK_CAP_TOUCH
  bool powerConfirmClickFrame = false;
#endif
};
