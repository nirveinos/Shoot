#pragma once

#include "raylib.h"
#include "constants.h"
#include "Bodies.h"
#include <string>

extern bool levelUp;

class Button{
    public:
        Rectangle rect;
        std::string string;
        Vector2 textPos;
        Color color = BLUE;

    Button(int x, int y,int width,int height,std::string text);
    Button(int x, int y,int width,int height,std::string text,Color colour);

    bool checkPressed(Vector2 mousePosition);

    void Draw(void);
};

void ShowLevelUpgrades(Player *player);

void drawUIelements(Player& player, int levelEnemyCount, int level);