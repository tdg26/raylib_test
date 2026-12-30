#pragma once

#include "./core/core.h"

const float gravity{ 32.f };
const float maxSpeed{ 20.f };
const float jumpForce{ 14.f };
const float maxAccel{ 150.f };
const float friction{ 0.93f }; // increase to increase walkspeed
const float airDrag{ 0.98f };
const float control{ 15.f };
const float standHeight{ 2.2f };
const float bottomHeight{ 0.5f };
const bool normalizedInput{};

const float camFovY{ 90.f };
const float bobSide{ 0.1f };
const float bobUp{ 0.15f };

std::unordered_map<KeyboardKey, int> movDirs{
	{ KEY_W, 1 },
	{ KEY_A, -1 },
	{ KEY_S, -1 },
	{ KEY_D, 1 },
};

struct Body {
	Vector3 position;
	Vector3 velocity;
	Vector3 dir;
	float height = 2.5f;
	float radius = 1.f;
	bool isGrounded;

	float velocityLength;
};
struct Gun {
	std::string name;
	float fireDelay;
	Model model;
	Vector3 position;
	Texture2D normal;
	Texture2D diffuse;
	Texture2D spec;
	float lastFire;
};

void InitCamera();
void DrawLevel();
void DrawViewmodel();
void UpdateCamera(Camera* camera);
void UpdateBody(Body* body, float rot, int side, int forward, bool jumpPressed);
void UpdateInput(float dt);

void LoadGunAssets();

void Fire();