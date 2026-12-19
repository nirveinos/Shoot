#include "raylib.h"
#include "raymath.h"
#include "Bodies.h"
#include "constants.h"


Body::Body(){};
Building::Building(){}
Building::Building(Vector3 position,Vector3 size){
    this -> position = position;
    this -> size = size;
    box = (BoundingBox){
        {position.x - (size.x/2),
        position.y - (size.y/2),
        position.z - (size.z/2)},

        {position.x + (size.x/2),
        position.y + (size.y/2),
        position.z + (size.z/2)}
    };
}
void Building::Draw(Color colour){
    DrawCubeV(position,size,colour);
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





Enemy::Enemy() {
    position = {0, 0, 0};
    size = {2.0f,2.0f,2.0f};
}
Enemy::Enemy(Vector3 Nposition){
    position = Nposition;
    size = {2.0f,2.0f,2.0f};
    position.y = 0.0f + (size.y/2);
    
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
void Enemy::MoveTowardsPlayer(Vector3 playerPosition)
    {
        float dt = GetFrameTime();

        Vector3 toPlayer = Vector3Subtract(playerPosition, position);
        toPlayer.y = 0.0f;
        float distanceToPlayer = Vector3Length(toPlayer);
        RayCollision currentCollision = {};
        if (Vector3Length(toPlayer) > 0.001f)
            toPlayer = Vector3Normalize(toPlayer);
        Ray toPlayerRayLeft = {box.min,toPlayer};
        Ray toPlayerRayRight = {box.max,toPlayer};

        Vector3 moveDirection = Vector3Add(toPlayer, awaydirection);
        moveDirection.y = 0.0f;

        if (Vector3Length(moveDirection) > 0.001f)
            direction = Vector3Normalize(moveDirection);
        for(int i = 0; i < MAXIMUM_BUILDINGS; i++){
            Building& building = buildings[i];
            RayCollision collisionL = GetRayCollisionBox(toPlayerRayLeft,building.box);
            RayCollision collisionR = GetRayCollisionBox(toPlayerRayRight,building.box);
            if(collisionL.hit){
                currentCollision = collisionL;
                break;
                
            }
            else if(collisionR.hit){   
                currentCollision = collisionR;
                break;
            }     
            
        }
        if(currentCollision.distance < distanceToPlayer){
            if(!tangentChecked){
                Vector3 tangent = Vector3Normalize(Vector3CrossProduct((Vector3){0,1,0},currentCollision.normal));
                direction = tangent;
                tangentChecked = true;
                Xflipped = false;
            }
            else if(!Xflipped){
                direction.x *= -1.0f;
                Xflipped = true;
                tangentChecked = false;
            }
            }
        position.x += direction.x * speed * dt;
        position.z += direction.z * speed * dt;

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
        this ->sepperationBox = (BoundingBox){
                    {
                    position.x - (size.x + ENEMY_SEPPERATION )/ 2,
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
