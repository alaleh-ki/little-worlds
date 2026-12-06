#include "FlightGame.h"

#include "ActionFooter.h"

namespace {
enum class Screen { Ready, Playing, GameOver };
Screen screen = Screen::Ready;

constexpr int screenWidth = 128;
constexpr int fieldTop = 11;
constexpr int fieldBottom = 63;
constexpr int jellyX = 28;
constexpr int startY = 37;
// The bell is the collision target. Animated tentacles are purely visual.
constexpr int bellHalfWidth = 3;
constexpr int bellHalfHeight = 2;
constexpr int obstacleWidth = 12;
constexpr int obstacleSpacing = 68;
constexpr int firstObstacleX = 109;
constexpr unsigned long stepMs = 20;
constexpr unsigned long renderMs = 45;
constexpr unsigned long maxSteps = 4;
constexpr int unitsPerPixel = 256;
constexpr int gravity = 17;
constexpr int flapVelocity = -300;
constexpr int maxFallVelocity = 340;
constexpr int initialObstacleSpeed = 155;
constexpr int obstacleSpeedIncrement = 10;
constexpr int spriteWidth = 12;
constexpr int spriteHeight = 10;
constexpr int spriteFrameBytes = ((spriteWidth + 7) / 8) * spriteHeight;
constexpr int bellAnchorY = 4;

// Flight-only XBM frames. Each row of the table is one complete frame.
// Both animations keep the bell centered while the tentacles move.
const uint8_t floatingFrames[][spriteFrameBytes] PROGMEM = {
  0xf0, 0x00, 0xf8, 0x01, 0xfc, 0x03, 0xfc, 0x03, 0xfc, 0x03, 0xf8, 0x01, 0x28, 0x01, 0x24, 0x02, 0x44, 0x02, 0x48, 0x01,
  0x60, 0x00, 0xf0, 0x00, 0xf8, 0x01, 0xfc, 0x03, 0xfc, 0x03, 0xf8, 0x01, 0x48, 0x01, 0x48, 0x01, 0x24, 0x02, 0x24, 0x02,
  0xf0, 0x00, 0xf8, 0x01, 0xfc, 0x03, 0xfc, 0x03, 0xfc, 0x03, 0xf8, 0x01, 0x48, 0x01, 0x50, 0x02, 0x30, 0x02, 0x28, 0x01,
  0x60, 0x00, 0xf0, 0x00, 0xf8, 0x01, 0xfc, 0x03, 0xfc, 0x03, 0xf8, 0x01, 0x28, 0x01, 0x24, 0x01, 0xc4, 0x00, 0xc8, 0x00,
};
const uint8_t upwardFrames[][spriteFrameBytes] PROGMEM = {
  0xf0, 0x00, 0xf8, 0x01, 0xfc, 0x03, 0xfc, 0x03, 0xfc, 0x03, 0xf8, 0x01, 0x28, 0x01, 0x24, 0x02, 0x44, 0x02, 0x48, 0x01,
  0x60, 0x00, 0xf0, 0x00, 0xf8, 0x01, 0xfc, 0x03, 0xfe, 0x07, 0xfc, 0x03, 0x28, 0x01, 0x28, 0x02, 0x44, 0x04, 0x42, 0x04,
  0xf0, 0x00, 0xf8, 0x01, 0xfc, 0x03, 0xfe, 0x07, 0xfe, 0x07, 0xfc, 0x03, 0x24, 0x02, 0x22, 0x04, 0x42, 0x04, 0x41, 0x08,
  0xf0, 0x00, 0xf8, 0x01, 0xfc, 0x03, 0xfe, 0x07, 0xfe, 0x07, 0xfc, 0x03, 0x44, 0x02, 0x42, 0x04, 0x21, 0x08, 0x22, 0x04,
  0x60, 0x00, 0xf0, 0x00, 0xf8, 0x01, 0xfc, 0x03, 0xfe, 0x07, 0xfc, 0x03, 0x24, 0x02, 0x22, 0x04, 0x42, 0x04, 0x41, 0x08,
  0xf0, 0x00, 0xf8, 0x01, 0xfc, 0x03, 0xfc, 0x03, 0xfc, 0x03, 0xf8, 0x01, 0x28, 0x01, 0x28, 0x02, 0x44, 0x04, 0x42, 0x04,
  0x60, 0x00, 0xf0, 0x00, 0xf8, 0x01, 0xfc, 0x03, 0xfc, 0x03, 0xf8, 0x01, 0x44, 0x02, 0x44, 0x02, 0x28, 0x01, 0xb0, 0x00,
  0x60, 0x00, 0xf0, 0x00, 0xf8, 0x01, 0xfc, 0x03, 0xfc, 0x03, 0xf8, 0x01, 0x48, 0x01, 0x48, 0x01, 0x24, 0x02, 0x24, 0x02,
  0xf0, 0x00, 0xf8, 0x01, 0xfc, 0x03, 0xfc, 0x03, 0xfc, 0x03, 0xf8, 0x01, 0x28, 0x01, 0x24, 0x02, 0x44, 0x02, 0x48, 0x01,
};
constexpr unsigned int floatingFrameCount = sizeof(floatingFrames) / sizeof(floatingFrames[0]);
constexpr uint8_t swimDurationSteps = 2 * (sizeof(upwardFrames) / sizeof(upwardFrames[0]));

struct Obstacle {
  int x;
  int gapTop;
  int gapBottom;
  bool passed;
};

Obstacle obstacles[3];
int jellyY = startY * unitsPerPixel;
int velocity = 0;
int lastGapCenter = startY;
uint32_t randomState = 0x4a656c6c;
unsigned long score = 0;
unsigned long sessionBest = 0;
unsigned long runStartedAt = 0;
unsigned long lastStepAt = 0;
unsigned long lastRenderAt = 0;
uint8_t swimSteps = 0;
bool flapPending = false;

int difficultyLevel() {
  const unsigned long level = score / 8;
  return level < 6 ? static_cast<int>(level) : 6;
}

Obstacle makeObstacle(int x, bool centered = false) {
  // Keep the first approach predictable. Later gaps shift by at most 4 pixels.
  if (!centered) {
    randomState = randomState * 1664525u + 1013904223u;
    const int shift = static_cast<int>((randomState >> 16) % 9) - 4;
    lastGapCenter = constrain(lastGapCenter + shift, 33, 41);
  }
  const int halfGap = 19 - difficultyLevel() / 2;
  return {x, lastGapCenter - halfGap, lastGapCenter + halfGap, false};
}

void resetRun(unsigned long now) {
  discardInput(true);
  jellyY = startY * unitsPerPixel;
  velocity = 0;
  score = 0;
  swimSteps = 0;
  flapPending = false;
  runStartedAt = now;
  lastStepAt = now;
  lastRenderAt = now;
}

bool hitsObstacle(const Obstacle& obstacle) {
  const int left = (jellyX - bellHalfWidth) * unitsPerPixel;
  const int right = (jellyX + bellHalfWidth) * unitsPerPixel;
  if (right <= obstacle.x || left >= obstacle.x + obstacleWidth * unitsPerPixel) {
    return false;
  }
  return jellyY - bellHalfHeight * unitsPerPixel < obstacle.gapTop * unitsPerPixel ||
         jellyY + bellHalfHeight * unitsPerPixel > obstacle.gapBottom * unitsPerPixel;
}

void simulateStep() {
  if (flapPending) {
    velocity = flapVelocity;
    swimSteps = swimDurationSteps;
    flapPending = false;
  } else if (swimSteps > 0) {
    --swimSteps;
  }
  velocity = min(velocity + gravity, maxFallVelocity);
  jellyY += velocity;

  const int speed = initialObstacleSpeed + obstacleSpeedIncrement * difficultyLevel();
  for (Obstacle& obstacle : obstacles) {
    obstacle.x -= speed;
  }
  if (jellyY - bellHalfHeight * unitsPerPixel < fieldTop * unitsPerPixel ||
      jellyY + bellHalfHeight * unitsPerPixel > fieldBottom * unitsPerPixel) {
    screen = Screen::GameOver;
    return;
  }
  for (const Obstacle& obstacle : obstacles) {
    if (hitsObstacle(obstacle)) {
      screen = Screen::GameOver;
      return;
    }
  }

  const int jellyLeft = (jellyX - bellHalfWidth) * unitsPerPixel;
  for (Obstacle& obstacle : obstacles) {
    const int right = obstacle.x + obstacleWidth * unitsPerPixel;
    if (!obstacle.passed && right <= jellyLeft) {
      obstacle.passed = true;
      ++score;
      sessionBest = max(score, sessionBest);
    }
    if (right <= 0) {
      int furthestX = obstacle.x;
      for (const Obstacle& other : obstacles) {
        furthestX = max(furthestX, other.x);
      }
      const int nextX = furthestX + obstacleSpacing * unitsPerPixel;
      obstacle = makeObstacle(nextX);
    }
  }
}

void drawCentered(const char* label, int baseline) {
  u8g2.drawStr((screenWidth - u8g2.getStrWidth(label)) / 2, baseline, label);
}

void drawScore(const char* label, unsigned long value, int baseline) {
  char text[24];
  snprintf(text, sizeof(text), "%s %lu", label, value);
  drawCentered(text, baseline);
}

void drawJellyfish(int x, int bellY, unsigned long elapsed) {
  const uint8_t bitmapMode = u8g2.getU8g2()->bitmap_transparency;
  u8g2.setBitmapMode(1);
  const uint8_t* frame = swimSteps > 0
    ? upwardFrames[(swimDurationSteps - swimSteps) / 2]
    : floatingFrames[elapsed / 125 % floatingFrameCount];
  u8g2.drawXBMP(x - spriteWidth / 2, bellY - bellAnchorY,
                spriteWidth, spriteHeight, frame);
  u8g2.setBitmapMode(bitmapMode);
}

void drawObstacle(const Obstacle& obstacle) {
  const int x = (obstacle.x + obstacleWidth * unitsPerPixel) / unitsPerPixel - obstacleWidth;
  const int left = max(0, x);
  const int right = min(screenWidth, x + obstacleWidth);
  if (right > left) {
    u8g2.drawBox(left, fieldTop, right - left, obstacle.gapTop - fieldTop);
    u8g2.drawBox(left, obstacle.gapBottom, right - left, fieldBottom - obstacle.gapBottom);
  }
}

void render(unsigned long now) {
  u8g2.clearBuffer();
  switch (screen) {
    case Screen::Ready:
      drawCentered("Jellyfish Flight", 13);
      drawJellyfish(screenWidth / 2, 29, 0);
      drawCentered("Press to swim", 55);
      break;
    case Screen::Playing:
      drawScore("Score", score, 9);
      u8g2.drawHLine(0, fieldTop - 1, screenWidth);
      u8g2.drawHLine(0, fieldBottom, screenWidth);
      for (const Obstacle& obstacle : obstacles) {
        drawObstacle(obstacle);
      }
      u8g2.setClipWindow(0, fieldTop, screenWidth, fieldBottom);
      drawJellyfish(jellyX, jellyY / unitsPerPixel, now - runStartedAt);
      u8g2.setMaxClipWindow();
      break;
    case Screen::GameOver:
      drawCentered("Game over", 16);
      drawScore("Score", score, 33);
      drawScore("Best", sessionBest, 46);
      drawActionFooter(nullptr, "Restart");
      break;
  }
  u8g2.sendBuffer();
}

void startRun(unsigned long now) {
  resetRun(now);
  lastGapCenter = startY;
  for (unsigned int i = 0; i < sizeof(obstacles) / sizeof(obstacles[0]); ++i) {
    const int x = firstObstacleX + i * obstacleSpacing;
    obstacles[i] = makeObstacle(x * unitsPerPixel, i == 0);
  }
  screen = Screen::Playing;
  flapPending = true;
  render(now);
}
}

void enterFlightGame(unsigned long now) {
  resetRun(now);
  screen = Screen::Ready;
  render(now);
}

void updateFlightGame(unsigned long now, Input input) {
  if (screen != Screen::Playing) {
    if (input == Input::Primary) {
      startRun(now);
    }
    return;
  }

  if (input == Input::Primary) {
    flapPending = true;
  }
  const unsigned long elapsed = now - lastStepAt;
  unsigned long steps = elapsed / stepMs;
  if (steps > maxSteps) {
    steps = maxSteps;
    lastStepAt = now - elapsed % stepMs;
  } else {
    lastStepAt += steps * stepMs;
  }
  for (unsigned long i = 0; i < steps; ++i) {
    simulateStep();
    if (screen == Screen::GameOver) {
      discardInput(true);
      flapPending = false;
      render(now);
      return;
    }
  }
  if (now - lastRenderAt >= renderMs) {
    lastRenderAt = now;
    render(now);
  }
}
