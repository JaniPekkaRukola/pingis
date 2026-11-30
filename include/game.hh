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
        int winScore = 25;  // game win score
        int playerOffset = 5;   // how much players are offset from the border
        
        Ball ball;
        int ballSize = 2;       // 2 = 2x2
        float ballCollisionSpeedIncrease = 0.1; // if gameSettings.increaseSpeed, this is how much ball speed increases when colliding with a player
        bool drawGameTime = true;
    
    public:

        struct gameSettings {
            float ballSpeed = 1.0f;     // yeah
            bool increaseSpeed = true;  // ball increases velocity.x with every player collision
            bool enableAudio = false;   // enables buzzer
            bool drawScore = false;     // draws score to the screen
        };
        gameSettings settings;

        struct gameStats {
            int gamesPlayed;
            int totalGoals;
            long distanceReadTimes;
        };
        gameStats stats = {0};

        bool gameActive = false;
        bool askToResetStats = false;
        bool settingsLoaded = false;    // have settings been loaded succesfully from eeprom?
        bool statsLoaded = false;       // have stats    been loaded succesfully from eeprom?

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
        bool isTimeUp();
};