#include "FlightGame.h"

#include "ActionFooter.h"
#include "aquarium_assets/bubble_sprites.h"
#include "flight_assets/sirene_opening.h"
#include "flight_assets/sirene_player.h"

namespace {
enum class Screen { Ready, Playing, GameOver };
enum class Pickup : uint8_t { None, Shell, Pearl };
Screen screen = Screen::Ready;

constexpr int screenWidth = 128;
constexpr int fieldTop = 11;
constexpr int fieldBottom = 63;
constexpr int jellyX = 28;
constexpr int startY = 37;
// The original Flight hitbox is centered on the sprite's torso anchor.
constexpr int bellHalfWidth = 3;
constexpr int bellHalfHeight = 2;
constexpr int obstacleWidth = 12;
constexpr int obstacleSpacing = 68;
constexpr int firstObstacleX = 109;
constexpr unsigned long stepMs = 20;
constexpr unsigned long renderMs = 45;
constexpr unsigned long readyRenderMs = 90;
constexpr unsigned long maxSteps = 4;
constexpr int unitsPerPixel = 256;
constexpr int gravity = 17;
constexpr int flapVelocity = -300;
constexpr int maxFallVelocity = 340;
constexpr int initialObstacleSpeed = 155;
constexpr int obstacleSpeedIncrement = 10;
constexpr bool useFullSizeSirene = true;
constexpr int spriteSize = useFullSizeSirene ? 16 : 12;
constexpr int spriteFrameBytes = ((spriteSize + 7) / 8) * spriteSize;
constexpr int torsoAnchor = spriteSize / 2;
constexpr uint8_t swimDurationSteps = 18;

static_assert(sizeof(SirenePlayer::ink16) == 6 * 32 && sizeof(SirenePlayer::mask16) == 6 * 32,
              "Expected six full-size Sirène image and mask frames");
static_assert(sizeof(SirenePlayer::ink12) == 6 * 24 && sizeof(SirenePlayer::mask12) == 6 * 24,
              "Expected six compact Sirène image and mask frames");

struct Obstacle {
  int x;
  int gapTop;
  int gapBottom;
  bool passed;
  Pickup pickup;
  uint8_t coralStyle;
};

struct PickupSparkles {
  int x, y;
  uint8_t stepsLeft;
};

constexpr int pickupHeight = 5;
constexpr uint8_t sparkleSteps = 12;
const uint8_t shellBits[] PROGMEM = {0x1c, 0x7f, 0x55, 0x3e, 0x1c};
const uint8_t pearlBits[] PROGMEM = {0x0e, 0x1b, 0x1f, 0x1f, 0x0e};

Obstacle obstacles[3];
int jellyY = startY * unitsPerPixel;
int velocity = 0;
int lastGapCenter = startY;
uint32_t randomState = 0x4a656c6c;
unsigned long score = 0;
unsigned long bonusScore = 0;
unsigned long sessionBest = 0;
unsigned long obstacleNumber = 0;
PickupSparkles pickupSparkles = {};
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
  ++obstacleNumber;
  Pickup pickup = Pickup::None;
  if (obstacleNumber % 3 == 2) {
    pickup = obstacleNumber % 9 == 8 ? Pickup::Pearl : Pickup::Shell;
  }
  const uint8_t style = (obstacleNumber + obstacleNumber / 3) % 3;
  return {x, lastGapCenter - halfGap, lastGapCenter + halfGap, false, pickup, style};
}

void resetRun(unsigned long now) {
  discardInput(true);
  jellyY = startY * unitsPerPixel;
  velocity = 0;
  score = 0;
  bonusScore = 0;
  obstacleNumber = 0;
  pickupSparkles = {};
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

int pickupWidth(Pickup pickup) {
  return pickup == Pickup::Shell ? 7 : 5;
}

int pickupTop(const Obstacle& obstacle) {
  return (obstacle.gapTop + obstacle.gapBottom - pickupHeight) / 2;
}

void collectPickup(Obstacle& obstacle) {
  if (obstacle.pickup == Pickup::None) {
    return;
  }
  const int width = pickupWidth(obstacle.pickup);
  const int left = obstacle.x + ((obstacleWidth - width) / 2) * unitsPerPixel;
  const int top = pickupTop(obstacle) * unitsPerPixel;
  if (left < (jellyX + bellHalfWidth) * unitsPerPixel &&
      left + width * unitsPerPixel > (jellyX - bellHalfWidth) * unitsPerPixel &&
      top < jellyY + bellHalfHeight * unitsPerPixel &&
      top + pickupHeight * unitsPerPixel > jellyY - bellHalfHeight * unitsPerPixel) {
    bonusScore += obstacle.pickup == Pickup::Pearl ? 3 : 1;
    obstacle.pickup = Pickup::None;
    sessionBest = max(score + bonusScore, sessionBest);
    pickupSparkles = {left / unitsPerPixel + width / 2,
                      top / unitsPerPixel + pickupHeight / 2, sparkleSteps};
  }
}

void simulateStep() {
  if (pickupSparkles.stepsLeft > 0) {
    --pickupSparkles.stepsLeft;
  }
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
    collectPickup(obstacle);
    const int right = obstacle.x + obstacleWidth * unitsPerPixel;
    if (!obstacle.passed && right <= jellyLeft) {
      obstacle.passed = true;
      ++score;
      sessionBest = max(score + bonusScore, sessionBest);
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

void drawPlayer(int x, int y, unsigned long elapsed) {
  const unsigned long frame = swimSteps > 0
    ? (swimDurationSteps - swimSteps) / (swimDurationSteps / SirenePlayer::frameCount)
    : elapsed / 167 % SirenePlayer::frameCount;
  const auto* ink = useFullSizeSirene ? SirenePlayer::ink16 : SirenePlayer::ink12;
  const auto* mask = useFullSizeSirene ? SirenePlayer::mask16 : SirenePlayer::mask12;
  const unsigned long offset = frame * spriteFrameBytes;
  const int left = x - torsoAnchor;
  const int top = y - torsoAnchor;

  const uint8_t bitmapMode = u8g2.getU8g2()->bitmap_transparency;
  const uint8_t drawColor = u8g2.getU8g2()->draw_color;
  u8g2.setBitmapMode(1);
  u8g2.setDrawColor(0);
  u8g2.drawXBMP(left, top, spriteSize, spriteSize, mask + offset);
  u8g2.setDrawColor(1);
  u8g2.drawXBMP(left, top, spriteSize, spriteSize, ink + offset);
  u8g2.setDrawColor(drawColor);
  u8g2.setBitmapMode(bitmapMode);
}

void drawCoral(int x, int rimY, int rootY, int direction, uint8_t style) {
  const int left = max(0, x);
  const int right = min(screenWidth, x + obstacleWidth);
  if (right <= left) {
    return;
  }
  // Rows run from the gap rim toward the root. Bit zero is the left edge.
  constexpr uint16_t branches[][8] = {
    {0x000, 0x104, 0x196, 0x0dc, 0x078, 0x1b8, 0x038, 0x038},
    {0x000, 0x202, 0x326, 0x1ac, 0x1e8, 0x1f0, 0x1c0, 0x1c0},
    {0x000, 0x084, 0x28c, 0x38c, 0x1de, 0x0f8, 0x070, 0x070},
  };
  const int height = (rootY - rimY) * direction + 1;
  u8g2.setDrawColor(0);
  u8g2.drawBox(left, min(rimY, rootY), right - left, height);
  u8g2.setDrawColor(1);

  // The full-width rim and edge marks show the collision rectangle exactly.
  u8g2.drawHLine(left, rimY, right - left);
  for (int depth = 1; depth < height; ++depth) {
    const uint16_t row = branches[style][min(depth, 7)];
    for (int column = left; column < right; ++column) {
      const int offset = column - x;
      const bool edgeMark = (offset == 0 || offset == obstacleWidth - 1) &&
                            (depth % 4 == 0 || depth == height - 1);
      if (edgeMark || (row & (1u << offset))) {
        u8g2.drawPixel(column, rimY + depth * direction);
      }
    }
  }
}

int obstacleScreenX(const Obstacle& obstacle) {
  return (obstacle.x + obstacleWidth * unitsPerPixel) / unitsPerPixel - obstacleWidth;
}

void drawObstacle(const Obstacle& obstacle) {
  const int x = obstacleScreenX(obstacle);
  drawCoral(x, obstacle.gapTop - 1, fieldTop, -1, obstacle.coralStyle);
  drawCoral(x, obstacle.gapBottom, fieldBottom - 1, 1, (obstacle.coralStyle + 1) % 3);
}

void drawPickup(const Obstacle& obstacle) {
  if (obstacle.pickup == Pickup::None) {
    return;
  }
  const int width = pickupWidth(obstacle.pickup);
  const int left = obstacleScreenX(obstacle) + (obstacleWidth - width) / 2;
  if (left < 0 || left >= screenWidth) {
    return;
  }
  const uint8_t* bitmap = obstacle.pickup == Pickup::Shell ? shellBits : pearlBits;
  const uint8_t bitmapMode = u8g2.getU8g2()->bitmap_transparency;
  u8g2.setBitmapMode(0);
  u8g2.drawXBMP(left, pickupTop(obstacle), width, pickupHeight, bitmap);
  u8g2.setBitmapMode(bitmapMode);
}

void drawPickupSparkles() {
  if (pickupSparkles.stepsLeft > 0) {
    const int spread = 2 + (sparkleSteps - pickupSparkles.stepsLeft) / 3;
    u8g2.drawPixel(pickupSparkles.x - spread, pickupSparkles.y - 2);
    u8g2.drawPixel(pickupSparkles.x + spread, pickupSparkles.y + 1);
    u8g2.drawPixel(pickupSparkles.x + 1, pickupSparkles.y - spread);
    if (pickupSparkles.stepsLeft > 6) {
      u8g2.drawPixel(pickupSparkles.x - 1, pickupSparkles.y + spread);
    }
  }
}

void drawPassageBubbles(unsigned long elapsed) {
  struct Bubble {
    uint8_t x, phase, msPerPixel;
    bool medium;
  };
  constexpr Bubble bubbles[] = {
    {9, 12, 118, false}, {42, 48, 151, false}, {65, 24, 132, true},
    {88, 52, 94, false}, {116, 5, 164, false},
  };
  const uint8_t bitmapMode = u8g2.getU8g2()->bitmap_transparency;
  u8g2.setBitmapMode(1);
  u8g2.setClipWindow(0, fieldTop, screenWidth, fieldBottom);
  for (const Bubble& bubble : bubbles) {
    const int travel = (elapsed / bubble.msPerPixel + bubble.phase) % 68;
    const int x = bubble.x + ((travel / 8) % 2);
    const int y = 67 - travel;
    const int size = bubble.medium ? bubble_medium_width : bubble_small_width;
    u8g2.drawXBMP(x, y, size, size, bubble.medium ? bubble_medium_bits : bubble_small_bits);
  }
  u8g2.setMaxClipWindow();
  u8g2.setBitmapMode(bitmapMode);
}

void drawReady(unsigned long elapsed) {
  struct Bubble {
    uint8_t x, size, phase, msPerPixel;
    const uint8_t* bitmap;
  };
  constexpr Bubble bubbles[] = {
    {4, bubble_small_width, 32, 74, bubble_small_bits},
    {31, bubble_medium_width, 14, 112, bubble_medium_bits},
    {47, bubble_small_width, 24, 93, bubble_small_bits},
    {55, bubble_small_width, 4, 137, bubble_small_bits},
  };
  const uint8_t bitmapMode = u8g2.getU8g2()->bitmap_transparency;
  const uint8_t drawColor = u8g2.getU8g2()->draw_color;
  u8g2.setBitmapMode(1);
  u8g2.setDrawColor(1);
  u8g2.setClipWindow(0, 7, 62, 51);
  for (const Bubble& bubble : bubbles) {
    const int travel = (elapsed / bubble.msPerPixel + bubble.phase) % 55;
    u8g2.drawXBMP(bubble.x, 54 - travel, bubble.size, bubble.size, bubble.bitmap);
  }
  u8g2.setMaxClipWindow();

  // Clear the covered pixels first so bubbles stay behind the mermaid and ledge.
  constexpr int artworkX = 8;
  constexpr int artworkY = 8;
  u8g2.setDrawColor(0);
  u8g2.drawXBMP(artworkX, artworkY, SireneOpening::width, SireneOpening::height, SireneOpening::mask);
  u8g2.setDrawColor(1);
  u8g2.drawXBMP(artworkX, artworkY, SireneOpening::width, SireneOpening::height, SireneOpening::ink);
  u8g2.setBitmapMode(bitmapMode);

  constexpr int titleCenter = 94;
  u8g2.drawStr(titleCenter - u8g2.getStrWidth(FlightTitle::firstLine) / 2, 24, FlightTitle::firstLine);
  u8g2.drawStr(titleCenter - u8g2.getStrWidth(FlightTitle::secondLine) / 2, 38, FlightTitle::secondLine);
  drawCentered("Press to swim", 61);
  u8g2.setDrawColor(drawColor);
}

void render(unsigned long now) {
  u8g2.clearBuffer();
  switch (screen) {
    case Screen::Ready:
      drawReady(now - runStartedAt);
      break;
    case Screen::Playing:
      drawScore("Score", score + bonusScore, 9);
      u8g2.drawHLine(0, fieldTop - 1, screenWidth);
      u8g2.drawHLine(0, fieldBottom, screenWidth);
      drawPassageBubbles(now - runStartedAt);
      for (const Obstacle& obstacle : obstacles) {
        drawObstacle(obstacle);
        drawPickup(obstacle);
      }
      u8g2.setClipWindow(0, fieldTop, screenWidth, fieldBottom);
      drawPickupSparkles();
      drawPlayer(jellyX, jellyY / unitsPerPixel, now - runStartedAt);
      u8g2.setMaxClipWindow();
      break;
    case Screen::GameOver:
      drawCentered("Game over", 16);
      drawScore("Score", score + bonusScore, 33);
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
    } else if (screen == Screen::Ready && now - lastRenderAt >= readyRenderMs) {
      lastRenderAt = now;
      render(now);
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
