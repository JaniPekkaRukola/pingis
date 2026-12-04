#pragma once

#include "struct.hh"

class Ball{

    private:
        Dir dir;
        Vector2 pos;
        Hitbox hitbox = {0};    // ball size = hitbox, should be set in game class
        Vector2 velocity = {0, 0};
        float friction = 0.5f;  // how much velocity ball inherits from paddle hit (paddle_vel * friction)
        void updateHitbox();

    public:

        Ball();
        ~Ball();

        // setters
        bool setPos(int x, int y);
        bool setSize(int w, int h);
        void setVelocity(Vector2 v);
        void setVelocityX(float v);
        void setVelocityY(float v);
        void setDir(bool right, bool up, bool stationary);
        void setDirX(bool right);
        
        // getters
        Vector2 getPos();
        Vector2 getSize();
        Vector2 getVelocity();
        Dir getDir();
        
        bool update();
        void draw();
        void toggleDirX();
        void calculateVelocity(float playerVelocity, float xIncrement);
};