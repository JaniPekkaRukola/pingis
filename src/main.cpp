/* 
Pingis
5G00ET65-3014 Sulautetun järjestelmän ohjelmointi ja mikrokontrollerit
11.2026 (init 3.11.2026)
*/
#include <Arduino.h>
#include <EEPROM.h>
#include "Adafruit_GFX.h"       //https://github.com/adafruit/Adafruit-GFX-Library/blob/master/src/Adafruit_GFX.cpp
#include <Adafruit_SSD1306.h>   // for "MDOB128064WV-YBI" display
#include <Wire.h>               //i2c
#include "buzzer.hh"
#include "logo.hh"

// hidden settings
// -------------------------------------------------
bool printFps = false;
bool printSensor = false;
bool enableMenuBall = true;

// Pins
// -------------------------------------------------
const uint8_t BUTTON_1 = (1 << PE4); // D2
const uint8_t BUTTON_2 = (1 << PE5); // D3

#include "struct.hh"

// display
#define SCREEN_ADDRESS 0x3C     // i2c addr
#define SSD1306_NO_SPLASH true  // disable adafruit splash screen
Adafruit_SSD1306 display(SCREEN_WIDTH, SCREEN_HEIGHT, &Wire, -1);

// variables
// -------------------------------------------------

// ADC
const float V_REF = 5.0;        // Analog reference voltage ( 5V )
const float R_BITS = 10.0;      // ADC resolution (bits)
const float ADC_STEPS = (1 << int(R_BITS)) - 1; // Number of steps (2^R_BITS - 1)
const int NUM_READINGS = 5;     // 

// Button VARS
volatile bool button1Pressed = false;
volatile bool button2Pressed = false;
volatile unsigned long button1PressTime = 0;
volatile unsigned long button2PressTime = 0;
const unsigned long DEBOUNCE_DELAY = 20;

// delta t
unsigned long prev_time = 0;
unsigned long delta_t = 0;

// Gui
enum guiState { //TODO: move this to "struct.hh"?
    guiNil = 0,     // not used
    guiMenu,        // mainmenu
    guiGame,        // game
    guiSettings,    // settings
    guiStats,       // stats from eeprom
    guiTimeUP,      // time up screen
    guiMax          // not used
};
guiState GUI = guiMenu;
int menuIndex = 1;                  // menu gui index
int settingsIndex = 1;              // settings gui index
const int settingsIndexMax = 8;     // settings gui index max
unsigned long timeUPstart = 0;


// forward decls
uint16_t readAnalog(uint8_t channel);
int getDistance(uint8_t sensor);
void initADC();
void loadSettingsEEPROM();
void loadStatsEEPROM();
void loadMatchEEPROM();
void saveMatchEEPROM(int p1Score, int p2Score); 
void drawMenu();
void drawSettings();
void drawStats();
void drawMenuBall();
void drawTimeUP();
bool buttonPressCheck(uint8_t button, volatile bool &buttonPressed, volatile unsigned long &buttonPressTime);

#include "game.hh"

// main game obj
Game game;

// EEPROM settings
const uint16_t SIGNATURE_settings = 0xACAB;
const int SIGNATURE_ADDR_settings = 0;
const int DATA_ADDR_settings = SIGNATURE_ADDR_settings + 2;

// EEPROM stats
const uint16_t SIGNATURE_stats = 0xDCBA;
const int SIGNATURE_ADDR_stats = DATA_ADDR_settings + sizeof(Game::gameSettings);
const int DATA_ADDR_stats = SIGNATURE_ADDR_stats + 2;

struct LastMatch {
    int p1Score;
    int p2Score;
};
LastMatch lastMatch = {0, 0};

const uint16_t SIGNATURE_match = 0xCAFE;
const int SIGNATURE_ADDR_match = DATA_ADDR_stats + sizeof(Game::gameStats);
const int DATA_ADDR_match = SIGNATURE_ADDR_match + 2;

void setup(){
    
    // init
    Serial.begin(115200);
    Buzzer::initialization();    
    game.gameTimerInitialization();
    initADC();
    randomSeed(readAnalog(2)); // Seed (from A2 pin) for random ball direction on game start and on main menu

    // load data from eeprom
    loadSettingsEEPROM();
    loadStatsEEPROM();
    loadMatchEEPROM();

    DDRE &= ~(BUTTON_1 | BUTTON_2); // D2 and D3 -> INPUT
    PORTE |= BUTTON_1 | BUTTON_2; // D2 and D3 -> PULLUP ON
    // Conf INT4 and INT5 to trigger on FALLING edges (button pressed)
    EICRB = 0b00001010;
    EIFR |= (1 << INTF4) | (1 << INTF5);
    EIMSK |= (1 << INT4) | (1 << INT5);

    // display (from "ssd1306_128x64_i2c" example)
    if(!display.begin(SSD1306_SWITCHCAPVCC, SCREEN_ADDRESS)){
        Serial.println(F("[ERROR @setup()]: SSD1306 allocation failed"));
        for(;;);
    }

    // clear displaybuffer
    display.clearDisplay();

    // print team name and logo
    display.cp437(true);
    display.setTextSize(2);
    display.drawBitmap(0, 0, logo_bmp, SCREEN_WIDTH, SCREEN_HEIGHT, WHITE); // draw bitmap logo
    display.setTextColor(SSD1306_BLACK);
    display.setCursor(1,1);
    display.print("Ykk\x94sryhm\x84");
    display.display();
    delay(1000);

    // reset display settings to default
    display.setTextSize(1);
    display.setTextColor(SSD1306_WHITE);
    display.clearDisplay();

    GUI = guiMenu;
}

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

void bombo(){
    static int x = 0;
    static unsigned long last = 0;
    Vector2 end = {93,18};
    display.drawBitmap(0, 0, bombo_bmp, SCREEN_WIDTH, SCREEN_HEIGHT, WHITE);
    display.drawLine(x, end.y, end.x, end.y, WHITE);
    delay(10);
    if (millis() - last >= (unsigned long)map(x, 0, end.x, 500, 20)){
        last = millis(); 
        Buzzer::play(Buzzer::PADDLE);
    }
    x++;
    if (x > end.x){
        display.clearDisplay();
        display.display();
        for(;;);
    }
}

void loop(){
    // delta t
    unsigned long current_time = millis();
	delta_t = current_time - prev_time;
	prev_time = current_time; 
    int fps = (delta_t > 0) ? (1000.0 / delta_t) : 0;
    if (printFps) Serial.println("Delta_t = " + String(delta_t) + " ms\t fps = " + String(fps));

    display.clearDisplay(); // clear display buffer

    // BUTTON 1
    if (buttonPressCheck(BUTTON_1, button1Pressed, button1PressTime)){
        if (DEBUG) Serial.println(F("Button 1 was pressed"));
        switch(GUI){

            case (guiGame):{
                game.stopGame();
                GUI = guiMenu;
            } break;

            case (guiMenu):{
                menuIndex++;
                if (menuIndex > 3) menuIndex = 1;
            } break;

            case (guiSettings):{
                settingsIndex++;
                if (settingsIndex > settingsIndexMax) settingsIndex = 1;
            } break;

            case (guiStats):{
                GUI = guiMenu;
                game.askToResetStats = false;
            } break;

            default: { Serial.println(F("gui switch defaulted @button1Pressed")); }
        }
        if (game.settings.enableEasterEgg && random(1,100) == 1) { GUI = guiMax; }
    }

    // BUTTON 2
    if (buttonPressCheck(BUTTON_2, button2Pressed, button2PressTime)){
        if (DEBUG) Serial.println(F("Button 2 was pressed"));

        if (GUI == guiMenu){
            switch(menuIndex) {
                case 1:{ GUI = guiGame; game.startGame(); } break;
                case 2:{ GUI = guiSettings; } break;
                case 3:{ GUI = guiStats; } break;
                default:{ Serial.println(F("menuIndex switch defaulted")); }
            }
        } else if (GUI == guiSettings) {
            switch(settingsIndex) {
                case 1: {   // ball increaseSpeed amount
                    game.settings.ballSpeed += 0.5f;
                    if (game.settings.ballSpeed > 4.0f) game.settings.ballSpeed = 0.5f;
                } break;

                case 2: {   // ball increaseSpeed (bool)
                    game.settings.increaseSpeed = !game.settings.increaseSpeed;
                } break;

                case 3: {   // audio
                    game.settings.enableAudio = !game.settings.enableAudio;
                    if (game.settings.enableAudio == 1) Buzzer::play(Buzzer::SETTING);
                } break;

                case 4: {   // drawScore
                    game.settings.drawScore = !game.settings.drawScore;
                } break;

                case 5: {   // game time
                    game.settings.gameTime += 30;
                    if (game.settings.gameTime > game.gameTimeMax){
                        game.settings.gameTime = 0;
                    }

                    if (game.settings.gameTime == 0){ game.settings.infiniteGame = true; }
                    else { game.settings.infiniteGame = false; }
                    
                } break;

                case 6: {   // paddle height
                    game.settings.paddleHeight += 2;
                    if (game.settings.paddleHeight > SCREEN_HEIGHT / 2) game.settings.paddleHeight = 2;
                } break;

                case 7: {   // enable easteregg
                    game.settings.enableEasterEgg = !game.settings.enableEasterEgg;
                } break;

                case settingsIndexMax: { // #8 apply
                    EEPROM.put(DATA_ADDR_settings, game.settings);
                    settingsIndex = 1;
                    GUI = guiMenu;
                } break;

                default:{ Serial.println(F("settingsIndex switch defaulted")); }
            }
        }
        else if (GUI == guiStats){
            if (ALLOWSTATSRESET){
                if (game.askToResetStats == false){
                    game.askToResetStats = true;
                }
                else{
                    game.stats = {0};
                    saveStatsEEPROM();
                    loadStatsEEPROM();
                    game.askToResetStats = false;
                }
            }
        }
    }


    // ::MAINGUI
    switch(GUI){
        case (guiMenu):{
            drawMenu();
            if (enableMenuBall) drawMenuBall();
            display.display();

        } break;

        case (guiGame):{

            if (game.isTimeUp()) {
                game.stopGame();
                timeUPstart = millis();
                GUI = guiTimeUP;
                if (DEBUG) Serial.println("TIME UP");
                break;
            }
            game.update();
            game.draw();

            display.display();
        } break;

        case (guiTimeUP):{
            drawTimeUP();
            
            if (millis() - timeUPstart >= game.endScreenDelay){
                GUI = guiMenu;
            }
            display.display();
        } break;

        case (guiSettings):{
            drawSettings();
            display.display();
        } break;

        case (guiStats):{
            drawStats();
            display.display();
        } break;

        case (guiMax):{
            bombo();
            display.display();
        } break;

        default: { Serial.println(F("Main Gui switch defaulted")); GUI = guiMenu; menuIndex = 1; }
    }
}

void initADC() {
    DDRF &= ~((1 << PF0) | (1 << PF1)); // A0 and A1 -> INPUT
    DIDR0 |= (1 << ADC1D) | (1 << ADC0D); // disable A0 and A1 digital input buffer
    ADMUX = (1 << REFS0); // Reference voltage AVcc
    ADCSRA = (1 << ADPS2) | (1 << ADPS1) | (1 << ADPS0) | (1 << ADEN); // 128 prescaler and enable ADC
}

uint16_t readAnalog(uint8_t channel) {
    ADMUX = (ADMUX & ~0b00011111) | (channel & 0x07); // select channel
    // Start ADC conv and return the result
    ADCSRA |= (1 << ADSC);
    while (ADCSRA & (1 << ADSC));
    return ADC;
}

int getDistance(uint8_t sensor){    // TODO: move this to a header file
    uint8_t channel = (sensor == A0) ? 0 : 1;

    int highest = -1;
    int lowest = 2000;
    long totalADC = 0;

    for (int i = 0; i < NUM_READINGS; i++) {
        int rawADC = readAnalog(channel);
        if (rawADC > highest) highest = rawADC;
        if (rawADC < lowest) lowest = rawADC;
        
        totalADC += rawADC;

        game.stats.distanceReadTimes++;
    }

    long filteredTotal = totalADC - highest - lowest;
    float averageADC = filteredTotal / 3.0; 
    float distance_cm = (averageADC / ADC_STEPS) * 520.0;

    distance_cm = (int) distance_cm;

    if (printSensor) {
        Serial.print(F("sensor("));
        Serial.print(channel);
        Serial.println(") = " + String(distance_cm) + " cm");
    }

    return distance_cm;
}

int getId(){   // TODO: move this to a header file
    return random();
}

void drawMenuBall(){
    // draws a bouncing ball over the menu
    static Vector2 pos = {0,0};
    static Vector2 vel = {1.2, 1.5};
    const int size = 2;
    if (pos.x + vel.x > SCREEN_WIDTH || pos.x + vel.x < 0) vel.x *= -1;
    if (pos.y + vel.y > SCREEN_HEIGHT || pos.y + vel.y < 0) vel.y *= -1;
    pos.x += vel.x;
    pos.y += vel.y;
    display.drawRect(pos.x, pos.y, size, size, WHITE);
}

void drawMenu(){
    display.setTextColor(SSD1306_WHITE);
    
    // Title (draw "P" normally first and the rest 1px higher)
    display.setTextSize(2);
    display.setCursor(0, 0);
    display.print("P");
    display.setCursor(charSize_2.x + 1, -1);
    display.print("ingis");
    display.drawLine(0, 14, SCREEN_WIDTH, 14, WHITE);

    // settings
    Vector2 boxSize = {10, 10};
    int padding = 5;
    int y_pos = 16 + 3;
    int x_pos = boxSize.x + padding;
    display.setTextSize(1);

    // new game
    (menuIndex == 1) ? 
        display.fillRect(0, y_pos, boxSize.x, boxSize.y, WHITE):
        display.drawRect(0, y_pos, boxSize.x, boxSize.y, WHITE); 
    display.setCursor(x_pos, y_pos + 1);
    display.print("New game");

    // settings
    y_pos += boxSize.y + padding;
    (menuIndex == 2) ? 
        display.fillRect(0, y_pos, boxSize.x, boxSize.y, WHITE):
        display.drawRect(0, y_pos, boxSize.x, boxSize.y, WHITE);
    display.setCursor(x_pos, y_pos + 1);
    display.print("Settings");

    // stats
    y_pos += boxSize.y + padding;
    (menuIndex == 3) ? 
        display.fillRect(0, y_pos, boxSize.x, boxSize.y, WHITE):
        display.drawRect(0, y_pos, boxSize.x, boxSize.y, WHITE);
    display.setCursor(x_pos, y_pos + 1);
    display.print("Stats");

    // draw bottom line
    display.drawLine(0, SCREEN_HEIGHT-1, SCREEN_WIDTH, SCREEN_HEIGHT-1, WHITE);
}

void drawSettings(){
    display.setTextColor(SSD1306_WHITE);
    display.setTextSize(2);
    display.setCursor(0, 0);
    display.print("Settings");
    display.drawLine(0, 14, SCREEN_WIDTH, 14, WHITE);

    // calculate page
    const float maxSettingsPerPage = 4;   // how many settings can be displayed at once
    int page = ((settingsIndex - 1) / maxSettingsPerPage) + 1;

    // draw page number
    display.setCursor(SCREEN_WIDTH - (charSize_2.x), 0);
    display.print(page);

    // settings
    Vector2 boxSize = {8, 8};
    int padding = 4;
    int y_pos = 16;
    int x_pos = boxSize.x + padding;
    display.setTextSize(1);

    // page 1
    if (page == 1){

        // #1 increase ball speed
        (settingsIndex == 1) ?
            display.fillRect(0, y_pos, boxSize.x, boxSize.y, WHITE) :
            display.drawRect(0, y_pos, boxSize.x, boxSize.y, WHITE);
        display.setCursor(x_pos, y_pos);
        display.print("Ball speed: ");
        display.print(game.settings.ballSpeed);

        // #2 ball's speed change after every round
        y_pos += boxSize.y + padding;
        (settingsIndex == 2) ?
            display.fillRect(0, y_pos, boxSize.x, boxSize.y, WHITE) :
            display.drawRect(0, y_pos, boxSize.x, boxSize.y, WHITE);
        display.setCursor(x_pos, y_pos);
        display.print("Ball speed up: ");
        display.print(game.settings.increaseSpeed ? "ON" : "OFF");

        // #3 audio
        y_pos += boxSize.y + padding;
        (settingsIndex == 3) ?
            display.fillRect(0, y_pos, boxSize.x, boxSize.y, WHITE) :
            display.drawRect(0, y_pos, boxSize.x, boxSize.y, WHITE);
        display.setCursor(x_pos, y_pos);
        display.print("Audio: ");
        display.print(game.settings.enableAudio ? "ON" : "OFF");

        // #4 drawScore
        y_pos += boxSize.y + padding;
        (settingsIndex == 4) ?
            display.fillRect(0, y_pos, boxSize.x, boxSize.y, WHITE) :
            display.drawRect(0, y_pos, boxSize.x, boxSize.y, WHITE);
        display.setCursor(x_pos, y_pos);
        display.print("DrawScore: ");
        display.print(game.settings.drawScore ? "ON" : "OFF");
    }

    if (page == 2){

        // #5 game time
        (settingsIndex == 5) ?
            display.fillRect(0, y_pos, boxSize.x, boxSize.y, WHITE) :
            display.drawRect(0, y_pos, boxSize.x, boxSize.y, WHITE);
        display.setCursor(x_pos, y_pos);
        display.print("GameTime: ");
        if (!game.isGameInifnite()){
            display.print(game.settings.gameTime);
            display.print(" s");
        }
        else { display.print("INFINITE"); }

        // #6 paddle height
        y_pos += boxSize.y + padding;
        (settingsIndex == 6) ?
            display.fillRect(0, y_pos, boxSize.x, boxSize.y, WHITE) :
            display.drawRect(0, y_pos, boxSize.x, boxSize.y, WHITE);
        display.setCursor(x_pos, y_pos);
        display.print("Paddle height: ");
        display.print(game.settings.paddleHeight);

        // #7 enable easteregg
        y_pos += boxSize.y + padding;
        (settingsIndex == 7) ?
            display.fillRect(0, y_pos, boxSize.x, boxSize.y, WHITE) :
            display.drawRect(0, y_pos, boxSize.x, boxSize.y, WHITE);
        display.setCursor(x_pos, y_pos);
        display.print("EasterEgg: ");
        display.print(game.settings.enableEasterEgg ? "ON" : "OFF");
        
        // #8 Apply button
        int charCount = 5;  // "Apply" = 5
        Vector2 buttonSize;
        buttonSize = {(charSize_1.x * charCount) + ((charCount - 1) * 1) + padding, charSize_1.y + padding};
        y_pos += boxSize.y + padding;
        display.setCursor(0 + padding, y_pos + padding / 2);

        if (settingsIndex == 8){
            display.fillRect(0, y_pos, buttonSize.x, buttonSize.y, WHITE);
            display.setTextColor(BLACK);
            display.print("Apply");
            display.setTextColor(WHITE);
        }
        else {
            display.drawRect(0, y_pos, buttonSize.x, buttonSize.y, WHITE);
            display.print("Apply");
        }
    }
}

void drawStats(){
    display.setTextColor(SSD1306_WHITE);
    display.setTextSize(2);
    display.setCursor(0, 0);
    display.print("Stats");
    display.drawLine(0, 14, SCREEN_WIDTH, 14, WHITE);                                                                   

    int padding = 4;
    int y_pos = 16;
    int x_pos = 0;
    display.setTextSize(1);

    // games played
    display.setCursor(x_pos, y_pos);
    display.print("Games played: ");
    display.print(game.stats.gamesPlayed);
    
    // totalGoals
    y_pos += padding + charSize_1.y;
    display.setCursor(x_pos, y_pos);
    display.print("Total goals:  ");
    display.print(game.stats.totalGoals);

    // sensor readings count
    y_pos += padding + charSize_1.y;
    display.setCursor(x_pos, y_pos);
    display.print("Sensor read:  ");
    display.print(game.stats.distanceReadTimes);
    
    Vector2 buttonSize;

    // back button
    int charCount = 4;  // "back" = 4
    buttonSize = {(charSize_1.x * charCount) + ((charCount - 1) * 1) + padding, charSize_1.y + padding};
    y_pos += padding + charSize_1.y;
    display.drawRect(x_pos, y_pos, buttonSize.x, buttonSize.y, WHITE);
    display.setCursor(x_pos + padding, y_pos + padding / 2);
    display.print("Back");
    
    // reset button
    charCount = 5;  // "reset" = 5
    buttonSize = {(charSize_1.x * charCount) + ((charCount - 1) * 1) + padding, charSize_1.y + padding};
    x_pos = SCREEN_WIDTH - buttonSize.x;
    display.drawRect(x_pos, y_pos, buttonSize.x, buttonSize.y, WHITE);
    display.setCursor(x_pos + padding, y_pos + padding / 2);
    display.print("Reset");

    if (game.askToResetStats){
        display.clearDisplay();
        display.setCursor(SCREEN_WIDTH / 2 - ((20 * charSize_1.x) / 2), SCREEN_HEIGHT / 2); // center text
        display.println("Press button 2 again");
        display.setCursor(SCREEN_WIDTH / 2 - ((14 * charSize_1.x) / 2), SCREEN_HEIGHT / 2 + charSize_1.y + padding);  // center text
        display.print("to reset stats");
    }
}

void drawTimeUP(){
    // settings
    display.clearDisplay();
    display.setTextColor(SSD1306_WHITE);
    
    // display "TIME UP!" text
    display.setTextSize(2);
    int y = (SCREEN_HEIGHT / 2 - ((1 * charSize_2.y) / 2));
    int charCount = 10;      // "GAME OVER!" = 10
    display.setCursor((SCREEN_WIDTH / 2 - ((charCount * charSize_2.x) / 2)), y);   // center text
    display.print("GAME OVER!");
    
    // display winner
    display.setTextSize(1);
    y += charSize_2.y * 2;

    int id = game.getWinner();
    if (id != 0){
        charCount = 14;         // "Player X wins!" = 14
        display.setCursor((SCREEN_WIDTH / 2 - ((charCount * charSize_1.x) / 2)), y);   // center text
        display.print("Player ");
        display.print(id);
        display.print(" wins");
    }
    else{
        charCount = 4;          // "Draw" = 4
        display.setCursor((SCREEN_WIDTH / 2 - ((charCount * charSize_1.x) / 2)), y);   // center text
        display.print("Draw");
    }
}

// D2 pin ISR
ISR(INT4_vect) {
    button1Pressed = true;
    button1PressTime = millis();
}

// D3 pin ISR
ISR(INT5_vect) {
    button2Pressed = true;
    button2PressTime = millis();
}

bool buttonPressCheck(uint8_t button, volatile bool &buttonPressed, volatile unsigned long &buttonPressTime) {
    if (!buttonPressed) return false;

    uint8_t oldSREG = SREG;
    cli();
    unsigned long pressedTime = buttonPressTime;
    SREG = oldSREG;

    if (millis() - pressedTime >= DEBOUNCE_DELAY) {
        buttonPressed = false;
        return ((PINE & (button)) == 0);
    }

    return false;
}

ISR(TIMER1_COMPA_vect){
    int time = game.getGameTime();
    time > 0 ? game.decreaseGameTime() : game.setTimeUp(true);
}

//TODO:
/*
-   BUGFIX: eventually paddles will end up at the top. Reason: "newPosCounter" combined with bad sensor readings when paddle not above sensor 
-   paddle velocity impro
-   investigate: display's rows have small black padding with mega?
-   button 1 and 2 input switches are a mess
-   move stuff to headers from main
-   cleanup
-   TODO CHECK IF BALL SPEED AND OTHER SETTINGS ARE ACTUALLY APPLIED OR USED?
*/