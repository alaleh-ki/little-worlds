#include "Tarot.h"

#include "tarot_oled/tarot_cards.h"
#include "tarot_oled/tarot_readings.h"

namespace {
enum class Screen { Orientation, Welcome, Introduction, CardBack, RevealAnimation, Reveal, Reading, ReadingActions };
Screen screen = Screen::Introduction;
int lastCardIndex = -1;
const char* nextReadingPage = nullptr;

constexpr unsigned long frameMs = 60;
constexpr unsigned long orientationLeadMs = 60;
constexpr unsigned long orientationTurnMs = 780;
constexpr unsigned long orientationPortraitMs = orientationLeadMs + orientationTurnMs;
constexpr unsigned long orientationMs = orientationPortraitMs + 700;
constexpr unsigned long welcomeFrameMs = 100;
constexpr unsigned long welcomeMs = 15 * welcomeFrameMs;
constexpr unsigned long greetingStepMs = 120;
constexpr unsigned long revealTurnMs = 420;
constexpr unsigned long revealFullSizeMs = 900;
constexpr unsigned long revealEndMs = 1260;
constexpr int revealTop = 4;
unsigned long animationStartedAt = 0;
unsigned long lastFrameAt = 0;
uint8_t greetingPhase = 3;

void resetAnimation(unsigned long now) {
  animationStartedAt = now;
  lastFrameAt = now;
  greetingPhase = 3;
}

void drawSparkle(int x, int y, bool cross) {
  u8g2.drawPixel(x, y);
  if (cross) {
    u8g2.drawPixel(x - 1, y);
    u8g2.drawPixel(x + 1, y);
    u8g2.drawPixel(x, y - 1);
    u8g2.drawPixel(x, y + 1);
  }
}

struct Twinkle {
  uint8_t x, y, start, lifetime;
};

void drawCentered(const char* text, int baseline) {
  const int x = (u8g2.getDisplayWidth() - u8g2.getStrWidth(text)) / 2;
  u8g2.drawStr(x, baseline, text);
}

void drawOrientationFrame(unsigned long elapsed) {
  struct Point { int x, y; };
  // Cosine and sine in units of 1/128, from landscape to a quarter turn.
  constexpr Point angles[] = {
    {128, 0}, {127, 15}, {124, 31}, {120, 45}, {113, 59}, {105, 73},
    {96, 85}, {85, 96}, {73, 105}, {59, 113}, {45, 120}, {31, 124},
    {15, 127}, {0, 128},
  };
  constexpr Point outline[] = {{-17, -10}, {17, -10}, {17, 10}, {-17, 10}};
  constexpr Point screenOutline[] = {{-12, -7}, {13, -7}, {13, 7}, {-12, 7}};
  constexpr Point arrow[] = {{91, 39}, {96, 36}, {100, 31}, {101, 25}, {99, 20}};
  const bool portrait = elapsed >= orientationPortraitMs;
  const unsigned long turnElapsed = elapsed > orientationLeadMs ? elapsed - orientationLeadMs : 0;
  const Point angle = angles[portrait ? orientationTurnMs / frameMs : turnElapsed / frameMs];
  const auto rotate = [angle](Point point) -> Point {
    return {62 + (point.x * angle.x + point.y * angle.y) / 128,
            26 + (point.y * angle.x - point.x * angle.y) / 128};
  };
  const auto drawOutline = [&rotate](const Point (&corners)[4]) {
    for (uint8_t i = 0; i < 4; ++i) {
      const Point start = rotate(corners[i]);
      const Point end = rotate(corners[(i + 1) % 4]);
      u8g2.drawLine(start.x, start.y, end.x, end.y);
    }
  };

  u8g2.clearBuffer();
  drawOutline(outline);
  drawOutline(screenOutline);
  const Point button = rotate({-15, 0});
  u8g2.drawPixel(button.x, button.y);
  if (!portrait) {
    for (uint8_t i = 1; i < sizeof(arrow) / sizeof(arrow[0]); ++i) {
      u8g2.drawLine(arrow[i - 1].x, arrow[i - 1].y, arrow[i].x, arrow[i].y);
    }
    u8g2.drawLine(99, 20, 98, 25);
    u8g2.drawLine(99, 20, 104, 22);
  }
  drawCentered(portrait ? "...to portrait mode!" : "Turn your world...", 60);
  u8g2.sendBuffer();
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

void drawWelcomeFrame(unsigned long elapsed) {
  // Early marks span the screen. Later marks cluster around the title.
  constexpr Twinkle twinkles[] = {
    {7, 17, 0, 4}, {51, 104, 0, 5}, {22, 111, 1, 3}, {57, 34, 1, 4},
    {11, 89, 2, 4}, {39, 19, 3, 5}, {6, 48, 4, 4}, {55, 85, 5, 4},
    {17, 41, 6, 4}, {45, 93, 7, 4}, {52, 48, 8, 4}, {10, 68, 8, 5},
    {29, 47, 9, 4}, {20, 84, 10, 4}, {56, 70, 11, 4}, {39, 81, 11, 3},
    {44, 49, 12, 3}, {27, 85, 12, 3},
  };
  const unsigned long frame = elapsed / welcomeFrameMs;
  u8g2.clearBuffer();
  if (frame >= 4) {
    drawCentered("Tarot", 60);
    drawCentered("Reader", 73);
  }
  for (const Twinkle& twinkle : twinkles) {
    if (frame >= twinkle.start && frame < twinkle.start + twinkle.lifetime) {
      drawSparkle(twinkle.x, twinkle.y, frame == twinkle.start + 1);
    }
  }
  u8g2.sendBuffer();
}

constexpr char greeting[] = "seeker.";

void drawGreetingSparkle(bool cross) {
  const int width = u8g2.getStrWidth(greeting);
  const int x = (u8g2.getDisplayWidth() + width) / 2 + 3;
  drawSparkle(x, 30, cross);
}

void showIntroduction(unsigned long now) {
  resetAnimation(now);
  screen = Screen::Introduction;
  nextReadingPage = nullptr;
  u8g2.clearBuffer();
  drawCentered("Welcome,", 22);
  drawCentered(greeting, 34);
  drawCentered("Draw a", 56);
  drawCentered("tarot card", 68);
  drawCentered("and read", 80);
  drawCentered("its tale.", 92);
  drawCentered("4 OK", 120);
  greetingPhase = 0;
  drawGreetingSparkle(false);
  u8g2.sendBuffer();
}

void updateGreeting(unsigned long now) {
  if (greetingPhase == 3) {
    return;
  }
  const unsigned long step = (now - animationStartedAt) / greetingStepMs;
  const uint8_t phase = step >= 3 ? 3 : step;
  if (phase == greetingPhase) {
    return;
  }
  if (!(greetingPhase == 0 && phase == 2)) {
    u8g2.setDrawColor(0);
    drawGreetingSparkle(greetingPhase == 1);
    u8g2.setDrawColor(1);
    if (phase < 3) {
      drawGreetingSparkle(phase == 1);
    }
    u8g2.sendBuffer();
  }
  greetingPhase = phase;
}

void showCardBack() {
  resetAnimation(0);
  screen = Screen::CardBack;
  nextReadingPage = nullptr;
  u8g2.clearBuffer();
  drawUprightArtwork(tarot_card_back, 8);
  drawCentered("Press to", 104);
  drawCentered("draw a", 115);
  drawCentered("card", 126);
  u8g2.sendBuffer();
}

void drawScaledArtwork(const TarotBitmap& card, int width, int height) {
  const int left = (u8g2.getDisplayWidth() - width) / 2;
  const int top = revealTop + (card.width - height) / 2;
  if (width <= 2) {
    u8g2.drawBox(left, top, width, height);
    return;
  }

  const int stride = (card.width + 7) / 8;
  for (int y = 0; y < height; ++y) {
    // Sample at pixel centers, then undo the stored clockwise rotation.
    const int sy = (2 * y + 1) * card.width / (2 * height);
    const int storedX = card.width - 1 - sy;
    for (int x = 0; x < width; ++x) {
      const int sx = (2 * x + 1) * card.height / (2 * width);
      const uint8_t bits = pgm_read_byte(card.bits + sx * stride + storedX / 8);
      if (bits & (1 << (storedX % 8))) {
        u8g2.drawPixel(left + x, top + y);
      }
    }
  }
}

void drawRevealTwinkles(unsigned long frame, int width) {
  // The inner marks only show while their positions are clear of the card.
  constexpr Twinkle twinkles[] = {
    {5, 17, 0, 4}, {58, 26, 0, 5}, {4, 65, 2, 5}, {59, 73, 4, 5},
    {12, 31, 5, 4}, {48, 55, 6, 5}, {17, 70, 7, 5}, {56, 39, 9, 5},
    {13, 51, 10, 5}, {61, 64, 12, 5}, {5, 28, 14, 5},
    {57, 21, 14, 6}, {6, 75, 14, 5},
  };
  const int left = (u8g2.getDisplayWidth() - width) / 2;
  for (const Twinkle& twinkle : twinkles) {
    if (frame >= twinkle.start && frame < twinkle.start + twinkle.lifetime) {
      const bool cross = frame == twinkle.start + 1;
      const int radius = cross ? 1 : 0;
      if (twinkle.x + radius < left || twinkle.x - radius >= left + width) {
        drawSparkle(twinkle.x, twinkle.y, cross);
      }
    }
  }
}

void drawRevealFrame(unsigned long elapsed) {
  struct Size { uint8_t width, height; };
  constexpr Size receding[] = {
    {46, 81}, {44, 79}, {40, 76}, {34, 72}, {26, 67}, {17, 62}, {8, 58},
  };
  constexpr Size returning[] = {
    {2, 55}, {6, 57}, {13, 61}, {21, 65},
    {29, 70}, {36, 74}, {42, 78}, {45, 80},
  };
  const TarotBitmap& card = tarot_major_arcana[lastCardIndex];
  int width = card.height;
  u8g2.clearBuffer();
  if (elapsed < revealTurnMs) {
    const Size size = receding[elapsed / frameMs];
    width = size.width;
    drawScaledArtwork(tarot_card_back, width, size.height);
  } else if (elapsed < revealFullSizeMs) {
    const Size size = returning[(elapsed - revealTurnMs) / frameMs];
    width = size.width;
    drawScaledArtwork(card, width, size.height);
  } else {
    drawUprightArtwork(card, revealTop);
  }
  drawRevealTwinkles(elapsed / frameMs, width);
  u8g2.sendBuffer();
}

void startReveal(unsigned long now) {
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
  resetAnimation(now);
  screen = Screen::RevealAnimation;
  drawRevealFrame(0);
}

void showReveal() {
  resetAnimation(0);
  screen = Screen::Reveal;
  const TarotBitmap& card = tarot_major_arcana[lastCardIndex];
  u8g2.clearBuffer();
  drawUprightArtwork(card, revealTop);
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

void enterTarot(unsigned long now) {
  resetAnimation(now);
  nextReadingPage = nullptr;
  screen = Screen::Orientation;
  drawOrientationFrame(0);
}

void exitTarot() {
  resetAnimation(0);
  nextReadingPage = nullptr;
  screen = Screen::Introduction;
}

void updateTarot(unsigned long now, Input input) {
  const unsigned long elapsed = now - animationStartedAt;
  if (screen == Screen::Orientation) {
    if (elapsed >= orientationMs) {
      // Suppress a press already sampled during the intro, even mid-debounce.
      discardInput(true);
      prepareDisplay(U8G2_R1);
      resetAnimation(now);
      screen = Screen::Welcome;
      drawWelcomeFrame(0);
    } else if (lastFrameAt - animationStartedAt < orientationPortraitMs &&
               now - lastFrameAt >= frameMs) {
      lastFrameAt = now;
      drawOrientationFrame(elapsed);
    }
    return;
  }
  if (screen == Screen::Welcome) {
    if (input == Input::Primary || elapsed >= welcomeMs) {
      showIntroduction(now);
    } else if (now - lastFrameAt >= welcomeFrameMs) {
      lastFrameAt = now;
      drawWelcomeFrame(elapsed);
    }
    return;
  }
  if (screen == Screen::RevealAnimation) {
    // Cancel pending individual presses while leaving chord detection active.
    discardInput();
    if (now - lastFrameAt >= frameMs) {
      if (elapsed >= revealEndMs) {
        showReveal();
      } else {
        lastFrameAt = now;
        drawRevealFrame(elapsed);
      }
    }
    return;
  }
  if (screen == Screen::ReadingActions && input == Input::Secondary) {
    showIntroduction(now);
    return;
  }
  if (input != Input::Primary) {
    if (screen == Screen::Introduction) {
      updateGreeting(now);
    }
    return;
  }

  switch (screen) {
    case Screen::Orientation:
    case Screen::Welcome:
    case Screen::RevealAnimation:
      break;
    case Screen::Introduction:
      showCardBack();
      break;
    case Screen::CardBack:
      startReveal(now);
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
