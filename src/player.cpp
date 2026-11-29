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

int Player::getPosX() { return this->pos.x; }
int Player::getPosY() { return this->pos.y; }
Hitbox Player::getHitbox() { return this->hitbox; }
float Player::getVelocityF(){ return this->velocity; }
void Player::setId(int id){ this->id = id; }

void Player::setPosX(int x){
    // TODO: out of bounds check
    this->pos.x = x;
    this->hitbox.x = this->pos.x;
}
void Player::setPosY(int y){
    // TODO: out of bounds check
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
bool Player::draw(){
    drawRectHB(display, this->hitbox, WHITE);
    return true;
}

void Player::reset(){
    // resets some player vars after a match
    this->velocity = 0.0f;
    for (int i = 0; i < velocitySampleCount; i++){ this->locationHistory[i] = 0.0f; }
}

void Player::calculateVelocity(float currentDistInverted){
    // calculates approximated velocity fast without using timers
    /*
    float v = 0.0f;
    for (int i = 0; i < velocitySampleCount; i++){
        v += locationHistory[i];
    }
    v /= (float)velocitySampleCount;
    // this->velocity = abs(v - locationHistory[0]);
    this->velocity = v - locationHistory[0];
    if (this->velocity == -0.0f) this->velocity = 0.0f; // prevent weird -0.0f value
    
    // Serial.println("P1 v[]: " + String(this->locationHistory[0]) + ", " + String(this->locationHistory[1]) + ", " + String(this->locationHistory[2]));
    // Serial.println("vel = " + String(this->velocity));
    // Serial.println();
    */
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
    Serial.print("LocationHistory[]: ");
    for (int i = 0; i < this->velocitySampleCount; i++){
        Serial.print(String(this->locationHistory[i]) + " | ");
    }
    Serial.println("");
}

void Player::update(){

    bool res = this->updateMovement();

    if (res != 0){
        // if (1) Serial.println("Player " + String(this->id) + " updateMovement() returned with id " + String(res));
        // if (res == 3){ this->velocity = 0.0f; }
    }

    // update hitbox
    this->hitbox.x = this->pos.x;
    this->hitbox.y = this->pos.y;

    // debug
    // if (this->id == 1){
    //     Serial.println("Velocity = " + String(this->velocity));
    //     this->printLocationHistory();
    //     Serial.println("");
    // }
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
    if (dist_inverted < 0) dist_inverted = 0;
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

    // if (this->id == 1) Serial.println("dist = " + String(dist) + "   dist_inve = " + String(dist_inverted));

    firstRound = false;

    return 0;
}