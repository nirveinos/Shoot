#pragma once

#include "raylib.h"
#include "constants.h"


class Body{
    public:
        Vector3 position;
        Vector3 size;
        BoundingBox box;
    Body();
};      

class Building : public Body{
    public:

        Building();
        Building(Vector3 position,Vector3 size);


        void Draw(Color colour);
};

extern Building buildings[MAXIMUM_BUILDINGS + BORDERS];


class Bullet {
public:
    Vector3 position = {0, 0, 0};
    Vector3 direction = {0, 0, 1};
    float speed = 40.0f;
    bool active = false;
    float radius = 0.1f;
    int collisionCounter = 0;
    int collisionMax = 2;


    void Update();
};


class Enemy : public Body{
    public:
        Vector3 direction;
        float speed = 10.0f;
        bool alive = false;
        BoundingBox sepperationBox;
        Vector3 awaydirection = {0,0,0};
        bool tangentChecked = false;;
        bool Xflipped = false;
    Enemy();
    Enemy(Vector3 Nposition);


    void MoveTowardsPlayer(Vector3 playerPosition);
    

};

class Player : public Body{
    public:
        Vector3 velocity;
        Vector3 dir;
        float maxSpeed = 20.0f;
        bool isGrounded;
        bool isAlive = true;
        float HP = 100.0f;
        float maxHP = 100.0f;
        int magSize = 20;
        float reloadTime = 5.0f;
        float maxReloadTime = 5.0f;
        float headLerp = STAND_HEIGHT;

        Player();
        
        void UpdatePlayerBox();
};

struct HealthBox{
    bool isSpawned = false;
    float SpawnCounter = 0.0f;
    float SpawnInterval = 10.0f;
    Vector3 position = {0, 1, 0};
};

extern Enemy enemies[MAXIMUM_ENEMIES];
extern Bullet bullets[MAXIMUM_BULLETS];
extern int WorldMap[50][50];