#include "ball.hh"
#include "struct.hh"

#include <Adafruit_SSD1306.h>
extern Adafruit_SSD1306 display; 

Ball::Ball(){
    this->hitbox = {0,0,1,1}; // just in case
    this->dir.right = false;
    this->dir.up = false;
    this->dir.stationary = true;
}

Ball::~Ball(){}

// setters
// -------------------------------------------------
bool Ball::setPos(int x, int y){
    // out of bounds check
    if (x < 0 || x > SCREEN_WIDTH){ return false; }
    if (y < 0 || y > SCREEN_HEIGHT){ return false; }
    this->pos.x = x;
    this->pos.y = y;
    this->updateHitbox();
    return true;
}

bool Ball::setSize(int w, int h){
    if (w <= 0 || h <= 0) return false;
    if (w != h){ Serial.println(F("[WARNING]: ball size is not uniform")); }
    this->hitbox.width = w;
    this->hitbox.height = h;
    return true;
}

void Ball::setVelocity(Vector2 v){ this->velocity = v; }

void Ball::setVelocityX(float vx){ this->velocity.x = vx; }

void Ball::setVelocityY(float vy){ this->velocity.y = vy; }

void Ball::setDir(bool right, bool up, bool stationary){
    this->dir.right = right;
    this->dir.up = up;
    this->dir.stationary = stationary;
}

void Ball::setDirX(bool right){ this->dir.right = right; }

// getters
// -------------------------------------------------
Vector2 Ball::getPos(){ return (Vector2){this->pos.x, this->pos.y}; }

Vector2 Ball::getSize(){ return (Vector2){this->hitbox.width, this->hitbox.height}; }

Vector2 Ball::getVelocity(){ return this->velocity; }

Dir Ball::getDir(){ return this->dir; }

bool Ball::update(){
    if (this->dir.stationary){
        if (DEBUG) Serial.println(F("[DEBUG - @Ball::update()] ball stationary, returning"));
        return false;
    }

    if (this->velocity.x == 0.0f){
        if (DEBUG) Serial.println(F("[WARNING - @Ball::update()] ball NOT stationary but velocity.x = 0"));
    }

    // out of bounds check (projection) for y axis (x handled @Game::update() )
    float projectedPosY = this->pos.y;
    this->dir.up ? projectedPosY += this->velocity.y : projectedPosY -= this->velocity.y;
    if (projectedPosY <= 1 || projectedPosY >= SCREEN_HEIGHT - 1){ this->dir.up = !this->dir.up; }

    // update position x-axis
    this->dir.right ? this->pos.x += this->velocity.x : this->pos.x -= this->velocity.x;

    // update position y-axis
    this->dir.up ? this->pos.y += this->velocity.y : this->pos.y -= this->velocity.y;

    // update hitbox
    this->updateHitbox();

    return true;
}

void Ball::draw(){ drawRectHB(display, this->hitbox, WHITE); }

void Ball::toggleDirX(){ this->dir.right = !this->dir.right; }

void Ball::calculateVelocity(float playerVelocity, float xIncrement){
    float lim = 4.0f;
    this->velocity.y = (this->friction * playerVelocity);
    this->velocity.y = constrain(this->velocity.y, -lim, lim);
    this->velocity.x += xIncrement;
}

void Ball::updateHitbox(){
    this->hitbox.x = this->pos.x;
    this->hitbox.y = this->pos.y;
}