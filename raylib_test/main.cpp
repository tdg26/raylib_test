#include "main.h"

Camera camera{};
Vector2 sensitivity{ 0.001f, 0.001f };
Body player{ 0 };
Vector2 lookRotation{};
float headTimer{ 0.f };
float walkLerp{ 0.f };
float headLerp{ standHeight };
Vector2 lean{};

float osClock{};

std::vector<Gun> guns{
    Gun{ "ssg", 0.5f }
};
Gun* currentGun{};

void Start() {
    ChangeDirectory(GetApplicationDirectory());

    //TraceLog(LOG_INFO, "window ready: %d", IsWindowReady());
    //TraceLog(LOG_INFO, "working dir: %s", GetWorkingDirectory());
    //TraceLog(LOG_INFO, "model file exists: %d", FileExists(path));
    //TraceLog(LOG_INFO, "texture file exists: %d", FileExists(tpath));
    LoadGunAssets();

    InitCamera();
    UpdateCamera(&camera);

    DisableCursor();

    SetTargetFPS(200);

    currentGun = &guns[0];
}

void Update() {
    float delta{ GetFrameTime() };

    UpdateInput(delta);

    osClock += delta;

    Vector2 mouseDelta{ GetMouseDelta() };
    lookRotation.x -= mouseDelta.x * sensitivity.x;
    lookRotation.y += mouseDelta.y * sensitivity.y;

    int sideway{ IsKeyDown(KEY_D) - IsKeyDown(KEY_A) };
    int forward{ IsKeyDown(KEY_W) - IsKeyDown(KEY_S) };

    float wheel{ GetMouseWheelMove() };
    bool isWheeling{ wheel > 0.f || wheel < 0.f };
    UpdateBody(&player, lookRotation.x, sideway, forward, IsKeyPressed(KEY_SPACE) || isWheeling);

    headLerp = Lerp(headLerp, standHeight, 20.f * delta);
    camera.position = Vector3(player.position.x, player.position.y + (bottomHeight + headLerp), player.position.z);

    if (player.isGrounded && (forward != 0 || sideway != 0)) {
        headTimer += delta * 3.f;
        walkLerp = Lerp(walkLerp, 1.f, 10.f * delta);
        camera.fovy = Lerp(camera.fovy, camFovY+5.f, 5.f * delta);
    }
    else {
        walkLerp = Lerp(walkLerp, 0.0f, 10.f * delta);
        camera.fovy = Lerp(camera.fovy, camFovY, 5.f * delta);
    }

    lean.x = Lerp(lean.x, sideway*0.02f, 10.f * delta);
    lean.y = Lerp(lean.y, forward * 0.015f, 10.f * delta);
    UpdateCamera(&camera);
}
void UpdateInput(float dt) {
    if (IsMouseButtonDown(0) && osClock - currentGun->lastFire >= currentGun->fireDelay) {
        currentGun->lastFire = osClock;
        Fire();
    }
}
void Draw() {
    ClearBackground(GRAY);
    BeginMode3D(camera);
    DrawLevel();

    /*
    DrawCapsuleWires(
        Vector3(player.position.x, player.position.y + player.radius / 2.f, player.position.z),
        Vector3(player.position.x, player.position.y + player.height + player.radius / 2.f, player.position.z),
        player.radius,
        10, 10, GREEN
    );
    */
    DrawViewmodel();
    
    EndMode3D();

    player.velocityLength = Vector2Length(Vector2(player.velocity.x, player.velocity.z));
    DrawText(TextFormat("- Velocity Len: (%06.3f)", player.velocityLength), 15, 60, 10, BLACK);
}

void End() {
    currentGun = nullptr;
    for (const Gun & gun : guns) {
        UnloadTexture(gun.normal);
        UnloadTexture(gun.spec);
        UnloadTexture(gun.diffuse);
        UnloadModel(gun.model);
    }
}

void LoadGunAssets() {
    ChangeDirectory(GetApplicationDirectory());
    for (Gun& gun : guns) {
        std::string path{ "./resources/guns/" + gun.name };
        gun.model = LoadModel((path + "/meshes/model.gltf").c_str());
        gun.normal = LoadTexture((path + "/textures/normal.png").c_str());
        gun.diffuse = LoadTexture((path + "/textures/diffuse.png").c_str());
        gun.spec = LoadTexture((path + "/textures/spec.png").c_str());
        for (int i{}; i < gun.model.meshCount; ++i) {
            int m{ gun.model.meshMaterial[i] };
            gun.model.materials[m].maps[MATERIAL_MAP_DIFFUSE].texture = gun.diffuse;
            gun.model.materials[m].maps[MATERIAL_MAP_NORMAL].texture = gun.normal;
            gun.model.materials[m].maps[MATERIAL_MAP_SPECULAR].texture = gun.spec;
        }
    }
}

void Fire() {
    std::cout << "pew\n";
}

const Vector3 offset{ 0.3f, -0.4f, 0.5f };
void DrawViewmodel() {
    float delta{ GetFrameTime() };
    // camera direction
    Vector3 forward{ Vector3Normalize(Vector3Subtract(camera.target, camera.position)) };
    // perpendicular to forward and camera up: camera's right
    Vector3 right{ Vector3Normalize(Vector3CrossProduct(forward, camera.up)) };
    // perpendicular to right and forward: camera's up
    Vector3 up{ Vector3CrossProduct(right, forward) };

    // head anim (same as camera)
    float headSin{ sinf(headTimer * PI) };
    float headCos{ cosf(headTimer * PI) };

    // bobbing
    float bobX{ headSin * 0.06f * walkLerp };
    float bobY{ fabsf(headCos * 0.04f) * walkLerp };

    // swaying
    float swayX{ -lean.x * 2.f };
    float swayZ{ -lean.y * 2.f };

    // recoil
    float kickbackClock{ osClock - currentGun->lastFire };
    float kickback{};
    if (kickbackClock < 0.5f) {
        kickback = Lerp(kickback, 5.f, 20.f * delta);
    }

    Vector3 position{
        camera.position
        + right * (offset.x + bobX + swayX)
        + up * (offset.y + bobY)
        + forward * (offset.z + swayZ + kickback)
    };

    // rotation matrix
    Matrix view{ MatrixLookAt({ 0.f, 0.f, 0.f }, forward, up) };
    Matrix world{ MatrixInvert(view) };

    // fix model rotation
    Matrix rotate{ MatrixRotate({ 0.f, 1.f, 0.f }, PI / 2.f) };

    guns[0].model.transform = MatrixMultiply(rotate, world);
    DrawModel(guns[0].model, position, 2.f, WHITE);
}

void UpdateBody(Body* body, float rot, int side, int forward, bool jumpPressed) {
    Vector2 input{ Vector2(static_cast<float>(side), static_cast<float>(-forward)) };

    if (normalizedInput) {
        // to slow down diagonal movement
        if (side != 0 && forward != 0) {
            input = Vector2Normalize(input);
        }
    }

    float delta{ GetFrameTime() };
    if (!body->isGrounded) {
        body->velocity.y -= gravity * delta;
    }
    if (body->isGrounded && jumpPressed) {
        body->velocity.y = jumpForce;
        body->isGrounded = false;
    }

    Vector3 front{ Vector3(sinf(rot), 0.f, cosf(rot)) };
    Vector3 right{ Vector3(cosf(-rot), 0.f, sinf(-rot)) };

    Vector3 desiredDir{ Vector3(input.x * right.x + input.y * front.x, 0.0f, input.x * right.z + input.y * front.z) };
    body->dir = Vector3Lerp(body->dir, desiredDir, control * delta);

    float decel{};
    if (body->isGrounded) {
        decel = friction;
    }
    else {
        decel = airDrag;
    }

    Vector3 hVel{ Vector3(body->velocity.x*decel, 0.f, body->velocity.z*decel) };
    float hVelLength{ Vector3Length(hVel) }; // magnitude
    if (hVelLength < maxSpeed * 0.01) {
        hVel = Vector3(0);
    }

    float speed{ Vector3DotProduct(hVel, body->dir) };
    float accel{ Clamp(maxSpeed - speed, 0.f, maxAccel * delta) };
    hVel.x += body->dir.x * accel;
    hVel.z += body->dir.z * accel;

    body->velocity.x = hVel.x;
    body->velocity.z = hVel.z;

    body->position.x += body->velocity.x * delta;
    body->position.y += body->velocity.y * delta;
    body->position.z += body->velocity.z * delta;

    // floor collision
    if (body->position.y <= 0.f) {
        body->position.y = 0.f;
        body->velocity.y = 0.f;
        body->isGrounded = true; // enable jumping
    }
}

const Vector3 up{ Vector3(0.f, 1.f, 0.f) };
const Vector3 targetOffset{ Vector3(0.f, 0.f, -1.f) };
void UpdateCamera(Camera* camera) {
    // left right
    Vector3 yaw{ Vector3RotateByAxisAngle(targetOffset, up, lookRotation.x) };

    // clamp view up
    float maxAngleUp{ Vector3Angle(up, yaw) };
    maxAngleUp -= 0.001f;
    if (-lookRotation.y > maxAngleUp) {
        lookRotation.y = -maxAngleUp;
    }
    // clamp view down
    float maxAngleDown{ Vector3Angle(Vector3Negate(up), yaw) };
    maxAngleDown *= -1.f;
    maxAngleDown += 0.001f;
    if (-lookRotation.y < maxAngleDown) {
        lookRotation.y = -maxAngleDown;
    }

    // up down
    Vector3 right{ Vector3Normalize(Vector3CrossProduct(yaw, up)) };
    float pitchAngle{ -lookRotation.y - lean.y };
    pitchAngle = Clamp(pitchAngle, -PI / 2 + 0.0001f, PI / 2 - 0.0001f); // clamp angle so it doesnt go past 90 degrees up or down
    Vector3 pitch{ Vector3RotateByAxisAngle(yaw, right, pitchAngle) };

    // head anim
    float headSin{ sinf(headTimer * PI) };
    float headCos{ cosf(headTimer * PI) };
    camera->up = Vector3RotateByAxisAngle(up, pitch, headSin * 0.01f + lean.x);

    // bobbing
    Vector3 bobbing{ Vector3Scale(right, headSin*bobSide) };
    bobbing.y = fabsf(headCos * bobUp); // float absolute value

    camera->position = Vector3Add(camera->position, Vector3Scale(bobbing, walkLerp));
    camera->target = Vector3Add(camera->position, pitch);
}
void InitCamera() {
    camera.fovy = camFovY;
    camera.projection = CAMERA_PERSPECTIVE;
    camera.position = Vector3(player.position.x, player.position.y + (bottomHeight + headLerp), player.position.z);
}

void DrawLevel() {
    DrawGrid(100, 10.0f);

    const Vector3 towerSize = Vector3(16.0f, 32.0f, 16.0f);
    const Color towerColor = Color(150, 200, 200, 255);

    Vector3 towerPos = Vector3(16.0f, 16.0f, 16.0f);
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

    // red sun
    DrawSphere(Vector3(300.0f, 300.0f, 0.0f), 100.0f, Color(255, 0, 0, 255));
}