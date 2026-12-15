#include "StatusPeekBand.h"

#include <BoardConfig.h>
#include <GfxRenderer.h>
#include <HalClock.h>
#include <HalPowerManager.h>
#include <algorithm>
#include <cstdio>
#include "fontIds.h"

void drawStatusPeekBand(GfxRenderer& renderer, const char* progressText) {
  // 2.25x the font the status bar itself uses. drawScaledText() resamples the
  // glyph bitmap, so no larger face has to be loaded or shipped; the cost is
  // soft outlines, and less of it the lower this goes.
  //
  // Held as 8.8 fixed point rather than an integer multiplier so it can take a
  // fractional step like this one. Every field width, the band height and the
  // baseline derive from it, so it stays the only number to change.
  constexpr int PEEK_SCALE256 = 576;  // 2.25 * 256
  constexpr int PEEK_PADDING = 6;

  char battery[8];
  snprintf(battery, sizeof(battery), "%u%%", static_cast<unsigned>(powerManager.getBatteryPercentage()));

  // Always 12-hour h:mm with AM/PM, deliberately not SETTINGS.clockFormat, whose
  // default is 24-hour -- so for most readers this band and the configured status
  // bar show the same minute in two different formats. A board with no RTC leaves
  // the middle third blank rather than showing a placeholder.
  char clock[12] = "";
  const bool haveClock = halClock.isAvailable() && halClock.formatTime(clock, sizeof(clock), true);

  int marginTop, marginRight, marginBottom, marginLeft;
  renderer.getOrientedViewableTRBL(&marginTop, &marginRight, &marginBottom, &marginLeft);

  const int lineHeight = renderer.getLineHeight(SMALL_FONT_ID) * PEEK_SCALE256 / 256;
  int bandY = renderer.getScreenHeight() - marginBottom - lineHeight - PEEK_PADDING * 2;
  if (bandY < marginTop) bandY = marginTop;
  const int bandHeight = renderer.getScreenHeight() - marginBottom - bandY;
  if (bandHeight <= 0) return;
  renderer.fillRect(0, bandY, renderer.getScreenWidth(), bandHeight, false);

  const int baseline = bandY + PEEK_PADDING + renderer.getFontAscenderSize(SMALL_FONT_ID) * PEEK_SCALE256 / 256;

  // Keep the side fields out of a rounded corner, as drawStatusBar does.
  const int corner = BoardConfig::ACTIVE.bottomCornerRadius != 0 ? BoardConfig::ACTIVE.bottomCornerRadius
                                                                 : BoardConfig::ACTIVE.cornerRadius;
  const int leftX = std::max(marginLeft, corner) + PEEK_PADDING;
  const int rightEdge = renderer.getScreenWidth() - std::max(marginRight, corner) - PEEK_PADDING;

  renderer.drawScaledText(SMALL_FONT_ID, battery, EpdFontFamily::REGULAR, leftX, baseline, PEEK_SCALE256);
  if (haveClock) {
    const int clockWidth = renderer.getScaledTextWidth(SMALL_FONT_ID, clock, EpdFontFamily::REGULAR, PEEK_SCALE256);
    renderer.drawScaledText(SMALL_FONT_ID, clock, EpdFontFamily::REGULAR, (renderer.getScreenWidth() - clockWidth) / 2,
                            baseline, PEEK_SCALE256);
  }
  if (progressText && *progressText) {
    const int progressWidth =
        renderer.getScaledTextWidth(SMALL_FONT_ID, progressText, EpdFontFamily::REGULAR, PEEK_SCALE256);
    renderer.drawScaledText(SMALL_FONT_ID, progressText, EpdFontFamily::REGULAR, rightEdge - progressWidth, baseline,
                            PEEK_SCALE256);
  }
}
