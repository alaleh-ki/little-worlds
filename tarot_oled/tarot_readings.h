#pragma once

// Keep entries in the same order as tarot_major_arcana in tarot_cards.h.
// Use plain ASCII and optional
// \n line breaks. The display wraps words and paginates automatically.
constexpr const char* tarot_readings[] = {
  "Something new is calling you. Step into the unknown with curiosity. You do not need to know the whole path to begin.",  // The Fool
  "You already hold more power than you realize. Gather your gifts, trust your hands, and turn an idea into something real.",  // The Magician
  "Not every answer arrives as a sound. Be still, listen beneath the noise, and trust what your quiet intuition reveals.",  // The High Priestess
  "Something within you is ready to bloom. Give it patience, kindness, and room to grow. Beauty begins with care.",  // The Empress
  "Build your dreams on steady ground. Set clear boundaries, take responsibility, and remember that true strength can be gentle.",  // The Emperor
  "Look to the wisdom passed down to you, but do not follow blindly. Keep what feels true and question what does not.",  // The Hierophant
  "A meaningful choice is before you. Let honesty guide your heart, and seek the path that brings you closer to yourself.",  // The Lovers
  "You are ready to move forward. Keep your focus steady, guide your opposing forces, and do not let doubt hold the reins.",  // The Chariot
  "Truth asks for your attention. Look at things clearly, own your choices, and let fairness guide what comes next.",  // Justice
  "Step away from the noise for a moment. The light you seek is not far away; it has been waiting quietly within you.",  // The Hermit
  "Life is turning, as it always does. Welcome change, release your need to control everything, and stay open to new chances.",  // Wheel of Fortune
  "Your greatest strength is not force. Meet the difficult things with patience, courage, and a heart that remains kind.",  // Strength
  "Perhaps it is time to pause. Let go of your usual perspective and see what becomes visible when you stop pushing.",  // The Hanged Man
  "An ending is making room for a beginning. Release what has finished its journey, and let yourself become something new.",  // Death
  "Find the quiet harmony between too much and too little. Give things time to settle, and let balance guide your next step.",  // Temperance
  "Look closely at what keeps you bound. A habit, fear, or desire may have more power because you keep giving it away.",  // The Devil
  "Something built on shaky ground may need to fall. Do not fear the truth; what remains can be built more honestly.",  // The Tower
  "Even after the darkest night, a little light remains. Let hope return slowly, and remember that healing takes its own time.",  // The Star
  "Not everything is as it appears. Walk gently through uncertainty, notice your dreams, and wait for the fog to clear.",  // The Moon
  "Let yourself enjoy the light. This is a time for openness, warmth, and remembering that joy deserves to be welcomed.",  // The Sun
  "A quiet call for change is rising within you. Look back without regret, learn from your journey, and answer with courage.",  // Judgement
  "A chapter is coming together. Recognize how far you have traveled, celebrate what you have learned, and welcome the next horizon.",  // The World
};

static_assert(sizeof(tarot_readings) / sizeof(tarot_readings[0]) ==
                  tarot_major_arcana_count,
              "Expected one reading per Major Arcana card");

constexpr char tarot_reading_placeholder[] =
    "Reading unavailable.";
