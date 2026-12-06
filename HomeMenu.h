#pragma once

enum class App { Home, Aquarium, Tarot, Flight };

void drawHomeMenu();
void advanceHomeSelection();
App selectedApp();
