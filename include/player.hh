#pragma once

#include "struct.hh"
#include <stdint.h>

class Player{

    private:
        int id;
        Vector2 pos;
        Hitbox hitbox;

        float velocity;                     // y-velocity
        float maxMoveDelta = 20.0f;         // max accepted move-amount in a singe 'frame'. in cm
        float maxDistance = SCREEN_HEIGHT;  // max accepted distance for paddle in cm
        float minDistance = 1.0f;           // min accepted distance for paddle in cm
        float jitter = 1.5f;                // how many cm can paddle shake without movement acknowledgment
        int newPosCounter = 0;              // if paddle moves to a new position (without the travel eg: teleport), this counter tracks looping errors
        const int newPosCounterLimit = 5;   // when "newPosCounter" hits this limit, paddle's new position is assumed
        static const int velocitySampleCount = 6; // how many prev positions are used for velocity calculations
        float locationHistory[velocitySampleCount] = {0.0f};

        void printLocationHistory();

    public:

        uint8_t sensor;
        Vector2 paddleSize = {2, 16};   // this is default paddle height and will get overwritten at @startgame
    
        Player();
        ~Player();

        // setters
        void setPosX(int x);
        void setPosY(int y);
        bool setWidth(int w);
        bool setHeight(int h);
        void setId(int id);

        // getters
        int getPosX();
        int getPosY();
        float getVelocityF();
        Hitbox getHitbox();
        int getID();
        
        void update();
        void draw();
        void reset();
        int updateMovement();
        void calculateVelocity(float dist_inverted);
};