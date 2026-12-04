#pragma once

#include "player.hh"
#include "ball.hh"
#include "struct.hh"

class Game{

    private:
        Player p1;
        Player p2;
        int p1_score;
        int p2_score;
        // int winScore = 25;  // game win score
        int playerOffset = 5;   // how much players are offset from the border
        
        Ball ball;
        int ballSize = 2;       // 2 = 2x2
        float ballCollisionSpeedIncrease = 0.1; // if gameSettings.increaseSpeed, this is how much ball speed increases when colliding with a player
        bool drawGameTime = true;

        volatile int game_time;     // seconds (set in the constructor, based on the value in settings)
        static const int defaultGameTime = 60;
        volatile bool timeUp = false;   // is gametime reached
    
    public:

        // NOTE: if you change this struct, remember to change "SIGNATURE_settings" value too (eg: 0xABCE -> 0xASDA)
        struct gameSettings {
            float ballSpeed = 1.0f;     // yeah
            bool increaseSpeed = true;  // ball increases velocity.x with every player collision (velocity does NOT reset between rounds (goals). It does reset between games)
            bool enableAudio = false;   // enables buzzer
            bool drawScore = false;     // draws score to the screen
            int gameTime = defaultGameTime; // game time
            int paddleHeight = 16;      // default value = 16
            bool enableEasterEgg = false;
            bool infiniteGame = false;
        };
        gameSettings settings;

        // NOTE: if you change this struct, remember to change "SIGNATURE_stats" value too (eg: 0xDCBA -> 0xASDA)
        struct gameStats {
            int gamesPlayed;
            int totalGoals;
            long distanceReadTimes;
        };
        gameStats stats = {0};

        bool enableMenuBall = true;
        bool gameActive = false;
        bool askToResetStats = false;
        bool settingsLoaded = false;    // have settings been loaded succesfully from eeprom?
        bool statsLoaded = false;       // have stats    been loaded succesfully from eeprom?
        int gameTimeMax = 300;          // max possible game time (when game not infinite)
        unsigned int endScreenDelay = 5000;      // how long "game over" screen stays up in ms. 1000ms = 1s

        Game();
        ~Game();

        bool update();
        void draw();
        void drawUI();
        bool checkCollision(Player p);
        void startGame();
        void stopGame();
        void roundReset();
        void sendScoreUART(const char* event);

        // timing
        void gameTimerInitialization();
        void startGameTimer();
        // void addToGameTime(int v);
        void decreaseGameTime();    // decrease game_time by 1
        bool isTimeUp();
        void setTimeUp(bool v);
        int getGameTime();
        bool isGameInifnite();
        int getWinner();

};