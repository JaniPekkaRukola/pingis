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

#include "struct.hh"
#include "buzzer.hh"
#include "logo.hh"
#include "game.hh"
#include "memory.hh"
#include "gui.hh"
#include "sensor.hh"

// Debug settings
// -------------------------------------------------
bool printFps = false;      // prints fps and delta_t to console
bool printSensor = false;   // prints sensor readings to console

// Pins
// -------------------------------------------------
const uint8_t BUTTON_1 = (1 << PE4);    // D2
const uint8_t BUTTON_2 = (1 << PE5);    // D3

// Display
// -------------------------------------------------
#define SCREEN_ADDRESS 0x3C     // display i2c addr
#define SSD1306_NO_SPLASH true  // disable adafruit splash screen
Adafruit_SSD1306 display(SCREEN_WIDTH, SCREEN_HEIGHT, &Wire, -1);   // init display

// Variables
// -------------------------------------------------
Game game;          // main game obj
guiState GUI;       // gui enumerator
LastMatch lastMatch = {0, 0};   // lastmatch obj

// Button variables
volatile bool button1Pressed = false;
volatile bool button2Pressed = false;
volatile unsigned long button1PressTime = 0;
volatile unsigned long button2PressTime = 0;
const unsigned long DEBOUNCE_DELAY = 20;

// delta t
unsigned long prev_time = 0;
unsigned long delta_t = 0;

// Gui
int menuIndex = 1;                  // menu gui index
int settingsIndex = 1;              // settings gui index
const int menuIndexMax = 3;         // menu gui index max
const int settingsIndexMax = 8;     // settings gui index max
unsigned long gameOverStart = 0;    // gameover screen starting time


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

    // display begin
    if(!display.begin(SSD1306_SWITCHCAPVCC, SCREEN_ADDRESS)){
        Serial.println(F("[ERROR @setup()]: SSD1306 allocation failed"));
        for(;;);
    }

    // clear displaybuffer
    display.clearDisplay();

    // print team name and logo
    display.cp437(true); // enable Code Page 437-compatible charset
    display.setTextSize(2);
    display.drawBitmap(0, 0, logo_bmp, SCREEN_WIDTH, SCREEN_HEIGHT, WHITE); // draw bitmap logo
    display.setTextColor(BLACK);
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
                if (menuIndex > menuIndexMax) menuIndex = 1;
            } break;

            case (guiSettings):{
                settingsIndex++;
                if (settingsIndex > settingsIndexMax) settingsIndex = 1;
            } break;

            case (guiStats):{
                GUI = guiMenu;
                game.askToResetStats = false;
            } break;

            default: { break; }
        }

        // easter egg
        if (game.settings.enableEasterEgg && random(1,100) == 1) { GUI = guiMax; }
    }

    // BUTTON 2
    if (buttonPressCheck(BUTTON_2, button2Pressed, button2PressTime)){
        if (DEBUG) Serial.println(F("Button 2 was pressed"));

        switch (GUI){
            case (guiMenu):{
                switch(menuIndex) {
                    case 1:{ GUI = guiGame; game.startGame();   } break;
                    case 2:{ GUI = guiSettings;                 } break;
                    case 3:{ GUI = guiStats;                    } break;
                    default:{ Serial.println(F("menuIndex switch defaulted")); }
                }
            } break;

            case (guiSettings):{
                switch(settingsIndex){
                    case 1: {   // ball increaseSpeed amount
                        game.settings.ballSpeed += 0.5f;
                        if (game.settings.ballSpeed > 4.0f) game.settings.ballSpeed = 0.5f;
                    } break;

                    case 2: {   // ball increaseSpeed (bool)
                        game.settings.increaseSpeed = !game.settings.increaseSpeed;
                    } break;

                    case 3: {   // audio toggle
                        game.settings.enableAudio = !game.settings.enableAudio;
                        if (game.settings.enableAudio == 1) Buzzer::play(Buzzer::SETTING);
                    } break;

                    case 4: {   // drawScore
                        game.settings.drawScore = !game.settings.drawScore;
                    } break;

                    case 5: {   // game time
                        game.settings.gameTime += 30;
                        if (game.settings.gameTime > game.gameTimeMax){ game.settings.gameTime = 0; }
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
                        EEPROM.put(DATA_ADDR_settings, game.settings); // save settings to eeprom
                        settingsIndex = 1;
                        GUI = guiMenu;
                    } break;

                    default:{ Serial.println(F("settingsIndex switch defaulted")); }
                }
            } break;

            case (guiStats):{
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
            } break;

            default:{ break; }
        }
    }


    // MAINGUI switch
    switch(GUI){
        case (guiMenu):{
            drawMenu();
            if (game.enableMenuBall) drawMenuBall();
            display.display();
        } break;

        case (guiGame):{
            if (game.isTimeUp()) {
                game.stopGame();
                gameOverStart = millis();
                GUI = guiGameOver;
                if (DEBUG) Serial.println("GAME OVER, time up");
                break;
            }

            game.update();
            game.draw();
            display.display();
        } break;

        case (guiGameOver):{
            drawTimeUP();
            if (millis() - gameOverStart >= game.endScreenDelay){ GUI = guiMenu; }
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

// ISR
// -------------------------------------------------

ISR(INT4_vect){     // D2 pin ISR
    button1Pressed = true;
    button1PressTime = millis();
}

ISR(INT5_vect){     // D3 pin ISR
    button2Pressed = true;
    button2PressTime = millis();
}

ISR(TIMER1_COMPA_vect){     // T1
    int time = game.getGameTime();
    time > 0 ? game.decreaseGameTime() : game.setTimeUp(true);
}