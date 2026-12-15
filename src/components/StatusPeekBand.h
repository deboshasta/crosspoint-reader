#pragma once

class GfxRenderer;

// The oversized battery / clock band that a swipe up from the bottom-left
// corner raises. Shared so the reader and every other screen cannot drift into
// showing two different bands for one gesture.
//
// It paints straight into the framebuffer over whatever is already there and
// pushes no refresh of its own: the caller owns that, because the reader and a
// pushed activity settle the display in different ways.
//
// progressText is the right-hand field. Pass nullptr to leave it blank, which
// is what every screen outside the reader does: that field reports how far
// through a book you are, and off the page there is no book being displayed.
// The middle is left blank the same way on a board with no RTC.
void drawStatusPeekBand(GfxRenderer& renderer, const char* progressText);
