#include "raylib.h"
#include "raymath.h"
#include "Bodies.h"
#include "constants.h"
#include <cmath>
#include <iostream>

//body functions
Body::Body(){};
void Body::draw(void){
    DrawCubeV(position,size,colour);
    DrawCubeWiresV(position,size,BLACK);
}

//building functions
Building::Building(){
    colour = (Color){ 12, 14, 19, 255 };
}
Building::Building(Vector3 position,Vector3 size){
    this -> position = position;
    this -> size = size;
    colour = (Color){ 12, 14, 19, 255 };
    box = (BoundingBox){
        {position.x - (size.x/2),
        position.y - (size.y/2),
        position.z - (size.z/2)},

        {position.x + (size.x/2),
        position.y + (size.y/2),
        position.z + (size.z/2)}
    };
}
void Building::draw(void){
    Vector3 modelPosition = position;
    modelPosition.y -= 12;
    DrawModelEx(model,modelPosition,(Vector3){0.0f,1.0f,0.0f},0.0f,(Vector3){1.0f,4.0f,1.0f},colour);
}


Building buildings[MAXIMUM_BUILDINGS + BORDERS];

void Bullet::Update() {
    if (!active) return;

    float dt = GetFrameTime();
    float travelDistance = speed * dt;

    Ray ray = { position, direction };
    Vector3 newposition;
    RayCollision closestHit = { 0 };
    closestHit.distance = travelDistance + 1.0f;
    for (int i = 0; i < MAXIMUM_BUILDINGS + BORDERS; i++) {
        RayCollision collision =
            GetRayCollisionBox(ray, buildings[i].box);

        if (collision.hit && collision.distance < closestHit.distance) {
            closestHit = collision;
        }
    }
    
    if (closestHit.hit && closestHit.distance <= travelDistance) {
        if(collisionCounter >= collisionMax){
            active = false;
            collisionCounter = 0;
            return;
        }
        direction = Vector3Normalize(
            Vector3Reflect(direction, closestHit.normal)
        );
        newposition = Vector3Add(
            closestHit.point,
            Vector3Scale(closestHit.normal, 0.01f)
        );
        collisionCounter ++;
    }
    else {
        newposition = Vector3Add(
            position,
            Vector3Scale(direction, travelDistance)
        );
    }
    if (newposition.y < radius){
        direction = Vector3Normalize(Vector3Reflect(direction,(Vector3){0.0f,1.0f,0.0f}));
        newposition = Vector3Add(
            position,
            Vector3Scale(direction, travelDistance)
        );
        newposition.y = radius;
    }
    position = newposition;
}

//ENEMY FUNCTIONS
Enemy::Enemy() {
    position = {0, 0, 0};
    size = {2.0f,2.0f,2.0f};
    colour = RED;
    alive = false;
}
Enemy::Enemy(Vector3 Nposition, enemyTypes type){
    position = Nposition;
    size = {2.0f,2.0f,2.0f};
    switch(type){
        case enemyTypes::CRAWLER:
            position.y = 0.0f;
            activated = false;
            colour = (Color){0,0,0,0};
            break;
        case enemyTypes::BRUTE:
            size.y = 2;
            position.y = 0.0f + (size.y/2);
            HP = 40;
            damagePerSecond = 5.0f;
            colour = (Color)DARKGREEN;
            break;
        case enemyTypes::REGULAR:
            position.y = 0.0f + (size.y/2);
            colour = (Color)RED;
            break;
        case enemyTypes::SHOOTER:
            size = Vector3Scale(size,2);
            position.y = 0.0f + (size.y/2);
            damagePerSecond = 0.0f;
            colour = (Color)BLUE;
    }
    species = type;
    box = (BoundingBox){
        {
        position.x - size.x / 2,
        position.y - size.y / 2,
        position.z - size.z / 2
        },
        {
        position.x + size.x / 2,
        position.y + size.y / 2,
        position.z + size.z / 2
        }
            };
    sepperationBox = (BoundingBox){
        {
        position.x - (size.x + ENEMY_SEPPERATION) / 2,
        position.y - (size.y + ENEMY_SEPPERATION)/ 2,
        position.z - (size.z + ENEMY_SEPPERATION)/ 2
        },
        {
        position.x + (size.x + ENEMY_SEPPERATION)/ 2,
        position.y + (size.y + ENEMY_SEPPERATION)/ 2,
        position.z + (size.z + ENEMY_SEPPERATION)/ 2
        }
                        };
}


void Enemy::MoveTowardsPlayer(Player& player)
{   
    if(alive){
        
        float dt = GetFrameTime();

        toPlayer = Vector3Subtract(player.position, position);
        toPlayer.y = 0.0f;
        float distanceToPlayer = Vector3Length(toPlayer);
        //for crawlers
        if(!activated){
            rotationAxis = (Vector3){1.0f,0.0f,0.0f};
            if(position.y >= 2.0f){
                position.y = 1.0f;
                activated = true;
                rotationAxis = {0.0f,1.0f,0.0f};
                return;
            }
            else{
                if(distanceToPlayer < 25.0){
                    position.y += (speed/12.0f) * dt;
                    angle += (speed/12.0f) * dt * 45;
                    colour = GREEN;
                    return;
                }
                else if(position.y > 0.0f){
                    position.y += 0.5 * dt;
                    angle += (speed/12.0f) * dt * 45;
                    return;
                }
                angle = 270.0f;
                return;
            }
        }
        angle = atan2f(toPlayer.x, toPlayer.z) * RAD2DEG;
        if (distanceToPlayer < 0.5f){
            direction = {0.0f, 0.0f, 0.0f};
            return;
        }

        Vector3 directDirection = Vector3Normalize(toPlayer);

        Ray rayToPlayer = {position,directDirection};

        bool blocked = false;

        for (int i = 0; i < MAXIMUM_BUILDINGS + BORDERS; i++){
            RayCollision collision = GetRayCollisionBox(rayToPlayer, buildings[i].box);

            if (collision.hit && collision.distance < distanceToPlayer){
                blocked = true;
                break;
            }
        }
        if (species == enemyTypes::SHOOTER)
        {
            for (int i = 0; i < 10; i++)
            {
                if (enemyMag[i].active)
                {
                    enemyMag[i].Update();
                }
            }
        }   
        if(blocked)
        {
            if(distanceToPlayer > 75.0f)return;
            if(player.crouching && distanceToPlayer > 25.0f)return;
            int relativeX = (int)roundf((position.x + 125.0f) / 5.0f);

            int relativeZ = (int)roundf((position.z + 125.0f) / 5.0f);

            int around[4][2] = {
                {0, -1},
                {0,  1},
                {1,  0},
                {-1, 0}
            };

            float lowestH = INFINITY;
            Vector3 targetTile = position;
            bool foundTile = false;

            for (int i = 0; i < 4; i++){
                int targetX = relativeX + around[i][0];
                int targetZ = relativeZ + around[i][1];

                if (targetX < 0 || targetX > 50 ||targetZ < 0 || targetZ > 50){
                    continue;
                }

                if (WorldMap[targetX][targetZ] != 0){
                    continue;
                }

                float worldX = targetX * 5.0f - 125.0f;
                float worldZ = targetZ * 5.0f - 125.0f;

                Vector3 tile = {worldX, position.y, worldZ};

                float h = Vector3Distance(player.position,(Vector3){worldX, player.position.y, worldZ});

                if (h < lowestH)
                {
                    lowestH = h;
                    targetTile = tile;
                    foundTile = true;
                }
            }

            Vector3 toTile = Vector3Subtract(targetTile, position);
            toTile.y = 0.0f;

            direction = Vector3Normalize(toTile);
            if(species == enemyTypes::SHOOTER){
                if (distanceToPlayer < 21.0f){
                    direction = Vector3Normalize(Vector3CrossProduct(direction,(Vector3){0.0f,1.0f,0.0f}));
                }
            }
        }
        else{
            if (species == enemyTypes::SHOOTER)
            {
                if (distanceToPlayer > 50.0f)
                {
                    // Approach the player until within shooting range
                    direction = directDirection;
                }
                else if(distanceToPlayer < 12.0f){
                    direction = Vector3Negate(directDirection);
                }
                else
                {
                    direction = {0.0f, 0.0f, 0.0f};
                    bulletTimer += dt;

                    if (bulletTimer >= shootInterval)
                    {
                        int active = 0;
                        for (int i = 0; i < 10; i++)
                        {   
                            if (!enemyMag[i].active)
                            {
                                enemyMag[i].active = true;
                                enemyMag[i].position = position;
                                enemyMag[i].direction = Vector3Normalize(directDirection);
                                enemyMag[i].speed = 60.0f;
                                enemyMag[i].damage = 10.0f;

                                bulletTimer = 0.0f;
                                break;
                            }
                            
                        }
                    }
                }

                
            }
            else
            {
                direction = directDirection;
            }
        }
        
        position.x += direction.x * speed * dt;
        position.z += direction.z * speed * dt;

        box = GetBox();

        sepperationBox = {
            {
                position.x - (size.x + ENEMY_SEPPERATION) / 2,
                position.y - (size.y + ENEMY_SEPPERATION) / 2,
                position.z - (size.z + ENEMY_SEPPERATION) / 2
            },
            {
                position.x + (size.x + ENEMY_SEPPERATION) / 2,
                position.y + (size.y + ENEMY_SEPPERATION) / 2,
                position.z + (size.z + ENEMY_SEPPERATION) / 2
            }
        };
    }
}


void Enemy::Damage(float amt){
    HP -= amt;
    if(HP <= 0.0f){
        HP = 0.0f;
        if(species == enemyTypes::SHOOTER){
            for(int i = 0; i < 10;i++){
                enemyMag[i].active = false;
            }
        }
        alive = false;
    }
}

void Enemy::draw() {
    Vector3 drawPos = {position.x,position.y - (size.y / 2.0f),position.z};

    if (!activated) {
        drawPos.y = position.y - size.y;
    }

    // Play the current animation
    if (animations != nullptr && animationCount > 0 && currentAnimation >= 0 && currentAnimation < animationCount) {

        ModelAnimation anim = animations[currentAnimation];

        if (anim.keyframeCount > 0) {
            animationFrame += 24.0f * GetFrameTime();

            if (animationFrame >= anim.keyframeCount) {
                animationFrame = 0.0f;
            }

            UpdateModelAnimation(model,anim,(int)animationFrame);
        }
    }

    DrawModelEx(
        model,
        drawPos,
        rotationAxis,
        angle,
        size,
        WHITE
    );
}

BoundingBox Enemy::GetBox(void){
    BoundingBox box = GetModelBoundingBox(model);

    Vector3 min = {position.x + box.min.x * size.x, position.y + box.min.y * size.y, position.z + box.min.z * size.z};
    Vector3 max = {position.x + box.max.x * size.x, position.y + box.max.y * size.y, position.z + box.max.z * size.z};

    return (BoundingBox){min,max};
}
//player functions   
Player::Player(){
    size = (Vector3){2.0f,2.0f,2.0f};
};
void Player::UpdatePlayerBox(){
    box = {
        {
            position.x - size.x,
            position.y,
            position.z - size.x
        },
        {
            position.x + size.x,
            position.y + BOTTOM_HEIGHT + 2.0f * headLerp,
            position.z + size.x
        }
    };
}
void Player::takeDamage(float amount){
    HP -= amount;
    if(HP <= 0){
        isAlive = false;
    }
}

//healthbox functions
HealthBox::HealthBox(){
    position = (Vector3){0.0f,1.0f,0.0f};
    size = (Vector3){2.0f,2.0f,2.0f};
    colour = (Color)PURPLE;
}

void HealthBox::draw(float delta){
    angle += 90 * delta;
    DrawModelEx(model,position,(Vector3){0.0f,1.0f,0.0f},angle,(Vector3){1.0f,1.0f,1.0f},GREEN);
}
