#pragma once

#include "raylib.h"
#include "constants.h"



class Building{
    public:
        Vector3 position;
        Vector3 size;
        BoundingBox box;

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


class Enemy{
    public:
        Vector3 position;
        Vector3 direction;
        float speed = 10.0f;
        Vector3 size = {2,2,2};
        bool alive = false;
        BoundingBox hitBox;
        BoundingBox sepperationBox;
        Vector3 awaydirection = {0,0,0};
    Enemy();
    Enemy(Vector3 Nposition);


    void MoveTowardsPlayer(Vector3 playerPosition);
    

};

struct Player{
    Vector3 position;
    Vector3 velocity;
    Vector3 dir;
    float maxSpeed = 20.0f;
    bool isGrounded;
    bool isAlive = true;
    float HP = 100.0f;
    float maxHP = 100.0f;
    float size = 2.0f;
    int magSize = 20;
    float reloadTime = 5.0f;
    float maxReloadTime = 5.0f;
};

struct HealthBox{
    bool isSpawned = false;
    float SpawnCounter = 0.0f;
    float SpawnInterval = 10.0f;
    Vector3 position = {0, 1, 0};
};

extern Enemy enemies[MAXIMUM_ENEMIES];
extern Bullet bullets[MAXIMUM_BULLETS];