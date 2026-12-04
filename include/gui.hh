// this is a header file containing gui related variables and function definitions
#pragma once

#include <Adafruit_SSD1306.h>
#include "struct.hh"
#include "buzzer.hh"
#include "game.hh"
#include "logo.hh"

extern Adafruit_SSD1306 display;
extern Game game;
extern int menuIndex;
extern int settingsIndex;

void drawMenu();
void drawSettings();
void drawStats();
void drawMenuBall();
void drawTimeUP();
void bombo();