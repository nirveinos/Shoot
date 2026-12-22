#include "raylib.h"
#include "raymath.h"
#include <iostream>
#include "constants.h"
#include "Bodies.h"
#include "UI.h"



Vector2 sensitivity = { 0.001f, 0.001f };
int enemyCount = 0;
int level = 1;
bool gunDown = false;
bool wasLevelUp = false;
bool levelUp = false;
bool damageFlashing = false;
float damageFlash = 0.0f;
int enemyChance = 100;
bool reloading = false;
bool gameStarted = false;
bool accountedForStart = false;

Enemy enemies[MAXIMUM_ENEMIES];
Bullet bullets[MAXIMUM_BULLETS];
HealthBox healthbox;
Player player;
Vector2 lookRotation = { 0 };
Vector2 lean = { 0 };
float headTimer = 0.0f;
float walkLerp = 0.0f;
int levelEnemyCount = 5 + (2 * level);
int WorldMap[50][50];

Model floorModel;
Texture2D floorTexture;
Model buildingModel;
Model regularZombie;
Model shooterZombie;
Model crawlerZombie;
Model bruteZombie;
Model WallV;
Model WallH;
Model healthBoxModel;

ModelAnimation *regularAnimations = nullptr;
ModelAnimation *crawlerAnimations = nullptr;
ModelAnimation *shooterAnimations = nullptr;
ModelAnimation *bruteAnimations = nullptr;


int regularAnimationCount = 0;
int crawlerAnimationCount = 0;
int shooterAnimationCount = 0;
int bruteAnimationCount = 0;

float regularFrame = 0.0f;
float crawlerFrame = 0.0f;
float shooterFrame = 0.0f;
float bruteFrame = 0.0f;

int zombieCurrentAnimation = 0;


static void DrawLevel(float delta, bool minimap = false);
static void UpdateCameraFPS(Camera *camera);
static void UpdateBody(Player *body, float rot, char side, char forward, bool jumpPressed, bool crouchHold);
void loadLevel(void);
void checkPlayerCollisions(Building& building);
void checkCollisionEnemyWall(Building& building , Enemy& enemy);
void CheckCollisionEnemyEnemy(Enemy& enemy1,Enemy&enemy2);
void SpawnEnemies(void);
void loadingScreen(void);
void updateZombieAnimations(Model &model, ModelAnimation* animations, int animationCount,float& frame, float delta);
bool drawStartMenu(void);

int main(void)
{
   
    const int screenWidth = 800;
    const int screenHeight = 450;
    SetRandomSeed((unsigned int)time(nullptr));
    InitWindow(screenWidth, screenHeight, "Shoot");
    loadingScreen();

    Mesh WallVM = GenMeshCube(10,20,250);
    Mesh WallHM = GenMeshCube(250,20,10);

    WallV = LoadModelFromMesh(WallVM);
    WallH = LoadModelFromMesh(WallHM);

    buildingModel = LoadModel("assets/buildings.glb");
    regularZombie = LoadModel("assets/zombie_brute.glb");
    crawlerZombie = LoadModel("assets/zombie_ragged.glb");
    bruteZombie = LoadModel("assets/zombie_butcher.glb");
    shooterZombie = LoadModel("assets/zombie_red_hoodie.glb");
    healthBoxModel = LoadModel("assets/healthBox.glb");
    healthbox.model = healthBoxModel;
    
    regularAnimations = LoadModelAnimations("assets/zombie_brute.glb",&regularAnimationCount);
    crawlerAnimations = LoadModelAnimations("assets/zombie_ragged.glb",&crawlerAnimationCount);
    bruteAnimations = LoadModelAnimations("assets/zombie_butcher.glb",&bruteAnimationCount);
    shooterAnimations = LoadModelAnimations("assets/zombie_red_hoodie.glb",&shooterAnimationCount);
    floorTexture = LoadTexture("assets/grass.png"); 
    Mesh floorMesh = GenMeshPlane(125.0f, 125.0f, 1, 1);

    floorModel = LoadModelFromMesh(floorMesh);
    SetTextureWrap(floorTexture, TEXTURE_WRAP_REPEAT);
    floorModel.materials[0].maps[MATERIAL_MAP_DIFFUSE].texture = floorTexture;
        
    RenderTexture2D screenPlayer = LoadRenderTexture(800, 450);
    RenderTexture2D topView = LoadRenderTexture(160,160);
    Shader flashlightShader = LoadShader(0, "flashlight.fs");
    Rectangle screenRect = {0, 0,800,-450};
    Rectangle miniMapRect = {0,0,160,-160};

    Model gunModel = LoadModel("assets/gun.glb");
    //two cameras one controls the mini map and the other controls the whole actual screen
    Camera camera = { 0 };
    camera.fovy = 60.0f;
    camera.projection = CAMERA_PERSPECTIVE;
    camera.position = (Vector3){
        player.position.x,
        player.position.y + (BOTTOM_HEIGHT + player.headLerp),
        player.position.z,
    };
    Camera miniMap = { 0 };
    miniMap.fovy = 60.0f;
    miniMap.projection = CAMERA_ORTHOGRAPHIC;
    miniMap.position = (Vector3){player.position.x,100.0f,player.position.z};
    miniMap.up = (Vector3){0.0f,0.0f,-1.0f};
    loadLevel();
    UpdateCameraFPS(&camera);
    //DisableCursor();
    SetTargetFPS(60);
    player.UpdatePlayerBox();
    // Main game loop
    while (!WindowShouldClose()) 
       
    {
    
    if(!gameStarted){
        gameStarted = drawStartMenu();
        if(gameStarted){
            DisableCursor();
        }
        continue;
    }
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
        ClearBackground(BLACK);
        if (player.isAlive && !levelUp){
            if (enemyCount == 0) {
                SpawnEnemies();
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
                rotationAxis = (Vector3){ 0.0f, 1.0f, 0.0f };
            } 
            else {
                rotationAxis = Vector3Normalize(rotationAxis);
            }
            char sideway = (IsKeyDown(KEY_D) - IsKeyDown(KEY_A));
            char forward = (IsKeyDown(KEY_W) - IsKeyDown(KEY_S));
            player.crouching = IsKeyDown(KEY_LEFT_CONTROL);
            gunDown = reloading ? true : false; 
            if(IsKeyPressed(KEY_T)){
                for(int i = 0;i< MAXIMUM_ENEMIES;i++){
                    enemies[i].alive = false;
                }
                enemyCount = 0;
                level++;
                levelUp = true;
            }
            if(IsKeyPressed(KEY_P)){
                std::cout << player.position.x <<"," << player.position.z << std::endl;
            }
            float delta = GetFrameTime();

            updateZombieAnimations(regularZombie,regularAnimations,regularAnimationCount,regularFrame,delta);
            updateZombieAnimations(crawlerZombie,crawlerAnimations,crawlerAnimationCount,crawlerFrame,delta);
            updateZombieAnimations(shooterZombie,shooterAnimations,shooterAnimationCount,shooterFrame,delta);
            updateZombieAnimations(bruteZombie,bruteAnimations,bruteAnimationCount,bruteFrame,delta);
            if (damageFlashing) {
                damageFlash -= delta;

                if (damageFlash <= 0.0f) {
                    damageFlash = 0.0f;
                    damageFlashing = false;
                }
            }
            if(IsKeyPressed(KEY_R))player.bulletsShot = player.magSize;
            if (IsMouseButtonPressed(MOUSE_BUTTON_LEFT) && accountedForStart) {
                if(player.reloadTime == player.maxReloadTime){
                for (int i = 0; i < player.magSize; i++) {
                    if (player.bulletsShot < player.magSize){
                        if (!bullets[i].active) {
                            bullets[i].direction = Vector3Normalize(Vector3Subtract(camera.target, camera.position));
                            bullets[i].position = Vector3Add(gunPosition,Vector3Scale(bullets[i].direction, 1.0f));
                            bullets[i].active = true;
                            player.bulletsShot++;
                            break;
                        }
                    }
            

                    }
                
                }
            }
            else{
                accountedForStart = true;
            }
            if (player.bulletsShot == player.magSize){
                if (player.reloadTime > 0){
                    player.reloadTime -= delta;
                    reloading = true;
                }
                else{
                    for(int i = 0; i < player.magSize; i++){
                        bullets[i].active = false;
                    }
                    player.reloadTime = player.maxReloadTime;
                    player.bulletsShot = 0;
                    reloading = false;
                }
            }
            

            
            player.headLerp = Lerp(player.headLerp, (player.crouching ? CROUCH_HEIGHT : STAND_HEIGHT), 20.0f*delta);
            camera.position = (Vector3){
                player.position.x,
                player.position.y + (BOTTOM_HEIGHT + player.headLerp),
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
            UpdateBody(&player, lookRotation.x, sideway, forward, IsKeyPressed(KEY_SPACE), player.crouching);
            player.UpdatePlayerBox();
            for(int i = 0; i < player.magSize; i++){
                    if(bullets[i].active){
                        Bullet& current_bullet = bullets[i];
                        current_bullet.Update();
                    }
                }
            for(int i = 0;i<MAXIMUM_ENEMIES;i++){
                enemies[i].MoveTowardsPlayer(player);
                if(enemies[i].alive){
                    
                    Enemy& enemy = enemies[i];
                    BoundingBox enemyBox = enemy.box;
                    if (enemy.species == enemyTypes::SHOOTER){
                        for(int i = 0; i < 10; i++){
                            if(enemy.enemyMag[i].active){
                                if(CheckCollisionBoxSphere(player.box,enemy.enemyMag[i].position,enemy.enemyMag[i].radius)){
                                    player.takeDamage(enemy.enemyMag[i].damage);
                                    if(!damageFlashing){
                                        damageFlash=0.5f;
                                        damageFlashing=true;
                                    }
                                    enemy.enemyMag[i].active = false;
                                }
                            }
                        }
                    }
                    
                        for(int i = 0; i < player.magSize; i++){
                            if (bullets[i].active){
                                if(CheckCollisionBoxSphere(enemyBox,bullets[i].position,bullets[i].radius)){
                                    
                                    bullets[i].active = false;
                                    enemy.Damage(bullets[i].damage);
                                    if(!enemy.alive)enemyCount--;
                                    if (enemyCount == 0){
                                        level ++;
                                        levelUp = true;
                                    }
                                }
                            }
                            
                        }
                        if(CheckCollisionBoxes(player.box,enemyBox)){
                            player.takeDamage(enemy.damagePerSecond*delta);
                            if(!damageFlashing){
                                damageFlash=0.5f;
                                damageFlashing=true;
                            }
                        }
                        enemy.awaydirection = (Vector3){0, 0, 0};
                    for (int j = 0; j < MAXIMUM_BUILDINGS + BORDERS; j++)
                    {
                        
                        Building& building = buildings[j];
                        checkPlayerCollisions(building);

                        checkCollisionEnemyWall(building ,enemy);
                        
                    }
                    for (int j = i + 1; j < MAXIMUM_ENEMIES; j++) {
                        if (j == i || !enemies[j].alive) {
                            continue;
                        }
                        Enemy& checkingEnemy = enemies[j];
                        CheckCollisionEnemyEnemy(enemy,checkingEnemy);
                    }
                    
                }
            }
            
            if(!healthbox.isSpawned){
                if(healthbox.SpawnCounter >= healthbox.SpawnInterval){
                    int z;
                    int x;
                    do
                    {
                    x = GetRandomValue(0,49);
                    z = GetRandomValue(0,49);
                    } while (!WorldMap[z][x]);
                    healthbox.isSpawned = true;
                    healthbox.position.x = x * 5.0f - 125.0f;
                    healthbox.position.z = z * 5.0f - 125.0f;
                    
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
                if (CheckCollisionBoxes(healthboxBox,player.box)){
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
            }
            else{
                camera.up = (Vector3){1.0f,0.0f,0.0f};
                camera.target = player.position;
                camera.position = (Vector3){player.position.x,104.9f,player.position.z};
                camera.fovy = 100;
                gunDown = true;
                DrawCubeV(player.position,player.size,BLACK);
            }

            BeginTextureMode(screenPlayer);
                ClearBackground(BLACK);
                BeginMode3D(camera);
                    DrawLevel(delta);
                    if(!gunDown){
                        DrawModelEx(
                        gunModel,
                        gunPosition,
                        rotationAxis,
                        rotationAngle + 180,
                        (Vector3){ 3.0f, 3.0f, 3.0f },
                        DARKGRAY
                    );
                    }
                EndMode3D();
            EndTextureMode();
            
            BeginTextureMode(topView);
                ClearBackground(RAYWHITE);
                BeginMode3D(miniMap);
                    DrawLevel(delta,true);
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
        
        BeginShaderMode(flashlightShader);
        DrawTextureRec(screenPlayer.texture,
                    screenRect, (Vector2){0, 0}, WHITE);
        EndShaderMode();
        if (damageFlashing) {
            unsigned char alpha = (unsigned char)(damageFlash * 200.0f);

            DrawRectangle(0, 0,screenWidth, screenHeight,(Color){255, 0, 0, alpha});
        }
        drawUIelements(player,levelEnemyCount,level);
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
    UnloadShader(flashlightShader);
    UnloadModel(gunModel);
    UnloadTexture(floorTexture);
    UnloadModel(floorModel);
    UnloadModel(regularZombie);
    UnloadModel(buildingModel);
    CloseWindow();
    return 0;
}

void UpdateBody(Player *body, float rot, char side, char forward, bool jumpPressed, bool crouchHold)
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

static void DrawLevel(float delta,bool minimap)
{
    
    DrawModel(floorModel, (Vector3){-65.0f, 0, -65.0f}, 1.0f, WHITE);
    DrawModel(floorModel, (Vector3){-65.0f, 0, 60.0f}, 1.0f, WHITE);
    DrawModel(floorModel, (Vector3){60.0f, 0, -65.0f}, 1.0f, WHITE);
    DrawModel(floorModel, (Vector3){60.0f, 0, 60.0f}, 1.0f, WHITE);

    if(!minimap){

        for(int i = 0; i < MAXIMUM_ENEMIES;i++){
            if((enemies[i].alive))enemies[i].draw();
            Enemy& enemy = enemies[i];
            if (enemy.species == enemyTypes::SHOOTER){
                for(int i = 0; i < 10; i++){
                    if(enemy.enemyMag[i].active){
                        DrawSphere(enemy.enemyMag[i].position,enemy.enemyMag[i].radius,RED);
                    }
                }
            }
        }
        for(int i = 0; i < player.magSize;i++){
            if(bullets[i].active){
            DrawSphere(bullets[i].position,bullets[i].radius,GOLD);
            }
        }
        for(int i = 0; i < MAXIMUM_BUILDINGS + BORDERS;i++){
            buildings[i].draw();
        }


        if (healthbox.isSpawned){
            healthbox.draw(delta);
        }
    }
    else{
        for(int i = 0; i < MAXIMUM_BUILDINGS + BORDERS;i++){
            DrawCubeV(buildings[i].position,buildings[i].size,buildings[i].colour);
        }
        for (int i = 0; i < MAXIMUM_ENEMIES;i++){
            if(!enemies[i].alive)continue;
            DrawSphere(enemies[i].position,1.0f,enemies[i].colour);

        }
        if (healthbox.isSpawned){
            DrawCubeV(healthbox.position,healthbox.size,healthbox.colour);
            
        }
    }
}

void checkPlayerCollisions(Building& building){
    if (CheckCollisionBoxes(player.box, building.box)){
        float overlapX = fminf(
            player.box.max.x - building.box.min.x,
            building.box.max.x - player.box.min.x
        );

        float overlapZ = fminf(
            player.box.max.z - building.box.min.z,
            building.box.max.z - player.box.min.z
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

        player.box = {
            {
                player.position.x - player.size.x,
                player.position.y - player.headLerp,
                player.position.z - player.size.x
            },
            {
                player.position.x + player.size.x,
                player.position.y + player.headLerp,
                player.position.z + player.size.x
            }
        };
    }
}

void checkCollisionEnemyWall(Building& building, Enemy& enemy)
{
    if (!CheckCollisionBoxes(enemy.box, building.box))
        return;

    float overlapX = fminf(
        enemy.box.max.x - building.box.min.x,
        building.box.max.x - enemy.box.min.x
    );

    float overlapZ = fminf(
        enemy.box.max.z - building.box.min.z,
        building.box.max.z - enemy.box.min.z
    );

    // Push the enemy out along the axis with the least overlap.
    if (overlapX < overlapZ)
    {
        float enemyCenterX =
            (enemy.box.min.x + enemy.box.max.x) * 0.5f;

        float buildingCenterX =
            (building.box.min.x + building.box.max.x) * 0.5f;

        if (enemyCenterX < buildingCenterX)
            enemy.position.x -= overlapX;
        else
            enemy.position.x += overlapX;
    }
    else
    {
        float enemyCenterZ =
            (enemy.box.min.z + enemy.box.max.z) * 0.5f;

        float buildingCenterZ =
            (building.box.min.z + building.box.max.z) * 0.5f;

        if (enemyCenterZ < buildingCenterZ)
            enemy.position.z -= overlapZ;
        else
            enemy.position.z += overlapZ;
    }

    // Recalculate the model-based hitbox after resolving the collision.
    enemy.box = enemy.GetBox();

    // Refresh the separate enemy-spacing box too.
    enemy.sepperationBox = {
        {
            enemy.position.x - (enemy.size.x + ENEMY_SEPPERATION) / 2.0f,
            enemy.position.y - (enemy.size.y + ENEMY_SEPPERATION) / 2.0f,
            enemy.position.z - (enemy.size.z + ENEMY_SEPPERATION) / 2.0f
        },
        {
            enemy.position.x + (enemy.size.x + ENEMY_SEPPERATION) / 2.0f,
            enemy.position.y + (enemy.size.y + ENEMY_SEPPERATION) / 2.0f,
            enemy.position.z + (enemy.size.z + ENEMY_SEPPERATION) / 2.0f
        }
    };
}

void CheckCollisionEnemyEnemy(Enemy& enemy1,Enemy&enemy2){
    if (!CheckCollisionBoxes(enemy1.sepperationBox, enemy2.sepperationBox))
        return;

    
    float overlapX = fminf(
        enemy1.sepperationBox.max.x - enemy2.sepperationBox.min.x,
        enemy2.sepperationBox.max.x - enemy1.sepperationBox.min.x
    );

    float overlapZ = fminf(
        enemy1.sepperationBox.max.z - enemy2.sepperationBox.min.z,
        enemy2.sepperationBox.max.z - enemy1.sepperationBox.min.z
    );

    
    if (overlapX < overlapZ){
    
        if (enemy1.position.x < enemy2.position.x){
            enemy1.position.x = enemy2.sepperationBox.min.x - enemy1.size.x / 2.0f;
        }
        else{
            enemy1.position.x = enemy2.sepperationBox.max.x + enemy1.size.x / 2.0f;
        }
    }
    else{
        if (enemy1.position.z < enemy2.position.z){
            enemy1.position.z = enemy2.sepperationBox.min.z - enemy1.size.z / 2.0f;
        }
        else{    
            enemy1.position.z = enemy2.sepperationBox.max.z + enemy1.size.z / 2.0f;
        }
    }
    enemy1.box = enemy1.GetBox();
    enemy1.sepperationBox = (BoundingBox){
    {
    enemy1.position.x - (enemy1.size.x + ENEMY_SEPPERATION )/ 2,
    enemy1.position.y - (enemy1.size.y + ENEMY_SEPPERATION)/ 2,
    enemy1.position.z - (enemy1.size.z + ENEMY_SEPPERATION)/ 2
    },
    {
    enemy1.position.x + (enemy1.size.x + ENEMY_SEPPERATION)/ 2,
    enemy1.position.y + (enemy1.size.y + ENEMY_SEPPERATION)/ 2,
    enemy1.position.z + (enemy1.size.z + ENEMY_SEPPERATION)/ 2
    }
    };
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
    for (int row = 0; row < GRID_SIZE; row++) {
        for (int col = 0; col < GRID_SIZE; col++) {
            WorldMap[col][row] = buildingGrid[row][col];
        }
    }
    
    int currentIndex = 0;
    for (int row = 0; row < GRID_SIZE; row++) {
        for (int col = 0; col < GRID_SIZE; col++) {

            if (buildingGrid[row][col] == 1) {
                float x = (col - 25) * TILE_SIZE;
                float z = (row - 25) * TILE_SIZE;

                Building newBuilding = Building((Vector3){x,10.0f,z},(Vector3){5.0f,20.0f,5.0f});
                newBuilding.model = buildingModel;
                buildings[currentIndex] = newBuilding;
                currentIndex++;
            }
        }
    }
    Building wall1 = Building((Vector3){-132.5f,10.0f,-2.50f},{10.0f,20.0f,250.0f});
    wall1.model = WallV;
    buildings[currentIndex] = wall1;
    
    currentIndex++;
    Building wall2 = Building((Vector3){127.5f,10.0f,-2.50f},{10.0f,20.0f,250.0f});
    wall2.model = WallV;
    buildings[currentIndex] = wall2;
    
    currentIndex++;
    Building wall3 = Building((Vector3){-2.5f,10.0f,-132.5f},{250.0f,20.0f,10.0f});
    wall3.model = WallH;
    buildings[currentIndex] = wall3;
    
    currentIndex++;
    Building wall4 = Building((Vector3){-2.5f,10.0f,127.5f},{250.0f,20.0f,10.0f});
    wall4.model = WallH;
    buildings[currentIndex] = wall4;

}

void SpawnEnemies(void){
    levelEnemyCount = 5 + (2 * level);
    enemyTypes thisEnemy;
    float levelSpeed = 10.0f + (2.0f * level);
    //calculating chances for each enemy
    float progress = (float)(level - 1);
    float regularChance  = fmaxf(10.0f,70.0f - 10.0f * progress);
    float crawlerChance = fminf(30.0f, 15.0f + 2.5f * progress);
    float bruteChance = fminf(30.0f, 10.0f + 3.75f * progress);
    float shooterChance = 100.0f - regularChance - crawlerChance - bruteChance;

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
        int DiceRoll = GetRandomValue(1,100);


        if(DiceRoll <= regularChance){
            thisEnemy = enemyTypes::REGULAR;
        }
        else if(DiceRoll <= regularChance + crawlerChance){
            thisEnemy = enemyTypes::CRAWLER;
        }
        else if(DiceRoll <= regularChance + crawlerChance + bruteChance){
            thisEnemy= enemyTypes::BRUTE;
        }
        else{
            thisEnemy=enemyTypes::SHOOTER;
        }

        Enemy newEnemy((Vector3){x, 0, z},thisEnemy);
        newEnemy.speed = levelSpeed;
        switch(newEnemy.species){
            case enemyTypes::REGULAR:
                newEnemy.model = regularZombie;
                break;
            case enemyTypes::SHOOTER:
                newEnemy.model = shooterZombie;
                break;
            case enemyTypes::CRAWLER:
                newEnemy.model = crawlerZombie;
                break;
            case enemyTypes::BRUTE:
                newEnemy.model = bruteZombie;
                break;
        }
        
        if(newEnemy.species == enemyTypes::BRUTE || newEnemy.species == enemyTypes::SHOOTER){
            newEnemy.speed /= 2;
        }
        enemies[i] = newEnemy;
        
    }

    enemyCount = levelEnemyCount;

}

void loadingScreen(void){
    BeginDrawing();
    ClearBackground(BLACK);
    DrawText("LOADING...",320,200,24,RED);
    EndDrawing();
}

void updateZombieAnimations(Model &model, ModelAnimation* animations, int animationCount,float& frame, float delta){
    if(animations == nullptr || animationCount <= 0)return;
     int index = 0;
     ModelAnimation anim = animations[index];

     if(anim.keyframeCount <= 0)return;
     frame += 24.0f*delta;

     if(frame >= anim.keyframeCount){
        frame = 0.0f;
     }

     UpdateModelAnimation(model,anim,(int)frame);
}

bool drawStartMenu(void){
    BeginDrawing();
    ClearBackground(BLACK);
    DrawText("SHOOT",(GetScreenWidth() / 2) - 100,100,26,RED);
    Button button = Button((GetScreenWidth() / 2) - 100,300,100,50,"Play");
    button.color = RED;
    button.Draw();
    EndDrawing();
    if(button.checkPressed(GetMousePosition())){
        return true;
    }
    return false;

}