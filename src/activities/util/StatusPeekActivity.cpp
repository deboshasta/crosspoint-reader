#include "StatusPeekActivity.h"

#include <GfxRenderer.h>
#include <HalDisplay.h>

#include "activities/reader/ReaderUtils.h"
#include "components/StatusPeekBand.h"

void StatusPeekActivity::onEnter() {
  Activity::onEnter();

  // Deliberately no clearScreen(): the band paints OVER the screen that is
  // already there, the way the reader's does over its page. Clearing would
  // leave the menu underneath blank for the five seconds this is up.
  {
    RenderLock lock;  // the render task shares the framebuffer
    drawStatusPeekBand(renderer, nullptr);
    // HALF rather than FAST: at 2.25x the glyphs are large areas of solid
    // black, the worst case for a differential waveform, and the reader had to
    // force the same compromise for exactly this band. FULL would clear it more
    // completely still, at the cost of a full-screen flash twice over for a
    // five-second overlay.
    renderer.displayBuffer(HalDisplay::HALF_REFRESH);
  }

  // Started after it has painted, not before: the paint can block on the render
  // lock, and starting the clock first would spend part of the five seconds
  // waiting to become visible.
  shownAt = millis();
}

void StatusPeekActivity::loop() {
  // The timer is the only way out, matching the reader's band, which also
  // ignores input while it is up. Dismissing on the next touch is tempting and
  // wrong here: this is raised BY a swipe whose release is still in the input
  // snapshot on the first pass, so it would close itself immediately -- the
  // same trap FrontlightPanelActivity guards against with draggingSlider.
  if (millis() - shownAt >= ReaderUtils::STATUS_BAR_PEEK_DURATION_MS) finish();
}
