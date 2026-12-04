#include "game.hh"
#include "buzzer.hh"
#include <Arduino.h>
#include "struct.hh"

#include <Adafruit_SSD1306.h>
extern Adafruit_SSD1306 display;
extern void saveStatsEEPROM();
extern void saveMatchEEPROM(int p1Score, int p2Score);

Game::Game(){
    // player 1 init
    this->p1.setId(1);
    this->p1.setPosX(this->playerOffset);
    this->p1.sensor = A0;
    this->p1_score = 0;
    
    // player 2 init
    this->p2.setId(2);
    this->p2.setPosX(SCREEN_WIDTH - this->playerOffset - this->p2.getHitbox().width);
    this->p2.sensor = A1;
    this->p2_score = 0;

    // ball init
    this->ball.setSize(this->ballSize, this->ballSize);
    this->ball.setPos((SCREEN_WIDTH / 2) - (this->ball.getSize().x / 2), (SCREEN_HEIGHT / 2) - (this->ball.getSize().y / 2));

    this->game_time = this->settings.gameTime;
}

Game::~Game(){}

bool Game::update(){
    // update players
    this->p1.update();
    this->p2.update();

    // update ball
    this->ball.update();

    float xIncrement; // how much ball velocity.x should increase when colliding with player
    this->settings.increaseSpeed ? xIncrement = this->ballCollisionSpeedIncrease : xIncrement = 0.0f;

    // Collisions:

    // with player 1 (ball going left)
    if (!this->ball.getDir().right){
        
        // Collision with player 1
        if (checkCollision(this->p1)){  // check ball collision with player 1
            if (this->settings.enableAudio) Buzzer::play(Buzzer::PADDLE);   // play sound
            this->ball.setDirX(true);   // set ball direction.x to right

            // calculate new velocity for ball
            this->ball.calculateVelocity(this->p1.getVelocityF(), xIncrement);
        }

        
        // player 2 scores (ball out of bounds (player 1 missed))
        else if (this->ball.getPos().x < 0){
            this->p2_score++;               // increase player score
            this->stats.totalGoals++;       // increase stats
            this->sendScoreUART("UPDATE");  // send update to uart
            if (this->settings.enableAudio) Buzzer::play(Buzzer::SCORE);   // play sound
            this->ball.toggleDirX();        // toggle bar dir
            roundReset();                   // reset round

            if (DEBUG) Serial.println(F("PLAYER 2 SCORES!"));
        }
    }

    // with player 2 (ball going right)
    else{

        // Collision with player 2
        if (checkCollision(this->p2)){  // check ball collision with player 2
            if (this->settings.enableAudio) Buzzer::play(Buzzer::PADDLE);   // play sound
            this->ball.setDirX(false);  // set ball direction.x to left

            // calculate new velocity for ball
            this->ball.calculateVelocity(this->p2.getVelocityF(), xIncrement);
        }

        // player 1 scores (ball out of bounds (player 2 missed))
        else if (this->ball.getPos().x > SCREEN_WIDTH){
            this->p1_score++;               // increase player score
            this->stats.totalGoals++;       // increase stats
            this->sendScoreUART("UPDATE");  // send update to uart
            if (this->settings.enableAudio) Buzzer::play(Buzzer::SCORE);   // play sound
            this->ball.toggleDirX();        // toggle bar dir
            roundReset();                   // reset round

            if (DEBUG) Serial.println(F("PLAYER 1 SCORES!"));
        }
    }
    return true;
}

void Game::draw(){
    // draw players
    p1.draw();
    p2.draw();

    // draw ball
    ball.draw();

    // draw ui
    this->drawUI();
}

void Game::drawUI(){
    // draw top and bottom lines
    display.drawLine(0, 0, SCREEN_WIDTH, 0, WHITE);
    display.drawLine(0, SCREEN_HEIGHT - 1, SCREEN_WIDTH, SCREEN_HEIGHT - 1, WHITE);

    // draw gametime
    if (this->drawGameTime){
        int charCount;  // how many characters in game_time variable (eg: 15 = 2, 9 = 1)
        charCount = (game_time >= 100) ? 3 : (game_time >= 10) ? 2 : 1;

        int x = (SCREEN_WIDTH / 2) - ((charSize_1.x * charCount) + 1) / 2;
        int y = 2;
        display.setTextSize(1);
        display.setCursor(x, y);
        display.print(game_time);
    }
    
    // draw score
    if (this->settings.drawScore){
        int charCount1, charCount2;     // how many digits in score variable (eg: 15 = 2, 9 = 1)
        int offset = 15;                // offset from center
        int y = 8;
        this->p1_score >= 10 ? charCount1 = 2 : charCount1 = 1;
        this->p2_score >= 10 ? charCount2 = 2 : charCount2 = 1;
        display.setTextSize(1);

        // print p1 score
        display.setCursor(((SCREEN_WIDTH / 2) - ((charSize_1.x * charCount1) + 1) / 2) - offset, y);
        display.print(this->p1_score);
        
        // print p2 score
        display.setCursor(((SCREEN_WIDTH / 2) - ((charSize_1.x * charCount2) + 1) / 2) + offset, y);
        display.print(this->p2_score);
    }
}

void Game::startGame(){
    
    // zero score
    this->p1_score = 0;
    this->p2_score = 0;

    // zero ball position
    this->ball.setPos((SCREEN_WIDTH / 2) - (this->ball.getSize().x / 2), (SCREEN_HEIGHT / 2) - (this->ball.getSize().y / 2));
    
    // set player paddle heights
    this->p1.setHeight(this->settings.paddleHeight);
    this->p2.setHeight(this->settings.paddleHeight);

    // get random direction for ball
    uint8_t randomDir = random(0,2);
    this->ball.setDir(randomDir == 1, false, false);

    // set ball default velocity
    this->ball.setVelocity({this->settings.ballSpeed, 0.0});

    // increase counter
    this->stats.gamesPlayed++;

    // set gametime
    this->game_time = this->settings.gameTime;
    
    // start timer if game is not infinite
    if (!this->isGameInifnite()){
        this->startGameTimer();
        this->drawGameTime = true;
    }
    else{
        this->drawGameTime = false;
    }

    // send start to uart
    this->sendScoreUART("START");

    // activate game
    this->gameActive = true;

    if (DEBUG) Serial.println(F("Game starting"));
}

void Game::stopGame(){
    this->ball.setDir(false, false, true);
    this->gameActive = false;
    TIMSK1 &= ~(1 << OCIE1A); // don't compare timer interrupt anymore

    // send end to uart
    this->sendScoreUART("END");

    // save data to eeprom
    saveStatsEEPROM();
    saveMatchEEPROM(this->p1_score, this->p2_score);

    // reset players
    p1.reset();
    p2.reset();

    if (DEBUG) Serial.println(F("Game stopping"));
}

void Game::roundReset(){
    // reset ball pos and velocity
    this->ball.setPos((SCREEN_WIDTH / 2) - (this->ball.getSize().x / 2), (SCREEN_HEIGHT / 2) - (this->ball.getSize().y / 2));
    this->ball.setVelocityY(0.0f);
    if (DEBUG) Serial.println(F("round reset"));
}

bool Game::checkCollision(Player p){
    // checks collisions between specified player and ball
    Hitbox paddle = p.getHitbox();
    Vector2 ballPos = this->ball.getPos();
    Dir ballDir = this->ball.getDir();

    // NOTES:
    // this is a fix for ball going through players paddle at high speeds
    // end ressult of value = 2 was: padding = 25.8 on a 90s game with 0-0 score.
    // without this fix (eg: value = 0) the score was 31-33 on a 90s game 
    // both games had player paddle width = SCREEN_WIDTH
    float padding = 2;    // increased paddle width (paddles hitbox extends behind it for better collision detection with high ball speeds)
    int value = 2;
    padding += this->ball.getVelocity().x * value;  
    // Serial.println("padding = " + String(padding) + "  ball v.x = " + String(this->ball.getVelocity().x));

    // y collision
    if (ballPos.y >= paddle.y && ballPos.y <= (paddle.y + paddle.height)){
        
        // collision with player 2
        if (ballDir.right){
            if (ballPos.x >= paddle.x && ballPos.x <= (paddle.x + paddle.width + padding)){
                if (DEBUG) Serial.println(F("Collision with p2"));
                return true;    // x collision (ball going right)
            }
        }
        // collision with player 1
        else{
            if (ballPos.x <= paddle.x + paddle.width && ballPos.x >= paddle.x - padding){
                if (DEBUG) Serial.println(F("Collision with p1"));
                return true;    // x collision (ball going left)
            }
        }
    }

    // no collision
    return false;
}

void Game::sendScoreUART(const char* event){
    Serial.print(event);
    Serial.print(',');
    Serial.print(this->p1_score);
    Serial.print(',');
    Serial.println(this->p2_score);
}

// timing
// -------------------------------------------------
void Game::gameTimerInitialization() {
    uint8_t old_sreg = SREG;
    cli();
    // Clear interrupt register, control registers and counter register (just in case even while on setup initialization)
    TIMSK1 = 0;
    TCCR1A = 0;
    TCCR1B = 0;
    TCNT1 = 0;

    OCR1A = 15624; // calculated from datasheet's output frequency formula (1 Hz)
    TCCR1B |= (1 << WGM12) | (1 << CS10) | (1 << CS12); // CTC mode and 1024 prescaler
    SREG = old_sreg;
}

void Game::startGameTimer() {
    uint8_t old_sreg = SREG;
    cli();
    TCNT1 = 0; // clear timer1 counter
    // game_time = 60;
    this->timeUp = false;
    TIFR1 = (1 << OCF1A); // clear interrupt flag (if there would be old one hanging)
    TIMSK1 = (1 << OCIE1A); // to compare interrupt
    SREG = old_sreg;
}

void Game::decreaseGameTime() { this->game_time -= 1; }

bool Game::isTimeUp(){ return timeUp; }

void Game::setTimeUp(bool v) { this->timeUp = v; }

int Game::getGameTime(){ return this->game_time; }

bool Game::isGameInifnite(){ return this->settings.infiniteGame; }

int Game::getWinner(){
    if (this->p1_score == this->p2_score){ return 0; }
    if (this->p1_score > this->p2_score){ return this->p1.getID(); }
    return this->p2.getID();
}