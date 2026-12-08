#pragma once

#include "Hardware.h"

namespace FlightTitle {
constexpr char firstLine[] = "Siren's";
constexpr char secondLine[] = "Passage";
}

void enterFlightGame(unsigned long now);
void updateFlightGame(unsigned long now, Input input);
