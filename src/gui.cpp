#include "gui.hh"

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
    
    // display "GAME OVER!" text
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