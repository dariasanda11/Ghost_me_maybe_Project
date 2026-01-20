#include <iostream>
#include <vector>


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

//courtyard
const int COURTYARD_SIZE = 6;
const int COURTYARD_BACK_DEPTH = 10;
const float FENCE_POS_STEP = 10.0f;

//fence
float fenceScale = 15.0f;
float fenceStretch = 7.5f;
float fenceYOffset = 12.0f;
float groundOffset = 12.0f;

//atmosphere
glm::vec3 skyColor = glm::vec3(0.15f, 0.15f, 0.25f);
glm::vec3 lightColor = glm::vec3(0.7f, 0.7f, 0.9f);
glm::vec3 lightPos = glm::vec3(50.0f, 100.0f, -100.0f);
float fogDensity = 0.015f;

//player
glm::vec3 playerPos = glm::vec3(0.0f, 15.0f, 150.0f);
float playerSpeed = 15.0f;
float playerRotation = 0.0f;
bool isMoving = false;

//physics
float playerVelocityY = 0.0f;
float gravity = 35.0f;
float jumpForce = 15.0f;
bool isJumping = false;

//camera
float cameraAngle = 0.0f;
float cameraDistance = 25.0f;
float cameraHeight = 15.0f;

//tombstones
struct StaticObject {
    glm::vec3 pos;
    float rotation;
    float scale;
};
std::vector<StaticObject> tombstones;

Mesh tombstoneMesh;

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

float deltaTime = 0.0f;
float lastFrame = 0.0f;

bool showTaskDescription = false;
bool mouseWasPressed = false;

Window window("Game Engine - Graveyard Final", 800, 800);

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

    // background
    glColor3f(0.1f, 0.1f, 0.1f);
    glBegin(GL_QUADS);
    glVertex2f(screenX - fullWidth / 2, screenY);
    glVertex2f(screenX + fullWidth / 2, screenY);
    glVertex2f(screenX + fullWidth / 2, screenY + height);
    glVertex2f(screenX - fullWidth / 2, screenY + height);
    glEnd();

    // health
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
    for (char c : text) {
        float cx = x + offset;
        glBegin(GL_LINES);

        if (c == 'T') { glVertex2f(cx, y + scale); glVertex2f(cx + scale, y + scale); glVertex2f(cx + scale / 2, y + scale); glVertex2f(cx + scale / 2, y); }
        else if (c == 'A') { glVertex2f(cx, y); glVertex2f(cx + scale / 2, y + scale); glVertex2f(cx + scale / 2, y + scale); glVertex2f(cx + scale, y); glVertex2f(cx + scale / 4, y + scale / 2); glVertex2f(cx + 3 * scale / 4, y + scale / 2); }
        else if (c == 'S') { glVertex2f(cx + scale, y + scale); glVertex2f(cx, y + scale); glVertex2f(cx, y + scale); glVertex2f(cx, y + scale / 2); glVertex2f(cx, y + scale / 2); glVertex2f(cx + scale, y + scale / 2); glVertex2f(cx + scale, y + scale / 2); glVertex2f(cx + scale, y); glVertex2f(cx + scale, y); glVertex2f(cx, y); }
        else if (c == 'K') { glVertex2f(cx, y); glVertex2f(cx, y + scale); glVertex2f(cx, y + scale / 2); glVertex2f(cx + scale, y + scale); glVertex2f(cx, y + scale / 2); glVertex2f(cx + scale, y); }
        else if (c == '1') { glVertex2f(cx + scale / 2, y); glVertex2f(cx + scale / 2, y + scale); glVertex2f(cx + scale / 4, y + 0.8f * scale); glVertex2f(cx + scale / 2, y + scale); }
        else if (c == 'E') { glVertex2f(cx, y); glVertex2f(cx, y + scale); glVertex2f(cx, y + scale); glVertex2f(cx + scale, y + scale); glVertex2f(cx, y + scale / 2); glVertex2f(cx + 0.7f * scale, y + scale / 2); glVertex2f(cx, y); glVertex2f(cx + scale, y); }
        else if (c == 'R') { glVertex2f(cx, y); glVertex2f(cx, y + scale); glVertex2f(cx, y + scale); glVertex2f(cx + scale, y + scale); glVertex2f(cx + scale, y + scale); glVertex2f(cx + scale, y + scale / 2); glVertex2f(cx + scale, y + scale / 2); glVertex2f(cx, y + scale / 2); glVertex2f(cx + scale / 2, y + scale / 2); glVertex2f(cx + scale, y); }
        else if (c == 'U') { glVertex2f(cx, y + scale); glVertex2f(cx, y); glVertex2f(cx, y); glVertex2f(cx + scale, y); glVertex2f(cx + scale, y); glVertex2f(cx + scale, y + scale); }
        else if (c == 'P') { glVertex2f(cx, y); glVertex2f(cx, y + scale); glVertex2f(cx, y + scale); glVertex2f(cx + scale, y + scale); glVertex2f(cx + scale, y + scale); glVertex2f(cx + scale, y + scale / 2); glVertex2f(cx + scale, y + scale / 2); glVertex2f(cx, y + scale / 2); }
        else if (c == 'H') { glVertex2f(cx, y); glVertex2f(cx, y + scale); glVertex2f(cx + scale, y); glVertex2f(cx + scale, y + scale); glVertex2f(cx, y + scale / 2); glVertex2f(cx + scale, y + scale / 2); }
        else if (c == 'G') { glVertex2f(cx + scale, y + scale); glVertex2f(cx, y + scale); glVertex2f(cx, y + scale); glVertex2f(cx, y); glVertex2f(cx, y); glVertex2f(cx + scale, y); glVertex2f(cx + scale, y); glVertex2f(cx + scale, y + scale / 2); glVertex2f(cx + scale, y + scale / 2); glVertex2f(cx + scale / 2, y + scale / 2); }
        else if (c == 'O') { glVertex2f(cx, y); glVertex2f(cx, y + scale); glVertex2f(cx, y + scale); glVertex2f(cx + scale, y + scale); glVertex2f(cx + scale, y + scale); glVertex2f(cx + scale, y); glVertex2f(cx + scale, y); glVertex2f(cx, y); }
        else if (c == 'W') { glVertex2f(cx, y + scale); glVertex2f(cx + 0.2f * scale, y); glVertex2f(cx + 0.2f * scale, y); glVertex2f(cx + 0.5f * scale, y + 0.4f * scale); glVertex2f(cx + 0.5f * scale, y + 0.4f * scale); glVertex2f(cx + 0.8f * scale, y); glVertex2f(cx + 0.8f * scale, y); glVertex2f(cx + scale, y + scale); }
        else if (c == 'F') { glVertex2f(cx, y); glVertex2f(cx, y + scale); glVertex2f(cx, y + scale); glVertex2f(cx + scale, y + scale); glVertex2f(cx, y + scale / 2); glVertex2f(cx + scale / 2, y + scale / 2); }
        else if (c == 'I') { glVertex2f(cx + scale / 2, y); glVertex2f(cx + scale / 2, y + scale); glVertex2f(cx, y + scale); glVertex2f(cx + scale, y + scale); glVertex2f(cx, y); glVertex2f(cx + scale, y); }
        else if (c == 'N') { glVertex2f(cx, y); glVertex2f(cx, y + scale); glVertex2f(cx, y + scale); glVertex2f(cx + scale, y); glVertex2f(cx + scale, y); glVertex2f(cx + scale, y + scale); }
        else if (c == 'D') { glVertex2f(cx, y); glVertex2f(cx, y + scale); glVertex2f(cx, y + scale); glVertex2f(cx + 0.8f * scale, y + 0.8f * scale); glVertex2f(cx + 0.8f * scale, y + 0.8f * scale); glVertex2f(cx + 0.8f * scale, y + 0.2f * scale); glVertex2f(cx + 0.8f * scale, y + 0.2f * scale); glVertex2f(cx + 0.8f * scale, y + 0.2f * scale); glVertex2f(cx, y); }

        glEnd();
        offset += scale * 1.3f;
        if (c == ' ') offset += scale * 0.6f;
    }
}

void drawTaskUI(bool showMessage) {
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

    // task descripton box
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

        drawLineText("TASK 1", -0.15f, 0.45f, 0.06f);
        drawLineText("PASS THE GHOSTS", -0.45f, 0.32f, 0.045f);
        drawLineText("AND FIND THE CROSS", -0.55f, 0.20f, 0.045f);
    }

    glEnable(GL_DEPTH_TEST);
}
int main()
{
    std::cout << "--- START ---" << std::endl;
    glClearColor(skyColor.x, skyColor.y, skyColor.z, 1.0f);

    Shader shader("Shaders/vertex_shader.glsl", "Shaders/fragment_shader.glsl");
    Shader sunShader("Shaders/sun_vertex_shader.glsl", "Shaders/sun_fragment_shader.glsl");

    glEnable(GL_DEPTH_TEST);
    glEnable(GL_BLEND);
    glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);

    //resources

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

    MeshLoaderObj loader;
    Mesh playerMesh = loader.loadObj("Resources/Models/girl.obj", tGirl);
    Mesh moonMesh = loader.loadObj("Resources/Models/sphere.obj");
    Mesh grassTile = loader.loadObj("Resources/Models/grass.obj", tGrass);
    Mesh fenceMesh = loader.loadObj("Resources/Models/fence.obj", tFence);
    Mesh tombstoneMesh = loader.loadObj("Resources/Models/tombstone.obj", tRock);
    Mesh ghostMesh = loader.loadObj("Resources/Models/ghost.obj", tGhost);
    Mesh foodMesh = loader.loadObj("Resources/Models/health.obj", tHealth);
    Mesh weaponMesh = loader.loadObj("Resources/Models/cross.obj", tCross);
    Mesh treeMesh = loader.loadObj("Resources/Models/tree.obj", tTree);

    //random positions
    tombstones.clear();
    for (int i = 0; i < 12; i++) {

        float rx = (float)(rand() % 120) - 60.0f;
        float rz = (float)(rand() % 120) - 60.0f;
        if (abs(rx) < 10.0f && abs(rz) < 10.0f) {
            i--;
            continue;
        }
        float ry = getTerrainHeight(rx, rz);

        tombstones.push_back({ glm::vec3(rx, ry, rz), (float)(rand() % 360), 0.15f });
    }
    // trees alley
    std::vector<StaticObject> trees;

    // left trees
    trees.push_back({ glm::vec3(-25, 0, 80), 0.0f, 0.25f });
    trees.push_back({ glm::vec3(-25, 0, 110), 45.0f, 0.25f });
    trees.push_back({ glm::vec3(-25, 0, 125), 0.0f, 0.25f });
    trees.push_back({ glm::vec3(-25, 0, 144), 45.0f, 0.25f });

    // right trees
    trees.push_back({ glm::vec3(25, 0, 70), 180.0f, 0.25f });
    trees.push_back({ glm::vec3(25, 0, 95), 200.0f, 0.25f });
    trees.push_back({ glm::vec3(25, 0, 110), 180.0f, 0.25f });
    trees.push_back({ glm::vec3(25, 0, 125), 200.0f, 0.25f });
    trees.push_back({ glm::vec3(25, 0, 148), 200.0f, 0.25f });

    for (auto& t : trees) {
        t.pos.y = getTerrainHeight(t.pos.x, t.pos.z);
    }
    //ghosts
    ghosts.push_back({ glm::vec3(-30, 0, 35), -30.0f, 1.5f, 40.0f });
    ghosts.push_back({ glm::vec3(0, 0, 0),     0.0f,  2.0f, 50.0f });
    ghosts.push_back({ glm::vec3(30, 0, -35),  30.0f, 1.8f, 40.0f });

    //food
    for (int i = 0; i < 6; i++) {
        float rx = (float)(rand() % 100 - 50);
        float rz = (float)(rand() % 100 - 50);
        float ry = getTerrainHeight(rx, rz) + groundOffset;
        foods.push_back({ glm::vec3(rx, ry, rz), true });
    }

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

    while (!window.isPressed(GLFW_KEY_ESCAPE) && glfwWindowShouldClose(window.getWindow()) == 0)
    {
        window.clear();
        float currentFrame = (float)glfwGetTime();
        deltaTime = currentFrame - lastFrame;
        lastFrame = currentFrame;

        if (deltaTime > 0.1f) deltaTime = 0.1f;

        processKeyboardInput();
        double mouseX, mouseY;
        glfwGetCursorPos(window.getWindow(), &mouseX, &mouseY);

        float ndcX = (float)(mouseX / window.getWidth() * 2.0f - 1.0f);
        float ndcY = (float)(1.0f - mouseY / window.getHeight() * 2.0f); // Y is
        int mouseState = glfwGetMouseButton(window.getWindow(), GLFW_MOUSE_BUTTON_LEFT);

        if (mouseState == GLFW_PRESS && !mouseWasPressed) {
    
            if (ndcX > 0.6f && ndcX < 0.95f && ndcY > 0.85f && ndcY < 0.95f) {
                showTaskDescription = !showTaskDescription; // Toggle

                if (showTaskDescription) {
                    std::cout << "TASK 1: Pass the ghosts and find the weapon!" << std::endl;
                }
            }
            mouseWasPressed = true;
        }
        else if (mouseState == GLFW_RELEASE) {
            mouseWasPressed = false;
        }

        //physics
        playerVelocityY -= gravity * deltaTime;
        playerPos.y += playerVelocityY * deltaTime;
        float h = getTerrainHeight(playerPos.x, playerPos.z);
        float correctY = h + groundOffset;
        if (playerPos.y < correctY) { playerPos.y = correctY; playerVelocityY = 0.0f; isJumping = false; }

        //camera
        float camX = (float)sin(cameraAngle) * cameraDistance;
        float camZ = (float)cos(cameraAngle) * cameraDistance;
        glm::vec3 currentCameraPos = glm::vec3(playerPos.x + camX, playerPos.y + cameraHeight, playerPos.z + camZ);

        glm::mat4 Proj = glm::perspective(90.0f, window.getWidth() * 1.0f / window.getHeight(), 0.1f, 10000.0f);
        glm::mat4 View = glm::lookAt(currentCameraPos, playerPos, glm::vec3(0.0f, 1.0f, 0.0f));

        //moon
        sunShader.use();
        glm::mat4 MVP_Moon = Proj * View * glm::translate(glm::mat4(1.0), lightPos);
        glUniformMatrix4fv(loc_SunMVP, 1, GL_FALSE, &MVP_Moon[0][0]);
        moonMesh.draw(sunShader);

        //scene
        shader.use();
        glUniformMatrix4fv(loc_View, 1, GL_FALSE, &View[0][0]);
        glUniformMatrix4fv(loc_Proj, 1, GL_FALSE, &Proj[0][0]);
        float flicker = 0.9f + (float)(rand() % 20) / 100.0f;
        glm::vec3 currentLightColor = lightColor * flicker;

        glUniform3f(loc_LightColor, currentLightColor.x, currentLightColor.y, currentLightColor.z);
        glUniform3f(loc_LightColor, lightColor.x, lightColor.y, lightColor.z);
        glUniform3f(loc_LightPos, lightPos.x, lightPos.y, lightPos.z);
        glUniform3f(loc_ViewPos, currentCameraPos.x, currentCameraPos.y, currentCameraPos.z);
        glUniform3f(loc_FogColor, skyColor.x, skyColor.y, skyColor.z);
        glUniform1f(loc_FogDensity, fogDensity);

        //player
        glUniform1i(loc_EnableTerrain, 0);
        float walkOffset = 0.0f;
        if (isMoving && !isJumping) walkOffset = (float)sin(glfwGetTime() * 15.0f) * 0.2f;
        glm::mat4 ModelP = glm::translate(glm::mat4(1.0), glm::vec3(playerPos.x, playerPos.y + walkOffset, playerPos.z));
        ModelP = glm::rotate(ModelP, glm::radians(playerRotation), glm::vec3(0, 1, 0));
        ModelP = glm::scale(ModelP, glm::vec3(1.0f));
        glUniformMatrix4fv(loc_Model, 1, GL_FALSE, &ModelP[0][0]);
        glUniformMatrix4fv(loc_MVP, 1, GL_FALSE, &glm::mat4(Proj * View * ModelP)[0][0]);
        playerMesh.draw(shader);

        if (!gameOver) {
            for (auto& g : ghosts) {
                g.pos.x = g.startX + sin(glfwGetTime() * g.speed) * g.range;

                float dx = playerPos.x - g.pos.x;
                float dz = playerPos.z - g.pos.z;
                float distanceXZ = sqrt(dx * dx + dz * dz);

                if (distanceXZ < 6.0f) {
                    playerHealth -= 50.0f * deltaTime;

                    std::cout << "GHOST ATTACK! Health: " << (int)playerHealth << std::endl;
                }
            }

            //collision with food
            for (auto& f : foods) {
                if (f.active) {
                    float dist = glm::distance(playerPos, f.pos);
                    if (dist < 4.0f) {
                        f.active = false;
                        playerHealth = glm::min(100.0f, playerHealth + 20.0f);
                        std::cout << "Healed! Health: " << (int)playerHealth << std::endl;
                    }
                }
            }

            // collision with weapon
            float distToWeapon = glm::distance(playerPos, weaponPos);

            
            if (distToWeapon < 15.0f && !hasWeapon) {

                int mouseState = glfwGetMouseButton(window.getWindow(), GLFW_MOUSE_BUTTON_LEFT);

                if (mouseState == GLFW_PRESS) {
                    hasWeapon = true;
                    std::cout << "YOU GOT THE WEAPON! MISSION ACCOMPLISHED!" << std::endl;

                    PlaySound(TEXT("Resources/Sounds/pickup.wav"), NULL, SND_FILENAME | SND_ASYNC);
                }
            }
            //check death
            if (playerHealth <= 0) {
                gameOver = true;
                std::cout << "GAME OVER! The ghosts caught you." << std::endl;
            }
        }

        //grass
        glUniform1i(loc_EnableTerrain, 1);
        glUniform1f(loc_TerrFreq, TERRAIN_FREQ);
        glUniform1f(loc_TerrAmp, TERRAIN_AMP);
        glUniform1f(loc_TerrOffset, TERRAIN_OFFSET);
        int mapSize = 15;
        float tileSize = 10.0f;
        for (int i = -mapSize; i < mapSize; i++) {
            for (int j = -mapSize; j < mapSize; j++) {
                glm::mat4 ModelG = glm::translate(glm::mat4(1.0), glm::vec3(i * tileSize, 0.0f, j * tileSize));
                glUniformMatrix4fv(loc_Model, 1, GL_FALSE, &ModelG[0][0]);
                glUniformMatrix4fv(loc_MVP, 1, GL_FALSE, &glm::mat4(Proj * View * ModelG)[0][0]);
                grassTile.draw(shader);
            }
        }
        //draw trees
        glUniform1i(loc_EnableTerrain, 0);
        for (auto& tree : trees) {
            glm::mat4 M = glm::translate(glm::mat4(1.0), glm::vec3(tree.pos.x, tree.pos.y + 11.0f , tree.pos.z));

            M = glm::rotate(M, glm::radians(tree.rotation), glm::vec3(0, 1, 0));
            M = glm::scale(M, glm::vec3(tree.scale));

            glUniformMatrix4fv(loc_Model, 1, GL_FALSE, &M[0][0]);
            glUniformMatrix4fv(loc_MVP, 1, GL_FALSE, &glm::mat4(Proj * View * M)[0][0]);
            treeMesh.draw(shader);
        }

        //draw fences
        glUniform1i(loc_EnableTerrain, 0);

        //back fence
        for (int i = -COURTYARD_SIZE; i <= COURTYARD_SIZE; i++) {
            float x = i * FENCE_POS_STEP;

            float z = -COURTYARD_BACK_DEPTH * FENCE_POS_STEP;

            float y = getTerrainHeight(x, z) + fenceYOffset;

            glm::mat4 M = glm::translate(glm::mat4(1.0), glm::vec3(x, y, z));
            M = glm::scale(M, glm::vec3(fenceStretch, fenceScale, fenceScale));

            glUniformMatrix4fv(loc_Model, 1, GL_FALSE, &M[0][0]);
            glUniformMatrix4fv(loc_MVP, 1, GL_FALSE, &glm::mat4(Proj * View * M)[0][0]);
            fenceMesh.draw(shader);
        }

        //front face
        for (int i = -COURTYARD_SIZE; i <= COURTYARD_SIZE; i++) {
            float x = i * FENCE_POS_STEP; float z = COURTYARD_SIZE * FENCE_POS_STEP;
            float y = getTerrainHeight(x, z) + fenceYOffset;
            if (i == 0) continue;

            glm::mat4 M = glm::translate(glm::mat4(1.0), glm::vec3(x, y, z));

            if (i == -1) M = glm::rotate(M, glm::radians(90.0f), glm::vec3(0, 1, 0));
            if (i == 1) M = glm::rotate(M, glm::radians(-90.0f), glm::vec3(0, 1, 0));

            M = glm::scale(M, glm::vec3(fenceStretch, fenceScale, fenceScale));

            glUniformMatrix4fv(loc_Model, 1, GL_FALSE, &M[0][0]);
            glUniformMatrix4fv(loc_MVP, 1, GL_FALSE, &glm::mat4(Proj * View * M)[0][0]);
            fenceMesh.draw(shader);
        }

        //left fence
        for (int i = -COURTYARD_BACK_DEPTH; i <= COURTYARD_SIZE; i++) {
            float x = -COURTYARD_SIZE * FENCE_POS_STEP;
            float z = i * FENCE_POS_STEP;
            float y = getTerrainHeight(x, z) + fenceYOffset;

            glm::mat4 M = glm::translate(glm::mat4(1.0), glm::vec3(x, y, z));
            M = glm::rotate(M, glm::radians(90.0f), glm::vec3(0, 1, 0));
            M = glm::scale(M, glm::vec3(fenceStretch, fenceScale, fenceScale));

            glUniformMatrix4fv(loc_Model, 1, GL_FALSE, &M[0][0]);
            glUniformMatrix4fv(loc_MVP, 1, GL_FALSE, &glm::mat4(Proj * View * M)[0][0]);
            fenceMesh.draw(shader);
        }

        //right fence
        for (int i = -COURTYARD_BACK_DEPTH; i <= COURTYARD_SIZE; i++) {
            float x = COURTYARD_SIZE * FENCE_POS_STEP;
            float z = i * FENCE_POS_STEP;
            float y = getTerrainHeight(x, z) + fenceYOffset;

            glm::mat4 M = glm::translate(glm::mat4(1.0), glm::vec3(x, y, z));
            M = glm::rotate(M, glm::radians(90.0f), glm::vec3(0, 1, 0));
            M = glm::scale(M, glm::vec3(fenceStretch, fenceScale, fenceScale));

            glUniformMatrix4fv(loc_Model, 1, GL_FALSE, &M[0][0]);
            glUniformMatrix4fv(loc_MVP, 1, GL_FALSE, &glm::mat4(Proj * View * M)[0][0]);
            fenceMesh.draw(shader);
        }
        //draw tombstones
        glUniform1i(loc_EnableTerrain, 0);
        for (auto& tomb : tombstones) {
            glm::mat4 M = glm::translate(glm::mat4(1.0), tomb.pos);
            M = glm::rotate(M, glm::radians(tomb.rotation), glm::vec3(0, 1, 0));
            M = glm::scale(M, glm::vec3(3.0f));
            glUniformMatrix4fv(loc_Model, 1, GL_FALSE, &M[0][0]);
            glUniformMatrix4fv(loc_MVP, 1, GL_FALSE, &glm::mat4(Proj * View * M)[0][0]);
            tombstoneMesh.draw(shader);
        }

        //draw ghosts
        shader.use();
        glUniform1i(loc_EnableTerrain, 0);

        for (auto& g : ghosts) {
            float currentY = getTerrainHeight(g.pos.x, g.pos.z) + groundOffset + 5.0f;
            glm::mat4 M = glm::translate(glm::mat4(1.0), glm::vec3(g.pos.x, currentY, g.pos.z));
            M = glm::scale(M, glm::vec3(4.0f));

            glUniformMatrix4fv(loc_Model, 1, GL_FALSE, &M[0][0]);
            glUniformMatrix4fv(loc_MVP, 1, GL_FALSE, &glm::mat4(Proj * View * M)[0][0]);
            ghostMesh.draw(shader);
        }

        //draw food
        for (auto& f : foods) {
            if (f.active) {
                glm::mat4 M = glm::translate(glm::mat4(1.0), f.pos);
                M = glm::scale(M, glm::vec3(20.0f));
                glUniformMatrix4fv(loc_Model, 1, GL_FALSE, &M[0][0]);
                glUniformMatrix4fv(loc_MVP, 1, GL_FALSE, &glm::mat4(Proj * View * M)[0][0]);
                foodMesh.draw(shader);
            }
        }

        //draw weapon
        if (!hasWeapon) {
            float wY = getTerrainHeight(weaponPos.x, weaponPos.z) + groundOffset + 7.0f;
            glm::mat4 M = glm::translate(glm::mat4(1.0), glm::vec3(weaponPos.x, wY, weaponPos.z));

            M = glm::rotate(M, (float)glfwGetTime() * 1.0f, glm::vec3(0, 1, 0));
            M = glm::scale(M, glm::vec3(0.015f));

            glUniformMatrix4fv(loc_Model, 1, GL_FALSE, &M[0][0]);
            glUniformMatrix4fv(loc_MVP, 1, GL_FALSE, &glm::mat4(Proj * View * M)[0][0]);
            weaponMesh.draw(shader);
        }

        drawTaskUI(showTaskDescription);
        drawHealthBar3D(playerPos, playerHealth, View, Proj);

        if (playerHealth < 50) {
            glUniform3f(loc_LightColor, lightColor.x * 0.5f, 0.0f, 0.0f);
        }
        window.update();
    }
}
float getTerrainHeight(float x, float z) {
    if (abs(x) < 5.0f && abs(z) < 5.0f) return TERRAIN_OFFSET;
    return (float)(sin(x * TERRAIN_FREQ) * cos(z * TERRAIN_FREQ) * TERRAIN_AMP + TERRAIN_OFFSET);
}

void processKeyboardInput() {
    float s = playerSpeed * deltaTime;
    float rs = 2.0f * deltaTime;
    isMoving = false;
    if (window.isPressed(GLFW_KEY_W)) { playerPos.z -= s; playerRotation = 180.0f; isMoving = true; }
    if (window.isPressed(GLFW_KEY_S)) { playerPos.z += s; playerRotation = 0.0f; isMoving = true; }
    if (window.isPressed(GLFW_KEY_A)) { playerPos.x -= s; playerRotation = -90.0f; isMoving = true; }
    if (window.isPressed(GLFW_KEY_D)) { playerPos.x += s; playerRotation = 90.0f; isMoving = true; }
    if (window.isPressed(GLFW_KEY_SPACE) && !isJumping) { playerVelocityY = jumpForce; isJumping = true; }
    if (window.isPressed(GLFW_KEY_R)) { cameraAngle -= rs; }
    if (window.isPressed(GLFW_KEY_F)) { cameraAngle += rs; }
}
