#pragma once

#include "activities/Activity.h"

// The battery and clock band for every screen that is NOT the reader, raised by
// a swipe up from the bottom-left corner.
//
// It is a pushed activity rather than something each screen paints, for one
// reason: the band has to clear itself after a few seconds, and that needs a
// tick. Activities override loop() without chaining, so a timer on the base
// class would never run; the manager's own loop would run it, but putting it
// there means every screen pays for a feature almost none of them use. Popping
// an activity already makes the manager re-render what it reveals, which is
// exactly the repaint that takes the band away -- so the stack gives us both
// the tick and the cleanup for free.
//
// The reader does NOT use this: it paints the band into its own page buffer so
// it can add how far through the book you are, and it owns a refresh cadence
// this has no equivalent of. Both draw through drawStatusPeekBand() so the two
// cannot drift into showing different bands for one gesture.
class StatusPeekActivity final : public Activity {
  unsigned long shownAt = 0;

 public:
  StatusPeekActivity(GfxRenderer& renderer, MappedInputManager& mappedInput)
      : Activity("StatusPeek", renderer, mappedInput) {}

  void onEnter() override;
  void loop() override;
};
