#include "Tarot.h"

#include "tarot_oled/tarot_cards.h"
#include "tarot_oled/tarot_readings.h"

namespace {
enum class Screen { Introduction, CardBack, Reveal, Reading, ReadingActions };
Screen screen = Screen::Introduction;
int lastCardIndex = -1;
const char* nextReadingPage = nullptr;

void drawCentered(const char* text, int baseline) {
  const int x = (u8g2.getDisplayWidth() - u8g2.getStrWidth(text)) / 2;
  u8g2.drawStr(x, baseline, text);
}

void drawCardTitle(const TarotBitmap& card, int baseline) {
  drawCentered(card.titleLines[0], baseline);
  if (card.titleLines[1]) {
    drawCentered(card.titleLines[1], baseline + 11);
  }
}

void drawUprightArtwork(const TarotBitmap& card, int top) {
  // Undo the stored clockwise rotation. XBM packs each row LSB first.
  const int left = (u8g2.getDisplayWidth() - card.height) / 2;
  const int stride = (card.width + 7) / 8;
  for (int y = 0; y < card.height; ++y) {
    for (int x = 0; x < card.width; ++x) {
      const uint8_t bits = pgm_read_byte(card.bits + y * stride + x / 8);
      if (bits & (1 << (x % 8))) {
        u8g2.drawPixel(left + y, top + card.width - 1 - x);
      }
    }
  }
}

void showIntroduction() {
  screen = Screen::Introduction;
  nextReadingPage = nullptr;
  u8g2.clearBuffer();
  drawCentered("Welcome,", 22);
  drawCentered("seeker.", 34);
  drawCentered("Draw a", 56);
  drawCentered("tarot card", 68);
  drawCentered("and read", 80);
  drawCentered("its tale.", 92);
  drawCentered("4 OK", 120);
  u8g2.sendBuffer();
}

void showCardBack() {
  screen = Screen::CardBack;
  nextReadingPage = nullptr;
  u8g2.clearBuffer();
  drawUprightArtwork(tarot_card_back, 8);
  drawCentered("Press to", 104);
  drawCentered("draw a", 115);
  drawCentered("card", 126);
  u8g2.sendBuffer();
}

void drawCard() {
  int cardIndex;
  if (lastCardIndex < 0) {
    cardIndex = random(tarot_major_arcana_count);
  } else {
    // Draw from one fewer index and skip the previous card.
    cardIndex = random(tarot_major_arcana_count - 1);
    if (cardIndex >= lastCardIndex) {
      ++cardIndex;
    }
  }

  lastCardIndex = cardIndex;
  screen = Screen::Reveal;
  const TarotBitmap& card = tarot_major_arcana[cardIndex];
  u8g2.clearBuffer();
  drawUprightArtwork(card, 4);
  drawCardTitle(card, 98);
  drawCentered("4 Read", 124);
  u8g2.sendBuffer();
}

void showReadingPage(const char* text) {
  u8g2.clearBuffer();
  drawCardTitle(tarot_major_arcana[lastCardIndex], 11);

  // The 6x10 font fits ten characters across the 64-pixel display.
  constexpr size_t columns = 10;
  for (int baseline = 35; baseline <= 95 && *text; baseline += 10) {
    size_t length = 0;
    size_t lastSpace = 0;
    while (length < columns && text[length] && text[length] != '\n') {
      if (text[length] == ' ') {
        lastSpace = length;
      }
      ++length;
    }
    if (length == columns && text[length] && text[length] != ' ' &&
        text[length] != '\n' && lastSpace > 0) {
      length = lastSpace;
    }

    char line[columns + 1];
    memcpy(line, text, length);
    line[length] = '\0';
    u8g2.drawStr(1, baseline, line);

    text += length;
    while (*text == ' ') {
      ++text;
    }
    if (*text == '\n') {
      ++text;
    }
  }

  nextReadingPage = text;
  if (*text) {
    screen = Screen::Reading;
    drawCentered("4 Next", 124);
  } else {
    screen = Screen::ReadingActions;
    drawCentered("4 Continue", 112);
    drawCentered("3 Exit", 124);
  }
  u8g2.sendBuffer();
}

}

void enterTarot() {
  showIntroduction();
}

void updateTarot(Input input) {
  if (screen == Screen::ReadingActions && input == Input::Secondary) {
    showIntroduction();
    return;
  }
  if (input != Input::Primary) {
    return;
  }

  switch (screen) {
    case Screen::Introduction:
      showCardBack();
      break;
    case Screen::CardBack:
      drawCard();
      break;
    case Screen::Reveal: {
      const char* reading = tarot_readings[lastCardIndex];
      showReadingPage(*reading ? reading : tarot_reading_placeholder);
      break;
    }
    case Screen::Reading:
      showReadingPage(nextReadingPage);
      break;
    case Screen::ReadingActions:
      showCardBack();
      break;
  }
}
