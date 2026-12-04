#include "memory.hh"

void loadSettingsEEPROM() {
    uint16_t storedSIGNATURE_settings;
    EEPROM.get(SIGNATURE_ADDR_settings, storedSIGNATURE_settings);
    
    if (storedSIGNATURE_settings != SIGNATURE_settings) {
        EEPROM.put(DATA_ADDR_settings, game.settings);
        EEPROM.put(SIGNATURE_ADDR_settings, SIGNATURE_settings);
    } else {
        EEPROM.get(DATA_ADDR_settings, game.settings);
    }
}

bool checkStatsSignature(){
    uint16_t storedSIGNATURE_stats;
    EEPROM.get(SIGNATURE_ADDR_stats, storedSIGNATURE_stats);
    if (storedSIGNATURE_stats == SIGNATURE_stats) return true;
    return false;
}

void loadStatsEEPROM(){
    if (checkStatsSignature()){
        EEPROM.get(DATA_ADDR_stats, game.stats);
        game.statsLoaded = true;
        Serial.println(F("Stats loaded succesfully from eeprom"));
        
        // sanity check
        if (game.stats.gamesPlayed < 0 || game.stats.gamesPlayed > 1000000) game.stats.gamesPlayed = 0;
        if (game.stats.totalGoals < 0 || game.stats.totalGoals > 1000000) game.stats.totalGoals = 0;
        if (game.stats.distanceReadTimes < 0 || game.stats.distanceReadTimes > 100000000) game.stats.distanceReadTimes = 0;
    }
    else{
        Serial.println(F("[ERROR: @loadStatsEEPROM()] Failed to load stats from eeprom (signature mismatch). Stats = 0, eeprom not affected"));
        game.stats = {0};
    }
}

void saveStatsEEPROM(){
    if (checkStatsSignature()){
        EEPROM.put(DATA_ADDR_stats, game.stats);
        EEPROM.put(SIGNATURE_ADDR_stats, SIGNATURE_stats);
        Serial.println(F("stats saved to eeprom succesfully"));
    }
    else{
        if (ALLOWSTATSRESET){
            Game::gameStats stats_temp = {0};
            EEPROM.put(DATA_ADDR_stats, stats_temp);
            EEPROM.put(SIGNATURE_ADDR_stats, SIGNATURE_stats);
            Serial.println(F("stats reset to 0 and saved to eeprom succesfully"));
        }
        else{
            Serial.println(F("[ERROR: @loadStatsEEPROM()] Failed to load stats from eeprom (signature mismatch).. Also 'ALLOWSTATSRESET' is disabled so if the stats are important, dump them and figure it out"));
        }
    }
}

void loadMatchEEPROM(){
    uint16_t storedSIGNATURE_match;
    EEPROM.get(SIGNATURE_ADDR_match, storedSIGNATURE_match);

    if (storedSIGNATURE_match == SIGNATURE_match){
        EEPROM.get(DATA_ADDR_match, lastMatch);
    }
    else{
        lastMatch = {0, 0};
        EEPROM.put(DATA_ADDR_match, lastMatch);
        EEPROM.put(SIGNATURE_ADDR_match, SIGNATURE_match);
    }
}

void saveMatchEEPROM(int p1Score, int p2Score){
    lastMatch.p1Score = p1Score;
    lastMatch.p2Score = p2Score;
    EEPROM.put(DATA_ADDR_match, lastMatch);
    EEPROM.put(SIGNATURE_ADDR_match, SIGNATURE_match);
}