#include "raylib.h"
#include "raymath.h"


#define GRAVITY         32.0f
#define MAX_SPEED       20.0f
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

typedef struct {
    Vector3 position;
    Vector3 velocity;
    Vector3 dir;
    bool isGrounded;
    bool isAlive = true;
    float HP = 100;
    float size = 2.0f;
} Body;

static Vector2 sensitivity = { 0.001f, 0.001f };
int enemyCount = 0;
int level = 1;
static Body player;
static Vector2 lookRotation = { 0 };
static float headTimer = 0.0f;
static float walkLerp = 0.0f;
static float headLerp = STAND_HEIGHT;
static Vector2 lean = { 0 };


static void DrawLevel(void);
static void UpdateCameraFPS(Camera *camera);
static void UpdateBody(Body *body, float rot, char side, char forward, bool jumpPressed, bool crouchHold);

class Bullet {
public:
    Vector3 position = {0, 0, 0};
    Vector3 direction = {0, 0, 1};
    float speed = 40.0f;
    bool active = false;
    float radius = 0.1f;

    void Update() {
        if (!active) return;

        float dt = GetFrameTime();

        position.x += direction.x * speed * dt;
        position.y += direction.y * speed * dt;
        position.z += direction.z * speed * dt;
    }
};

class Enemy{
    public:
        Vector3 position;
        Vector3 direction;
        float speed = 10.0f;
        Vector3 size = {2,2,2};
        bool alive = false;
    Enemy() {
    position = {0, 0, 0};
    }
    Enemy(Vector3 Nposition){
        this->position = Nposition;
        this->position.y = 0.0f + (this->size.y/2);
    }
    void MoveTowardsPlayer(Vector3 playerPosition){
        Vector3 direction = Vector3Subtract(playerPosition,this->position);
        this -> direction = Vector3Normalize(direction);
        float dt = GetFrameTime();
        this->position.x += this->direction.x * this->speed * dt;
        this->position.z += this->direction.z * this->speed *dt;

    }

};

Enemy enemies[MAXIMUM_ENEMIES];
Bullet bullets[MAXIMUM_BULLETS];
int main(void)
{
   
    const int screenWidth = 800;
    const int screenHeight = 450;

    InitWindow(screenWidth, screenHeight, "raylib [core] example - 3d camera fps");
    Mesh gunMesh = GenMeshCube(0.3f, 0.3f, 0.8f);
    Model gunModel = LoadModelFromMesh(gunMesh);
    Camera camera = { 0 };
    camera.fovy = 60.0f;
    camera.projection = CAMERA_PERSPECTIVE;
    camera.position = (Vector3){
        player.position.x,
        player.position.y + (BOTTOM_HEIGHT + headLerp),
        player.position.z,
    };

    UpdateCameraFPS(&camera);

    DisableCursor(); 

    SetTargetFPS(60);

    // Main game loop
    while (!WindowShouldClose()) 
    {
        if (player.isAlive){
            if (enemyCount == 0) {
                int levelEnemyCount = 5 + (2 * level);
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
            if (IsMouseButtonPressed(MOUSE_BUTTON_LEFT)) {
                for (int i = 0; i < MAXIMUM_BULLETS; i++) {
                    if (!bullets[i].active) {
                        bullets[i].direction = Vector3Normalize(Vector3Subtract(camera.target, camera.position));
                        bullets[i].position = Vector3Add(gunPosition,Vector3Scale(bullets[i].direction, 1.0f));
                        bullets[i].active = true;
                        break;
                    }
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
            float delta = GetFrameTime();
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
            for(int i = 0;i<MAXIMUM_ENEMIES;i++){
                enemies[i].MoveTowardsPlayer(player.position);
            }
            for(int i = 0; i < MAXIMUM_BULLETS; i++){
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
                    Enemy& enemy = enemies[i];
                    BoundingBox enemyBox = {
                        {
                        enemy.position.x - enemy.size.x / 2,
                        enemy.position.y - enemy.size.y / 2,
                        enemy.position.z - enemy.size.z / 2
                        },
                        {
                        enemy.position.x + enemy.size.x / 2,
                        enemy.position.y + enemy.size.y / 2,
                        enemy.position.z + enemy.size.z / 2
                        }
                            };
                        for(int i = 0; i < MAXIMUM_BULLETS; i++){
                            if (bullets[i].active){
                                if(CheckCollisionBoxSphere(enemyBox,bullets[i].position,bullets[i].radius)){
                                    enemy.alive = false;
                                    bullets[i].active = false;
                                    enemyCount --;
                                    if (enemyCount == 0){
                                        level ++;
                                    }
                                }
                            }
                            
                        }
                        if(CheckCollisionBoxes(playerBox,enemyBox)){
                            player.HP -= 5*delta;
                            if (player.HP <= 0){
                                player.isAlive = false;
                            }
                        }
                    }
                }

            UpdateCameraFPS(&camera);
            
            BeginDrawing();

                ClearBackground(RAYWHITE);

                BeginMode3D(camera);
                    DrawLevel();
                    DrawModelEx(
                        gunModel,
                        gunPosition,
                        rotationAxis,
                        rotationAngle,
                        (Vector3){ 1.0f, 1.0f, 1.0f },
                        DARKGRAY
                    );
                
                EndMode3D();
            DrawCircle(GetScreenWidth()/2, GetScreenHeight()/2, 4, BLACK); // Crosshair
            DrawText(TextFormat("Health:%.0f",player.HP), 20, 20, 24, GREEN);
            DrawText(TextFormat("Enemies Left:%d",enemyCount), 20, 40, 24, BLACK);
            DrawText(TextFormat("LEVEL:%d",level), 20, 60, 24, BLACK);
            EndDrawing();
                }   
        else{
            break;
        }
    
    }
    UnloadModel(gunModel);
    CloseWindow();
    return 0;
}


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
    if (hvelLength < (MAX_SPEED*0.01f)) hvel = (Vector3){ 0 };

    // This is what creates strafing
    float speed = Vector3DotProduct(hvel, body->dir);

    float maxSpeed = (crouchHold? CROUCH_SPEED : MAX_SPEED);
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
    for(int i = 0; i < MAXIMUM_ENEMIES;i++){
        if(enemies[i].alive){
        DrawCubeV(enemies[i].position,enemies[i].size,RED);
        }
    }
    for(int i = 0; i < MAXIMUM_BULLETS;i++){
        if(bullets[i].active){
        DrawSphere(bullets[i].position,bullets[i].radius,GOLD);
        }
    }

    Vector3 towerPos = (Vector3){ 16.0f, 16.0f, 16.0f };
    DrawCubeV(towerPos, towerSize, towerColor);
    DrawCubeWiresV(towerPos, towerSize, DARKBLUE);

    towerPos.x *= -1;
    DrawCubeV(towerPos, towerSize, towerColor);
    DrawCubeWiresV(towerPos, towerSize, DARKBLUE);

    towerPos.z *= -1;
    DrawCubeV(towerPos, towerSize, towerColor);
    DrawCubeWiresV(towerPos, towerSize, DARKBLUE);

    towerPos.x *= -1;
    DrawCubeV(towerPos, towerSize, towerColor);
    DrawCubeWiresV(towerPos, towerSize, DARKBLUE);
    //DrawCube(player.position,2,headLerp,2,BLACK);

    DrawSphere((Vector3){ 300.0f, 300.0f, 0.0f }, 100.0f, (Color){ 255, 0, 0, 255 });
}
