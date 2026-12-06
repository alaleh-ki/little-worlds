#pragma once

enum class App { Home, Aquarium, Tarot };

void drawHomeMenu();
void advanceHomeSelection();
App selectedApp();
