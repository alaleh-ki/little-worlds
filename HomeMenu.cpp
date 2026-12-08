#include "HomeMenu.h"

#include "ActionFooter.h"
#include "FlightGame.h"
#include "flight_assets/sirene_player.h"

namespace {
constexpr int coverWidth = 28;
constexpr int coverHeight = 27;
constexpr int coverStride = (coverWidth + 7) / 8;

// Jellyfish over a quiet seabed.
const uint8_t aquariumCover[] PROGMEM = {
  0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
  0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x80, 0x00, 0x00, 0xf8, 0x40, 0x01,
  0x00, 0xfe, 0x83, 0x00, 0x00, 0xff, 0x07, 0x00, 0x80, 0xff, 0x0f, 0x00,
  0x80, 0xff, 0x4f, 0x00, 0x00, 0xff, 0x07, 0x00, 0x20, 0xfe, 0x03, 0x02,
  0x00, 0x92, 0x04, 0x00, 0x00, 0x09, 0x05, 0x00, 0x00, 0x09, 0x09, 0x00,
  0x00, 0x0a, 0x09, 0x00, 0x00, 0x92, 0x04, 0x00, 0x00, 0x92, 0x04, 0x00,
  0x04, 0x91, 0x00, 0x04, 0x08, 0x09, 0x01, 0x02, 0x48, 0x08, 0x41, 0x02,
  0x30, 0x08, 0x80, 0x01, 0x30, 0x00, 0x80, 0x01, 0x10, 0x00, 0x00, 0x01,
  0x3f, 0x00, 0x80, 0x0f, 0xc0, 0x27, 0x7c, 0x00, 0x00, 0x00, 0x00, 0x00,
};
// A crescent and guiding star framed by a single tarot card.
const uint8_t tarotCover[] PROGMEM = {
  0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x80, 0xff, 0x1f, 0x00,
  0x40, 0x00, 0x20, 0x00, 0x20, 0x00, 0x40, 0x00, 0x20, 0x07, 0x4e, 0x00,
  0x20, 0x01, 0x48, 0x00, 0x20, 0x01, 0x48, 0x02, 0x20, 0x00, 0x42, 0x00,
  0x20, 0x78, 0x42, 0x00, 0x24, 0x1c, 0x47, 0x00, 0x2e, 0xce, 0x5f, 0x00,
  0x24, 0x0e, 0x47, 0x00, 0x20, 0x0e, 0x42, 0x00, 0x20, 0x1e, 0x42, 0x00,
  0x20, 0xfc, 0x40, 0x02, 0x20, 0x78, 0x42, 0x07, 0x20, 0x00, 0x40, 0x02,
  0x20, 0x00, 0x40, 0x00, 0x28, 0x01, 0x48, 0x00, 0x20, 0x01, 0x48, 0x00,
  0x20, 0x07, 0x4e, 0x00, 0x20, 0x00, 0x40, 0x00, 0x40, 0x00, 0x20, 0x00,
  0x80, 0xff, 0x1f, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
};

struct GameCard {
  App app;
  const char* title;
  const char* subtitle;
  const uint8_t* cover;
  uint8_t nativeSize = 0;
};

static_assert(sizeof(aquariumCover) == coverStride * coverHeight, "Invalid Aquarium cover size");
static_assert(sizeof(tarotCover) == coverStride * coverHeight, "Invalid Tarot cover size");

constexpr GameCard games[] = {
  {App::Aquarium, "Aquarium", nullptr, aquariumCover},
  {App::Tarot, "Tarot", "Reader", tarotCover},
  {App::Flight, FlightTitle::firstLine, FlightTitle::secondLine, SirenePlayer::ink16, 16},
};
constexpr unsigned int gameCount = sizeof(games) / sizeof(games[0]);
unsigned int selected = 0;

void centerLabel(int center, int baseline, const char* text) {
  u8g2.drawStr(center - u8g2.getStrWidth(text) / 2, baseline, text);
}

void drawBackgroundStars() {
  u8g2.drawPixel(5, 15);
  u8g2.drawPixel(120, 20);
  u8g2.drawPixel(6, 33);
  u8g2.drawPixel(122, 34);
}

bool coverPixel(const uint8_t* cover, int x, int y) {
  const uint8_t bits = pgm_read_byte(cover + y * coverStride + x / 8);
  return bits & (1 << (x % 8));
}

void drawCover(const uint8_t* cover, int left, int top, int width, int height) {
  if (width == coverWidth && height == coverHeight) {
    u8g2.drawXBMP(left, top, coverWidth, coverHeight, cover);
    return;
  }
  // Keep thin outlines and tentacles visible when reducing the cover.
  for (int y = 0; y < height; ++y) {
    const int firstY = y * coverHeight / height;
    const int endY = (y + 1) * coverHeight / height;
    for (int x = 0; x < width; ++x) {
      const int firstX = x * coverWidth / width;
      const int endX = (x + 1) * coverWidth / width;
      bool lit = false;
      for (int sourceY = firstY; sourceY < endY && !lit; ++sourceY) {
        for (int sourceX = firstX; sourceX < endX && !lit; ++sourceX) {
          lit = coverPixel(cover, sourceX, sourceY);
        }
      }
      if (lit) {
        u8g2.drawPixel(left + x, top + y);
      }
    }
  }
}

void drawGameCard(const GameCard& card, int left, bool focused) {
  const int width = focused ? 42 : 36;
  const int height = focused ? 48 : 38;
  const int top = focused ? 8 : 13;
  const int center = left + width / 2;
  u8g2.setDrawColor(0);
  u8g2.drawBox(left, top, width, height);
  u8g2.setDrawColor(1);
  u8g2.drawFrame(left, top, width, height);

  const int artWidth = focused ? coverWidth : 20;
  const int artHeight = focused ? coverHeight : 20;
  const int artTop = top + (focused ? 2 : 1);
  if (card.nativeSize) {
    u8g2.drawXBMP(center - card.nativeSize / 2, artTop + (artHeight - card.nativeSize) / 2,
                  card.nativeSize, card.nativeSize, card.cover);
  } else {
    drawCover(card.cover, center - artWidth / 2, artTop, artWidth, artHeight);
  }

  if (focused) {
    u8g2.drawHLine(left + 3, top + 30, width - 6);
    u8g2.setFont(u8g2_font_4x6_tr);
  } else {
    u8g2.setFont(u8g2_font_3x5im_tr);
  }
  if (card.subtitle) {
    centerLabel(center, focused ? 47 : 42, card.title);
    centerLabel(center, focused ? 54 : 48, card.subtitle);
  } else {
    centerLabel(center, focused ? 51 : 45, card.title);
  }
}
}

void drawHomeMenu() {
  u8g2.clearBuffer();
  drawBackgroundStars();

  if (gameCount > 1) {
    drawGameCard(games[(selected + gameCount - 1) % gameCount], 3, false);
    drawGameCard(games[(selected + 1) % gameCount], 89, false);
  }
  drawGameCard(games[selected], 43, true);

  u8g2.setFont(u8g2_font_5x7_tr);
  centerLabel(64, 7, "LittleWorlds");
  drawActionFooter("Play", "Next");
  u8g2.setFont(u8g2_font_6x10_tr);
  u8g2.sendBuffer();
}

void advanceHomeSelection() {
  selected = (selected + 1) % gameCount;
  drawHomeMenu();
}

App selectedApp() {
  return games[selected].app;
}
