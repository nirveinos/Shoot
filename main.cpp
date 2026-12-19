#include "raylib.h"
#include "raymath.h"
#include <iostream>

#define GRAVITY         32.0f
#define CROUCH_SPEED     5.0f
#define JUMP_FORCE      12.0f
#define MAX_ACCEL      150.0f

#define FRICTION         0.86f

#define AIR_DRAG         0.98f

#define CONTROL         15.0f
#define CROUCH_HEIGHT    0.0f
#define STAND_HEIGHT     1.0f
#define BOTTOM_HEIGHT    0.5f

#define NORMALIZE_INPUT  0
#define MAXIMUM_ENEMIES  20
#define MAXIMUM_BULLETS  20
#define MAXIMUM_BUILDINGS 200
#define BORDERS 4
;
struct Body{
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
Vector2 sensitivity = { 0.001f, 0.001f };
int enemyCount = 0;
int level = 1;
int bulletsShot = 0;
bool gunDown = false;
bool levelUp = false;
bool wasLevelUp = false;

HealthBox healthbox;
Body player;
Vector2 lookRotation = { 0 };
Vector2 lean = { 0 };
float headTimer = 0.0f;
float walkLerp = 0.0f;
float headLerp = STAND_HEIGHT;
float enemySepperation = 1.5f;
int levelEnemyCount = 5 + (2 * level);

static void DrawLevel(void);
static void UpdateCameraFPS(Camera *camera);
static void UpdateBody(Body *body, float rot, char side, char forward, bool jumpPressed, bool crouchHold);
void ShowLevelUpgrades(Body *player);
void loadLevel(void);


class Building{
    public:
        Vector3 position;
        Vector3 size;
        BoundingBox box;

        Building(){}
        Building(Vector3 position,Vector3 size){
            this -> position = position;
            this -> size = size;
            this->box = (BoundingBox){
                {position.x - (size.x/2),
                position.y - (size.y/2),
                position.z - (size.z/2)},

                {position.x + (size.x/2),
                position.y + (size.y/2),
                position.z + (size.z/2)}
            };
        }
        void Draw(Color colour){
            DrawCubeV(this->position,this->size,colour);
        }
};

Building buildings[MAXIMUM_BUILDINGS + BORDERS];

class Bullet {
public:
    Vector3 position = {0, 0, 0};
    Vector3 direction = {0, 0, 1};
    float speed = 40.0f;
    bool active = false;
    float radius = 0.1f;
    int collisionCounter = 0;
    int collisionMax = 2;
    void Update() {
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
    Enemy() {
    position = {0, 0, 0};
    }
    Enemy(Vector3 Nposition){
        this->position = Nposition;
        this->position.y = 0.0f + (this->size.y/2);
        this ->hitBox = (BoundingBox){
                        {
                        this->position.x - this->size.x / 2,
                        this->position.y - this->size.y / 2,
                        this->position.z - this->size.z / 2
                        },
                        {
                        this->position.x + this->size.x / 2,
                        this->position.y + this->size.y / 2,
                        this->position.z + this->size.z / 2
                        }
                            };
        this ->sepperationBox = (BoundingBox){
                        {
                        this->position.x - (this->size.x + enemySepperation) / 2,
                        this->position.y - (this->size.y + enemySepperation)/ 2,
                        this->position.z - (this->size.z + enemySepperation)/ 2
                        },
                        {
                        this->position.x + (this->size.x + enemySepperation)/ 2,
                        this->position.y + (this->size.y + enemySepperation)/ 2,
                        this->position.z + (this->size.z + enemySepperation)/ 2
                        }
                            };
    }
    void MoveTowardsPlayer(Vector3 playerPosition)
        {
            float dt = GetFrameTime();

            Vector3 toPlayer = Vector3Subtract(playerPosition, this->position);
            toPlayer.y = 0.0f;
            float distanceToPlayer = Vector3Length(toPlayer);
            RayCollision currentCollision = {};
            if (Vector3Length(toPlayer) > 0.001f)
                toPlayer = Vector3Normalize(toPlayer);
            Ray toPlayerRayLeft = {this->hitBox.min,toPlayer};
            Ray toPlayerRayRight = {this->hitBox.max,toPlayer};

            Vector3 moveDirection = Vector3Add(toPlayer, this->awaydirection);
            moveDirection.y = 0.0f;

            if (Vector3Length(moveDirection) > 0.001f)
                this->direction = Vector3Normalize(moveDirection);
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
                    Vector3 tangent = Vector3Normalize(Vector3CrossProduct((Vector3){0,1,0},currentCollision.normal));
                    this->direction = tangent;
                }
            this->position.x += this->direction.x * this->speed * dt;
            this->position.z += this->direction.z * this->speed * dt;

            this->hitBox = (BoundingBox){
                {
                    this->position.x - this->size.x / 2,
                    this->position.y - this->size.y / 2,
                    this->position.z - this->size.z / 2
                },
                {
                    this->position.x + this->size.x / 2,
                    this->position.y + this->size.y / 2,
                    this->position.z + this->size.z / 2
                }
            };
            this ->sepperationBox = (BoundingBox){
                        {
                        this->position.x - (this->size.x + enemySepperation )/ 2,
                        this->position.y - (this->size.y + enemySepperation)/ 2,
                        this->position.z - (this->size.z + enemySepperation)/ 2
                        },
                        {
                        this->position.x + (this->size.x + enemySepperation)/ 2,
                        this->position.y + (this->size.y + enemySepperation)/ 2,
                        this->position.z + (this->size.z + enemySepperation)/ 2
                        }
                        };
        }
    

};

class Button{
    public:
        Rectangle rect;
        std::string string;
        Vector2 textPos;
        Color color = BLUE;

    Button(int x, int y,int width,int height,std::string text){
        this -> rect = Rectangle {(float)x,(float)y,(float)width,(float)height};
        this -> string = text;
        this ->textPos = (Vector2){(float)x + 10,(float)y+10};
    }
    Button(int x, int y,int width,int height,std::string text,Color colour){
        this -> rect = Rectangle {(float)x,(float)y,(float)width,(float)height};
        this -> string = text;
        this ->textPos = (Vector2){(float)x + 10,(float)y+10};
        this ->color = colour;
    }

    bool checkPressed(Vector2 mousePosition){
        return CheckCollisionPointRec(mousePosition, this->rect)
        && IsMouseButtonPressed(MOUSE_BUTTON_LEFT);
    }

    void Draw(void){
        DrawRectangleRec(this->rect,this->color);
        DrawText(this->string.c_str(),(int)textPos.x,(int)textPos.y,24,WHITE);

    }
};


Enemy enemies[MAXIMUM_ENEMIES];
Bullet bullets[MAXIMUM_BULLETS];


int main(void)
{
   
    const int screenWidth = 800;
    const int screenHeight = 450;
    SetRandomSeed((unsigned int)time(nullptr));
    InitWindow(screenWidth, screenHeight, "Shoot");
    RenderTexture2D screenPlayer = LoadRenderTexture(800, 450);
    RenderTexture2D topView = LoadRenderTexture(160,160);

    Rectangle screenRect = {0, 0,800,-450};
    Rectangle miniMapRect = {0,0,160,-160};

    Mesh gunMesh = GenMeshCube(0.3f, 0.3f, 0.8f);
    Model gunModel = LoadModelFromMesh(gunMesh);
    //two cameras one controls the mini map and the other controls the whole actual screen
    Camera camera = { 0 };
    camera.fovy = 60.0f;
    camera.projection = CAMERA_PERSPECTIVE;
    camera.position = (Vector3){
        player.position.x,
        player.position.y + (BOTTOM_HEIGHT + headLerp),
        player.position.z,
    };
    Camera miniMap = { 0 };
    miniMap.fovy = 60.0f;
    miniMap.projection = CAMERA_ORTHOGRAPHIC;
    miniMap.position = (Vector3){player.position.x,100.0f,player.position.z};
    miniMap.up = (Vector3){0.0f,0.0f,-1.0f};
    loadLevel();
    UpdateCameraFPS(&camera);
    DisableCursor();
    SetTargetFPS(60);

    // Main game loop
    while (!WindowShouldClose()) 
       
    {
        if (levelUp && !wasLevelUp)
         {
            EnableCursor();
            wasLevelUp = true;
        }
    else if (!levelUp && wasLevelUp)
        {
            DisableCursor();
            wasLevelUp = false;
        }
        BeginDrawing();
        ClearBackground(RAYWHITE);
        if (player.isAlive && !levelUp){
            if (enemyCount == 0) {
                levelEnemyCount = 5 + (2 * level);
                float levelSpeed = 10.0f + (2.0f * level);

                if (levelEnemyCount > MAXIMUM_ENEMIES)
                    levelEnemyCount = MAXIMUM_ENEMIES;

                for (int i = 0; i < levelEnemyCount; i++) {
                    float x,z;
                    do {
                        x = (float)GetRandomValue(-125, 125);
                        z = (float)GetRandomValue(-125, 125);
                    } while (
                        fabsf(player.position.x - x) <= 20 ||
                        fabsf(player.position.z - z) <= 20
                    );

                    Enemy newEnemy((Vector3){x, 0, z});
                    newEnemy.speed = levelSpeed;
                    newEnemy.alive = true;
                    enemies[i] = newEnemy;
                    
                }

                enemyCount = levelEnemyCount;
            }
            Vector2 mouseDelta = GetMouseDelta();
            lookRotation.x -= mouseDelta.x*sensitivity.x;
            lookRotation.y += mouseDelta.y*sensitivity.y;        
                    
            Vector3 viewForward = Vector3Normalize(Vector3Subtract(camera.target, camera.position));
            Vector3 right = Vector3Normalize(Vector3CrossProduct(viewForward, camera.up));
            Vector3 gunPosition = camera.position;

            gunPosition = Vector3Add(gunPosition, Vector3Scale(viewForward, 1.5f));
            gunPosition = Vector3Add(gunPosition, Vector3Scale(right, 0.5f));
            gunPosition = Vector3Add(gunPosition, Vector3Scale(camera.up, -0.4f));
            
            Vector3 defaultForward = { 0.0f, 0.0f, 1.0f };
            Vector3 rotationAxis = Vector3CrossProduct(defaultForward, viewForward);
            float rotationAngle = Vector3Angle(defaultForward, viewForward) * RAD2DEG;
            if (Vector3Length(rotationAxis) < 0.2f) {
                rotationAxis = (Vector3){ 0.0f, 0.0f, 0.0f };
            } 
            else {
                rotationAxis = Vector3Normalize(rotationAxis);
            }
            char sideway = (IsKeyDown(KEY_D) - IsKeyDown(KEY_A));
            char forward = (IsKeyDown(KEY_W) - IsKeyDown(KEY_S));
            bool crouching = IsKeyDown(KEY_LEFT_CONTROL);
            float delta = GetFrameTime();

            if (IsMouseButtonPressed(MOUSE_BUTTON_LEFT)) {
                
                for (int i = 0; i < player.magSize; i++) {
                    if (bulletsShot != player.magSize){
                        if (!bullets[i].active) {
                            bullets[i].direction = Vector3Normalize(Vector3Subtract(camera.target, camera.position));
                            bullets[i].position = Vector3Add(gunPosition,Vector3Scale(bullets[i].direction, 1.0f));
                            bullets[i].active = true;
                            bulletsShot++;
                            break;
                        }
                    }
            

                }
                
            }
            if (bulletsShot == player.magSize){
                if (player.reloadTime > 0){
                    player.reloadTime -= delta;
                    gunDown = true;
                }
                else{
                    player.reloadTime = player.maxReloadTime;
                    bulletsShot = 0;
                    gunDown = false;
                }
            }
            UpdateBody(&player, lookRotation.x, sideway, forward, IsKeyPressed(KEY_SPACE), crouching);

            BoundingBox playerBox =  {
            {
                player.position.x - player.size,
                player.position.y - headLerp,
                player.position.z - player.size
            },
            {
                player.position.x + player.size,
                player.position.y + headLerp,
                player.position.z + player.size  
            }
            };
            
            headLerp = Lerp(headLerp, (crouching ? CROUCH_HEIGHT : STAND_HEIGHT), 20.0f*delta);
            camera.position = (Vector3){
                player.position.x,
                player.position.y + (BOTTOM_HEIGHT + headLerp),
                player.position.z,
            };

            if (player.isGrounded && ((forward != 0) || (sideway != 0)))
            {
                headTimer += delta*3.0f;
                walkLerp = Lerp(walkLerp, 1.0f, 10.0f*delta);
                camera.fovy = Lerp(camera.fovy, 55.0f, 5.0f*delta);
            }
            else
            {
                walkLerp = Lerp(walkLerp, 0.0f, 10.0f*delta);
                camera.fovy = Lerp(camera.fovy, 60.0f, 5.0f*delta);
            }

            lean.x = Lerp(lean.x, sideway*0.02f, 10.0f*delta);
            lean.y = Lerp(lean.y, forward*0.015f, 10.0f*delta);
            
            for(int i = 0; i < player.magSize; i++){
                    if(bullets[i].active){
                        Bullet& current_bullet = bullets[i];
                        if(current_bullet.position.y < 0 ||current_bullet.position.y > 30 ||current_bullet.position.x < -125 || current_bullet.position.x > 125 ||current_bullet.position.z < -125 ||current_bullet.position.z > 125){
                            current_bullet.active = false;
                        
                        }
                        else{
                            current_bullet.Update();
                        }
                         
                    }
                }
            for(int i = 0;i<MAXIMUM_ENEMIES;i++){
                
                if(enemies[i].alive){
                    enemies[i].MoveTowardsPlayer(player.position);
                    Enemy& enemy = enemies[i];
                    BoundingBox enemyBox = enemy.hitBox;
                        for(int i = 0; i < player.magSize; i++){
                            if (bullets[i].active){
                                if(CheckCollisionBoxSphere(enemyBox,bullets[i].position,bullets[i].radius)){
                                    enemy.alive = false;
                                    bullets[i].active = false;
                                    enemyCount --;
                                    if (enemyCount == 0){
                                        level ++;
                                        levelUp = true;
                                    }
                                }
                            }
                            
                        }
                        if(CheckCollisionBoxes(playerBox,enemyBox)){
                            player.HP -= 2*delta;
                            if (player.HP <= 0){
                                player.isAlive = false;
                            }
                        }
                        enemy.awaydirection = (Vector3){0, 0, 0};
                    for (int j = 0; j < MAXIMUM_BUILDINGS + BORDERS; j++)
                    {
                        
                        Building& building = buildings[j];
                        if (CheckCollisionBoxes(playerBox, building.box)){
                            float overlapX = fminf(
                                playerBox.max.x - building.box.min.x,
                                building.box.max.x - playerBox.min.x
                            );

                            float overlapZ = fminf(
                                playerBox.max.z - building.box.min.z,
                                building.box.max.z - playerBox.min.z
                            );

                            if (overlapX < overlapZ){
                                if (player.position.x < building.position.x){
                                    player.position.x -= overlapX;
                                }
                                else{
                                    player.position.x += overlapX;
                                }

                                player.velocity.x = 0.0f;
                            }
                            else{
                                if (player.position.z < building.position.z){
                                    player.position.z -= overlapZ;
                                }
                                else{
                                    player.position.z += overlapZ;
                                }

                                player.velocity.z = 0.0f;
                            }

                            playerBox = {
                                {
                                    player.position.x - player.size,
                                    player.position.y - headLerp,
                                    player.position.z - player.size
                                },
                                {
                                    player.position.x + player.size,
                                    player.position.y + headLerp,
                                    player.position.z + player.size
                                }
                            };
                        }

                        if (!CheckCollisionBoxes(enemy.hitBox, building.box))
                            continue;

                        
                        float overlapX = fminf(
                            enemy.hitBox.max.x - building.box.min.x,
                            building.box.max.x - enemy.hitBox.min.x
                        );

                        float overlapZ = fminf(
                            enemy.hitBox.max.z - building.box.min.z,
                            building.box.max.z - enemy.hitBox.min.z
                        );

                        
                        if (overlapX < overlapZ){
                        
                            if (enemy.position.x < building.position.x){
                                enemy.position.x = building.box.min.x - enemy.size.x / 2.0f;
                            }
                            else{
                                enemy.position.x = building.box.max.x + enemy.size.x / 2.0f;
                            }
                        }
                        else{
                            if (enemy.position.z < building.position.z){
                                enemy.position.z = building.box.min.z - enemy.size.z / 2.0f;
                            }
                            else{    
                                enemy.position.z = building.box.max.z + enemy.size.z / 2.0f;
                            }
                        }
                        enemy.hitBox = {
                            {
                                enemy.position.x - enemy.size.x / 2.0f,
                                enemy.position.y - enemy.size.y / 2.0f,
                                enemy.position.z - enemy.size.z / 2.0f
                            },
                            {
                                enemy.position.x + enemy.size.x / 2.0f,
                                enemy.position.y + enemy.size.y / 2.0f,
                                enemy.position.z + enemy.size.z / 2.0f
                            }
                        };
                    }
                    for (int j = i + 1; j < MAXIMUM_ENEMIES; j++) {
                        if (j == i || !enemies[j].alive) {
                            continue;
                        }

                         if (!CheckCollisionBoxes(enemy.sepperationBox, enemies[j].sepperationBox))
                            continue;

                        
                        float overlapX = fminf(
                            enemy.sepperationBox.max.x - enemies[j].sepperationBox.min.x,
                            enemies[j].sepperationBox.max.x - enemy.sepperationBox.min.x
                        );

                        float overlapZ = fminf(
                            enemy.sepperationBox.max.z - enemies[j].sepperationBox.min.z,
                            enemies[j].sepperationBox.max.z - enemy.sepperationBox.min.z
                        );

                        
                        if (overlapX < overlapZ){
                        
                            if (enemy.position.x < enemies[j].position.x){
                                enemy.position.x = enemies[j].sepperationBox.min.x - enemy.size.x / 2.0f;
                            }
                            else{
                                enemy.position.x = enemies[j].sepperationBox.max.x + enemy.size.x / 2.0f;
                            }
                        }
                        else{
                            if (enemy.position.z < enemies[j].position.z){
                                enemy.position.z = enemies[j].sepperationBox.min.z - enemy.size.z / 2.0f;
                            }
                            else{    
                                enemy.position.z = enemies[j].sepperationBox.max.z + enemy.size.z / 2.0f;
                            }
                        }
                        enemy.hitBox = {
                            {
                                enemy.position.x - enemy.size.x / 2.0f,
                                enemy.position.y - enemy.size.y / 2.0f,
                                enemy.position.z - enemy.size.z / 2.0f
                            },
                            {
                                enemy.position.x + enemy.size.x / 2.0f,
                                enemy.position.y + enemy.size.y / 2.0f,
                                enemy.position.z + enemy.size.z / 2.0f
                            }
                        };
                        enemy.sepperationBox = (BoundingBox){
                        {
                        enemy.position.x - (enemy.size.x + enemySepperation )/ 2,
                        enemy.position.y - (enemy.size.y + enemySepperation)/ 2,
                        enemy.position.z - (enemy.size.z + enemySepperation)/ 2
                        },
                        {
                        enemy.position.x + (enemy.size.x + enemySepperation)/ 2,
                        enemy.position.y + (enemy.size.y + enemySepperation)/ 2,
                        enemy.position.z + (enemy.size.z + enemySepperation)/ 2
                        }
                        };
                    }
                    
                }
            }
            if(!healthbox.isSpawned){
                if(healthbox.SpawnCounter >= healthbox.SpawnInterval){
                    healthbox.position.x = GetRandomValue(-125,125);
                    healthbox.position.z = GetRandomValue(-125,125);
                    healthbox.isSpawned = true;
                }
                else{
                    healthbox.SpawnCounter += delta;
                }
            }
            else{
                BoundingBox healthboxBox = {
                    {
                        healthbox.position.x - 1.0f,
                        healthbox.position.y - 1.0f,
                        healthbox.position.z - 1.0f
                    },
                    {
                        healthbox.position.x + 1.0f,
                        healthbox.position.y + 1.0f,
                        healthbox.position.z + 1.0f
                    }
                };
                if (CheckCollisionBoxes(healthboxBox,playerBox)){
                    healthbox.isSpawned =false;
                    if(player.HP + 20 > player.maxHP){
                        player.HP = player.maxHP;
                    }
                    else{
                        player.HP += 20;
                    }
                    
                    healthbox.SpawnCounter = 0.0f;
                }
                
            }  
            miniMap.position = (Vector3){player.position.x,100.0f,player.position.z};
            miniMap.target = (Vector3){player.position.x,0.0f,player.position.z};
            if(!IsKeyDown(KEY_Z)){
                UpdateCameraFPS(&camera);
                if(!bulletsShot == player.magSize) gunDown=false;}
            else{
                camera.up = (Vector3){1.0f,0.0f,0.0f};
                camera.target = player.position;
                camera.position = (Vector3){player.position.x,104.9f,player.position.z};
                camera.fovy = 100;
                gunDown = true;
                DrawCubeV(player.position,(Vector3){player.size,player.size,player.size},BLACK);
            }

            BeginTextureMode(screenPlayer);
                ClearBackground(RAYWHITE);
                BeginMode3D(camera);
                    DrawLevel();
                    if(!gunDown){
                        DrawModelEx(
                        gunModel,
                        gunPosition,
                        rotationAxis,
                        rotationAngle,
                        (Vector3){ 1.0f, 1.0f, 1.0f },
                        DARKGRAY
                    );
                    }
                EndMode3D();
                DrawCircle(GetScreenWidth()/2, GetScreenHeight()/2, 4, BLACK); // Crosshair
                Rectangle healthEmp = {20,20,150,20};
                float healthlevel = (player.HP/player.maxHP) * 150.0f;
                Rectangle healthfull = {20,20,healthlevel,20};
                DrawRectangleRec(healthEmp,DARKGRAY);
                DrawRectangleRec(healthfull,GREEN);
                for(int i = 0;i < levelEnemyCount;i++){
                        Color colour = GRAY;
                        int x = 20 + (i % 10) * 15;
                        int y = 80 + (i / 10) * 15;
                        if(enemies[i].alive)colour=RED;
                        DrawRectangle(x,y,10,10,colour);
                    }
                DrawText(TextFormat("LEVEL:%d",level), 20, 120, 24, BLACK);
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
                        if(i >= bulletsShot)colour=GOLD;
                        DrawRectangle(x,y,10,10,colour);
                    }
                }
            EndTextureMode();
            
            BeginTextureMode(topView);
                ClearBackground(RAYWHITE);
                BeginMode3D(miniMap);
                    DrawLevel();
                    float angle = lookRotation.x;

                Vector3 tip = {
                    player.position.x - sinf(angle) * 2.0f,
                    player.position.y + 0.2f,
                    player.position.z - cosf(angle) * 2.0f
                };

                Vector3 leftL = {
                    player.position.x - sinf(angle + 2.5f) * 2.0f,
                    player.position.y + 0.2f,
                    player.position.z - cosf(angle + 2.5f) * 2.0f
                };

                Vector3 rightL = {
                    player.position.x - sinf(angle - 2.5f) * 2.0f,
                    player.position.y + 0.2f,
                    player.position.z - cosf(angle - 2.5f) * 2.0f
                };

                DrawTriangle3D(tip, leftL, rightL, MAGENTA);
                EndMode3D();
            EndTextureMode();
        
        ClearBackground(WHITE);

        DrawTextureRec(screenPlayer.texture,
                    screenRect, (Vector2){0, 0}, WHITE);

        DrawTextureRec(
            topView.texture,
            miniMapRect,
            (Vector2){600, 20},
            WHITE
        );
        } 
        else if (player.isAlive && levelUp){
            ShowLevelUpgrades(&player);
        }
        else{
            DrawText("Game over",300,200,30,RED);
        }
        EndDrawing();
    
    }
    UnloadModel(gunModel);
    CloseWindow();
    return 0;
}
//Update the player body

void UpdateBody(Body *body, float rot, char side, char forward, bool jumpPressed, bool crouchHold)
{
    Vector2 input = (Vector2){ (float)side, (float)-forward };

#if defined(NORMALIZE_INPUT)
    // Slow down diagonal movement
    if ((side != 0) && (forward != 0)) input = Vector2Normalize(input);
#endif
    
    float delta = GetFrameTime();
    
    if (!body->isGrounded) body->velocity.y -= GRAVITY*delta;

    if (body->isGrounded && jumpPressed)
    {
        body->velocity.y = JUMP_FORCE;
        body->isGrounded = false;

    }

    Vector3 front = (Vector3){ sinf(rot), 0.f, cosf(rot) };
    Vector3 right = (Vector3){ cosf(-rot), 0.f, sinf(-rot) };

    Vector3 desiredDir = (Vector3){ input.x*right.x + input.y*front.x, 0.0f, input.x*right.z + input.y*front.z, };
    body->dir = Vector3Lerp(body->dir, desiredDir, CONTROL*delta);

    float decel = (body->isGrounded ? FRICTION : AIR_DRAG);
    Vector3 hvel = (Vector3){ body->velocity.x*decel, 0.0f, body->velocity.z*decel };

    float hvelLength = Vector3Length(hvel); // Magnitude
    if (hvelLength < (body->maxSpeed*0.01f)) hvel = (Vector3){ 0 };

    // This is what creates strafing
    float speed = Vector3DotProduct(hvel, body->dir);

    float maxSpeed = (crouchHold? CROUCH_SPEED : body->maxSpeed);
    float accel = Clamp(maxSpeed - speed, 0.f, MAX_ACCEL*delta);
    hvel.x += body->dir.x*accel;
    hvel.z += body->dir.z*accel;

    body->velocity.x = hvel.x;
    body->velocity.z = hvel.z;

    body->position.x += body->velocity.x*delta;
    body->position.y += body->velocity.y*delta;
    body->position.z += body->velocity.z*delta;

    if (body->position.y <= 0.0f)
    {
        body->position.y = 0.0f;
        body->velocity.y = 0.0f;
        body->isGrounded = true; 
    }
}

// Update camera for FPS behaviour
static void UpdateCameraFPS(Camera *camera)
{
    const Vector3 up = (Vector3){ 0.0f, 1.0f, 0.0f };
    const Vector3 targetOffset = (Vector3){ 0.0f, 0.0f, -1.0f };

    // Left and right
    Vector3 yaw = Vector3RotateByAxisAngle(targetOffset, up, lookRotation.x);

    // Clamp view up
    float maxAngleUp = Vector3Angle(up, yaw);
    maxAngleUp -= 0.001f; // Avoid numerical errors
    if ( -(lookRotation.y) > maxAngleUp) { lookRotation.y = -maxAngleUp; }

    // Clamp view down
    float maxAngleDown = Vector3Angle(Vector3Negate(up), yaw);
    maxAngleDown *= -1.0f; // Downwards angle is negative
    maxAngleDown += 0.001f; // Avoid numerical errors
    if ( -(lookRotation.y) < maxAngleDown) { lookRotation.y = -maxAngleDown; }

    // Up and down
    Vector3 right = Vector3Normalize(Vector3CrossProduct(yaw, up));

    // Rotate view vector around right axis
    float pitchAngle = -lookRotation.y - lean.y;
    pitchAngle = Clamp(pitchAngle, -PI/2 + 0.0001f, PI/2 - 0.0001f); // Clamp angle so it doesn't go past straight up or straight down
    Vector3 pitch = Vector3RotateByAxisAngle(yaw, right, pitchAngle);

    // Head animation
    // Rotate up direction around forward axis
    float headSin = sinf(headTimer*PI);
    float headCos = cosf(headTimer*PI);
    const float stepRotation = 0.01f;
    camera->up = Vector3RotateByAxisAngle(up, pitch, headSin*stepRotation + lean.x);

    // Camera BOB
    const float bobSide = 0.1f;
    const float bobUp = 0.15f;
    Vector3 bobbing = Vector3Scale(right, headSin*bobSide);
    bobbing.y = fabsf(headCos*bobUp);

    camera->position = Vector3Add(camera->position, Vector3Scale(bobbing, walkLerp));
    camera->target = Vector3Add(camera->position, pitch);
}

// Draw game level
static void DrawLevel(void)
{
    const int floorExtent = 25;
    const float tileSize = 5.0f;
    const Color tileColor1 = (Color){ 150, 200, 200, 255 };

    // Floor tiles
    for (int y = -floorExtent; y < floorExtent; y++)
    {
        for (int x = -floorExtent; x < floorExtent; x++)
        {
            if ((y & 1) && (x & 1))
            {
                DrawPlane((Vector3){ x*tileSize, 0.0f, y*tileSize}, (Vector2){ tileSize, tileSize }, tileColor1);
            }
            else if (!(y & 1) && !(x & 1))
            {
                DrawPlane((Vector3){ x*tileSize, 0.0f, y*tileSize}, (Vector2){ tileSize, tileSize }, LIGHTGRAY);
            }
        }
    }

    const Vector3 towerSize = (Vector3){ 16.0f, 32.0f, 16.0f };
    const Color towerColor = (Color){ 150, 200, 200, 255 };
    //draw enemies
    for(int i = 0; i < MAXIMUM_ENEMIES;i++){
        if(enemies[i].alive){
        DrawCubeV(enemies[i].position,enemies[i].size,RED);
        }
    }
    //draw bullets
    for(int i = 0; i < player.magSize;i++){
        if(bullets[i].active){
        DrawSphere(bullets[i].position,bullets[i].radius,GOLD);
        }
    }
    for(int i = 0; i < MAXIMUM_BUILDINGS + BORDERS;i++){
        buildings[i].Draw(BLUE);
    }

    //DrawSphere((Vector3){ 300.0f, 300.0f, 0.0f }, 100.0f, (Color){ 255, 0, 0, 255 });

    if (healthbox.isSpawned){
        DrawCubeV(healthbox.position,(Vector3){2,2,2},PURPLE);
    }
}

void ShowLevelUpgrades(Body *player){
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

void loadLevel(void){
    const int GRID_SIZE = 50;
    const float TILE_SIZE = 5.0f;
    int buildingsSpawned = 0;
    int buildingGrid[GRID_SIZE][GRID_SIZE] = {0};
    while(buildingsSpawned < MAXIMUM_BUILDINGS){
        int x = GetRandomValue(0,49);
        int z = GetRandomValue(0,49);

        if(!bool(buildingGrid[x][z])){
            buildingGrid[x][z] = 1;
            buildingsSpawned++;
        }
    }
    int currentIndex = 0;
    for (int row = 0; row < GRID_SIZE; row++) {
        for (int col = 0; col < GRID_SIZE; col++) {

            if (buildingGrid[row][col] == 1) {
                float x = (col - 25) * TILE_SIZE;
                float z = (row - 25) * TILE_SIZE;

                Building newBuilding = Building((Vector3){x,10.0f,z},(Vector3){5.0f,20.0f,5.0f});
                buildings[currentIndex] = newBuilding;
                currentIndex++;
            }
        }
    }
    Building wall1 = Building((Vector3){-132.5f,10.0f,-2.50f},{10.0f,20.0f,250.0f});
    buildings[currentIndex] = wall1;
    currentIndex++;
    Building wall2 = Building((Vector3){127.5f,10.0f,-2.50f},{10.0f,20.0f,250.0f});
    buildings[currentIndex] = wall2;
    currentIndex++;
    Building wall3 = Building((Vector3){-2.5f,10.0f,-132.50f},{250.0f,20.0f,10.0f});
    buildings[currentIndex] = wall3;
    currentIndex++;
    Building wall4 = Building((Vector3){-2.5f,10.0f,127.5f},{250.0f,20.0f,10.0f});
    buildings[currentIndex] = wall4;

}   