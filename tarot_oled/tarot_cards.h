#pragma once

#include "the_fool.h"
#include "the_magician.h"
#include "the_high_priestess.h"
#include "the_empress.h"
#include "the_emperor.h"
#include "the_hierophant.h"
#include "the_lovers.h"
#include "the_chariot.h"
#include "justice.h"
#include "the_hermit.h"
#include "wheel_of_fortune.h"
#include "strength.h"
#include "the_hanged_man.h"
#include "death.h"
#include "temperance.h"
#include "the_devil.h"
#include "the_tower.h"
#include "the_star.h"
#include "the_moon.h"
#include "the_sun.h"
#include "judgement.h"
#include "the_world.h"
#include "tarot_card_back.h"

struct TarotBitmap {
  uint16_t width;
  uint16_t height;
  const uint8_t* bits;
  const char* titleLines[2];
};

constexpr TarotBitmap tarot_card_back = {
  tarot_card_back_width, tarot_card_back_height, tarot_card_back_bits, {},
};

constexpr TarotBitmap tarot_major_arcana[] = {
  {tarot_the_fool_width, tarot_the_fool_height, tarot_the_fool_bits, {"The Fool"}},
  {tarot_the_magician_width, tarot_the_magician_height, tarot_the_magician_bits, {"The", "Magician"}},
  {tarot_the_high_priestess_width, tarot_the_high_priestess_height, tarot_the_high_priestess_bits, {"The High", "Priestess"}},
  {tarot_the_empress_width, tarot_the_empress_height, tarot_the_empress_bits, {"The", "Empress"}},
  {tarot_the_emperor_width, tarot_the_emperor_height, tarot_the_emperor_bits, {"The", "Emperor"}},
  {tarot_the_hierophant_width, tarot_the_hierophant_height, tarot_the_hierophant_bits, {"The", "Hierophant"}},
  {tarot_the_lovers_width, tarot_the_lovers_height, tarot_the_lovers_bits, {"The Lovers"}},
  {tarot_the_chariot_width, tarot_the_chariot_height, tarot_the_chariot_bits, {"The", "Chariot"}},
  {tarot_justice_width, tarot_justice_height, tarot_justice_bits, {"Justice"}},
  {tarot_the_hermit_width, tarot_the_hermit_height, tarot_the_hermit_bits, {"The Hermit"}},
  {tarot_wheel_of_fortune_width, tarot_wheel_of_fortune_height, tarot_wheel_of_fortune_bits, {"Wheel of", "Fortune"}},
  {tarot_strength_width, tarot_strength_height, tarot_strength_bits, {"Strength"}},
  {tarot_the_hanged_man_width, tarot_the_hanged_man_height, tarot_the_hanged_man_bits, {"The Hanged", "Man"}},
  {tarot_death_width, tarot_death_height, tarot_death_bits, {"Death"}},
  {tarot_temperance_width, tarot_temperance_height, tarot_temperance_bits, {"Temperance"}},
  {tarot_the_devil_width, tarot_the_devil_height, tarot_the_devil_bits, {"The Devil"}},
  {tarot_the_tower_width, tarot_the_tower_height, tarot_the_tower_bits, {"The Tower"}},
  {tarot_the_star_width, tarot_the_star_height, tarot_the_star_bits, {"The Star"}},
  {tarot_the_moon_width, tarot_the_moon_height, tarot_the_moon_bits, {"The Moon"}},
  {tarot_the_sun_width, tarot_the_sun_height, tarot_the_sun_bits, {"The Sun"}},
  {tarot_judgement_width, tarot_judgement_height, tarot_judgement_bits, {"Judgement"}},
  {tarot_the_world_width, tarot_the_world_height, tarot_the_world_bits, {"The World"}},
};

constexpr int tarot_major_arcana_count =
    sizeof(tarot_major_arcana) / sizeof(tarot_major_arcana[0]);
static_assert(tarot_major_arcana_count == 22, "Expected 22 Major Arcana cards");
