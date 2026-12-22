#pragma once

#include "raylib.h"
#include "constants.h"


enum enemyTypes{
    REGULAR,
    CRAWLER,
    BRUTE,
    SHOOTER
};

class Body{
    public:
        Vector3 position;
        Vector3 size;
        BoundingBox box;
        Color colour = BLACK;
        Model model;
    Body();
    virtual void draw(void);
};      

class Building : public Body{
    public:
        Building();
        Building(Vector3 position,Vector3 size);
        void draw(void) override;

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
    float damage = 20.0f;


    void Update();
};


class Player : public Body{
    public:
        Vector3 velocity;
        Vector3 dir;
        float maxSpeed = 20.0f;
        bool isGrounded;
        bool isAlive = true;
        float HP = 100.0f;
        bool crouching = false;
        float maxHP = 100.0f;
        int magSize = 10;
        float reloadTime = 5.0f;
        float maxReloadTime = 5.0f;
        float headLerp = STAND_HEIGHT;
        int bulletsShot = 0;

        Player();
        
        void UpdatePlayerBox();
        void takeDamage(float amount);
};


class Enemy : public Body{
    public:
        Vector3 direction;
        Vector3 toPlayer;
        Vector3 rotationAxis = {0.0f,1.0f,0.0f};
        float speed = 10.0f;
        bool alive = true;
        float angle;
        BoundingBox sepperationBox;
        Vector3 awaydirection = {0,0,0};
        float damagePerSecond = 5.0f;
        bool activated = true;
        float HP = 20;
        ModelAnimation *animations = nullptr;
        int animationCount = 0;
        int currentAnimation = 0;
        float animationFrame = 0.0f;
        enemyTypes species;


        //for shooter
        float bulletTimer = 0.0f;
        float shootInterval = 2.0f;
        Bullet enemyMag[10];
        int currentShot = 0;
    Enemy();
    Enemy(Vector3 Nposition, enemyTypes type);

    BoundingBox GetBox(void);
    void MoveTowardsPlayer(Player& player); 
    void Damage(float amt);
    void draw(void) override;
};


class HealthBox : public Body{
    public:
        bool isSpawned = false;
        float SpawnCounter = 0.0f;
        float SpawnInterval = 10.0f;
        float angle = 0.0f;
        HealthBox();
        void draw(float delta);
};

extern Enemy enemies[MAXIMUM_ENEMIES];
extern Bullet bullets[MAXIMUM_BULLETS];
extern int WorldMap[50][50];