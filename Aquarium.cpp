#include "Aquarium.h"
#include "ActionFooter.h"

#include "aquarium_assets/aquarium_background.h"
#include "aquarium_assets/seaweed_background.h"
#include "aquarium_assets/jellyfish_frames.h"
#include "aquarium_assets/jellyfish_idle_frames.h"
#include "aquarium_assets/bubble_sprites.h"
#include "aquarium_assets/small_jellyfish_floating.h"
#include "aquarium_assets/small_jellyfish_upward.h"

namespace {
enum class Screen { Welcome, Introduction, Gameplay };
Screen screen = Screen::Welcome;
constexpr unsigned long welcomeMs = 1500;
constexpr unsigned long welcomeFrameMs = 60;
unsigned long welcomeStartedAt = 0;
unsigned long lastWelcomeFrameAt = 0;

void drawCentered(const char* text, int baseline) {
  const int x = (u8g2.getDisplayWidth() - u8g2.getStrWidth(text)) / 2;
  u8g2.drawStr(x, baseline, text);
}

void drawWelcome(unsigned long elapsed) {
  struct WelcomeBubble {
    uint8_t x, startY, size, stepMs;
    uint16_t startMs, lifetimeMs;
    const uint8_t* bits;
  };
  constexpr WelcomeBubble bubbles[] = {
    {8, 41, bubble_medium_width, 32, 0, 1300, bubble_medium_bits},
    {24, 58, bubble_small_width, 23, 100, 1280, bubble_small_bits},
    {39, 49, bubble_small_width, 25, 0, 1440, bubble_small_bits},
    {53, 58, bubble_medium_width, 24, 180, 1250, bubble_medium_bits},
    {74, 35, bubble_small_width, 22, 0, 1050, bubble_small_bits},
    {88, 59, bubble_small_width, 17, 430, 1070, bubble_small_bits},
    {106, 52, bubble_big_width, 28, 0, 1500, bubble_big_bits},
    {119, 57, bubble_medium_width, 29, 300, 1120, bubble_medium_bits},
    {15, 54, bubble_small_width, 20, 650, 850, bubble_small_bits},
  };

  u8g2.clearBuffer();
  for (const WelcomeBubble& bubble : bubbles) {
    if (elapsed < bubble.startMs || elapsed - bubble.startMs >= bubble.lifetimeMs) {
      continue;
    }
    const int y = bubble.startY - static_cast<int>((elapsed - bubble.startMs) / bubble.stepMs);
    if (y >= 0) {
      u8g2.drawXBMP(bubble.x, y, bubble.size, bubble.size, bubble.bits);
    }
  }

  constexpr char title[] = "AQUARIUM";
  constexpr int baseline = 38;
  const uint8_t* previousFont = u8g2.getU8g2()->font;
  u8g2.setFont(u8g2_font_9x15B_tr);
  const int width = u8g2.getStrWidth(title);
  const int left = (u8g2.getDisplayWidth() - width) / 2;
  const int ascent = u8g2.getFontAscent();
  u8g2.setDrawColor(0);
  u8g2.drawBox(left - 2, baseline - ascent - 2, width + 4, ascent + 4);
  u8g2.setDrawColor(1);
  drawCentered(title, baseline);
  u8g2.setFont(previousFont);
  u8g2.sendBuffer();
}

void showIntroduction() {
  screen = Screen::Introduction;
  u8g2.clearBuffer();
  drawCentered("Hello, explorer!", 11);
  drawCentered("Your jellyfish", 23);
  drawCentered("are hungry.", 34);
  drawCentered("Feed them!", 46);
  drawActionFooter(nullptr, "Open");
  u8g2.sendBuffer();
}

// -------------------------
// Jellyfish
// -------------------------

enum JellyfishMood {
  RELAXING,
  SWIMMING
};

struct Jellyfish {
  int x;
  int y;

  JellyfishMood mood;

  int frame;
  unsigned long previousFrameTime;
  unsigned long frameDelay;

  int driftX;
  unsigned long verticalDelayOffset;
  unsigned long previousMoveTime;
  unsigned long previousHorizontalMoveTime;
  unsigned long horizontalMoveDelay;
  unsigned long previousDirectionTime;
  unsigned long directionDelay;
  int targetY;
  unsigned long idlePause;
};

// One large jellyfish.
// x and y represent their CENTER position.
constexpr Jellyfish initialJellyfish[] = {
  {35, 40, RELAXING, 0, 0, 220,
   0, 0, 0, 0, 1700, 0, 0, 0, 0}
};

const int JELLY_COUNT =
  sizeof(initialJellyfish) / sizeof(initialJellyfish[0]);
Jellyfish jellyfish[JELLY_COUNT];

void chooseDirection(Jellyfish &j, unsigned long currentTime) {
  j.driftX = random(-1, 2);
  j.previousDirectionTime = currentTime;
  j.directionDelay = random(5000, 9001);
}

void setMood(Jellyfish &j, JellyfishMood mood, unsigned long currentTime) {
  j.mood = mood;
  j.frame = 0;
  j.previousFrameTime = currentTime;
  j.frameDelay = mood == RELAXING ? random(200, 301) : random(130, 191);
  if (mood == RELAXING) {
    // Most descents are short, with occasional deeper drifts.
    const int descent = random(0, 4) == 0 ? random(12, 27) : random(0, 11);
    j.targetY = min(49, j.y + descent);
    j.idlePause = random(200, 4501);
  } else {
    j.targetY = max(15, j.y - static_cast<int>(random(5, 19)));
    j.idlePause = 0;
  }
  chooseDirection(j, currentTime);
}

void updateJellyfish(Jellyfish &j, unsigned long currentTime) {
  // Animate the current mood.
  if (currentTime - j.previousFrameTime >= j.frameDelay) {
    j.previousFrameTime = currentTime;

    j.frame++;

    int frameCount = (j.mood == RELAXING)
      ? JELLY_IDLE_FRAME_COUNT
      : JELLY_FRAME_COUNT;

    if (j.frame >= frameCount) {
      j.frame = 0;
    }
  }

  if (j.mood == RELAXING &&
      currentTime - j.previousDirectionTime >= j.directionDelay) {
    chooseDirection(j, currentTime);
  }

  const unsigned long verticalDelay =
    (j.mood == RELAXING ? 460UL : 280UL) + j.verticalDelayOffset + j.idlePause;
  if (currentTime - j.previousMoveTime >= verticalDelay) {
    j.previousMoveTime = currentTime;
    j.idlePause = 0;
    if (j.y != j.targetY) {
      j.y += j.mood == RELAXING ? 1 : -1;
    }
    if (j.y == j.targetY) {
      setMood(j, j.mood == RELAXING ? SWIMMING : RELAXING, currentTime);
    }
  }

  if (currentTime - j.previousHorizontalMoveTime >= j.horizontalMoveDelay) {
    j.previousHorizontalMoveTime = currentTime;
    j.x = constrain(j.x + j.driftX, 10, 118);
  }
}

void drawJellyfish(const Jellyfish &j, int feedingFrame) {
  if (feedingFrame < 0 && j.mood == RELAXING) {

    int drawX = j.x - JELLY_IDLE_FRAME_WIDTH / 2;
    int drawY = j.y - JELLY_IDLE_FRAME_HEIGHT / 2;

    u8g2.drawXBMP(
      drawX,
      drawY,
      JELLY_IDLE_FRAME_WIDTH,
      JELLY_IDLE_FRAME_HEIGHT,
      jellyfishIdleFrames[j.frame]
    );

  } else {

    int drawX = j.x - JELLY_FRAME_WIDTH / 2;
    int drawY = j.y - JELLY_FRAME_HEIGHT / 2;

    u8g2.drawXBMP(
      drawX,
      drawY,
      JELLY_FRAME_WIDTH,
      JELLY_FRAME_HEIGHT,
      &jellyfishFrames[(feedingFrame < 0 ? j.frame : feedingFrame) * JELLY_FRAME_BYTES]
    );
  }
}

// -------------------------
// Small jellyfish
// -------------------------

// Use the same movement and center coordinates as the large jellyfish.
constexpr Jellyfish initialSmallJellyfish[] = {
  {14, 24, RELAXING, 0, 0, 220,
   0, 0, 0, 0, 1700, 0, 0, 0, 0},

  {63, 43, SWIMMING, 0, 0, 160,
   0, 40, 0, 0, 2300, 0, 0, 0, 0}
};

const int SMALL_JELLY_COUNT =
  sizeof(initialSmallJellyfish) / sizeof(initialSmallJellyfish[0]);
Jellyfish smallJellyfish[SMALL_JELLY_COUNT];

void updateSmallJellyfish(Jellyfish &j, unsigned long currentTime) {
  updateJellyfish(j, currentTime);

  // Wrap at the end of the small sprite's own frame sequence.
  const int frameCount = j.mood == RELAXING
    ? SMALL_JELLY_FLOATING_FRAME_COUNT
    : SMALL_JELLY_UPWARD_FRAME_COUNT;
  if (j.frame >= frameCount) {
    j.frame = 0;
  }
}

void drawSmallJellyfish(const int *feedingFrames) {
  for (int i = 0; i < SMALL_JELLY_COUNT; i++) {
    const Jellyfish &j = smallJellyfish[i];
    const int feedingFrame = feedingFrames[i];
    if (feedingFrame < 0 && j.mood == RELAXING) {
      u8g2.drawXBMP(
        j.x - SMALL_JELLY_FLOATING_FRAME_WIDTH / 2,
        j.y - SMALL_JELLY_FLOATING_FRAME_HEIGHT / 2,
        SMALL_JELLY_FLOATING_FRAME_WIDTH,
        SMALL_JELLY_FLOATING_FRAME_HEIGHT,
        &smallJellyfishFloatingFrames[j.frame * SMALL_JELLY_FLOATING_FRAME_BYTES]
      );
    } else {
      u8g2.drawXBMP(
        j.x - SMALL_JELLY_UPWARD_FRAME_WIDTH / 2,
        j.y - SMALL_JELLY_UPWARD_FRAME_HEIGHT / 2,
        SMALL_JELLY_UPWARD_FRAME_WIDTH,
        SMALL_JELLY_UPWARD_FRAME_HEIGHT,
        &smallJellyfishUpwardFrames[
          (feedingFrame < 0 ? j.frame : feedingFrame) * SMALL_JELLY_UPWARD_FRAME_BYTES]
      );
    }
  }
}

// -------------------------
// Feeding
// -------------------------

const int MAX_FOOD = 8;
const int FOOD_SPAWN_Y = 0;
const int FOOD_SPAWN_EDGE_PADDING = 5; // Added to each particle's width.
const int FOOD_SPAWN_PREFERRED_GAP = 12;
const int FOOD_SPAWN_RETRIES = 2;
// Sinking speed is expressed as milliseconds per pixel.
const unsigned long FOOD_FASTEST_STEP_MS = 210;
const unsigned long FOOD_SLOWEST_STEP_MS = 390;
const unsigned long CHASE_STEP_MS = 65;
const unsigned long CHASE_FRAME_MS = 145;
const unsigned long CHASE_DECISION_MS = 195;
const int CHASE_MAX_Y = 49;
const int BELL_HALF_HEIGHT = 4;
const int NO_TARGET = -1;
const int FEEDER_COUNT = JELLY_COUNT + SMALL_JELLY_COUNT;
// Both chase sprites are 18 pixels wide: two approximate 9-pixel radii.
const int CHASE_CROWD_DISTANCE = JELLY_FRAME_WIDTH;

struct FoodParticle {
  bool active;
  int x;
  int y;
  uint8_t width;
  uint8_t height;
  unsigned long stepDelay;
  unsigned long previousStepTime;
};

struct FeedingState {
  int target;
  unsigned long previousDecisionTime;
  uint32_t seenFoodRevision;
  unsigned long previousMoveTime;
  unsigned long previousFrameTime;
};

FoodParticle food[MAX_FOOD] = {};
uint32_t foodRevision = 0;
FeedingState feeders[FEEDER_COUNT];
int feedingFrames[FEEDER_COUNT];
int previousSpawnX = -1;

Jellyfish &feedingJellyfish(int index) {
  return index < JELLY_COUNT ? jellyfish[index] : smallJellyfish[index - JELLY_COUNT];
}

void spawnFood(unsigned long currentTime) {
  for (FoodParticle &particle : food) {
    if (!particle.active) {
      const uint8_t size = random(2, 4);
      const int minSpawnX = FOOD_SPAWN_EDGE_PADDING + size;
      const int maxSpawnX = AQUARIUM_BG_WIDTH - minSpawnX - size;
      int spawnX = random(minSpawnX, maxSpawnX + 1);
      // Give nearby positions up to two rerolls to spread out consecutive drops.
      for (int retry = 0; retry < FOOD_SPAWN_RETRIES && previousSpawnX >= 0 &&
                          abs(spawnX - previousSpawnX) < FOOD_SPAWN_PREFERRED_GAP; retry++) {
        spawnX = random(minSpawnX, maxSpawnX + 1);
      }
      particle = {true, spawnX, FOOD_SPAWN_Y, size, size,
                  static_cast<unsigned long>(random(FOOD_FASTEST_STEP_MS, FOOD_SLOWEST_STEP_MS + 1)),
                  currentTime};
      previousSpawnX = spawnX;
      foodRevision++;
      return;
    }
  }
}

void sinkFood(unsigned long currentTime) {
  for (FoodParticle &particle : food) {
    if (particle.active && currentTime - particle.previousStepTime >= particle.stepDelay) {
      particle.previousStepTime = currentTime;
      particle.y++;
      if (particle.y + particle.height >= AQUARIUM_BG_HEIGHT) {
        particle.active = false;
        foodRevision++;
      }
    }
  }
}

int chooseFoodTarget(int index) {
  const Jellyfish &j = feedingJellyfish(index);
  const int bellOffsetY = index < JELLY_COUNT ? 7 : 4;
  const int bellY = j.y - bellOffsetY;
  int nearbyChasers[MAX_FOOD] = {};
  // Earlier decisions have priority so nearby jellyfish don't swap targets in response to each other.
  for (int i = 0; i < index; i++) {
    const int target = feeders[i].target;
    if (target != NO_TARGET && food[target].active) {
      const Jellyfish &other = feedingJellyfish(i);
      const int dx = j.x - other.x;
      const int dy = j.y - other.y;
      if (dx * dx + dy * dy <= CHASE_CROWD_DISTANCE * CHASE_CROWD_DISTANCE) {
        nearbyChasers[target]++;
      }
    }
  }

  int nearest = NO_TARGET;
  int nearestDistance = 0;
  for (int f = 0; f < MAX_FOOD; f++) {
    const FoodParticle &particle = food[f];
    // Food below the lowest bell position will only sink farther away.
    if (particle.active && particle.y < CHASE_MAX_Y - bellOffsetY + BELL_HALF_HEIGHT) {
      // Double the coordinates to retain half-pixel food centers.
      const int dx = 2 * (particle.x - j.x) + particle.width - 1;
      const int dy = 2 * (particle.y - bellY) + particle.height - 1;
      const int distance = dx * dx + dy * dy;
      if (nearest == NO_TARGET || nearbyChasers[f] < nearbyChasers[nearest] ||
          (nearbyChasers[f] == nearbyChasers[nearest] && distance < nearestDistance)) {
        nearest = f;
        nearestDistance = distance;
      }
    }
  }
  return nearest;
}

void eatTouchingFood(int index) {
  const Jellyfish &j = feedingJellyfish(index);
  const int halfWidth = index < JELLY_COUNT ? 6 : 5;
  const int bellY = j.y - (index < JELLY_COUNT ? 7 : 4);
  for (FoodParticle &particle : food) {
    if (particle.active &&
        particle.x < j.x + halfWidth && particle.x + particle.width > j.x - halfWidth &&
        particle.y < bellY + BELL_HALF_HEIGHT &&
        particle.y + particle.height > bellY - BELL_HALF_HEIGHT) {
      particle.active = false;
      foodRevision++;
    }
  }
}

void chaseFood(int index, int target, unsigned long currentTime) {
  if (target == NO_TARGET || !food[target].active) {
    return;
  }

  Jellyfish &j = feedingJellyfish(index);
  const int bellOffsetY = index < JELLY_COUNT ? 7 : 4;
  FeedingState &state = feeders[index];
  const FoodParticle &particle = food[target];
  if (feedingFrames[index] < 0) {
    state.previousMoveTime = currentTime;
    feedingFrames[index] = j.mood == SWIMMING ? j.frame : 0;
    state.previousFrameTime = currentTime;
  }

  if (currentTime - state.previousFrameTime >= CHASE_FRAME_MS) {
    state.previousFrameTime = currentTime;
    const int frameCount = index < JELLY_COUNT ? JELLY_FRAME_COUNT : SMALL_JELLY_UPWARD_FRAME_COUNT;
    feedingFrames[index] = (feedingFrames[index] + 1) % frameCount;
  }

  // Aim the center of the bell at the food, within the autonomous swim area.
  if (currentTime - state.previousMoveTime >= CHASE_STEP_MS) {
    state.previousMoveTime = currentTime;
    const int goalX = constrain(particle.x + (particle.width - 1) / 2, 10, 118);
    const int goalY = constrain(particle.y + (particle.height - 1) / 2 + bellOffsetY, 15, CHASE_MAX_Y);
    j.x += (goalX > j.x) - (goalX < j.x);
    j.y += (goalY > j.y) - (goalY < j.y);
    eatTouchingFood(index);
  }
}

void finishFeeding(int index, unsigned long currentTime) {
  Jellyfish &j = feedingJellyfish(index);
  feedingFrames[index] = NO_TARGET;
  // A chase may have taken the jellyfish past its autonomous destination.
  j.targetY = j.mood == RELAXING ? max(j.targetY, j.y) : min(j.targetY, j.y);
  j.previousMoveTime = currentTime;
  j.previousHorizontalMoveTime = currentTime;
  j.previousDirectionTime = currentTime;
  j.previousFrameTime = currentTime;
}

void updateFeeding(unsigned long currentTime) {
  sinkFood(currentTime);
  // Check sinking food against all bells before any jellyfish moves.
  for (int i = 0; i < FEEDER_COUNT; i++) {
    eatTouchingFood(i);
  }
  for (int i = 0; i < FEEDER_COUNT; i++) {
    FeedingState &state = feeders[i];
    if (state.seenFoodRevision != foodRevision ||
        currentTime - state.previousDecisionTime >= CHASE_DECISION_MS) {
      state.target = chooseFoodTarget(i);
      state.previousDecisionTime = currentTime;
      state.seenFoodRevision = foodRevision;
    }
    chaseFood(i, state.target, currentTime);
  }
  bool foodRemains = false;
  for (const FoodParticle &particle : food) {
    if (particle.active) {
      foodRemains = true;
      break;
    }
  }

  for (int i = 0; i < FEEDER_COUNT; i++) {
    if (foodRemains && feeders[i].target != NO_TARGET) {
      // If a later jellyfish ate this target, reselect next update without restarting the chase animation.
      if (!food[feeders[i].target].active) {
        feeders[i].target = NO_TARGET;
      }
      continue;
    }
    feeders[i].target = NO_TARGET;
    if (feedingFrames[i] >= 0) {
      finishFeeding(i, currentTime);
    }
    Jellyfish &j = feedingJellyfish(i);
    if (i < JELLY_COUNT) {
      updateJellyfish(j, currentTime);
    } else {
      updateSmallJellyfish(j, currentTime);
    }
  }
}

void drawFood() {
  for (const FoodParticle &particle : food) {
    if (particle.active) {
      u8g2.drawBox(particle.x, particle.y, particle.width, particle.height);
    }
  }
}

// -------------------------
// Bubbles
// -------------------------

struct Bubble {
  int x;
  int y;
  uint8_t width;
  uint8_t height;
  unsigned long moveDelay;
  unsigned long previousMoveTime;
  const uint8_t* bitmap;
  int8_t drift;
};

// Keep Arduino from generating this prototype before Bubble is defined.
void releaseBubble(Bubble &b, int emitterX, bool small, unsigned long currentTime);

const uint8_t bubbleEmitterX[] = {10, 42, 115};
const int BUBBLE_EMITTER_Y = 61;
const int BUBBLE_EMITTER_COUNT = sizeof(bubbleEmitterX) / sizeof(bubbleEmitterX[0]);
const int BUBBLE_SLOTS_PER_EMITTER = 4;
const int BUBBLE_COUNT = BUBBLE_EMITTER_COUNT * BUBBLE_SLOTS_PER_EMITTER;
Bubble bubbles[BUBBLE_COUNT] = {};

struct BubbleEmitter {
  unsigned long previousEmissionTime;
  unsigned long waitTime;
  uint8_t remaining;
  int spawnX;
  bool small;
};

BubbleEmitter bubbleEmitters[BUBBLE_EMITTER_COUNT] = {};

void releaseBubble(Bubble &b, int emitterX, bool small, unsigned long currentTime) {
  b.width = small ? bubble_small_width : bubble_medium_width;
  b.height = small ? bubble_small_height : bubble_medium_height;
  b.bitmap = small ? bubble_small_bits : bubble_medium_bits;
  b.x = emitterX - b.width / 2;
  b.y = BUBBLE_EMITTER_Y - b.height;
  b.moveDelay = random(46, 57);
  b.previousMoveTime = currentTime;
  b.drift = random(-1, 2);
}

void updateBubbles(unsigned long currentTime) {
  for (int i = 0; i < BUBBLE_COUNT; i++) {
    Bubble &b = bubbles[i];
    if (b.bitmap == nullptr) continue;

    const unsigned long steps = (currentTime - b.previousMoveTime) / b.moveDelay;
    if (steps >= static_cast<unsigned long>(b.y + b.height)) {
      b.bitmap = nullptr;
    } else if (steps > 0) {
      const int previousY = b.y;
      b.previousMoveTime += steps * b.moveDelay;
      b.y -= static_cast<int>(steps);
      if (previousY > 30 && b.y <= 30) b.x += b.drift;
    }
  }

  for (int i = 0; i < BUBBLE_EMITTER_COUNT; i++) {
    BubbleEmitter &emitter = bubbleEmitters[i];
    if (emitter.waitTime == 0) {
      emitter.previousEmissionTime = currentTime;
      emitter.waitTime = random(200, 1801);
    }
    if (currentTime - emitter.previousEmissionTime < emitter.waitTime) continue;

    const int start = i * BUBBLE_SLOTS_PER_EMITTER;
    Bubble* freeBubble = nullptr;
    uint8_t freeCount = 0;
    for (int slot = start; slot < start + BUBBLE_SLOTS_PER_EMITTER; slot++) {
      if (bubbles[slot].bitmap != nullptr) continue;
      freeBubble = &bubbles[slot];
      freeCount++;
    }

    if (emitter.remaining == 0) {
      const uint8_t burstSize = random(1, 4);
      if (freeCount < burstSize) {
        emitter.previousEmissionTime = currentTime;
        emitter.waitTime = random(1200, 1801);
        continue;
      }
      emitter.remaining = burstSize;
      emitter.spawnX = bubbleEmitterX[i];
      emitter.small = random(2) == 0;
    }

    const int width = emitter.small ? bubble_small_width : bubble_medium_width;
    const int height = emitter.small ? bubble_small_height : bubble_medium_height;
    const int x = emitter.spawnX - width / 2;
    const int y = BUBBLE_EMITTER_Y - height;
    bool spawnClear = true;
    for (int slot = start; slot < start + BUBBLE_SLOTS_PER_EMITTER; slot++) {
      const Bubble &b = bubbles[slot];
      if (b.bitmap != nullptr && x < b.x + b.width && b.x < x + width &&
          y < b.y + b.height && b.y < y + height) {
        spawnClear = false;
        break;
      }
    }
    // Keep the selected bubble pending until the launch area clears.
    if (!spawnClear) continue;

    releaseBubble(*freeBubble, emitter.spawnX, emitter.small, currentTime);
    emitter.previousEmissionTime = currentTime;
    emitter.remaining--;
    if (emitter.remaining == 0) {
      emitter.waitTime = random(1200, 1801);
    } else {
      emitter.waitTime = random(165, 206);
      int offset = random(1, 3) * (random(2) == 0 ? -1 : 1);
      if (abs(emitter.spawnX + offset - bubbleEmitterX[i]) > 3) offset = -offset;
      emitter.spawnX += offset;
      emitter.small = random(2) == 0;
    }
  }
}

void drawBubbles() {
  for (int i = 0; i < BUBBLE_COUNT; i++) {
    Bubble &b = bubbles[i];
    if (b.bitmap == nullptr) continue;

    u8g2.drawXBMP(
      b.x,
      b.y,
      b.width,
      b.height,
      b.bitmap
    );
  }
}

// -------------------------
// Setup
// -------------------------

const unsigned long SEAWEED_FRAME_INTERVAL = 575;
unsigned long previousSeaweedFrameTime;
uint8_t seaweedFrame = 0;

void startGameplay(unsigned long currentTime) {
  memcpy(jellyfish, initialJellyfish, sizeof(jellyfish));
  memcpy(smallJellyfish, initialSmallJellyfish, sizeof(smallJellyfish));

  for (FoodParticle& particle : food) {
    particle = {};
  }
  foodRevision = 0;
  previousSpawnX = -1;
  for (int i = 0; i < FEEDER_COUNT; i++) {
    feeders[i] = {NO_TARGET, currentTime, foodRevision, currentTime, currentTime};
    feedingFrames[i] = NO_TARGET;
  }

  for (Bubble& bubble : bubbles) {
    bubble = {};
  }
  for (BubbleEmitter& emitter : bubbleEmitters) {
    emitter = {};
  }
  seaweedFrame = 0;

  // Make zero bits transparent as in the standalone Aquarium.
  u8g2.setBitmapMode(1);

  for (int i = 0; i < JELLY_COUNT; i++) {
    setMood(jellyfish[i], jellyfish[i].mood, currentTime);

    jellyfish[i].previousMoveTime = currentTime;
    jellyfish[i].previousHorizontalMoveTime = currentTime;
  }
  for (int i = 0; i < SMALL_JELLY_COUNT; i++) {
    Jellyfish &j = smallJellyfish[i];
    setMood(j, j.mood, currentTime);
    j.previousMoveTime = currentTime;
    j.previousHorizontalMoveTime = currentTime;
  }
  previousSeaweedFrameTime = currentTime;
}

// -------------------------
// Main loop
// -------------------------

void updateGameplay(unsigned long currentTime, bool feed) {
  if (feed) {
    spawnFood(currentTime);
  }

  updateFeeding(currentTime);

  updateBubbles(currentTime);

  if (currentTime - previousSeaweedFrameTime >= SEAWEED_FRAME_INTERVAL) {
    previousSeaweedFrameTime = currentTime;
    seaweedFrame = (seaweedFrame + 1) % SEAWEED_BACKGROUND_FRAME_COUNT;
  }

  // Redraw aquarium.
  u8g2.clearBuffer();

  u8g2.drawXBMP(
    0,
    0,
    SEAWEED_BACKGROUND_WIDTH,
    SEAWEED_BACKGROUND_HEIGHT,
    static_cast<const uint8_t*>(pgm_read_ptr(&seaweedBackgroundFrames[seaweedFrame]))
  );

  drawBubbles();
  drawFood();
  drawSmallJellyfish(feedingFrames + JELLY_COUNT);

  for (int i = 0; i < JELLY_COUNT; i++) {
    drawJellyfish(jellyfish[i], feedingFrames[i]);
  }

  u8g2.sendBuffer();
}

}

void enterAquarium(unsigned long now) {
  screen = Screen::Welcome;
  welcomeStartedAt = now;
  lastWelcomeFrameAt = now;
  drawWelcome(0);
}

void updateAquarium(unsigned long now, Input input) {
  switch (screen) {
    case Screen::Welcome: {
      const unsigned long elapsed = now - welcomeStartedAt;
      if (elapsed >= welcomeMs) {
        discardInput(true);
        showIntroduction();
      } else if (now - lastWelcomeFrameAt >= welcomeFrameMs) {
        lastWelcomeFrameAt = now;
        drawWelcome(elapsed);
      }
      break;
    }
    case Screen::Introduction:
      if (input == Input::Primary) {
        screen = Screen::Gameplay;
        startGameplay(now);
        updateGameplay(now, false);
      }
      break;
    case Screen::Gameplay:
      updateGameplay(now, input == Input::Primary);
      break;
  }
}

