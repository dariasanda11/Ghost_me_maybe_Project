#include <iostream>
#include <vector>
#include <cctype>


#define NOMINMAX
#define WIN32_LEAN_AND_MEAN
#include <Windows.h>
#include <mmsystem.h>
#pragma comment(lib, "winmm.lib")

#ifdef near
#undef near
#endif
#ifdef far
#undef far
#endif

#include "Graphics\window.h"
#include "Camera\camera.h"
#include "Shaders\shader.h"
#include "Model Loading\mesh.h"
#include "Model Loading\texture.h"
#include "Model Loading\meshLoaderObj.h"


// terrain
const float TERRAIN_FREQ = 0.08f;
const float TERRAIN_AMP = 4.0f;
const float TERRAIN_OFFSET = -3.0f;

// courtyard
const int COURTYARD_SIZE = 6;
const int COURTYARD_BACK_DEPTH = 10;
const float FENCE_POS_STEP = 10.0f;

//the void
const float VOID_START_Z = -200.0f;
const float VOID_END_Z = -300.0f;
const float VOID_DEPTH = -60.0f;
const float PLATFORM_SIZE = 1.25f;
const float WATER_LEVEL = 0.0f;
std::vector<glm::vec3> platforms;

// fence
float fenceScale = 15.0f;
float fenceStretch = 7.5f;
float fenceYOffset = 12.0f;
float groundOffset = 12.0f;

//atmosphere
glm::vec3 skyColor = glm::vec3(0.15f, 0.15f, 0.25f);
glm::vec3 lightColor = glm::vec3(0.7f, 0.7f, 0.9f);
glm::vec3 lightPos = glm::vec3(50.0f, 100.0f, -100.0f);
float fogDensity = 0.015f;

// player
glm::vec3 playerPos = glm::vec3(0.0f, 15.0f, 150.0f);
float playerSpeed = 15.0f;
float playerRotation = 0.0f;
bool isMoving = false;

// physics
float playerVelocityY = 0.0f;
float gravity = 25.0f;
float jumpForce = 20.0f;
bool isJumping = false;

bool isWalkingSoundPlaying = false;
float lastHitTime = -5.0f;

//gate
bool isBackGateOpen = false;
int gateClicks = 0;
bool isGateClosed = false;

//creature 
glm::vec3 creaturePos = glm::vec3(0.0f, 0.0f, -160.0f);
bool isNearCreature = false;
bool spellCast = false;

// camera
float cameraAngle = 0.0f;
float cameraDistance = 25.0f;
float cameraHeight = 15.0f;

//ritual
struct RitualStep {
	std::string text;
	int key;
};
std::vector<RitualStep> ritualSteps = {
	{ "BACK ", GLFW_KEY_S },
	{ "BACK ", GLFW_KEY_S },
	{ "JUMP ", GLFW_KEY_SPACE },
	{ "LEFT ", GLFW_KEY_A },
	{ "RIGHT ", GLFW_KEY_D },
	{ "LEFT ", GLFW_KEY_A },
	{ "FRONT ", GLFW_KEY_W }
};
int currentStepIndex = 0;
bool isPerformingRitual = false;
bool ritualCompleted = false;
float stepCooldown = 0.0f;
bool isSpellAudioActive = false;

//toumbstones
struct StaticObject {
	glm::vec3 pos;
	float rotation;
	float scale;
};
std::vector<StaticObject> tombstones;

Mesh tombstoneMesh;

glm::vec3 respawnPos = glm::vec3(0.0f, 15.0f, -190.0f);
bool isWaitingForRespawn = false;

struct Ghost {
	glm::vec3 pos;
	float startX;
	float speed;
	float range;
};
std::vector<Ghost> ghosts;

struct Food {
	glm::vec3 pos;
	bool active;
};
std::vector<Food> foods;

glm::vec3 weaponPos = glm::vec3(0.0f, 0.0f, -80.0f);
bool hasWeapon = false;
float playerHealth = 100.0f;
bool gameOver = false;

Mesh ghostMesh;
Mesh foodMesh;
Mesh weaponMesh;

// time
float deltaTime = 0.0f;
float lastFrame = 0.0f;

// ui task settings
bool showTaskDescription = false;
bool mouseWasPressed = false;

Window window("Ghost me maybe", 800, 800);

void processKeyboardInput();
float getTerrainHeight(float x, float z);

void drawHealthBar3D(glm::vec3 playerPos, float health, glm::mat4 View, glm::mat4 Proj) {
	glDisable(GL_DEPTH_TEST);
	glUseProgram(0);
	glm::vec4 pos = Proj * View * glm::vec4(playerPos.x, playerPos.y + 20.0f, playerPos.z, 1.0f);

	if (pos.w <= 0) return;

	float screenX = pos.x / pos.w;
	float screenY = pos.y / pos.w;

	float fullWidth = 0.3f;
	float barWidth = fullWidth * (health / 100.0f);
	float height = 0.03f;

	// Background
	glColor3f(0.1f, 0.1f, 0.1f);
	glBegin(GL_QUADS);
	glVertex2f(screenX - fullWidth / 2, screenY);
	glVertex2f(screenX + fullWidth / 2, screenY);
	glVertex2f(screenX + fullWidth / 2, screenY + height);
	glVertex2f(screenX - fullWidth / 2, screenY + height);
	glEnd();

	// Health
	if (health > 30) glColor3f(0.0f, 1.0f, 0.0f);
	else glColor3f(1.0f, 0.0f, 0.0f);

	glBegin(GL_QUADS);
	glVertex2f(screenX - fullWidth / 2, screenY);
	glVertex2f(screenX - fullWidth / 2 + barWidth, screenY);
	glVertex2f(screenX - fullWidth / 2 + barWidth, screenY + height);
	glVertex2f(screenX - fullWidth / 2, screenY + height);
	glEnd();

	glEnable(GL_DEPTH_TEST);
}

void drawLineText(const std::string& text, float x, float y, float scale) {
	glLineWidth(2.0f);
	glColor3f(1.0f, 1.0f, 1.0f);

	float offset = 0.0f;

	float s = scale;
	float w = scale;
	float h = scale / 2.0f;

	for (char rawC : text) {
		char c = toupper(rawC);
		float cx = x + offset;

		glBegin(GL_LINES);

		switch (c) {
			// letters
		case 'A':
			glVertex2f(cx, y);     glVertex2f(cx, y + s / 2);
			glVertex2f(cx, y + s / 2); glVertex2f(cx + w / 2, y + s);
			glVertex2f(cx + w / 2, y + s); glVertex2f(cx + w, y + s / 2);
			glVertex2f(cx + w, y + s / 2); glVertex2f(cx + w, y);
			glVertex2f(cx, y + s / 2); glVertex2f(cx + w, y + s / 2);
			break;
		case 'B':
			glVertex2f(cx, y); glVertex2f(cx, y + s);
			glVertex2f(cx, y + s); glVertex2f(cx + w * 0.8f, y + s);
			glVertex2f(cx + w * 0.8f, y + s); glVertex2f(cx + w, y + s * 0.75f);
			glVertex2f(cx + w, y + s * 0.75f); glVertex2f(cx + w * 0.8f, y + h);
			glVertex2f(cx + w * 0.8f, y + h); glVertex2f(cx, y + h);
			glVertex2f(cx + w * 0.8f, y + h); glVertex2f(cx + w, y + s * 0.25f);
			glVertex2f(cx + w, y + s * 0.25f); glVertex2f(cx + w * 0.8f, y);
			glVertex2f(cx + w * 0.8f, y); glVertex2f(cx, y);
			break;
		case 'C':
			glVertex2f(cx + w, y + s); glVertex2f(cx, y + s);
			glVertex2f(cx, y + s); glVertex2f(cx, y);
			glVertex2f(cx, y); glVertex2f(cx + w, y);
			break;
		case 'D':
			glVertex2f(cx, y); glVertex2f(cx, y + s);
			glVertex2f(cx, y + s); glVertex2f(cx + w * 0.7f, y + s);
			glVertex2f(cx + w * 0.7f, y + s); glVertex2f(cx + w, y + h);
			glVertex2f(cx + w, y + h); glVertex2f(cx + w * 0.7f, y);
			glVertex2f(cx + w * 0.7f, y); glVertex2f(cx, y);
			break;
		case 'E':
			glVertex2f(cx, y); glVertex2f(cx, y + s);
			glVertex2f(cx, y + s); glVertex2f(cx + w, y + s);
			glVertex2f(cx, y + h); glVertex2f(cx + w * 0.8f, y + h);
			glVertex2f(cx, y); glVertex2f(cx + w, y);
			break;
		case 'F':
			glVertex2f(cx, y); glVertex2f(cx, y + s);
			glVertex2f(cx, y + s); glVertex2f(cx + w, y + s);
			glVertex2f(cx, y + h); glVertex2f(cx + w * 0.8f, y + h);
			break;
		case 'G':
			glVertex2f(cx + w, y + s); glVertex2f(cx, y + s);
			glVertex2f(cx, y + s); glVertex2f(cx, y);
			glVertex2f(cx, y); glVertex2f(cx + w, y);
			glVertex2f(cx + w, y); glVertex2f(cx + w, y + h);
			glVertex2f(cx + w, y + h); glVertex2f(cx + w * 0.5f, y + h);
			break;
		case 'H':
			glVertex2f(cx, y); glVertex2f(cx, y + s);
			glVertex2f(cx + w, y); glVertex2f(cx + w, y + s);
			glVertex2f(cx, y + h); glVertex2f(cx + w, y + h);
			break;
		case 'I':
			glVertex2f(cx + w * 0.2f, y + s); glVertex2f(cx + w * 0.8f, y + s);
			glVertex2f(cx + w / 2, y + s); glVertex2f(cx + w / 2, y);
			glVertex2f(cx + w * 0.2f, y); glVertex2f(cx + w * 0.8f, y);
			break;
		case 'J':
			glVertex2f(cx + w, y + s); glVertex2f(cx + w, y + s * 0.2f);
			glVertex2f(cx + w, y + s * 0.2f); glVertex2f(cx + w * 0.5f, y);
			glVertex2f(cx + w * 0.5f, y); glVertex2f(cx, y + s * 0.2f);
			break;
		case 'K':
			glVertex2f(cx, y); glVertex2f(cx, y + s);
			glVertex2f(cx + w, y + s); glVertex2f(cx, y + h);
			glVertex2f(cx, y + h); glVertex2f(cx + w, y);
			break;
		case 'L':
			glVertex2f(cx, y + s); glVertex2f(cx, y);
			glVertex2f(cx, y); glVertex2f(cx + w, y);
			break;
		case 'M':
			glVertex2f(cx, y); glVertex2f(cx, y + s);
			glVertex2f(cx, y + s); glVertex2f(cx + w / 2, y + h);
			glVertex2f(cx + w / 2, y + h); glVertex2f(cx + w, y + s);
			glVertex2f(cx + w, y + s); glVertex2f(cx + w, y);
			break;
		case 'N':
			glVertex2f(cx, y); glVertex2f(cx, y + s);
			glVertex2f(cx, y + s); glVertex2f(cx + w, y);
			glVertex2f(cx + w, y); glVertex2f(cx + w, y + s);
			break;
		case 'O':
			glVertex2f(cx, y); glVertex2f(cx, y + s);
			glVertex2f(cx, y + s); glVertex2f(cx + w, y + s);
			glVertex2f(cx + w, y + s); glVertex2f(cx + w, y);
			glVertex2f(cx + w, y); glVertex2f(cx, y);
			break;
		case 'P':
			glVertex2f(cx, y); glVertex2f(cx, y + s);
			glVertex2f(cx, y + s); glVertex2f(cx + w, y + s);
			glVertex2f(cx + w, y + s); glVertex2f(cx + w, y + h);
			glVertex2f(cx + w, y + h); glVertex2f(cx, y + h);
			break;
		case 'Q':
			// La fel ca O
			glVertex2f(cx, y); glVertex2f(cx, y + s);
			glVertex2f(cx, y + s); glVertex2f(cx + w, y + s);
			glVertex2f(cx + w, y + s); glVertex2f(cx + w, y);
			glVertex2f(cx + w, y); glVertex2f(cx, y);
			// Linia mica jos
			glVertex2f(cx + w * 0.5f, y + h * 0.5f); glVertex2f(cx + w, y - s * 0.1f);
			break;
		case 'R':
			glVertex2f(cx, y); glVertex2f(cx, y + s);
			glVertex2f(cx, y + s); glVertex2f(cx + w, y + s);
			glVertex2f(cx + w, y + s); glVertex2f(cx + w, y + h);
			glVertex2f(cx + w, y + h); glVertex2f(cx, y + h);
			glVertex2f(cx, y + h); glVertex2f(cx + w, y);
			break;
		case 'S':
			glVertex2f(cx + w, y + s); glVertex2f(cx, y + s);
			glVertex2f(cx, y + s); glVertex2f(cx, y + h);
			glVertex2f(cx, y + h); glVertex2f(cx + w, y + h);
			glVertex2f(cx + w, y + h); glVertex2f(cx + w, y);
			glVertex2f(cx + w, y); glVertex2f(cx, y);
			break;
		case 'T':
			glVertex2f(cx, y + s); glVertex2f(cx + w, y + s);
			glVertex2f(cx + w / 2, y + s); glVertex2f(cx + w / 2, y);
			break;
		case 'U':
			glVertex2f(cx, y + s); glVertex2f(cx, y);
			glVertex2f(cx, y); glVertex2f(cx + w, y);
			glVertex2f(cx + w, y); glVertex2f(cx + w, y + s);
			break;
		case 'V':
			glVertex2f(cx, y + s); glVertex2f(cx + w / 2, y);
			glVertex2f(cx + w / 2, y); glVertex2f(cx + w, y + s);
			break;
		case 'W':
			glVertex2f(cx, y + s); glVertex2f(cx, y);
			glVertex2f(cx, y); glVertex2f(cx + w / 2, y + h);
			glVertex2f(cx + w / 2, y + h); glVertex2f(cx + w, y);
			glVertex2f(cx + w, y); glVertex2f(cx + w, y + s);
			break;
		case 'X':
			glVertex2f(cx, y); glVertex2f(cx + w, y + s);
			glVertex2f(cx, y + s); glVertex2f(cx + w, y);
			break;
		case 'Y':
			glVertex2f(cx, y + s); glVertex2f(cx + w / 2, y + h);
			glVertex2f(cx + w, y + s); glVertex2f(cx + w / 2, y + h);
			glVertex2f(cx + w / 2, y + h); glVertex2f(cx + w / 2, y);
			break;
		case 'Z':
			glVertex2f(cx, y + s); glVertex2f(cx + w, y + s);
			glVertex2f(cx + w, y + s); glVertex2f(cx, y);
			glVertex2f(cx, y); glVertex2f(cx + w, y);
			break;

			// numbers
		case '0':
			glVertex2f(cx, y); glVertex2f(cx, y + s);
			glVertex2f(cx, y + s); glVertex2f(cx + w, y + s);
			glVertex2f(cx + w, y + s); glVertex2f(cx + w, y);
			glVertex2f(cx + w, y); glVertex2f(cx, y);
			glVertex2f(cx + w, y + s); glVertex2f(cx, y);
			break;
		case '1':
			glVertex2f(cx + w / 2, y); glVertex2f(cx + w / 2, y + s);
			glVertex2f(cx + w / 2, y + s); glVertex2f(cx + w * 0.2f, y + s * 0.8f);
			break;
		case '2':
			glVertex2f(cx, y + s); glVertex2f(cx + w, y + s);
			glVertex2f(cx + w, y + s); glVertex2f(cx + w, y + h);
			glVertex2f(cx + w, y + h); glVertex2f(cx, y + h);
			glVertex2f(cx, y + h); glVertex2f(cx, y);
			glVertex2f(cx, y); glVertex2f(cx + w, y);
			break;
		case '3':
			glVertex2f(cx, y + s); glVertex2f(cx + w, y + s);
			glVertex2f(cx + w, y + s); glVertex2f(cx + w, y);
			glVertex2f(cx + w, y); glVertex2f(cx, y);
			glVertex2f(cx, y + h); glVertex2f(cx + w, y + h);
			break;
		case '4':
			glVertex2f(cx, y + s); glVertex2f(cx, y + h);
			glVertex2f(cx, y + h); glVertex2f(cx + w, y + h);
			glVertex2f(cx + w, y + s); glVertex2f(cx + w, y);
			break;
		case '5':
			glVertex2f(cx + w, y + s); glVertex2f(cx, y + s);
			glVertex2f(cx, y + s); glVertex2f(cx, y + h);
			glVertex2f(cx, y + h); glVertex2f(cx + w, y + h);
			glVertex2f(cx + w, y + h); glVertex2f(cx + w, y);
			glVertex2f(cx + w, y); glVertex2f(cx, y);
			break;
		case '6':
			glVertex2f(cx + w, y + s); glVertex2f(cx, y + s);
			glVertex2f(cx, y + s); glVertex2f(cx, y);
			glVertex2f(cx, y); glVertex2f(cx + w, y);
			glVertex2f(cx + w, y); glVertex2f(cx + w, y + h);
			glVertex2f(cx + w, y + h); glVertex2f(cx, y + h);
			break;
		case '7':
			glVertex2f(cx, y + s); glVertex2f(cx + w, y + s);
			glVertex2f(cx + w, y + s); glVertex2f(cx, y);
			break;
		case '8':
			glVertex2f(cx, y); glVertex2f(cx, y + s);
			glVertex2f(cx, y + s); glVertex2f(cx + w, y + s);
			glVertex2f(cx + w, y + s); glVertex2f(cx + w, y);
			glVertex2f(cx + w, y); glVertex2f(cx, y);
			glVertex2f(cx, y + h); glVertex2f(cx + w, y + h);
			break;
		case '9':
			glVertex2f(cx + w, y); glVertex2f(cx + w, y + s);
			glVertex2f(cx + w, y + s); glVertex2f(cx, y + s);
			glVertex2f(cx, y + s); glVertex2f(cx, y + h);
			glVertex2f(cx, y + h); glVertex2f(cx + w, y + h);
			break;
		case '-':
			glVertex2f(cx, y + h); glVertex2f(cx + w, y + h);
			break;
		}

		glEnd();

		offset += scale * 1.3f;
		if (c == ' ') offset += scale * 0.6f;
		if (c == 'I' || c == '1') offset -= scale * 0.5f;
	}
}

//interaction prompt 
void drawInteractionPrompt() {
	glDisable(GL_DEPTH_TEST);
	glUseProgram(0);

	drawLineText("PRESS X TO START", -0.6f, -0.8f, 0.05f);

	glEnable(GL_DEPTH_TEST);
}
//respawn prompt
void drawRespawnPrompt() {
	glDisable(GL_DEPTH_TEST);
	glUseProgram(0);
	glColor3f(1.0f, 0.0f, 0.0f);
	drawLineText("YOU ARE LOST IN THE VOID", -0.7f, 0.1f, 0.06f);
	glColor3f(1.0f, 1.0f, 1.0f);
	drawLineText("PRESS P TO RESPAWN", -0.45f, -0.1f, 0.05f);

	glEnable(GL_DEPTH_TEST);
}
//ritual
void drawRitualUI() {
	if (!isPerformingRitual) return;

	glDisable(GL_DEPTH_TEST);
	glUseProgram(0);
	std::string txt = ritualSteps[currentStepIndex].text;
	glColor3f(1.0f, 1.0f, 0.0f);
	drawLineText(txt, -0.5f, -0.75f, 0.08f);

	glEnable(GL_DEPTH_TEST);
}

void drawTaskUI(bool showMessage, int stage) {
	glDisable(GL_DEPTH_TEST);
	glUseProgram(0);

	// task button
	glColor3f(0.2f, 0.2f, 0.4f);
	glBegin(GL_QUADS);
	glVertex2f(0.6f, 0.95f);
	glVertex2f(0.95f, 0.95f);
	glVertex2f(0.95f, 0.85f);
	glVertex2f(0.6f, 0.85f);
	glEnd();
	drawLineText("TASKS", 0.65f, 0.88f, 0.035f);

	// task description box
	if (showMessage) {
		glColor4f(0.0f, 0.0f, 0.0f, 0.85f);
		glBegin(GL_QUADS);
		glVertex2f(-0.7f, 0.6f);
		glVertex2f(0.7f, 0.6f);
		glVertex2f(0.7f, 0.1f);
		glVertex2f(-0.7f, 0.1f);
		glEnd();

		glColor3f(1.0f, 1.0f, 1.0f);
		glBegin(GL_LINE_LOOP);
		glVertex2f(-0.7f, 0.6f);
		glVertex2f(0.7f, 0.6f);
		glVertex2f(0.7f, 0.1f);
		glVertex2f(-0.7f, 0.1f);
		glEnd();

		if (stage == 1) {
			// task 1
			drawLineText("TASK 1", -0.15f, 0.45f, 0.06f);
			drawLineText("FOLLOW THE TREE PATH", -0.55f, 0.32f, 0.045f);
			drawLineText("TO ENTER THE CEMETERY", -0.58f, 0.20f, 0.045f);
		}
		else if (stage == 2) {
			// task 2
			drawLineText("TASK 2", -0.15f, 0.45f, 0.06f);
			drawLineText("PASS THE GHOSTS", -0.45f, 0.32f, 0.045f);
			drawLineText("AND FIND THE KEY", -0.55f, 0.20f, 0.045f);
		}
		else if (stage == 3) {
			// task 3
			drawLineText("TASK 3", -0.15f, 0.45f, 0.06f);
			drawLineText("USE THE KEY TO OPEN", -0.55f, 0.32f, 0.045f);
			drawLineText("THE GATE BY CLICKING", -0.55f, 0.22f, 0.045f);

			extern int gateClicks;
			std::string progressText = "IT 3 TIMES (" + std::to_string(gateClicks) + "/3)";
			drawLineText(progressText, -0.45f, 0.12f, 0.045f);
		}
		else if (stage == 4) {
			// task 4
			drawLineText("TASK 4", -0.15f, 0.45f, 0.06f);
			drawLineText("HELP THE MONSTER", -0.50f, 0.32f, 0.045f);
			drawLineText("WITH THE SPELL", -0.45f, 0.22f, 0.045f);
		}
		else if (stage == 5) {
			// task 5
			drawLineText("TASK 5", -0.15f, 0.45f, 0.06f);
			drawLineText("CROSS THE VOID", -0.45f, 0.32f, 0.045f);
			drawLineText("USING THE PLATFORMS", -0.52f, 0.22f, 0.045f);
		}
		else if (stage == 6) {
			// task 6
			drawLineText("TASK 6", -0.15f, 0.45f, 0.06f);
			drawLineText("FIND THE HOLY WATER", -0.50f, 0.32f, 0.045f);
			drawLineText("AND DEFEAT THE DEMON", -0.50f, 0.22f, 0.045f);
		}
		else if (stage == 7) {
			// task 7
			drawLineText("FINAL TASK", -0.22f, 0.45f, 0.06f);
			drawLineText("CELEBRATE WITH THE GIRLS!", -0.65f, 0.32f, 0.045f);
		}
	}

	glEnable(GL_DEPTH_TEST);
}
void playIntro(Window& window) {
	const int totalFrames = 240;
	const float fps = 30.0f;
	std::vector<GLuint> introTextures;

	for (int i = 1; i <= totalFrames; i++) {
		char path[128];
		sprintf_s(path, sizeof(path), "Resources/Intro/frame_%03d.bmp", i);
		GLuint tex = loadBMP(path);
		if (tex != 0) introTextures.push_back(tex);
	}

	if (introTextures.empty()) return;

	PlaySound(TEXT("Resources/Sounds/intro.wav"), NULL, SND_FILENAME | SND_ASYNC);

	float startTime = (float)glfwGetTime();
	int lastFrameIndex = -1;

	while (true) {
		float elapsed = (float)glfwGetTime() - startTime;
		int currentFrameIndex = (int)(elapsed * fps);

		if ((size_t)currentFrameIndex >= introTextures.size()) break;

		if (currentFrameIndex != lastFrameIndex) {
			window.clear();
			glDisable(GL_DEPTH_TEST);
			glUseProgram(0);
			glEnable(GL_TEXTURE_2D);
			glBindTexture(GL_TEXTURE_2D, introTextures[currentFrameIndex]);
			glBegin(GL_QUADS);
			glTexCoord2f(0, 0); glVertex2f(-1, -1);
			glTexCoord2f(1, 0); glVertex2f(1, -1);
			glTexCoord2f(1, 1); glVertex2f(1, 1);
			glTexCoord2f(0, 1); glVertex2f(-1, 1);
			glEnd();
			window.update();
			lastFrameIndex = currentFrameIndex;
		}
		if (window.isPressed(GLFW_KEY_SPACE) || window.isPressed(GLFW_KEY_ESCAPE)) break;
	}

	for (GLuint tex : introTextures) glDeleteTextures(1, &tex);
	glEnable(GL_DEPTH_TEST);
	PlaySound(NULL, 0, 0);
}

int main()
{
	std::cout << "START " << std::endl;
	glClearColor(skyColor.x, skyColor.y, skyColor.z, 1.0f);

	Shader shader("Shaders/vertex_shader.glsl", "Shaders/fragment_shader.glsl");
	Shader sunShader("Shaders/sun_vertex_shader.glsl", "Shaders/sun_fragment_shader.glsl");

	glEnable(GL_DEPTH_TEST);
	glEnable(GL_BLEND);
	glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);

	//resource loading

	GLuint texGirl = loadBMP("Resources/Textures/girl.bmp");
	GLuint texGrass = loadBMP("Resources/Textures/grass.bmp");
	GLuint texMoon = loadBMP("Resources/Textures/rock.bmp");
	GLuint texFence = loadBMP("Resources/Textures/fence.bmp");
	GLuint texRock = loadBMP("Resources/Textures/rock.bmp");
	GLuint texOrange = loadBMP("Resources/Textures/orange.bmp");
	GLuint texWood = loadBMP("Resources/Textures/wood.bmp");
	GLuint texGhost = loadBMP("Resources/Textures/ghost.bmp");
	GLuint texHealth = loadBMP("Resources/Textures/health.bmp");
	GLuint texTree = loadBMP("Resources/Textures/tree.bmp");
	GLuint texCross = loadBMP("Resources/Textures/cross.bmp");
	GLuint texBrick = loadBMP("Resources/Textures/brick.bmp");
	GLuint texGold = loadBMP("Resources/Textures/key.bmp");
	GLuint texCreature = loadBMP("Resources/Textures/creature.bmp");
	GLuint texWater = loadBMP("Resources/Textures/water.bmp");
	GLuint texCharacter = loadBMP("Resources/Textures/character.bmp");
	GLuint texChurch = loadBMP("Resources/Textures/church.bmp");
	GLuint texHolyWater = loadBMP("Resources/Textures/holyWater.bmp");
	GLuint texDemon = loadBMP("Resources/Textures/demon.bmp");
	GLuint texGirl1 = loadBMP("Resources/Textures/girl1.bmp");
	GLuint texGirl2 = loadBMP("Resources/Textures/girl2.bmp");

	std::vector<Texture> tGirl; tGirl.push_back(Texture()); tGirl[0].id = texGirl; tGirl[0].type = "texture_diffuse";
	std::vector<Texture> tGrass; tGrass.push_back(Texture()); tGrass[0].id = texGrass; tGrass[0].type = "texture_diffuse";
	std::vector<Texture> tFence; tFence.push_back(Texture()); tFence[0].id = texFence; tFence[0].type = "texture_diffuse";
	std::vector<Texture> tRock; tRock.push_back(Texture()); tRock[0].id = texRock; tRock[0].type = "texture_diffuse";
	std::vector<Texture> tOrange; tOrange.push_back(Texture()); tOrange[0].id = texOrange; tOrange[0].type = "texture_diffuse";
	std::vector<Texture> tWood; tWood.push_back(Texture()); tWood[0].id = texWood; tWood[0].type = "texture_diffuse";
	std::vector<Texture> tGhost; tGhost.push_back(Texture()); tGhost[0].id = texGhost; tGhost[0].type = "texture_diffuse";
	std::vector<Texture> tHealth; tHealth.push_back(Texture()); tHealth[0].id = texHealth; tHealth[0].type = "texture_diffuse";
	std::vector<Texture> tTree; tTree.push_back(Texture()); tTree[0].id = texTree; tTree[0].type = "texture_diffuse";
	std::vector<Texture> tCross; tCross.push_back(Texture()); tCross[0].id = texCross; tCross[0].type = "texture_diffuse";
	std::vector<Texture> tBrick; tBrick.push_back(Texture()); tBrick[0].id = texBrick; tBrick[0].type = "texture_diffuse";
	std::vector<Texture> tGold; tGold.push_back(Texture()); tGold[0].id = texGold; tGold[0].type = "texture_diffuse";
	std::vector<Texture> tCreature; tCreature.push_back(Texture()); tCreature[0].id = texCreature; tCreature[0].type = "texture_diffuse";
	std::vector<Texture> tCharacter; tCharacter.push_back(Texture()); tCharacter[0].id = texCharacter; tCharacter[0].type = "texture_diffuse";
	std::vector<Texture> tChurch; tChurch.push_back(Texture()); tChurch[0].id = texChurch; tChurch[0].type = "texture_diffuse";
	std::vector<Texture> tHolyWater; tHolyWater.push_back(Texture()); tHolyWater[0].id = texHolyWater; tHolyWater[0].type = "texture_diffuse";
	std::vector<Texture> tDemon; tDemon.push_back(Texture()); tDemon[0].id = texDemon; tDemon[0].type = "texture_diffuse";
	std::vector<Texture> tGirl1; tGirl1.push_back(Texture()); tGirl1[0].id = texGirl1; tGirl1[0].type = "texture_diffuse";
	std::vector<Texture> tGirl2; tGirl2.push_back(Texture()); tGirl2[0].id = texGirl2; tGirl2[0].type = "texture_diffuse";


	MeshLoaderObj loader;
	Mesh playerMesh = loader.loadObj("Resources/Models/girl.obj", tGirl);
	Mesh moonMesh = loader.loadObj("Resources/Models/sphere.obj");
	Mesh grassTile = loader.loadObj("Resources/Models/grass.obj", tGrass);
	Mesh fenceMesh = loader.loadObj("Resources/Models/fence.obj", tFence);
	Mesh tombstoneMesh = loader.loadObj("Resources/Models/tombstone.obj", tRock);
	Mesh ghostMesh = loader.loadObj("Resources/Models/ghost.obj", tGhost);
	Mesh foodMesh = loader.loadObj("Resources/Models/health.obj", tHealth);
	Mesh weaponMesh = loader.loadObj("Resources/Models/key.obj", tGold);
	Mesh treeMesh = loader.loadObj("Resources/Models/tree.obj", tTree);
	Mesh cubeMesh = loader.loadObj("Resources/Models/cube.obj", tBrick);
	Mesh specialFenceMesh = loader.loadObj("Resources/Models/fence.obj", tGold);
	Mesh creatureMesh = loader.loadObj("Resources/Models/creature.obj", tCreature);
	Mesh characterMesh = loader.loadObj("Resources/Models/character.obj", tCharacter);
	Mesh curchMesh = loader.loadObj("Resources/Models/church.obj", tChurch);
	Mesh holyWaterMesh = loader.loadObj("Resources/Models/holyWater.obj", tHolyWater);
	Mesh demonMesh = loader.loadObj("Resources/Models/demon.obj", tDemon);
	Mesh girl1Mesh = loader.loadObj("Resources/Models/Girl2.obj", tGirl1);
	Mesh girl2Mesh = loader.loadObj("Resources/Models/Girl2.obj", tGirl2);

	// generate random positions
	tombstones.clear();
	for (int i = 0; i < 12; i++) {
		float rx = (float)(rand() % 120) - 60.0f;
		float rz = (float)(rand() % 120) - 60.0f;
		if (abs(rx) < 10.0f && abs(rz) < 10.0f) { i--; continue; }
		float ry = getTerrainHeight(rx, rz);
		tombstones.push_back({ glm::vec3(rx, ry, rz), (float)(rand() % 360), 0.15f });
	}

	// tree pathway
	std::vector<StaticObject> trees;
	trees.push_back({ glm::vec3(-25, 0, 80), 0.0f, 0.25f });
	trees.push_back({ glm::vec3(-25, 0, 110), 45.0f, 0.25f });
	trees.push_back({ glm::vec3(-25, 0, 125), 0.0f, 0.25f });
	trees.push_back({ glm::vec3(-25, 0, 144), 45.0f, 0.25f });
	trees.push_back({ glm::vec3(25, 0, 70), 180.0f, 0.25f });
	trees.push_back({ glm::vec3(25, 0, 95), 200.0f, 0.25f });
	trees.push_back({ glm::vec3(25, 0, 110), 180.0f, 0.25f });
	trees.push_back({ glm::vec3(25, 0, 125), 200.0f, 0.25f });
	trees.push_back({ glm::vec3(25, 0, 148), 200.0f, 0.25f });

	for (auto& t : trees) t.pos.y = getTerrainHeight(t.pos.x, t.pos.z);

	// ghosts and food
	ghosts.push_back({ glm::vec3(-30, 0, 35), -30.0f, 1.5f, 40.0f });
	ghosts.push_back({ glm::vec3(0, 0, 0),      0.0f,  2.0f, 50.0f });
	ghosts.push_back({ glm::vec3(30, 0, -35),   30.0f, 1.8f, 40.0f });

	for (int i = 0; i < 6; i++) {
		float rx = (float)(rand() % 100 - 50);
		float rz = (float)(rand() % 100 - 50);
		float ry = getTerrainHeight(rx, rz) + groundOffset;
		foods.push_back({ glm::vec3(rx, ry, rz), true });
	}

	// uniforms
	shader.use();
	GLuint loc_MVP = glGetUniformLocation(shader.getId(), "MVP");
	GLuint loc_Model = glGetUniformLocation(shader.getId(), "model");
	GLuint loc_View = glGetUniformLocation(shader.getId(), "view");
	GLuint loc_Proj = glGetUniformLocation(shader.getId(), "projection");
	GLuint loc_LightColor = glGetUniformLocation(shader.getId(), "lightColor");
	GLuint loc_LightPos = glGetUniformLocation(shader.getId(), "lightPos");
	GLuint loc_ViewPos = glGetUniformLocation(shader.getId(), "viewPos");
	GLuint loc_FogColor = glGetUniformLocation(shader.getId(), "fogColor");
	GLuint loc_FogDensity = glGetUniformLocation(shader.getId(), "fogDensity");
	GLuint loc_EnableTerrain = glGetUniformLocation(shader.getId(), "enableTerrain");
	GLuint loc_TerrFreq = glGetUniformLocation(shader.getId(), "terrainFreq");
	GLuint loc_TerrAmp = glGetUniformLocation(shader.getId(), "terrainAmp");
	GLuint loc_TerrOffset = glGetUniformLocation(shader.getId(), "terrainOffset");

	sunShader.use();
	GLuint loc_SunMVP = glGetUniformLocation(sunShader.getId(), "MVP");

	lastFrame = (float)glfwGetTime();
	int currentTask = 1;
	respawnPos = glm::vec3(0.0f, 15.0f, -180.0f); //safe respawn position

	// church position
	glm::vec3 churchPos = glm::vec3(0.0f, groundOffset, VOID_END_Z - 100.0f);

	// holy water position
	glm::vec3 holyWaterPos = churchPos + glm::vec3(15.0f, 0.0f, 90.0f);
	bool hasHolyWater = false;

	bool isDemonAlive = true;
	glm::vec3 demonPos = glm::vec3(0.0f, groundOffset, -360.0f);
	float demonHealth = 100.0f;

	bool showSplashes = false;
	float splashTimer = 0.0f;
	float splashDuration = 0.5f;
	glm::vec3 splashPos;

	glm::vec3 girl1Pos = glm::vec3(0, 0, 0);
	glm::vec3 girl2Pos = glm::vec3(0, 0, 0);
	float girlsExitProgress = 0.0f;
	bool startGirlsAnimation = false;

	//void generation
	float currentPlatZ = VOID_START_Z - 10.0f;
	float currentPlatX = 0.0f;
	bool toggleSide = true;

	while (currentPlatZ > VOID_END_Z + 10.0f) {
		platforms.push_back(glm::vec3(currentPlatX, groundOffset - 5.0f, currentPlatZ));

		currentPlatZ -= 11.0f;
		currentPlatX = toggleSide ? 8.0f : -8.0f;
		toggleSide = !toggleSide;
	}
	playIntro(window);
	lastFrame = (float)glfwGetTime();
	platforms.push_back(glm::vec3(0.0f, groundOffset - 5.0f, VOID_END_Z + 5.0f));
	PlaySound(TEXT("Resources/Sounds/start.wav"), NULL, SND_FILENAME | SND_ASYNC);
	while (!window.isPressed(GLFW_KEY_ESCAPE) && glfwWindowShouldClose(window.getWindow()) == 0)
	{
		window.clear();
		float currentFrame = (float)glfwGetTime();
		deltaTime = currentFrame - lastFrame;
		lastFrame = currentFrame;
		if (deltaTime > 0.1f) deltaTime = 0.1f;

		if (showSplashes) {
			splashTimer -= deltaTime;
			if (splashTimer <= 0) {
				showSplashes = false;
			}
		}

		processKeyboardInput();

		// input mouse
		double mouseX, mouseY;
		glfwGetCursorPos(window.getWindow(), &mouseX, &mouseY);
		float ndcX = (float)(mouseX / window.getWidth() * 2.0f - 1.0f);
		float ndcY = (float)(1.0f - mouseY / window.getHeight() * 2.0f);
		int mouseState = glfwGetMouseButton(window.getWindow(), GLFW_MOUSE_BUTTON_LEFT);

		bool playerClicked = false;

		if (mouseState == GLFW_PRESS && !mouseWasPressed) {
			playerClicked = true;
			mouseWasPressed = true;
		}
		else if (mouseState == GLFW_RELEASE) {
			mouseWasPressed = false;
		}

		// ui interactions
		if (playerClicked) {
			if (ndcX > 0.6f && ndcX < 0.95f && ndcY > 0.85f && ndcY < 0.95f) {
				showTaskDescription = !showTaskDescription;
			}
			if (!hasHolyWater) {
				float distToHolyWater = glm::distance(playerPos, holyWaterPos);

				if (distToHolyWater < 15.0f) {
					hasHolyWater = true;
					PlaySound(TEXT("Resources/Sounds/pickup.wav"), NULL, SND_FILENAME | SND_ASYNC);
					std::cout << "You picked up holy water" << std::endl;
				}
			}
			if (hasHolyWater && isDemonAlive) {
				float distToDemon = glm::distance(playerPos, demonPos);
				if (distToDemon < 60.0f) {
					showSplashes = true;
					splashTimer = splashDuration;
					splashPos = demonPos + glm::vec3(0, 15.0f, 0);

					demonHealth -= 34.0f;
					if (demonHealth <= 0) {
						std::cout << "DEMON KILLED!" << std::endl;
						isDemonAlive = false;
						startGirlsAnimation = true;
						girlsExitProgress = 0.0f;
						currentTask = 7;

						PlaySound(TEXT("Resources/Sounds/celebration.wav"), NULL, SND_FILENAME | SND_ASYNC | SND_LOOP);
						girl1Pos = churchPos + glm::vec3(-4.0f, 0.0f, 5.0f);
						girl2Pos = churchPos + glm::vec3(4.0f, 0.0f, 5.0f);
					}
				}
			}
			if (demonHealth <= 0 && isDemonAlive) {
				isDemonAlive = false;
				girl1Pos = churchPos + glm::vec3(-4.0f, 0.0f, 2.0f);
				girl2Pos = churchPos + glm::vec3(4.0f, 0.0f, 2.0f);
				girlsExitProgress = 0.0f;
				std::cout << "DEMON KILLED! Girls are coming out!" << std::endl;
			}
		}

		// physics logic
		float previousPlayerY = playerPos.y;
		bool onPlatform = false;
		float platformTopY = -1000.0f;
		float actualHalfSize = PLATFORM_SIZE * 5.0f;

		if (playerVelocityY <= 0.1f) {
			for (const auto& platPos : platforms) {
				float minX = platPos.x - actualHalfSize;
				float maxX = platPos.x + actualHalfSize;
				float minZ = platPos.z - actualHalfSize;
				float maxZ = platPos.z + actualHalfSize;

				if (playerPos.x >= minX && playerPos.x <= maxX &&
					playerPos.z >= minZ && playerPos.z <= maxZ) {

					float topOfCube = platPos.y + actualHalfSize;

					if (playerPos.y >= topOfCube - 4.0f && playerPos.y <= topOfCube + 4.0f) {
						onPlatform = true;
						platformTopY = topOfCube;
						break;
					}
				}
			}
		}
		if (onPlatform) {
			playerPos.y = platformTopY;
			playerVelocityY = 0.0f;
			isJumping = false;
		}
		else {
			playerVelocityY -= gravity * deltaTime;
			playerPos.y += playerVelocityY * deltaTime;

			float h = getTerrainHeight(playerPos.x, playerPos.z);
			float correctY = h + groundOffset;

			if (playerPos.y < correctY && h > VOID_DEPTH + 5.0f) {
				playerPos.y = correctY;
				playerVelocityY = 0.0f;
				isJumping = false;
			}
		}

		// death check
		if (!isWaitingForRespawn) {
			if (playerPos.y < (groundOffset - 15.0f) || playerHealth <= 0) {
				isWaitingForRespawn = true;
				gameOver = true;
				PlaySound(TEXT("Resources/Sounds/auch.wav"), NULL, SND_FILENAME | SND_ASYNC);
			}
		}


		//end task 1
		if (!isGateClosed && playerPos.z < 50.0f) {
			isGateClosed = true;

			if (currentTask == 1) {
				currentTask = 2;
				std::cout << "TASK 1 COMPLETE! You entered the graveyard." << std::endl;
			}

			std::cout << "THE GATES ARE CLOSED! THERE IS NO ESCAPE!" << std::endl;
			PlaySound(TEXT("Resources/Sounds/gate.wav"), NULL, SND_FILENAME | SND_ASYNC);
		}

		// camera
		float camX = (float)sin(cameraAngle) * cameraDistance;
		float camZ = (float)cos(cameraAngle) * cameraDistance;
		glm::vec3 currentCameraPos = glm::vec3(playerPos.x + camX, playerPos.y + cameraHeight, playerPos.z + camZ);
		glm::mat4 Proj = glm::perspective(90.0f, window.getWidth() * 1.0f / window.getHeight(), 0.1f, 10000.0f);
		glm::mat4 View = glm::lookAt(currentCameraPos, playerPos, glm::vec3(0.0f, 1.0f, 0.0f));

		// drawing
		sunShader.use();
		glm::mat4 MVP_Moon = Proj * View * glm::translate(glm::mat4(1.0), lightPos);
		glUniformMatrix4fv(loc_SunMVP, 1, GL_FALSE, &MVP_Moon[0][0]);
		moonMesh.draw(sunShader);

		shader.use();
		glUniformMatrix4fv(loc_View, 1, GL_FALSE, &View[0][0]);
		glUniformMatrix4fv(loc_Proj, 1, GL_FALSE, &Proj[0][0]);
		glm::vec3 currentLightColor = lightColor * (0.9f + (float)(rand() % 20) / 100.0f);
		glUniform3f(loc_LightColor, currentLightColor.x, currentLightColor.y, currentLightColor.z);
		glUniform3f(loc_LightPos, lightPos.x, lightPos.y, lightPos.z);
		glUniform3f(loc_ViewPos, currentCameraPos.x, currentCameraPos.y, currentCameraPos.z);
		glUniform3f(loc_FogColor, skyColor.x, skyColor.y, skyColor.z);
		glUniform1f(loc_FogDensity, fogDensity);
		glUniform1i(loc_EnableTerrain, 0);

		float playerHop = 0.0f;
		float walkOffset = 0.0f;

		if (!isDemonAlive && startGirlsAnimation && glm::distance(playerPos, girl1Pos) < 15.0f) {
			playerHop = abs(sin((float)glfwGetTime() * 10.0f)) * 3.0f;
		}
		else if (isMoving && !isJumping) {
			walkOffset = (float)sin(glfwGetTime() * 15.0f) * 0.2f;
		}

		float finalPlayerY = playerPos.y + walkOffset + playerHop;
		glm::mat4 ModelP = glm::translate(glm::mat4(1.0), glm::vec3(playerPos.x, finalPlayerY, playerPos.z));
		ModelP = glm::rotate(ModelP, glm::radians(playerRotation), glm::vec3(0, 1, 0));
		ModelP = glm::scale(ModelP, glm::vec3(1.0f));

		// sending to shader
		glUniformMatrix4fv(loc_Model, 1, GL_FALSE, &ModelP[0][0]);
		glUniformMatrix4fv(loc_MVP, 1, GL_FALSE, &glm::mat4(Proj * View * ModelP)[0][0]);

		playerMesh.draw(shader);

		if (hasHolyWater) {
			glm::mat4 ModelInHand = ModelP;

			ModelInHand = glm::translate(ModelInHand, glm::vec3(1.2f, 4.0f, 1.5f));
			ModelInHand = glm::scale(ModelInHand, glm::vec3(0.5f));

			glUniformMatrix4fv(loc_Model, 1, GL_FALSE, &ModelInHand[0][0]);
			glUniformMatrix4fv(loc_MVP, 1, GL_FALSE, &glm::mat4(Proj * View * ModelInHand)[0][0]);

			holyWaterMesh.draw(shader);
		}

		if (!gameOver) {
			// GHOSTS
			for (auto& g : ghosts) {
				g.pos.x = g.startX + sin(glfwGetTime() * g.speed) * g.range;
				float dx = playerPos.x - g.pos.x;
				float dz = playerPos.z - g.pos.z;
				float distanceXZ = sqrt(dx * dx + dz * dz);

				if (distanceXZ < 6.0f) {
					playerHealth -= 50.0f * deltaTime;

					float currentTime = (float)glfwGetTime();

					if (currentTime - lastHitTime > 1.0f) {
						PlaySound(TEXT("Resources/Sounds/auch.wav"), NULL, SND_FILENAME | SND_ASYNC);
						lastHitTime = currentTime;
					}
					std::cout << "GHOST ATTACK! Health: " << (int)playerHealth << std::endl;
				}
			}
			// FOOD
			for (auto& f : foods) {
				if (f.active && glm::distance(playerPos, f.pos) < 4.0f) {
					f.active = false;
					playerHealth = glm::min(100.0f, playerHealth + 20.0f);
					PlaySound(TEXT("Resources/Sounds/health.wav"), NULL, SND_FILENAME | SND_SYNC);
					std::cout << "Healed! Health: " << (int)playerHealth << std::endl;
				}
			}


			// draw key
			if (!hasWeapon) {
				float wY = getTerrainHeight(weaponPos.x, weaponPos.z) + groundOffset + 5.0f;
				glm::mat4 M = glm::translate(glm::mat4(1.0), glm::vec3(weaponPos.x, wY, weaponPos.z));
				M = glm::rotate(M, (float)glfwGetTime() * 1.0f, glm::vec3(0, 1, 0));
				M = glm::scale(M, glm::vec3(0.0012f));
				glUniformMatrix4fv(loc_Model, 1, GL_FALSE, &M[0][0]);
				glUniformMatrix4fv(loc_MVP, 1, GL_FALSE, &glm::mat4(Proj * View * M)[0][0]);
				weaponMesh.draw(shader);

				if (glm::distance(playerPos, weaponPos) < 15.0f) {
					if (playerClicked) {
						hasWeapon = true;
						currentTask = 3;
						std::cout << "TASK 2 COMPLETE! NEXT: Open the back gate." << std::endl;
						PlaySound(TEXT("Resources/Sounds/pickup.wav"), NULL, SND_FILENAME | SND_ASYNC);
					}
				}
			}


			//draw creature
			if (isBackGateOpen) {
				float cY = getTerrainHeight(creaturePos.x, creaturePos.z) + groundOffset;

				//  ritual not completed yet
				if (!ritualCompleted) {
					glm::mat4 M = glm::translate(glm::mat4(1.0), glm::vec3(creaturePos.x, cY, creaturePos.z));
					M = glm::rotate(M, glm::radians(0.0f), glm::vec3(0, 1, 0));
					M = glm::scale(M, glm::vec3(7.0f));

					glUniformMatrix4fv(loc_Model, 1, GL_FALSE, &M[0][0]);
					glUniformMatrix4fv(loc_MVP, 1, GL_FALSE, &glm::mat4(Proj * View * M)[0][0]);
					creatureMesh.draw(shader);
				}
				// ritual completed 
				else {
					float verticalAdjustment = 7.0f;
					float bobbing = (float)sin(glfwGetTime() * 5.0f) * 0.5f;

					glm::mat4 M = glm::translate(glm::mat4(1.0), glm::vec3(creaturePos.x, cY + verticalAdjustment + bobbing, creaturePos.z));
					M = glm::rotate(M, glm::radians(0.0f), glm::vec3(0, 1, 0));
					M = glm::scale(M, glm::vec3(7.0f));
					glUniformMatrix4fv(loc_Model, 1, GL_FALSE, &M[0][0]);
					glUniformMatrix4fv(loc_MVP, 1, GL_FALSE, &glm::mat4(Proj * View * M)[0][0]);
					characterMesh.draw(shader);
				}
				if (!ritualCompleted) {
					float distToCreature = glm::distance(playerPos, glm::vec3(creaturePos.x, cY, creaturePos.z));

					if (distToCreature < 25.0f) {
						isNearCreature = true;

						if (window.isPressed(GLFW_KEY_X) && !spellCast && !isPerformingRitual) {
							PlaySound(TEXT("Resources/Sounds/instruction1.wav"), NULL, SND_FILENAME | SND_ASYNC);

							spellCast = true;
							isPerformingRitual = true;
							currentStepIndex = 0;
							stepCooldown = 1.0f;
						}
					}
					else {
						isNearCreature = false;
					}
				}
				else {
					isNearCreature = false;
				}
			}
			if (ritualCompleted) {
				if (creaturePos.z < 150.0f) {
					creaturePos.z += 2.0f * deltaTime;
				}
			}

			//  movement ritual logic
			if (isPerformingRitual && !ritualCompleted) {
				if (stepCooldown > 0.0f) {
					stepCooldown -= deltaTime;
				}
				else {
					//  PORNIRE SUNET VRAJA 
					if (!isSpellAudioActive) {
						PlaySound(TEXT("Resources/Sounds/spell.wav"), NULL, SND_FILENAME | SND_ASYNC | SND_LOOP);
						isSpellAudioActive = true;
					}
					int requiredKey = ritualSteps[currentStepIndex].key;

					if (window.isPressed(requiredKey)) {
						currentStepIndex++;
						stepCooldown = 0.4f;

						if (currentStepIndex >= ritualSteps.size()) {
							ritualCompleted = true;
							isPerformingRitual = false;
							isSpellAudioActive = false;

							currentTask = 5;

							std::cout << "RITUAL FINISHED! MONSTER SAVED!" << std::endl;
							PlaySound(NULL, 0, 0);
							PlaySound(TEXT("Resources/Sounds/thankyou.wav"), NULL, SND_FILENAME | SND_SYNC);
						}
					}
				}
			}

			// task3: open back gate
			if (currentTask == 3 && !isBackGateOpen) {

				glm::vec3 gatePos = glm::vec3(0.0f, 0.0f, -100.0f);

				if (glm::distance(playerPos, gatePos) < 20.0f) {
					if (playerClicked) {
						if (ndcX < 0.6f) {
							PlaySound(TEXT("Resources/Sounds/key.wav"), NULL, SND_FILENAME | SND_ASYNC);
							gateClicks++;
							std::cout << "Gate hit: " << gateClicks << "/3" << std::endl;

							if (gateClicks >= 3) {
								Sleep(500);
								PlaySound(TEXT("Resources/Sounds/gate.wav"), NULL, SND_FILENAME | SND_ASYNC);
								isBackGateOpen = true;

								currentTask = 4;

								std::cout << "GATE OPEN! VICTORY!" << std::endl;
							}
						}
					}
				}
			}

			if (playerHealth <= 0) {
				gameOver = true;
				std::cout << "GAME OVER!" << std::endl;
			}
		}

		// draw terraain
		glUniform1i(loc_EnableTerrain, 1);
		glUniform1f(loc_TerrFreq, TERRAIN_FREQ);
		glUniform1f(loc_TerrAmp, TERRAIN_AMP);
		glUniform1f(loc_TerrOffset, TERRAIN_OFFSET);
		glUniform1i(loc_EnableTerrain, 1);
		glUniform1f(loc_TerrFreq, TERRAIN_FREQ);
		glUniform1f(loc_TerrAmp, TERRAIN_AMP);
		glUniform1f(loc_TerrOffset, TERRAIN_OFFSET);

		for (int i = -15; i < 15; i++) {
			for (int j = -40; j < 20; j++) {
				float tileX = i * 10.0f;
				float tileZ = j * 10.0f;

				if (tileZ <= VOID_START_Z && tileZ >= VOID_END_Z) {
					continue;
				}

				glm::mat4 M = glm::translate(glm::mat4(1.0), glm::vec3(tileX, 0.0f, tileZ));
				glUniformMatrix4fv(loc_Model, 1, GL_FALSE, &M[0][0]);
				glUniformMatrix4fv(loc_MVP, 1, GL_FALSE, &glm::mat4(Proj * View * M)[0][0]);
				grassTile.draw(shader);
			}
		}

		glUniform1i(loc_EnableTerrain, 0);
		glUniform3f(loc_LightColor, 0.0f, 0.4f, 0.8f);

		glActiveTexture(GL_TEXTURE0);
		glBindTexture(GL_TEXTURE_2D, texWater);

		float waterOsc = (float)sin(glfwGetTime() * 1.5f) * 0.15f;

		glm::mat4 M_water = glm::translate(glm::mat4(1.0),
			glm::vec3(0.0f, 0.2f + waterOsc, (VOID_START_Z + VOID_END_Z) / 2.0f));

		float waterLength = abs(VOID_START_Z - VOID_END_Z);
		M_water = glm::scale(M_water, glm::vec3(400.0f, 0.1f, waterLength));

		glUniformMatrix4fv(loc_Model, 1, GL_FALSE, &M_water[0][0]);
		glUniformMatrix4fv(loc_MVP, 1, GL_FALSE, &glm::mat4(Proj * View * M_water)[0][0]);

		cubeMesh.draw(shader);

		glUniform3f(loc_LightColor, lightColor.x, lightColor.y, lightColor.z);

		for (const auto& pPos : platforms) {
			glm::mat4 M_plat = glm::translate(glm::mat4(1.0), pPos);
			M_plat = glm::scale(M_plat, glm::vec3(PLATFORM_SIZE));
			glUniformMatrix4fv(loc_Model, 1, GL_FALSE, &M_plat[0][0]);
			glUniformMatrix4fv(loc_MVP, 1, GL_FALSE, &glm::mat4(Proj * View * M_plat)[0][0]);
			cubeMesh.draw(shader);
		}
		// void crossing task
		if (currentTask == 5) {
			if (playerPos.z < -310.0f) {
				currentTask = 6;

				std::cout << "TASK 5 COMPLETE! YOU CROSSED THE VOID!" << std::endl;

			}
		}

		// holly water drawing
		if (!hasHolyWater) {
			glUniform1i(loc_EnableTerrain, 0);

			float hwY = getTerrainHeight(holyWaterPos.x, holyWaterPos.z) + groundOffset;

			glm::mat4 ModelHW = glm::translate(glm::mat4(1.0), glm::vec3(holyWaterPos.x, hwY + 2.0f, holyWaterPos.z));

			ModelHW = glm::rotate(ModelHW, (float)glfwGetTime() * 1.5f, glm::vec3(0, 1, 0));
			ModelHW = glm::scale(ModelHW, glm::vec3(0.8f));

			glUniformMatrix4fv(loc_Model, 1, GL_FALSE, &ModelHW[0][0]);
			glUniformMatrix4fv(loc_MVP, 1, GL_FALSE, &glm::mat4(Proj * View * ModelHW)[0][0]);

			holyWaterMesh.draw(shader);
		}

		//demon drawing 
		if (isDemonAlive) {
			glUniform1i(loc_EnableTerrain, 0);

			float dY = getTerrainHeight(demonPos.x, demonPos.z) + groundOffset;
			glm::mat4 ModelDemon = glm::translate(glm::mat4(1.0), glm::vec3(demonPos.x, dY, demonPos.z));
			ModelDemon = glm::rotate(ModelDemon, glm::radians(180.0f), glm::vec3(0, 1, 0));
			ModelDemon = glm::scale(ModelDemon, glm::vec3(22.0f));

			glUniformMatrix4fv(loc_Model, 1, GL_FALSE, &ModelDemon[0][0]);
			glUniformMatrix4fv(loc_MVP, 1, GL_FALSE, &glm::mat4(Proj * View * ModelDemon)[0][0]);

			glActiveTexture(GL_TEXTURE0);
			glBindTexture(GL_TEXTURE_2D, 0);
			glBindTexture(GL_TEXTURE_2D, texDemon);

			demonMesh.draw(shader);
		}
		if (showSplashes && isDemonAlive) {
			glEnable(GL_BLEND);
			glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);
			glUniform1i(loc_EnableTerrain, 0);

			float timePassed = splashDuration - splashTimer;

			for (int i = 0; i < 25; i++) {
				float angle = i * (360.0f / 25.0f);
				float variation = sin(i * 91.34f) * 0.5f;
				float dirX = sin(glm::radians(angle)) + variation;
				float dirZ = cos(glm::radians(angle)) + variation;
				float upwardForce = 12.0f * timePassed;
				float gravity = -18.0f * timePassed * timePassed;
				
				glm::vec3 offset = glm::vec3(dirX * 6.0f, upwardForce + gravity, dirZ * 6.0f);
				glm::mat4 ModelSplash = glm::translate(glm::mat4(1.0f), splashPos + offset);

				float s = 0.6f * (splashTimer / splashDuration);
				ModelSplash = glm::scale(ModelSplash, glm::vec3(s * 0.08f, s * 3.0f, s * 0.08f));
				ModelSplash = glm::rotate(ModelSplash, glm::radians(angle), glm::vec3(0, 1, 0));

				glUniformMatrix4fv(loc_Model, 1, GL_FALSE, &ModelSplash[0][0]);
				glUniformMatrix4fv(loc_MVP, 1, GL_FALSE, &glm::mat4(Proj * View * ModelSplash)[0][0]);

				glUniform3f(loc_LightColor, 0.5f, 0.8f, 1.0f);

				glActiveTexture(GL_TEXTURE0);
				glBindTexture(GL_TEXTURE_2D, texWater);
				cubeMesh.draw(shader);
			}

			glUniform3f(loc_LightColor, lightColor.x, lightColor.y, lightColor.z);
			glDisable(GL_BLEND);
		}
		glUniform1i(loc_EnableTerrain, 0);

		glm::mat4 ModelChurch = glm::translate(glm::mat4(1.0), churchPos);
		ModelChurch = glm::scale(ModelChurch, glm::vec3(20.0f));
		ModelChurch = glm::rotate(ModelChurch, glm::radians(180.0f), glm::vec3(0, 1, 0));

		glUniformMatrix4fv(loc_Model, 1, GL_FALSE, &ModelChurch[0][0]);
		glUniformMatrix4fv(loc_MVP, 1, GL_FALSE, &glm::mat4(Proj * View * ModelChurch)[0][0]);

		curchMesh.draw(shader);
		if (startGirlsAnimation) {
			float distToPlayer = glm::distance(playerPos, girl1Pos);
			bool isNearPlayer = distToPlayer < 15.0f;

			if (girlsExitProgress < 40.0f && !isNearPlayer) {
				float speed = 8.0f * deltaTime;
				girl1Pos.z += speed;
				girl2Pos.z += speed;
				girlsExitProgress += speed;
			}

			glUniform1i(loc_EnableTerrain, 0);
			float sizeFixa = 1.0f;

			// hoping
			float hop = 0.0f;
			if (isNearPlayer) {
				hop = abs(sin((float)glfwGetTime() * 10.0f)) * 3.0f;
			}

			// girl 1
			float y1 = getTerrainHeight(girl1Pos.x, girl1Pos.z) + groundOffset + hop;
			glm::mat4 M1 = glm::translate(glm::mat4(1.0), glm::vec3(girl1Pos.x, y1, girl1Pos.z));
			M1 = glm::rotate(M1, glm::radians(180.0f), glm::vec3(0, 1, 0));
			M1 = glm::scale(M1, glm::vec3(sizeFixa));

			glUniformMatrix4fv(loc_Model, 1, GL_FALSE, &M1[0][0]);
			glUniformMatrix4fv(loc_MVP, 1, GL_FALSE, &glm::mat4(Proj * View * M1)[0][0]);
			girl1Mesh.draw(shader);

			// girl 2
			float y2 = getTerrainHeight(girl2Pos.x, girl2Pos.z) + groundOffset + hop;
			glm::mat4 M2 = glm::translate(glm::mat4(1.0), glm::vec3(girl2Pos.x, y2, girl2Pos.z));
			M2 = glm::rotate(M2, glm::radians(180.0f), glm::vec3(0, 1, 0));
			M2 = glm::scale(M2, glm::vec3(sizeFixa));

			glUniformMatrix4fv(loc_Model, 1, GL_FALSE, &M2[0][0]);
			glUniformMatrix4fv(loc_MVP, 1, GL_FALSE, &glm::mat4(Proj * View * M2)[0][0]);
			girl2Mesh.draw(shader);
		}

		glUniform1i(loc_EnableTerrain, 0);
		for (auto& tree : trees) {
			glm::mat4 M = glm::translate(glm::mat4(1.0), glm::vec3(tree.pos.x, tree.pos.y + 11.0f, tree.pos.z));
			M = glm::rotate(M, glm::radians(tree.rotation), glm::vec3(0, 1, 0));
			M = glm::scale(M, glm::vec3(tree.scale));
			glUniformMatrix4fv(loc_Model, 1, GL_FALSE, &M[0][0]);
			glUniformMatrix4fv(loc_MVP, 1, GL_FALSE, &glm::mat4(Proj * View * M)[0][0]);
			treeMesh.draw(shader);
		}

		// fences
		for (int i = -COURTYARD_SIZE; i <= COURTYARD_SIZE; i++) {
			// back
			float x = i * FENCE_POS_STEP;
			float z = -COURTYARD_BACK_DEPTH * FENCE_POS_STEP;
			float y = getTerrainHeight(x, z) + fenceYOffset;
			glm::mat4 M = glm::translate(glm::mat4(1.0), glm::vec3(x, y, z));
			M = glm::scale(M, glm::vec3(fenceStretch, fenceScale, fenceScale));
			glUniformMatrix4fv(loc_Model, 1, GL_FALSE, &M[0][0]);
			glUniformMatrix4fv(loc_MVP, 1, GL_FALSE, &glm::mat4(Proj * View * M)[0][0]);

			if (i == 0) {
				if (!isBackGateOpen) specialFenceMesh.draw(shader);
			}
			else fenceMesh.draw(shader);

			// front
			z = COURTYARD_SIZE * FENCE_POS_STEP;
			y = getTerrainHeight(x, z) + fenceYOffset;
			if (i == 0 && !isGateClosed) continue;
			M = glm::translate(glm::mat4(1.0), glm::vec3(x, y, z));
			if (i == -1) M = glm::rotate(M, glm::radians(90.0f), glm::vec3(0, 1, 0));
			if (i == 1) M = glm::rotate(M, glm::radians(-90.0f), glm::vec3(0, 1, 0));
			M = glm::scale(M, glm::vec3(fenceStretch, fenceScale, fenceScale));
			glUniformMatrix4fv(loc_Model, 1, GL_FALSE, &M[0][0]);
			glUniformMatrix4fv(loc_MVP, 1, GL_FALSE, &glm::mat4(Proj * View * M)[0][0]);
			fenceMesh.draw(shader);
		}

		// laterals 
		float blockSize = 4.0f;
		float targetTopY = 25.0f;
		for (float z = -COURTYARD_BACK_DEPTH * FENCE_POS_STEP; z <= COURTYARD_SIZE * FENCE_POS_STEP; z += blockSize) {
			float wallX_Left = -COURTYARD_SIZE * FENCE_POS_STEP;
			float groundY_Left = getTerrainHeight(wallX_Left, z) + groundOffset;
			for (float y = groundY_Left + blockSize / 2.0f; y < targetTopY; y += blockSize) {
				glm::mat4 M = glm::translate(glm::mat4(1.0), glm::vec3(wallX_Left, y, z));
				M = glm::scale(M, glm::vec3(blockSize * 0.5f));
				glUniformMatrix4fv(loc_Model, 1, GL_FALSE, &M[0][0]);
				glUniformMatrix4fv(loc_MVP, 1, GL_FALSE, &glm::mat4(Proj * View * M)[0][0]);
				cubeMesh.draw(shader);
			}
			float wallX_Right = COURTYARD_SIZE * FENCE_POS_STEP;
			float groundY_Right = getTerrainHeight(wallX_Right, z) + groundOffset;
			for (float y = groundY_Right + blockSize / 2.0f; y < targetTopY; y += blockSize) {
				glm::mat4 M = glm::translate(glm::mat4(1.0), glm::vec3(wallX_Right, y, z));
				M = glm::scale(M, glm::vec3(blockSize * 0.5f));
				glUniformMatrix4fv(loc_Model, 1, GL_FALSE, &M[0][0]);
				glUniformMatrix4fv(loc_MVP, 1, GL_FALSE, &glm::mat4(Proj * View * M)[0][0]);
				cubeMesh.draw(shader);
			}
		}

		for (auto& tomb : tombstones) {
			glm::mat4 M = glm::translate(glm::mat4(1.0), tomb.pos);
			M = glm::rotate(M, glm::radians(tomb.rotation), glm::vec3(0, 1, 0));
			M = glm::scale(M, glm::vec3(3.0f));
			glUniformMatrix4fv(loc_Model, 1, GL_FALSE, &M[0][0]);
			glUniformMatrix4fv(loc_MVP, 1, GL_FALSE, &glm::mat4(Proj * View * M)[0][0]);
			tombstoneMesh.draw(shader);
		}

		for (auto& g : ghosts) {
			float currentY = getTerrainHeight(g.pos.x, g.pos.z) + groundOffset + 5.0f;
			glm::mat4 M = glm::translate(glm::mat4(1.0), glm::vec3(g.pos.x, currentY, g.pos.z));
			M = glm::scale(M, glm::vec3(4.0f));
			glUniformMatrix4fv(loc_Model, 1, GL_FALSE, &M[0][0]);
			glUniformMatrix4fv(loc_MVP, 1, GL_FALSE, &glm::mat4(Proj * View * M)[0][0]);
			ghostMesh.draw(shader);
		}

		for (auto& f : foods) {
			if (f.active) {
				glm::mat4 M = glm::translate(glm::mat4(1.0), f.pos);
				M = glm::scale(M, glm::vec3(20.0f));
				glUniformMatrix4fv(loc_Model, 1, GL_FALSE, &M[0][0]);
				glUniformMatrix4fv(loc_MVP, 1, GL_FALSE, &glm::mat4(Proj * View * M)[0][0]);
				foodMesh.draw(shader);
			}
		}

		drawTaskUI(showTaskDescription, currentTask);
		drawHealthBar3D(playerPos, playerHealth, View, Proj);
		if (playerHealth < 50) glUniform3f(loc_LightColor, lightColor.x * 0.5f, 0.0f, 0.0f);

		if (isNearCreature && !spellCast && !isPerformingRitual && !ritualCompleted) {
			drawInteractionPrompt(); 
		}
		else if (isPerformingRitual) {
			drawRitualUI();
		}
		else if (ritualCompleted && isNearCreature) {
			glDisable(GL_DEPTH_TEST);
			glUseProgram(0);
			glColor3f(0.0f, 1.0f, 0.0f);

			glEnable(GL_DEPTH_TEST);
		}
		// ui and game over
		drawTaskUI(showTaskDescription, currentTask);
		drawHealthBar3D(playerPos, playerHealth, View, Proj);

		if (playerHealth < 50) glUniform3f(loc_LightColor, lightColor.x * 0.5f, 0.0f, 0.0f);

		if (!isWaitingForRespawn) {
			if (isNearCreature && !spellCast && !isPerformingRitual && !ritualCompleted) {
				drawInteractionPrompt();
			}
			else if (isPerformingRitual) {
				drawRitualUI();
			}
		}

		// game over screen
		if (isWaitingForRespawn) {
			glDisable(GL_DEPTH_TEST);
			glUseProgram(0);
			glColor4f(0.0f, 0.0f, 0.0f, 0.75f);
			glBegin(GL_QUADS);
			glVertex2f(-1.0f, 1.0f);  glVertex2f(1.0f, 1.0f);
			glVertex2f(1.0f, -1.0f); glVertex2f(-1.0f, -1.0f);
			glEnd();


			glColor3f(1.0f, 0.0f, 0.0f);
			drawLineText("GAME OVER", -0.25f, 0.2f, 0.1f);

			glColor3f(1.0f, 1.0f, 1.0f);
			drawLineText("YOU FELL INTO THE VOID", -0.55f, 0.0f, 0.05f);
			drawLineText("PRESS P TO REVIVE", -0.4f, -0.2f, 0.05f);

			glEnable(GL_DEPTH_TEST);
		}

		// p key to respawn
		if (window.isPressed(GLFW_KEY_P) && isWaitingForRespawn) {
			playerPos = respawnPos;
			playerHealth = 100.0f;
			playerVelocityY = 0.0f;
			isWaitingForRespawn = false;
			gameOver = false;
		}

		window.update();
	}
}

float getTerrainHeight(float x, float z) {
	if (z < VOID_START_Z && z > VOID_END_Z) {
		return VOID_DEPTH;
	}
	if (abs(x) < 5.0f && abs(z) < 5.0f) {
		return TERRAIN_OFFSET;
	}

	return (float)(sin(x * TERRAIN_FREQ) * cos(z * TERRAIN_FREQ) * TERRAIN_AMP + TERRAIN_OFFSET);
}
void processKeyboardInput() {
	if (isWaitingForRespawn) {
		return;
	}

	glm::vec3 oldPos = playerPos;

	float s = playerSpeed * deltaTime;
	float rs = 2.0f * deltaTime;

	isMoving = false;

	// input movement
	if (window.isPressed(GLFW_KEY_W)) { playerPos.z -= s; playerRotation = 180.0f; isMoving = true; }
	if (window.isPressed(GLFW_KEY_S)) { playerPos.z += s; playerRotation = 0.0f; isMoving = true; }
	if (window.isPressed(GLFW_KEY_A)) { playerPos.x -= s; playerRotation = -90.0f; isMoving = true; }
	if (window.isPressed(GLFW_KEY_D)) { playerPos.x += s; playerRotation = 90.0f; isMoving = true; }

	// jumping logic
	if (window.isPressed(GLFW_KEY_SPACE) && !isJumping) {
		playerVelocityY = jumpForce;
		isJumping = true;
		isWalkingSoundPlaying = false;

		if (!isPerformingRitual) {
			PlaySound(TEXT("Resources/Sounds/jump.wav"), NULL, SND_FILENAME | SND_ASYNC);
		}
	}

	// camera control
	if (window.isPressed(GLFW_KEY_R)) { cameraAngle -= rs; }
	if (window.isPressed(GLFW_KEY_F)) { cameraAngle += rs; }

	//walking sound logic
	if (isMoving && !isJumping && !isWalkingSoundPlaying && !isPerformingRitual) {
		PlaySound(TEXT("Resources/Sounds/walk.wav"), NULL, SND_FILENAME | SND_ASYNC | SND_LOOP);
		isWalkingSoundPlaying = true;
	}
	else if ((!isMoving || isJumping || isPerformingRitual) && isWalkingSoundPlaying) {
		if (!isJumping) {
			PlaySound(NULL, 0, 0);
		}
		isWalkingSoundPlaying = false;
	}

	// limits of courtyard
	float limitX = (COURTYARD_SIZE * FENCE_POS_STEP) - 2.0f;
	float limitZ_Back = -(COURTYARD_BACK_DEPTH * FENCE_POS_STEP) + 2.0f;
	float limitZ_Front = (COURTYARD_SIZE * FENCE_POS_STEP) - 2.0f;

	bool wasInside = oldPos.z >= limitZ_Back;

	if (wasInside) {
		if (playerPos.x > limitX) playerPos.x = limitX;
		if (playerPos.x < -limitX) playerPos.x = -limitX;

		if (playerPos.z < limitZ_Back) {
			bool isAtGateGap = abs(playerPos.x) < 6.0f;
			if (isBackGateOpen && isAtGateGap) {
			}
			else {
				playerPos.z = limitZ_Back;
			}
		}
	}
	else {
		if (playerPos.z > limitZ_Back) {
			bool isAtGateGap = abs(playerPos.x) < 6.0f;
			if (isBackGateOpen && isAtGateGap) {
			}
			else {
				playerPos.z = limitZ_Back - 0.1f;
			}
		}
	}

	// front gate logic
	bool isInsideGap = abs(playerPos.x) < 5.0f;
	if (isGateClosed) {
		if (playerPos.z > limitZ_Front) playerPos.z = limitZ_Front;
	}
	else {
		if (!isInsideGap) {
			if (playerPos.z > limitZ_Front && playerPos.z < limitZ_Front + 4.0f) {
				if (oldPos.z > limitZ_Front + 1.0f) playerPos.z = limitZ_Front + 4.0f;
				else playerPos.z = limitZ_Front;
			}
		}
	}

	// collision with tombstones
	float playerRadius = 1.5f;
	float tombRadius = 2.5f;
	float minDistance = playerRadius + tombRadius;

	for (const auto& tomb : tombstones) {
		float dx = playerPos.x - tomb.pos.x;
		float dz = playerPos.z - tomb.pos.z;
		float distance = (float)sqrt(dx * dx + dz * dz);

		if (distance < minDistance) {
			float pushX = dx / distance;
			float pushZ = dz / distance;
			playerPos.x = tomb.pos.x + pushX * minDistance;
			playerPos.z = tomb.pos.z + pushZ * minDistance;
		}
	}
}