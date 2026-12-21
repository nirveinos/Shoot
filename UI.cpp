#include "raylib.h"
#include "UI.h"
#include "Bodies.h"

Button::Button(int x, int y,int width,int height,std::string text){
        this -> rect = Rectangle {(float)x,(float)y,(float)width,(float)height};
        this -> string = text;
        this ->textPos = (Vector2){(float)x + 10,(float)y+10};
    }
Button::Button(int x, int y,int width,int height,std::string text,Color colour){
        this -> rect = Rectangle {(float)x,(float)y,(float)width,(float)height};
        this -> string = text;
        this ->textPos = (Vector2){(float)x + 10,(float)y+10};
        this ->color = colour;
    }

bool Button::checkPressed(Vector2 mousePosition){
    return CheckCollisionPointRec(mousePosition, this->rect)
    && IsMouseButtonPressed(MOUSE_BUTTON_LEFT);
}

void Button::Draw(void){
    DrawRectangleRec(this->rect,this->color);
    DrawText(this->string.c_str(),(int)textPos.x,(int)textPos.y,24,WHITE);

}

void ShowLevelUpgrades(Player *player){
    Button incSpeed(50, 50, 200, 100, "20\% speed \nincrease");
    Button incMag(300, 50, 200, 100, "+2 mag increase");
    Button decRel(550, 50, 200, 100, "30% reload \ndecrease");
    Button incHealth(50,200,200,100,"Increase max \nhealth by 15\%");
    if (player->magSize >= MAXIMUM_BULLETS){
        incMag.color = GRAY;
    }
    incSpeed.Draw();
    incMag.Draw();
    decRel.Draw();
    incHealth.Draw();
    Vector2 mousePos = GetMousePosition();
    if(incSpeed.checkPressed(mousePos)){
        player->maxSpeed += player->maxSpeed*0.2f;
        levelUp = false;
    }
    else if(incMag.checkPressed(mousePos) && (player->magSize < MAXIMUM_BULLETS)){
        player->magSize += 2;
        player->bulletsShot += 2;
        levelUp = false;
    }
    else if(decRel.checkPressed(mousePos)){
        player->maxReloadTime -= player->maxReloadTime*0.3f;
        player->reloadTime = player->maxReloadTime;
        levelUp = false;
    }
    else if(incHealth.checkPressed(mousePos)){
        player->maxHP += player->maxHP*0.15;
        levelUp = false;
    }
    
}

void drawUIelements(Player& player, int levelEnemyCount, int level){
    DrawCircle(GetScreenWidth()/2, GetScreenHeight()/2, 4, WHITE); // Crosshair
        Rectangle healthEmp = {20,20,150,20};
        float healthlevel = (player.HP/player.maxHP) * 150.0f;
        Rectangle healthfull = {20,20,healthlevel,20};
        DrawRectangleRec(healthEmp,DARKGRAY);
        DrawRectangleRec(healthfull,GREEN);
        for(int i = 0;i < levelEnemyCount;i++){
                Color colour = GRAY;
                int x = 20 + (i % 10) * 15;
                int y = 80 + (i / 10) * 15;
                if(enemies[i].alive){
                    colour=enemies[i].colour;
                    if(enemies[i].species == enemyTypes::CRAWLER && !enemies[i].activated){
                        colour = WHITE;
                    }
                }
                DrawRectangle(x,y,10,10,colour);
            }
        DrawText(TextFormat("LEVEL:%d",level), 20, 120, 24, WHITE);
        if (player.reloadTime != player.maxReloadTime){
            //DrawText(TextFormat("RELOADING:%.0f",(player.reloadTime)), 20, 80, 24, BLACK);
            DrawRectangle(20,50,150,20,GRAY);
            DrawRectangle(20,50,(player.reloadTime/player.maxReloadTime) * 150,20,WHITE);
        }
        else{
            //DrawText(TextFormat("AMMO LEFT:%d",(player.magSize - bulletsShot)), 20, 80, 24, BLACK);
            for(int i = 0;i < player.magSize;i++){
                Color colour = GRAY;
                int x = 20 + (i % 10) * 15;
                int y = 48 + (i / 10) * 15;
                if(i >= player.bulletsShot)colour=GOLD;
                DrawRectangle(x,y,10,10,colour);
            }
        }
}