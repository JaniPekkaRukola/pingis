#include "player.hh"

#include <Adafruit_SSD1306.h>
extern Adafruit_SSD1306 display;
extern unsigned long delta_t;

int getDistance(uint8_t sensor);

Player::Player(){
    this->pos.x = 0;
    this->pos.y = 0;
    this->velocity = 0.0f;
    this->id = 0;

    this->hitbox.x = this->pos.x;
    this->hitbox.y = this->pos.y;
    this->hitbox.width = this->paddleSize.x;
    this->hitbox.height = this->paddleSize.y;
}

Player::~Player(){}

// setters
// -------------------------------------------------
void Player::setPosX(int x){
    this->pos.x = x;
    this->hitbox.x = this->pos.x;
}

void Player::setPosY(int y){
    this->pos.y = y;
    this->hitbox.y = this->pos.y;
}

bool Player::setWidth(int w){
    if (w <= 0) return false;
    this->paddleSize.x = w;
    this->hitbox.width = w;
    return true;
}

bool Player::setHeight(int h){
    if (h <= 0) return false;
    this->paddleSize.y = h;
    this->hitbox.height = h;
    return true;
}

void Player::setId(int id){ this->id = id; }

// getters
// -------------------------------------------------
int Player::getPosX() { return this->pos.x; }

int Player::getPosY() { return this->pos.y; }

float Player::getVelocityF(){ return this->velocity; }

Hitbox Player::getHitbox() { return this->hitbox; }

int Player::getID(){ return this->id; }

void Player::update(){
    bool error = this->updateMovement();

    if (error != 0){
        if (DEBUG) Serial.println("Player " + String(this->id) + " updateMovement() returned with id " + String(error));
        // if (error == 3){ this->velocity = 0.0f; }
    }

    // update hitbox
    this->hitbox.x = this->pos.x;
    this->hitbox.y = this->pos.y;
}

void Player::draw(){ drawRectHB(display, this->hitbox, WHITE); }

void Player::reset(){
    // resets some player vars after a match
    this->velocity = 0.0f;
    for (int i = 0; i < velocitySampleCount; i++){ this->locationHistory[i] = 0.0f; }
}

int Player::updateMovement(){
    bool localDebug1 = false;
    static bool firstRound = true;

    // get distance
    int dist = getDistance(this->sensor);

    // validation
    if (dist < this->minDistance) { return 1; }
    if (dist > this->maxDistance) { return 2; }

    // map distance
    // dist = map(dist, 0, 50, 0, 100);

    // invert (since [0,0] is topleft)
    float dist_inverted = SCREEN_HEIGHT - dist - this->paddleSize.y;

    // discard if too little movement
    if (abs(dist_inverted - this->locationHistory[0]) < this->jitter){ return 3; }

    // discard if too much movement
    if (abs(dist_inverted - this->locationHistory[0] > this->maxMoveDelta) && (firstRound == false)){
        this->newPosCounter++;
        if (this->newPosCounter >= this->newPosCounterLimit){
            newPosCounter = 0;
            if (DEBUG) Serial.println(F("new position assumed"));
            // and continue
        }
        else{ return 4;  }
    }

    // out of bounds check
    if (dist_inverted < 1) dist_inverted = 1;
    if (dist_inverted > SCREEN_HEIGHT - this->paddleSize.y) dist_inverted = SCREEN_HEIGHT - this->paddleSize.y;
    
    // smooth and apply (smoothing almost unnoticeable)
    float rate = 0.1f; // controls how fast smoothing is
    anim_float_to_target(&this->pos.y, dist_inverted, delta_t, rate);
    if (localDebug1) Serial.println("Dt = " + String(delta_t) + "    pos.y = " + String(this->pos.y) + "    dist_inverted = " + String(dist_inverted) + "    dist = " + String(dist));
    if (localDebug1) this->printLocationHistory();
    if (localDebug1) Serial.println("");

    // calc velocity (before updating location history)
    this->calculateVelocity(dist_inverted);

    // update location history 
    arrayAdd(this->locationHistory, this->velocitySampleCount, dist_inverted);

    firstRound = false;

    return 0;
}

void Player::calculateVelocity(float currentDistInverted){
    // calculates approximated velocity fast without using timers
   float oldest = this->locationHistory[this->velocitySampleCount - 1];
   float raw = (currentDistInverted - oldest) / (float)(this->velocitySampleCount - 1);

    // jitterfix
    const float lim = 0.34f;
    if (raw > -lim && raw < lim){
        raw = 0.0f;
    }
    this->velocity = raw;
}

void Player::printLocationHistory(){
    // debug purposes
    Serial.print("LocationHistory[]: ");
    for (int i = 0; i < this->velocitySampleCount; i++){
        Serial.print(String(this->locationHistory[i]) + " | ");
    }
    Serial.println("");
}