// this is a header file containing eeprom related variables and function definitions
#pragma once

#include <EEPROM.h>
#include "struct.hh"
#include "game.hh"

extern Game game;
extern LastMatch lastMatch;

// EEPROM settings
const uint16_t SIGNATURE_settings = 0xACAB;
const int SIGNATURE_ADDR_settings = 0;
const int DATA_ADDR_settings = SIGNATURE_ADDR_settings + 2;

// EEPROM stats
const uint16_t SIGNATURE_stats = 0xDCBA;
const int SIGNATURE_ADDR_stats = DATA_ADDR_settings + sizeof(Game::gameSettings);
const int DATA_ADDR_stats = SIGNATURE_ADDR_stats + 2;

// EEPROM lastmatch
const uint16_t SIGNATURE_match = 0xCAFE;
const int SIGNATURE_ADDR_match = DATA_ADDR_stats + sizeof(Game::gameStats);
const int DATA_ADDR_match = SIGNATURE_ADDR_match + 2;

void loadSettingsEEPROM();
bool checkStatsSignature();
void loadStatsEEPROM();
void saveStatsEEPROM();
void loadMatchEEPROM();
void saveMatchEEPROM(int p1Score, int p2Score);