#include "RustigTheme.h"

#include <GfxRenderer.h>
#include <HalStorage.h>
#include <I18n.h>

#include <algorithm>
#include <cstdio>
#include <string>
#include <vector>

#include "RecentBooksStore.h"
#include "components/UITheme.h"
#include "fontIds.h"

namespace {
constexpr int COVER_RADIUS = 8;
constexpr int COVER_TOP = 4;
constexpr int ROW_RADIUS = 16;
constexpr int ROW_PADDING = 20;
constexpr int BAR_WIDTH = 200;
constexpr int BAR_HEIGHT = 6;

void drawCenteredIn(const GfxRenderer& renderer, const int fontId, const Rect rect, const int y, const char* text,
                    const bool black, const EpdFontFamily::Style style) {
  const std::string line = renderer.truncatedText(fontId, text, rect.width, style);
  const int width = renderer.getTextWidth(fontId, line.c_str(), style);
  renderer.drawText(fontId, rect.x + (rect.width - width) / 2, y, line.c_str(), black, style);
}

// A plain black cover with the title, for books without cover art.
void drawTitleCover(const GfxRenderer& renderer, const Rect cover, const RecentBook& book) {
  constexpr int PADDING = 18;
  renderer.fillRoundedRect(cover.x, cover.y, cover.width, cover.height, COVER_RADIUS, Color::Black);
  const int lineHeight = renderer.getLineHeight(UI_12_FONT_ID);
  const auto lines =
      renderer.wrappedText(UI_12_FONT_ID, book.title.c_str(), cover.width - 2 * PADDING, 6, EpdFontFamily::BOLD);
  int y = cover.y + PADDING;
  for (const auto& line : lines) {
    renderer.drawText(UI_12_FONT_ID, cover.x + PADDING, y, line.c_str(), false, EpdFontFamily::BOLD);
    y += lineHeight;
  }
  if (book.author.empty()) return;
  const std::string author = renderer.truncatedText(SMALL_FONT_ID, book.author.c_str(), cover.width - 2 * PADDING);
  renderer.drawText(SMALL_FONT_ID, cover.x + PADDING,
                    cover.y + cover.height - PADDING - renderer.getLineHeight(SMALL_FONT_ID), author.c_str(), false);
}

bool drawCoverArt(const GfxRenderer& renderer, const RecentBook& book, const int centerX, const int y) {
  constexpr int height = RustigMetrics::values.homeCoverHeight;
  if (book.coverBmpPath.empty()) return false;
  HalFile file;
  if (!Storage.openFileForRead("HOME", UITheme::getCoverThumbPath(book.coverBmpPath, height), file)) return false;
  Bitmap bitmap(file);
  if (bitmap.parseHeaders() != BmpReaderError::Ok) return false;
  const int maxWidth = renderer.getScreenWidth() - 2 * RustigMetrics::values.contentSidePadding;
  const int width = std::min(renderer.bitmapWidth(bitmap), maxWidth);
  const Rect slot{centerX - width / 2, y, width, height};
  if (!BaseTheme::drawCoverThumbFill(renderer, bitmap, slot)) return false;
  renderer.maskRoundedRectOutsideCorners(slot.x, slot.y, slot.width, slot.height, COVER_RADIUS, Color::White);
  renderer.drawRoundedRect(slot.x, slot.y, slot.width, slot.height, 1, COVER_RADIUS, true);
  return true;
}

void drawProgress(const GfxRenderer& renderer, const Rect rect, const int y, const int progress) {
  char label[12];
  snprintf(label, sizeof(label), "%d%%", progress);
  constexpr int GAP = 12;
  const int labelWidth = renderer.getTextWidth(SMALL_FONT_ID, label);
  const int x = rect.x + (rect.width - BAR_WIDTH - GAP - labelWidth) / 2;
  const int barY = y + (renderer.getLineHeight(SMALL_FONT_ID) - BAR_HEIGHT) / 2;
  renderer.fillRoundedRect(x, barY, BAR_WIDTH, BAR_HEIGHT, BAR_HEIGHT / 2, Color::LightGray);
  const int filled = BAR_WIDTH * std::clamp(progress, 0, 100) / 100;
  if (filled > 0) {
    renderer.fillRoundedRect(x, barY, std::max(filled, BAR_HEIGHT), BAR_HEIGHT, BAR_HEIGHT / 2, Color::Black);
  }
  renderer.drawText(SMALL_FONT_ID, x + BAR_WIDTH + GAP, y, label);
}
}  // namespace

int RustigTheme::getMenuRowHeight(const GfxRenderer&) const { return RustigMetrics::values.menuRowHeight; }

void RustigTheme::drawHeader(const GfxRenderer& renderer, const Rect rect, const char* title, const char* subtitle,
                             const bool backButton) const {
  // Home shows the title under the cover, so its short band only holds the battery.
  const bool homeBand = rect.height < RustigMetrics::values.headerHeight && !backButton;
  BaseTheme::drawHeader(renderer, rect, homeBand ? nullptr : title, subtitle, backButton);
}

void RustigTheme::drawButtonHints(GfxRenderer& renderer, const char* btn1, const char* btn2, const char* btn3,
                                  const char* btn4) const {
  if (buttonHintsHidden()) return;
  const GfxRenderer::Orientation orientation = renderer.getOrientation();
  renderer.setOrientation(GfxRenderer::Orientation::Portrait);

  constexpr int BUTTON_WIDTH = 92;
  constexpr int height = RustigMetrics::values.buttonHintsHeight;
  constexpr int narrowPositions[] = {40, 136, 252, 348};
  constexpr int widePositions[] = {57, 153, 283, 379};
  const int* positions = renderer.getScreenWidth() >= 528 ? widePositions : narrowPositions;
  const int top = renderer.getScreenHeight() - height;
  const bool grayscale = renderer.getRenderMode() != GfxRenderer::BW && !renderer.grayPlanesAreAbsolute();
  const char* labels[] = {btn1, btn2, btn3, btn4};
  for (int i = 0; i < 4; i++) {
    if (labels[i] == nullptr || labels[i][0] == '\0') continue;
    renderer.fillRect(positions[i], top, BUTTON_WIDTH, height, grayscale);
    if (!grayscale) drawHintLabel(renderer, SMALL_FONT_ID, labels[i], positions[i], BUTTON_WIDTH, top, height);
  }
  renderer.setOrientation(orientation);
}

void RustigTheme::drawButtonMenu(GfxRenderer& renderer, const Rect rect, const int buttonCount, const int selectedIndex,
                                 const std::function<std::string(int index)>& buttonLabel,
                                 const std::function<UIIcon(int index)>&) const {
  constexpr int rowHeight = RustigMetrics::values.menuRowHeight;
  const int x = rect.x + RustigMetrics::values.contentSidePadding;
  const int width = rect.width - 2 * RustigMetrics::values.contentSidePadding;
  const int textOffset = (rowHeight - renderer.getLineHeight(UI_12_FONT_ID)) / 2;
  for (int i = 0; i < buttonCount; ++i) {
    const int y = rect.y + i * (rowHeight + RustigMetrics::values.menuSpacing);
    const bool selected = i == selectedIndex;
    const auto style = selected ? EpdFontFamily::BOLD : EpdFontFamily::REGULAR;
    if (selected) renderer.fillRoundedRect(x, y, width, rowHeight, ROW_RADIUS, Color::Black);
    const std::string label =
        renderer.truncatedText(UI_12_FONT_ID, buttonLabel(i).c_str(), width - 3 * ROW_PADDING, style);
    renderer.drawText(UI_12_FONT_ID, x + ROW_PADDING, y + textOffset, label.c_str(), !selected, style);
    if (selected) {
      const int tipX = x + width - ROW_PADDING;
      const int midY = y + rowHeight / 2;
      renderer.drawLine(tipX - 7, midY - 7, tipX, midY, 3, false);
      renderer.drawLine(tipX - 7, midY + 7, tipX, midY, 3, false);
    }
  }
}

void RustigTheme::drawRecentBookCover(GfxRenderer& renderer, const Rect rect,
                                      const std::vector<RecentBook>& recentBooks, int, bool& coverRendered,
                                      bool& coverBufferStored, bool&, const std::function<bool()> storeCoverBuffer,
                                      const int progress) const {
  if (recentBooks.empty()) {
    const int y = rect.y + rect.height / 2;
    drawCenteredIn(renderer, UI_12_FONT_ID, rect, y - renderer.getLineHeight(UI_12_FONT_ID), tr(STR_NO_OPEN_BOOK), true,
                   EpdFontFamily::BOLD);
    drawCenteredIn(renderer, UI_10_FONT_ID, rect, y + 4, tr(STR_START_READING), true, EpdFontFamily::REGULAR);
    return;
  }
  // The snapshot holds the cover and its text, so a restored tile needs no drawing.
  if (coverRendered) return;

  const RecentBook& book = recentBooks.front();
  constexpr int coverHeight = RustigMetrics::values.homeCoverHeight;
  constexpr int coverWidth = coverHeight * 2 / 3;
  const int centerX = rect.x + rect.width / 2;
  const int coverY = rect.y + COVER_TOP;
  if (!drawCoverArt(renderer, book, centerX, coverY)) {
    drawTitleCover(renderer, Rect{centerX - coverWidth / 2, coverY, coverWidth, coverHeight}, book);
  }

  const int side = RustigMetrics::values.contentSidePadding;
  const Rect text{rect.x + side, rect.y, rect.width - 2 * side, rect.height};
  int y = coverY + coverHeight + 16;
  drawCenteredIn(renderer, UI_12_FONT_ID, text, y, book.title.c_str(), true, EpdFontFamily::BOLD);
  y += renderer.getLineHeight(UI_12_FONT_ID) + 2;
  if (!book.author.empty()) {
    drawCenteredIn(renderer, UI_10_FONT_ID, text, y, book.author.c_str(), true, EpdFontFamily::REGULAR);
    y += renderer.getLineHeight(UI_10_FONT_ID);
  }
  if (progress >= 0) drawProgress(renderer, text, y + 8, progress);

  coverBufferStored = storeCoverBuffer();
  coverRendered = coverBufferStored;
}
