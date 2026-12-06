#include "HomeMenu.h"

#include "Hardware.h"

namespace {
const uint8_t fishIcon[] PROGMEM = {
  0x00, 0x00, 0xe0, 0x00, 0xf8, 0x01, 0x7c, 0x43,
  0xfc, 0x67, 0xfe, 0x3f, 0xfe, 0x1f, 0xfc, 0x67,
  0xf8, 0x43, 0xe0, 0x01, 0x00, 0x00, 0x00, 0x00,
};
const uint8_t tarotIcon[] PROGMEM = {
  0xf0, 0x07, 0x10, 0x04, 0x10, 0x34, 0x50, 0x04,
  0xf0, 0x05, 0x50, 0x04, 0x10, 0x04, 0x10, 0x04,
  0x10, 0x04, 0xf0, 0x07, 0x06, 0x00, 0x00, 0x00,
};

struct GameCard {
  App app;
  const char* title;
  const char* subtitle;
  const uint8_t* icon;
};

const GameCard games[] = {
  {App::Aquarium, "Aquarium", nullptr, fishIcon},
  {App::Tarot, "Tarot", "Reader", tarotIcon},
};
constexpr unsigned int gameCount = sizeof(games) / sizeof(games[0]);
constexpr unsigned int cardsPerPage = 2;
unsigned int selected = 0;

void centerLabel(int center, int baseline, const char* text) {
  u8g2.drawStr(center - u8g2.getStrWidth(text) / 2, baseline, text);
}
}

void drawHomeMenu() {
  u8g2.clearBuffer();
  const unsigned int first = selected - selected % cardsPerPage;
  for (unsigned int slot = 0; slot < cardsPerPage && first + slot < gameCount; ++slot) {
    const unsigned int index = first + slot;
    const GameCard& card = games[index];
    const int left = 2 + slot * 64;
    const int center = left + 30;
    u8g2.drawFrame(left, 1, 60, 49);
    if (index == selected) {
      u8g2.drawFrame(left + 2, 3, 56, 45);
    }
    u8g2.drawXBMP(center - 8, 9, 16, 12, card.icon);
    centerLabel(center, card.subtitle ? 32 : 37, card.title);
    if (card.subtitle) {
      centerLabel(center, 43, card.subtitle);
    }
  }
  centerLabel(64, 62, "5 Next     4 Play");
  u8g2.sendBuffer();
}

void advanceHomeSelection() {
  selected = (selected + 1) % gameCount;
  drawHomeMenu();
}

App selectedApp() {
  return games[selected].app;
}
