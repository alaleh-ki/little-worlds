#include "Aquarium.h"
#include "Hardware.h"
#include "HomeMenu.h"
#include "Tarot.h"

App activeApp = App::Home;

void switchApp(App app, unsigned long now) {
  discardInput();
  if (activeApp == App::Tarot) {
    exitTarot();
  }
  activeApp = app;
  prepareDisplay(app == App::Tarot ? U8G2_R1 : U8G2_R0);

  switch (app) {
    case App::Home:
      drawHomeMenu();
      break;
    case App::Aquarium:
      enterAquarium(now);
      updateAquarium(now, false);
      break;
    case App::Tarot:
      enterTarot(now);
      break;
  }
}

void setup() {
  beginHardware();
  switchApp(App::Home, millis());
}

void loop() {
  const unsigned long now = millis();
  const unsigned long debounceMs = activeApp == App::Aquarium ? 35 : 30;
  const Input input = readInput(now, activeApp != App::Home, debounceMs);
  if (input == Input::Home) {
    switchApp(App::Home, now);
    return;
  }

  switch (activeApp) {
    case App::Home:
      if (input == Input::Navigate) {
        advanceHomeSelection();
      } else if (input == Input::Primary) {
        switchApp(selectedApp(), now);
      }
      break;
    case App::Aquarium:
      updateAquarium(now, input == Input::Primary);
      break;
    case App::Tarot:
      updateTarot(now, input);
      break;
  }
}
