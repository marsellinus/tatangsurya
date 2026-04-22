#include <glad/gl.h>
#include <GLFW/glfw3.h>

#define STB_IMAGE_IMPLEMENTATION
#include "stb_image.h"

#include <glm/glm.hpp>
#include <glm/gtc/matrix_transform.hpp>
#include <glm/gtc/type_ptr.hpp>

#include "shader.h"
#include "camera.h"
#include "sphere.h"

#include "imgui.h"
#include "imgui_impl_glfw.h"
#include "imgui_impl_opengl3.h"

#include <iostream>
#include <vector>
#include <cstdlib> // rand

void framebuffer_size_callback(GLFWwindow* window, int width, int height);
void mouse_callback(GLFWwindow* window, double xpos, double ypos);
void scroll_callback(GLFWwindow* window, double xoffset, double yoffset);
void processInput(GLFWwindow *window);
unsigned int loadTexture(char const * path, glm::vec3 fallbackColor, bool hasAlpha = false);

bool RaySphereIntersect(glm::vec3 rayOrigin, glm::vec3 rayDir, glm::vec3 sphereCenter, float sphereRadius, float &t) {
    glm::vec3 oc = rayOrigin - sphereCenter;
    float a = glm::dot(rayDir, rayDir);
    float b = 2.0f * glm::dot(oc, rayDir);
    float c = glm::dot(oc, oc) - sphereRadius * sphereRadius;
    float discriminant = b * b - 4 * a * c;
    if (discriminant < 0) return false;
    t = (-b - sqrt(discriminant)) / (2.0f * a);
    return t > 0.0f;
}

const unsigned int SCR_WIDTH = 1280;
const unsigned int SCR_HEIGHT = 720;

Camera camera(glm::vec3(12.0f, 0.5f, 2.0f), glm::vec3(0.0f, 1.0f, 0.0f), -90.0f, 0.0f);
float lastX = SCR_WIDTH / 2.0f;
float lastY = SCR_HEIGHT / 2.0f;
bool firstMouse = true;

float deltaTime = 0.0f;
float lastFrame = 0.0f;

bool isPaused = false;
bool spacePressed = false;
float timeScale = 0.1f; 

struct Planet {
    std::string name;
    float radius;
    float orbitDistance;
    float orbitSpeed;
    float rotationSpeed;
    float axialTilt; 
    unsigned int textureID;
    float currentAngle;
    float currentRotation;
    std::string info;
};

int main()
{
    glfwInit();
    glfwWindowHint(GLFW_CONTEXT_VERSION_MAJOR, 3);
    glfwWindowHint(GLFW_CONTEXT_VERSION_MINOR, 3);
    glfwWindowHint(GLFW_OPENGL_PROFILE, GLFW_OPENGL_CORE_PROFILE);
    glfwWindowHint(GLFW_SAMPLES, 4); 

    GLFWwindow* window = glfwCreateWindow(SCR_WIDTH, SCR_HEIGHT, "Solar System - Ultimate Explorer", NULL, NULL);
    if (window == NULL) {
        std::cout << "Failed to create GLFW window" << std::endl;
        glfwTerminate();
        return -1;
    }
    glfwMakeContextCurrent(window);
    glfwSetFramebufferSizeCallback(window, framebuffer_size_callback);
    glfwSetCursorPosCallback(window, mouse_callback);
    glfwSetScrollCallback(window, scroll_callback);
    glfwSetInputMode(window, GLFW_CURSOR, GLFW_CURSOR_DISABLED);

    if (!gladLoadGL((GLADloadfunc)glfwGetProcAddress)) {
        std::cout << "Failed to initialize GLAD" << std::endl;
        return -1;
    }

    IMGUI_CHECKVERSION();
    ImGui::CreateContext();
    ImGuiIO& io = ImGui::GetIO(); (void)io;
    ImGui::StyleColorsDark();
    ImGui_ImplGlfw_InitForOpenGL(window, true);
    ImGui_ImplOpenGL3_Init("#version 330 core");

    glEnable(GL_DEPTH_TEST);
    glEnable(GL_MULTISAMPLE); 
    glEnable(GL_BLEND);       
    glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);

    Shader shader("../shaders/vertex.glsl", "../shaders/fragment.glsl");
    Shader orbitShader("../shaders/orbit_vertex.glsl", "../shaders/orbit_fragment.glsl");
    Shader asteroidShader("../shaders/asteroid_vertex.glsl", "../shaders/fragment.glsl");

    stbi_set_flip_vertically_on_load(true);
    unsigned int texSun = loadTexture("../textures/sun.jpg", glm::vec3(1.0f, 0.8f, 0.0f));
    unsigned int texMercury = loadTexture("../textures/mercury.jpg", glm::vec3(0.5f));
    unsigned int texVenus = loadTexture("../textures/venus.jpg", glm::vec3(0.8f, 0.6f, 0.2f));
    unsigned int texEarth = loadTexture("../textures/earth.jpg", glm::vec3(0.2f, 0.2f, 1.0f));
    unsigned int texMoon = loadTexture("../textures/moon.jpg", glm::vec3(0.7f));
    unsigned int texMars = loadTexture("../textures/mars.jpg", glm::vec3(0.8f, 0.3f, 0.1f));
    unsigned int texJupiter = loadTexture("../textures/jupiter.jpg", glm::vec3(0.6f, 0.5f, 0.4f));
    unsigned int texSaturn = loadTexture("../textures/saturn.jpg", glm::vec3(0.8f, 0.7f, 0.5f));
    unsigned int texUranus = loadTexture("../textures/uranus.jpg", glm::vec3(0.5f, 0.8f, 0.9f));
    unsigned int texNeptune = loadTexture("../textures/neptune.jpg", glm::vec3(0.1f, 0.2f, 0.8f));
    unsigned int texPluto = loadTexture("../textures/moon.jpg", glm::vec3(0.6f, 0.5f, 0.5f)); // using moon as generic rocky dwarf
    unsigned int texSaturnRing = loadTexture("../textures/saturn_ring.png", glm::vec3(0.8f, 0.7f, 0.5f), true);
    unsigned int texStars = loadTexture("../textures/stars.jpg", glm::vec3(0.0f)); 
    unsigned int texRocket = loadTexture("../textures/mars.jpg", glm::vec3(0.8f, 0.8f, 0.9f)); 
    unsigned int texAsteroid = loadTexture("../textures/moon.jpg", glm::vec3(0.4f, 0.4f, 0.4f)); 

    Sphere sphere(1.0f, 64, 64);
    Rock rock(1.0f, 14, 14);
    
    // Orbit lines
    std::vector<float> orbitVertices;
    const int numSegments = 120;
    for(int i = 0; i < numSegments; i++) {
        float theta = 2.0f * 3.1415926f * float(i) / float(numSegments);
        orbitVertices.push_back(cos(theta));
        orbitVertices.push_back(0.0f);
        orbitVertices.push_back(sin(theta));
    }
    unsigned int orbitVAO, orbitVBO;
    glGenVertexArrays(1, &orbitVAO);
    glGenBuffers(1, &orbitVBO);
    glBindVertexArray(orbitVAO);
    glBindBuffer(GL_ARRAY_BUFFER, orbitVBO);
    glBufferData(GL_ARRAY_BUFFER, orbitVertices.size() * sizeof(float), orbitVertices.data(), GL_STATIC_DRAW);
    glVertexAttribPointer(0, 3, GL_FLOAT, GL_FALSE, 3 * sizeof(float), (void*)0);
    glEnableVertexAttribArray(0);

    // Saturn Ring
    std::vector<float> ringVertices;
    int ringSegments = 100;
    float innerRadius = 3.2f; 
    float outerRadius = 5.5f;
    for(int i = 0; i <= ringSegments; ++i) {
        float angle = (float)i / (float)ringSegments * 2.0f * 3.1415926535f;
        float c = cos(angle);
        float s = sin(angle);
        ringVertices.push_back(outerRadius * c); ringVertices.push_back(0.0f); ringVertices.push_back(outerRadius * s);
        ringVertices.push_back(0.0f); ringVertices.push_back(1.0f); ringVertices.push_back(0.0f);
        ringVertices.push_back(1.0f); ringVertices.push_back(1.0f);
        ringVertices.push_back(innerRadius * c); ringVertices.push_back(0.0f); ringVertices.push_back(innerRadius * s);
        ringVertices.push_back(0.0f); ringVertices.push_back(1.0f); ringVertices.push_back(0.0f);
        ringVertices.push_back(0.0f); ringVertices.push_back(0.0f);
    }
    unsigned int ringVAO, ringVBO;
    glGenVertexArrays(1, &ringVAO);
    glGenBuffers(1, &ringVBO);
    glBindVertexArray(ringVAO);
    glBindBuffer(GL_ARRAY_BUFFER, ringVBO);
    glBufferData(GL_ARRAY_BUFFER, ringVertices.size() * sizeof(float), ringVertices.data(), GL_STATIC_DRAW);
    glEnableVertexAttribArray(0); glVertexAttribPointer(0, 3, GL_FLOAT, GL_FALSE, 8 * sizeof(float), (void*)0);
    glEnableVertexAttribArray(1); glVertexAttribPointer(1, 3, GL_FLOAT, GL_FALSE, 8 * sizeof(float), (void*)(3 * sizeof(float)));
    glEnableVertexAttribArray(2); glVertexAttribPointer(2, 2, GL_FLOAT, GL_FALSE, 8 * sizeof(float), (void*)(6 * sizeof(float)));

    // Asteroid Instancing
    unsigned int asteroidCount = 8000;
    glm::mat4* modelMatrices = new glm::mat4[asteroidCount];
    srand(1337); 
    float astRadius = 20.0f; 
    float astOffset = 1.8f;
    for (unsigned int i = 0; i < asteroidCount; i++) {
        glm::mat4 model = glm::mat4(1.0f);
        float angle = (float)i / (float)asteroidCount * 360.0f;
        float displacement = (rand() % (int)(2 * astOffset * 100)) / 100.0f - astOffset;
        float x = sin(angle) * astRadius + displacement;
        displacement = (rand() % (int)(2 * astOffset * 100)) / 100.0f - astOffset;
        float y = displacement * 0.15f; 
        displacement = (rand() % (int)(2 * astOffset * 100)) / 100.0f - astOffset;
        float z = cos(angle) * astRadius + displacement;
        model = glm::translate(model, glm::vec3(x, y, z));
        float scale = static_cast<float>((rand() % 20) / 1000.0f + 0.015f);
        model = glm::scale(model, glm::vec3(scale));
        float rotAngle = static_cast<float>((rand() % 360));
        model = glm::rotate(model, rotAngle, glm::vec3(0.4f, 0.6f, 0.8f));
        modelMatrices[i] = model;
    }
    unsigned int asteroidVBO;
    glGenBuffers(1, &asteroidVBO);
    glBindBuffer(GL_ARRAY_BUFFER, asteroidVBO);
    glBufferData(GL_ARRAY_BUFFER, asteroidCount * sizeof(glm::mat4), &modelMatrices[0], GL_STATIC_DRAW);
    
    glBindVertexArray(rock.getVAO());
    std::size_t vec4Size = sizeof(glm::vec4);
    glEnableVertexAttribArray(3); glVertexAttribPointer(3, 4, GL_FLOAT, GL_FALSE, 4 * vec4Size, (void*)0);
    glEnableVertexAttribArray(4); glVertexAttribPointer(4, 4, GL_FLOAT, GL_FALSE, 4 * vec4Size, (void*)(1 * vec4Size));
    glEnableVertexAttribArray(5); glVertexAttribPointer(5, 4, GL_FLOAT, GL_FALSE, 4 * vec4Size, (void*)(2 * vec4Size));
    glEnableVertexAttribArray(6); glVertexAttribPointer(6, 4, GL_FLOAT, GL_FALSE, 4 * vec4Size, (void*)(3 * vec4Size));
    glVertexAttribDivisor(3, 1);
    glVertexAttribDivisor(4, 1);
    glVertexAttribDivisor(5, 1);
    glVertexAttribDivisor(6, 1);
    glBindVertexArray(0);

    delete[] modelMatrices;

    std::vector<Planet> planets = {
        {"Mercury", 0.38f, 5.0f,  4.1f,  0.1f,   0.03f, texMercury, 0.0f, 0.0f, "Planet terkecil dan terdekat dari Matahari. Permukaannya penuh kawah dan ekstrem suhunya."},
        {"Venus",   0.95f, 8.0f,  1.6f, -0.05f, 177.3f, texVenus,   0.0f, 0.0f, "Planet terpanas di tata surya dengan atmosfer tebal beracun dan efek rumah kaca yang ekstrem."},
        {"Earth",   1.0f,  12.0f, 1.0f,  3.0f,   23.5f, texEarth,   0.0f, 0.0f, "Satu-satunya planet yang diketahui memiliki kehidupan. Sebagian besar permukaannya ditutupi air laut."},
        {"Mars",    0.53f, 16.0f, 0.5f,  2.9f,   25.2f, texMars,    0.0f, 0.0f, "Dijuluki Planet Merah. Diduga pernah memiliki sungai dan air permukaan di masa lalunya."},
        {"Jupiter", 3.0f,  25.0f, 0.08f, 7.0f,    3.1f, texJupiter, 0.0f, 0.0f, "Planet gas raksasa terbesar. Memiliki badai purba 'Bintik Merah Raksasa'."},
        {"Saturn",  2.5f,  34.0f, 0.03f, 6.5f,   26.7f, texSaturn,  0.0f, 0.0f, "Dikenal dengan sistem cincin debu dan es yang sangat megah dan sangat lebar."},
        {"Uranus",  1.0f,  45.0f, 0.015f, 4.0f,  97.7f, texUranus,  0.0f, 0.0f, "Planet es yang sangat dingin. Berotasi secara miring sehingga seolah-olah 'menggelinding' di orbitnya."},
        {"Neptune", 0.96f, 55.0f, 0.01f,  4.5f,  28.3f, texNeptune, 0.0f, 0.0f, "Planet terjauh di tata surya. Planet gas/es berwarna biru tua dengan angin yang sangat kencang."},
        {"Pluto",   0.18f, 65.0f, 0.005f, 1.0f, 122.5f, texPluto,   0.0f, 0.0f, "Planet kerdil misterius yang berada sangat jauh di Sabuk Kuiper."}
    };
    Planet moon = {"Moon", 0.27f, 2.0f, 13.3f, 0.5f, 1.5f, texMoon, 0.0f, 0.0f, "Satelit alami Bumi yang melindungi planet kita dari tabrakan asteroid."};
    
    float sunRadius = 3.0f;
    float sunRotationSpeed = 0.2f;
    float sunCurrentRotation = 0.0f;
    float asteroidBeltRotation = 0.0f;

    bool isAutoTraveling = false;
    std::string autoTravelTarget = "";
    std::string narrativeText = "Sistem Navigasi Online. Tekan [1-9, 0, R] untuk Autopilot.";

    while (!glfwWindowShouldClose(window))
    {
        float currentFrame = glfwGetTime();
        deltaTime = currentFrame - lastFrame;
        lastFrame = currentFrame;

        processInput(window);

        // Auto-Travel Inputs
        auto checkKey = [&](int key, std::string target, std::string startText) {
            static int keyStates[1024] = {0};
            if (glfwGetKey(window, key) == GLFW_PRESS) {
                if(keyStates[key] == 0) {
                    isAutoTraveling = true;
                    autoTravelTarget = target;
                    narrativeText = startText;
                    keyStates[key] = 1;
                }
            } else {
                keyStates[key] = 0;
            }
        };
        
        checkKey(GLFW_KEY_1, "Moon", "Memulai perjalanan dari Bumi menuju Bulan...");
        checkKey(GLFW_KEY_2, "Mars", "Mengatur rute ke Planet Merah, Mars...");
        checkKey(GLFW_KEY_3, "Jupiter", "Menuju planet gas raksasa terbesar, Jupiter...");
        checkKey(GLFW_KEY_4, "Saturn", "Menuju Saturnus untuk melihat cincin megahnya...");
        checkKey(GLFW_KEY_5, "Uranus", "Meluncur menuju Uranus, sang planet es miring...");
        checkKey(GLFW_KEY_6, "Neptune", "Autopilot ke Neptunus, planet dengan badai angin terkuat...");
        checkKey(GLFW_KEY_7, "Pluto", "Menjelajahi Sabuk Kuiper, menuju planet kerdil Pluto...");
        checkKey(GLFW_KEY_8, "Mercury", "Mendekati Matahari, menuju Merkurius yang ekstrim...");
        checkKey(GLFW_KEY_9, "Venus", "Memasuki zona ekstrim Venus yang dipenuhi efek rumah kaca...");
        checkKey(GLFW_KEY_R, "Earth", "Kembali pulang ke Bumi tercinta...");
        checkKey(GLFW_KEY_0, "Sun", "PERINGATAN: Menuju pusat Tata Surya, Matahari!");

        if (glfwGetKey(window, GLFW_KEY_W) == GLFW_PRESS || glfwGetKey(window, GLFW_KEY_S) == GLFW_PRESS || 
            glfwGetKey(window, GLFW_KEY_A) == GLFW_PRESS || glfwGetKey(window, GLFW_KEY_D) == GLFW_PRESS) {
            if (isAutoTraveling) {
                isAutoTraveling = false;
                narrativeText = "Autopilot dibatalkan. Mode kemudi manual aktif.";
            }
        }

        if (isAutoTraveling) {
            glm::vec3 targetPos = glm::vec3(0.0f);
            float targetRadius = sunRadius;
            
            if (autoTravelTarget == "Sun") { targetPos = glm::vec3(0.0f); }
            else if (autoTravelTarget == "Moon") {
                for(auto& p : planets) {
                    if (p.name == "Earth") {
                        targetPos = glm::vec3(p.orbitDistance * cos(p.currentAngle), 0.0f, p.orbitDistance * sin(p.currentAngle)) + 
                                    glm::vec3(moon.orbitDistance * cos(moon.currentAngle), 0.0f, moon.orbitDistance * sin(moon.currentAngle));
                        targetRadius = moon.radius;
                    }
                }
            }
            else {
                for(auto& p : planets) {
                    if (p.name == autoTravelTarget) {
                        targetPos = glm::vec3(p.orbitDistance * cos(p.currentAngle), 0.0f, p.orbitDistance * sin(p.currentAngle));
                        targetRadius = p.radius;
                    }
                }
            }

            glm::vec3 dirToTarget = targetPos - camera.Position;
            float dist = glm::length(dirToTarget);
            float safeDist = targetRadius * 5.0f;
            if (autoTravelTarget == "Sun") safeDist = targetRadius * 12.0f;
            
            if (dist > safeDist) {
                dirToTarget = glm::normalize(dirToTarget);
                float speed = std::max(20.0f, dist * 0.6f); // Interpolation speed depending on distance
                camera.Position += dirToTarget * speed * deltaTime;
                
                glm::vec3 f = glm::normalize(targetPos - camera.Position);
                float targetPitch = glm::degrees(asin(f.y));
                float targetYaw = glm::degrees(atan2(f.z, f.x)); 
                
                while(targetYaw - camera.Yaw > 180.0f) targetYaw -= 360.0f;
                while(targetYaw - camera.Yaw < -180.0f) targetYaw += 360.0f;
                
                camera.Yaw = glm::mix(camera.Yaw, targetYaw, deltaTime * 3.0f);
                camera.Pitch = glm::mix(camera.Pitch, targetPitch, deltaTime * 3.0f);
                camera.ProcessMouseMovement(0.0f, 0.0f); // Update vectors
            } else {
                isAutoTraveling = false;
                narrativeText = "Tiba di tujuan: " + autoTravelTarget + ". Kamera dikembalikan ke manual.";
            }
        }

        float dSun = glm::distance(camera.Position, glm::vec3(0.0f));
        if(dSun < sunRadius + 0.5f) {
            camera.Position = glm::normalize(camera.Position) * (sunRadius + 0.5f);
        }
        for(auto& p : planets) {
            float px = p.orbitDistance * cos(p.currentAngle);
            float pz = p.orbitDistance * sin(p.currentAngle);
            glm::vec3 pPos = glm::vec3(px, 0.0f, pz);
            if(glm::distance(camera.Position, pPos) < p.radius + 0.2f) {
                camera.Position = pPos + glm::normalize(camera.Position - pPos) * (p.radius + 0.2f);
            }
            if (p.name == "Earth") {
                glm::vec3 mPos = pPos + glm::vec3(moon.orbitDistance * cos(moon.currentAngle), 0.0f, moon.orbitDistance * sin(moon.currentAngle));
                if(glm::distance(camera.Position, mPos) < moon.radius + 0.2f) {
                    camera.Position = mPos + glm::normalize(camera.Position - mPos) * (moon.radius + 0.2f);
                }
            }
        }

        if (!isPaused) {
            float dt = deltaTime * timeScale;
            sunCurrentRotation += sunRotationSpeed * dt;
            asteroidBeltRotation += 0.05f * dt;
            for(auto& p : planets) {
                p.currentAngle += p.orbitSpeed * dt;
                p.currentRotation += p.rotationSpeed * dt;
            }
            moon.currentAngle += moon.orbitSpeed * dt;
            moon.currentRotation += moon.rotationSpeed * dt;
        }

        glClearColor(0.0f, 0.0f, 0.0f, 1.0f);
        glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);

        glm::mat4 view = camera.GetViewMatrix();
        glm::mat4 projection = glm::perspective(glm::radians(camera.Zoom), (float)SCR_WIDTH / (float)SCR_HEIGHT, 0.1f, 1000.0f);

        shader.use();
        shader.setMat4("projection", projection);
        shader.setMat4("view", view);
        shader.setVec3("viewPos", camera.Position);
        shader.setVec3("lightPos", glm::vec3(0.0f, 0.0f, 0.0f)); 
        shader.setVec3("lightColor", glm::vec3(1.0f, 1.0f, 1.0f));

        glActiveTexture(GL_TEXTURE0);

        // --- DRAW SKYBOX ---
        glDepthMask(GL_FALSE); 
        shader.setBool("isSun", true); 
        glm::mat4 skyboxModel = glm::mat4(1.0f);
        skyboxModel = glm::translate(skyboxModel, camera.Position);
        skyboxModel = glm::scale(skyboxModel, glm::vec3(500.0f)); 
        shader.setMat4("model", skyboxModel);
        glBindTexture(GL_TEXTURE_2D, texStars);
        sphere.Draw();
        glDepthMask(GL_TRUE); 

        // --- DRAW SUN ---
        shader.setBool("isSun", true);
        glm::mat4 model = glm::mat4(1.0f);
        model = glm::rotate(model, sunCurrentRotation, glm::vec3(0.0f, 1.0f, 0.0f));
        model = glm::scale(model, glm::vec3(sunRadius));
        shader.setMat4("model", model);
        glBindTexture(GL_TEXTURE_2D, texSun);
        sphere.Draw();

        // --- DRAW PLANETS ---
        shader.setBool("isSun", false);
        for(size_t i = 0; i < planets.size(); i++) {
            glm::mat4 pModel = glm::mat4(1.0f);
            float x = planets[i].orbitDistance * cos(planets[i].currentAngle);
            float z = planets[i].orbitDistance * sin(planets[i].currentAngle);
            pModel = glm::translate(pModel, glm::vec3(x, 0.0f, z));
            glm::vec3 planetPos = glm::vec3(x, 0.0f, z);
            
            pModel = glm::rotate(pModel, glm::radians(planets[i].axialTilt), glm::vec3(0.0f, 0.0f, 1.0f));
            pModel = glm::rotate(pModel, planets[i].currentRotation, glm::vec3(0.0f, 1.0f, 0.0f));
            
            glm::mat4 pScaleModel = glm::scale(pModel, glm::vec3(planets[i].radius));
            shader.setMat4("model", pScaleModel);
            glBindTexture(GL_TEXTURE_2D, planets[i].textureID);
            sphere.Draw();

            if(planets[i].name == "Saturn") {
                glm::mat4 ringModel = glm::mat4(1.0f);
                ringModel = glm::translate(ringModel, planetPos);
                ringModel = glm::rotate(ringModel, glm::radians(planets[i].axialTilt), glm::vec3(0.0f, 0.0f, 1.0f));
                glDisable(GL_CULL_FACE);
                shader.setMat4("model", ringModel);
                glBindTexture(GL_TEXTURE_2D, texSaturnRing);
                glBindVertexArray(ringVAO);
                glDrawArrays(GL_TRIANGLE_STRIP, 0, (ringSegments + 1) * 2);
                glBindVertexArray(0);
                glEnable(GL_CULL_FACE);
            }

            if(planets[i].name == "Earth") {
                glm::mat4 mModel = glm::mat4(1.0f);
                mModel = glm::translate(mModel, planetPos);
                mModel = glm::rotate(mModel, glm::radians(5.14f), glm::vec3(0.0f, 0.0f, 1.0f)); 
                float mx = moon.orbitDistance * cos(moon.currentAngle);
                float mz = moon.orbitDistance * sin(moon.currentAngle);
                mModel = glm::translate(mModel, glm::vec3(mx, 0.0f, mz));
                mModel = glm::rotate(mModel, glm::radians(moon.axialTilt), glm::vec3(0.0f, 0.0f, 1.0f));
                mModel = glm::rotate(mModel, moon.currentRotation, glm::vec3(0.0f, 1.0f, 0.0f));
                mModel = glm::scale(mModel, glm::vec3(moon.radius));
                shader.setMat4("model", mModel);
                glBindTexture(GL_TEXTURE_2D, moon.textureID);
                sphere.Draw();
            }
        }

        // --- DRAW ASTEROIDS ---
        asteroidShader.use();
        asteroidShader.setMat4("projection", projection);
        asteroidShader.setMat4("view", view);
        asteroidShader.setVec3("viewPos", camera.Position);
        asteroidShader.setVec3("lightPos", glm::vec3(0.0f, 0.0f, 0.0f)); 
        asteroidShader.setVec3("lightColor", glm::vec3(1.0f, 1.0f, 1.0f));
        asteroidShader.setBool("isSun", false);

        glm::mat4 astGlobalModel = glm::mat4(1.0f);
        astGlobalModel = glm::rotate(astGlobalModel, asteroidBeltRotation, glm::vec3(0.0f, 1.0f, 0.0f));
        asteroidShader.setMat4("model", astGlobalModel);
        
        glActiveTexture(GL_TEXTURE0);
        glBindTexture(GL_TEXTURE_2D, texAsteroid);
        rock.DrawInstanced(asteroidCount);

        // --- DRAW SPACESHIP (Rocket) IN FRONT OF CAMERA ---
        glClear(GL_DEPTH_BUFFER_BIT); 
        shader.use();
        shader.setBool("isSun", false);
        glm::mat4 camRot = glm::mat4(1.0f);
        camRot[0] = glm::vec4(camera.Right, 0.0f);
        camRot[1] = glm::vec4(camera.Up, 0.0f);
        camRot[2] = glm::vec4(-camera.Front, 0.0f);

        glm::mat4 rocketBody = glm::mat4(1.0f);
        rocketBody = glm::translate(rocketBody, camera.Position + camera.Front * 0.4f - camera.Up * 0.15f);
        rocketBody = rocketBody * camRot;
        rocketBody = glm::rotate(rocketBody, glm::radians(90.0f), glm::vec3(1.0f, 0.0f, 0.0f)); 
        rocketBody = glm::scale(rocketBody, glm::vec3(0.02f, 0.08f, 0.02f)); 
        shader.setMat4("model", rocketBody);
        glBindTexture(GL_TEXTURE_2D, texRocket);
        sphere.Draw();

        glm::mat4 leftWing = glm::mat4(1.0f);
        leftWing = glm::translate(leftWing, camera.Position + camera.Front * 0.4f - camera.Up * 0.15f - camera.Right * 0.025f - camera.Front * 0.02f);
        leftWing = leftWing * camRot;
        leftWing = glm::rotate(leftWing, glm::radians(90.0f), glm::vec3(1.0f, 0.0f, 0.0f));
        leftWing = glm::scale(leftWing, glm::vec3(0.03f, 0.02f, 0.005f)); 
        shader.setMat4("model", leftWing);
        sphere.Draw();

        glm::mat4 rightWing = glm::mat4(1.0f);
        rightWing = glm::translate(rightWing, camera.Position + camera.Front * 0.4f - camera.Up * 0.15f + camera.Right * 0.025f - camera.Front * 0.02f);
        rightWing = rightWing * camRot;
        rightWing = glm::rotate(rightWing, glm::radians(90.0f), glm::vec3(1.0f, 0.0f, 0.0f));
        rightWing = glm::scale(rightWing, glm::vec3(0.03f, 0.02f, 0.005f)); 
        shader.setMat4("model", rightWing);
        sphere.Draw();

        // --- DRAW ORBIT LINES ---
        orbitShader.use();
        orbitShader.setMat4("projection", projection);
        orbitShader.setMat4("view", view);
        orbitShader.setVec3("color", glm::vec3(0.15f, 0.15f, 0.2f)); 
        
        glBindVertexArray(orbitVAO);
        for(size_t i = 0; i < planets.size(); i++) {
            glm::mat4 oModel = glm::mat4(1.0f);
            oModel = glm::scale(oModel, glm::vec3(planets[i].orbitDistance));
            orbitShader.setMat4("model", oModel);
            glDrawArrays(GL_LINE_LOOP, 0, numSegments);
        }
        // Asteroid Belt inner/outer boundaries (optional visual guide)
        glm::mat4 innerAst = glm::scale(glm::mat4(1.0f), glm::vec3(18.0f));
        orbitShader.setMat4("model", innerAst); glDrawArrays(GL_LINE_LOOP, 0, numSegments);
        glm::mat4 outerAst = glm::scale(glm::mat4(1.0f), glm::vec3(22.0f));
        orbitShader.setMat4("model", outerAst); glDrawArrays(GL_LINE_LOOP, 0, numSegments);

        // --- IMGUI HUD ---
        ImGui_ImplOpenGL3_NewFrame();
        ImGui_ImplGlfw_NewFrame();
        ImGui::NewFrame();

        ImGui::SetNextWindowPos(ImVec2(20, 20));
        ImGui::SetNextWindowSize(ImVec2(350, 200));
        ImGui::Begin("SPACESHIP HUD", NULL, ImGuiWindowFlags_NoDecoration | ImGuiWindowFlags_NoBackground | ImGuiWindowFlags_AlwaysAutoResize);
        ImGui::TextColored(ImVec4(0.0f, 1.0f, 0.8f, 1.0f), "=== ASTRONAUT ONLINE ===");
        ImGui::Separator();
        
        ImGui::Text("Thruster Speed: %.1f km/s (Hold SHIFT for boost)", camera.MovementSpeed);
        
        std::string targetName = "None";
        std::string targetInfo = "Arahkan crosshair ke sebuah planet untuk memindai.";
        float minT = 99999.0f;
        float tSun;
        if(RaySphereIntersect(camera.Position, camera.Front, glm::vec3(0.0f), sunRadius, tSun) && tSun < minT) { 
            minT = tSun; targetName = "Sun"; targetInfo = "Bintang pusat tata surya. Bola plasma super panas penyedia energi fusi nuklir."; 
        }
        for(auto& p : planets) {
            float px = p.orbitDistance * cos(p.currentAngle);
            float pz = p.orbitDistance * sin(p.currentAngle);
            glm::vec3 pPos = glm::vec3(px, 0.0f, pz);
            float t;
            if(RaySphereIntersect(camera.Position, camera.Front, pPos, p.radius, t) && t < minT) { 
                minT = t; targetName = p.name; targetInfo = p.info; 
            }
            if (p.name == "Earth") {
                glm::vec3 mPos = pPos + glm::vec3(moon.orbitDistance * cos(moon.currentAngle), 0.0f, moon.orbitDistance * sin(moon.currentAngle));
                float tm;
                if(RaySphereIntersect(camera.Position, camera.Front, mPos, moon.radius, tm) && tm < minT) { 
                    minT = tm; targetName = moon.name; targetInfo = moon.info; 
                }
            }
        }
        if (targetName != "None") {
            ImGui::TextColored(ImVec4(1.0f, 1.0f, 0.0f, 1.0f), "Target Locked: %s (%.2f MKm)", targetName.c_str(), minT);
            ImGui::TextWrapped("%s", targetInfo.c_str());
        } else {
            ImGui::TextColored(ImVec4(0.5f, 0.5f, 0.5f, 1.0f), "Scanning... No Target");
        }
        
        ImGui::Text("Sim Time Scale: %.2f x", timeScale);
        if (isPaused) ImGui::TextColored(ImVec4(1,0,0,1), "[ SIMULATION PAUSED ]");
        
        ImGui::End();

        // NARRATIVE HUD
        ImGui::SetNextWindowPos(ImVec2(0, SCR_HEIGHT - 120), ImGuiCond_Always);
        ImGui::SetNextWindowSize(ImVec2(SCR_WIDTH, 100));
        ImGui::Begin("NARRATIVE", NULL, ImGuiWindowFlags_NoDecoration | ImGuiWindowFlags_NoBackground | ImGuiWindowFlags_NoInputs);
        ImGui::SetWindowFontScale(1.5f);
        float textWidth = ImGui::CalcTextSize(narrativeText.c_str()).x;
        ImGui::SetCursorPosX((SCR_WIDTH - textWidth) * 0.5f);
        ImGui::TextColored(ImVec4(0.4f, 1.0f, 0.8f, 1.0f), "%s", narrativeText.c_str());
        ImGui::End();

        ImVec2 center(SCR_WIDTH/2, SCR_HEIGHT/2);
        ImDrawList* drawList = ImGui::GetBackgroundDrawList();
        drawList->AddCircle(center, 4.0f, IM_COL32(0, 255, 200, 200));
        drawList->AddLine(ImVec2(center.x - 10, center.y), ImVec2(center.x + 10, center.y), IM_COL32(0, 255, 200, 200));
        drawList->AddLine(ImVec2(center.x, center.y - 10), ImVec2(center.x, center.y + 10), IM_COL32(0, 255, 200, 200));

        ImGui::Render();
        ImGui_ImplOpenGL3_RenderDrawData(ImGui::GetDrawData());

        glfwSwapBuffers(window);
        glfwPollEvents();
    }

    ImGui_ImplOpenGL3_Shutdown();
    ImGui_ImplGlfw_Shutdown();
    ImGui::DestroyContext();

    glDeleteVertexArrays(1, &orbitVAO);
    glDeleteBuffers(1, &orbitVBO);
    glDeleteVertexArrays(1, &ringVAO);
    glDeleteBuffers(1, &ringVBO);

    glfwTerminate();
    return 0;
}

void processInput(GLFWwindow *window) {
    if (glfwGetKey(window, GLFW_KEY_ESCAPE) == GLFW_PRESS)
        glfwSetWindowShouldClose(window, true);

    if (glfwGetKey(window, GLFW_KEY_LEFT_SHIFT) == GLFW_PRESS)
        camera.MovementSpeed = 50.0f; 
    else
        camera.MovementSpeed = 10.0f; 

    if (glfwGetKey(window, GLFW_KEY_W) == GLFW_PRESS)
        camera.ProcessKeyboard(FORWARD, deltaTime);
    if (glfwGetKey(window, GLFW_KEY_S) == GLFW_PRESS)
        camera.ProcessKeyboard(BACKWARD, deltaTime);
    if (glfwGetKey(window, GLFW_KEY_A) == GLFW_PRESS)
        camera.ProcessKeyboard(LEFT, deltaTime);
    if (glfwGetKey(window, GLFW_KEY_D) == GLFW_PRESS)
        camera.ProcessKeyboard(RIGHT, deltaTime);

    bool currentSpace = glfwGetKey(window, GLFW_KEY_SPACE) == GLFW_PRESS;
    if (currentSpace && !spacePressed) isPaused = !isPaused;
    spacePressed = currentSpace;

    if (glfwGetKey(window, GLFW_KEY_UP) == GLFW_PRESS) timeScale += 0.5f * deltaTime;
    if (glfwGetKey(window, GLFW_KEY_DOWN) == GLFW_PRESS) {
        timeScale -= 0.5f * deltaTime;
        if (timeScale < 0.0f) timeScale = 0.0f;
    }
}

void framebuffer_size_callback(GLFWwindow* window, int width, int height) {
    glViewport(0, 0, width, height);
}

void mouse_callback(GLFWwindow* window, double xposIn, double yposIn) {
    float xpos = static_cast<float>(xposIn);
    float ypos = static_cast<float>(yposIn);
    if (firstMouse) { lastX = xpos; lastY = ypos; firstMouse = false; }
    float xoffset = xpos - lastX;
    float yoffset = lastY - ypos; 
    lastX = xpos; lastY = ypos;
    camera.ProcessMouseMovement(xoffset, yoffset);
}

void scroll_callback(GLFWwindow* window, double xoffset, double yoffset) {
    camera.ProcessMouseScroll(static_cast<float>(yoffset));
}

unsigned int loadTexture(char const * path, glm::vec3 fallbackColor, bool hasAlpha) {
    unsigned int textureID;
    glGenTextures(1, &textureID);
    int width, height, nrComponents;
    unsigned char *data = stbi_load(path, &width, &height, &nrComponents, 0);
    if (data) {
        GLenum format;
        if (nrComponents == 1) format = GL_RED;
        else if (nrComponents == 3) format = GL_RGB;
        else if (nrComponents == 4) format = GL_RGBA;
        else format = hasAlpha ? GL_RGBA : GL_RGB;

        glBindTexture(GL_TEXTURE_2D, textureID);
        glTexImage2D(GL_TEXTURE_2D, 0, format, width, height, 0, format, GL_UNSIGNED_BYTE, data);
        glGenerateMipmap(GL_TEXTURE_2D);
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_REPEAT);
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_REPEAT);
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR_MIPMAP_LINEAR);
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_LINEAR);
        stbi_image_free(data);
    } else {
        unsigned char colorData[4] = {
            (unsigned char)(fallbackColor.r * 255),
            (unsigned char)(fallbackColor.g * 255),
            (unsigned char)(fallbackColor.b * 255),
            255
        };
        GLenum format = hasAlpha ? GL_RGBA : GL_RGB;
        glBindTexture(GL_TEXTURE_2D, textureID);
        glTexImage2D(GL_TEXTURE_2D, 0, format, 1, 1, 0, format, GL_UNSIGNED_BYTE, colorData);
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_REPEAT);
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_REPEAT);
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_NEAREST);
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_NEAREST);
        stbi_image_free(data);
    }
    return textureID;
}
