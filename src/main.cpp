#include <glad/glad.h>
#include <GLFW/glfw3.h>

#include <glm/glm.hpp>
#include <glm/gtc/matrix_transform.hpp>
#include <glm/gtc/type_ptr.hpp>

#include <learnopengl/shader_m.h>
#include <learnopengl/camera.h>
#include <learnopengl/model.h>

#include <node.h>
#include <grid.h>

#include <vector>
#include <list>
#include <unordered_set>
#include <algorithm>

#include <iostream>

using std::vector;
using std::list;
using std::unordered_set;

void framebuffer_size_callback(GLFWwindow* window, int width, int height);
void mouse_callback(GLFWwindow* window, double xpos, double ypos);
void scroll_callback(GLFWwindow* window, double xoffset, double yoffset);
void processInput(GLFWwindow *window);
unsigned int loadTexture(const char *path);
void retracePath(Node startNode, Node endNode);
void findPath();
int getDistance(Node nodeA, Node nodeB);
vector<std::pair<int, int>> getNeighborPositions(int x, int y, int maxX, int maxY);
void retracePath(int startX, int startZ, int endX, int endZ);

void input(GLFWwindow * window);

// settings
const unsigned int SCR_WIDTH = 1280;
const unsigned int SCR_HEIGHT = 720;

// camera
Camera camera(glm::vec3(0.0f, 1.0f, 3.0f));
float lastX = SCR_WIDTH / 2.0f;
float lastY = SCR_HEIGHT / 2.0f;
bool firstMouse = true;

// timing
float deltaTime = 0.0f;
float lastFrame = 0.0f;

//camera info
float cameraPitch = 0.0f;

//character movement
float charYaw = 0.0f;
glm::vec3 charPosition(10.0f, 0.0f, 12.0f);
float sensitivity = 0.1f;
float speed = 2.5f;
float cameraToChar = 2.5f;
float charBaseHalfSize = 0.3f;

//enemy movement
glm:: vec3 enemyPosition(15.0f, 0.0f, 12.0f);
float enemySpeed = 1.8f;
float enemyYaw = 0.0f;

//cubes info
vector<glm::vec3> cubePositions = {
    glm::vec3(3.0f, 0.0f, 5.0f),
    glm::vec3(4.0f, 0.0f, 5.0f),
    glm::vec3(5.0f, 0.0f, 5.0f),
    glm::vec3(20.0f, 0.0f, 22.0f),
    glm::vec3(20.0f, 0.0f, 21.0f),
    glm::vec3(21.0f, 0.0f, 21.0f),
    glm::vec3(21.0f, 0.0f, 20.0f),
    glm::vec3(22.0f, 0.0f, 20.0f),
    glm::vec3(4.0f, 0.0f, 12.0f),
    glm::vec3(4.0f, 0.0f, 13.0f),
    glm::vec3(5.0f, 0.0f, 13.0f),
    glm::vec3(6.0f, 0.0f, 13.0f),
    glm::vec3(15.0f, 0.0f, 6.0f),
    glm::vec3(15.0f, 0.0f, 7.0f),
    glm::vec3(15.0f, 0.0f, 8.0f),
    glm::vec3(16.0f, 0.0f, 8.0f),
    glm::vec3(16.0f, 0.0f, 9.0f),
};
float cubeBaseHalfSize = 0.5f;

//global directional light 
glm::vec3 lightDirection(0.4f, -1.0f, 0.27f);
glm:: vec3 lightAmbient(0.2f, 0.2f, 0.2f);
glm::vec3 lightDiffuse(1.0f, 1.0f, 1.0f);
glm::vec3 lightSpecular(1.0f, 1.0f, 1.0f);

//bounding boxes
struct AABB {
    glm::vec2 min; // bottom-left corner (x,z)
    glm::vec2 max; // top-right corner (x,z)
    
    bool collidesWith(const AABB& other) const {
        return (min.x < other.max.x && max.x > other.min.x) &&
               (min.y < other.max.y && max.y > other.min.y);
    }
};

AABB char_AABB = {
    .min = glm::vec2(charPosition.x - charBaseHalfSize, charPosition.z - charBaseHalfSize), 
    .max = glm::vec2(charPosition.x + charBaseHalfSize, charPosition.z + charBaseHalfSize)
};

vector<AABB> cubes_AABB;

Grid grid(cubePositions);


//pathfinding stuff
// Hash function for pairs
struct PairHash {
    template <class T1, class T2>
    std::size_t operator() (const std::pair<T1, T2>& pair) const {
        return std::hash<T1>()(pair.first) ^ (std::hash<T2>()(pair.second) << 1);
    }
};




int main()
{
    // glfw: initialize and configure
    // ------------------------------
    glfwInit();
    glfwWindowHint(GLFW_CONTEXT_VERSION_MAJOR, 3);
    glfwWindowHint(GLFW_CONTEXT_VERSION_MINOR, 3);
    glfwWindowHint(GLFW_OPENGL_PROFILE, GLFW_OPENGL_CORE_PROFILE);

#ifdef __APPLE__
    glfwWindowHint(GLFW_OPENGL_FORWARD_COMPAT, GL_TRUE);
#endif

    // glfw window creation
    // --------------------
    GLFWwindow* window = glfwCreateWindow(SCR_WIDTH, SCR_HEIGHT, "LearnOpenGL", NULL, NULL);
    if (window == NULL)
    {
        std::cout << "Failed to create GLFW window" << std::endl;
        glfwTerminate();
        return -1;
    }
    glfwMakeContextCurrent(window);
    glfwSetFramebufferSizeCallback(window, framebuffer_size_callback);
    glfwSetCursorPosCallback(window, mouse_callback);
    glfwSetScrollCallback(window, scroll_callback);

    // tell GLFW to capture our mouse
    glfwSetInputMode(window, GLFW_CURSOR, GLFW_CURSOR_DISABLED);

    // glad: load all OpenGL function pointers
    // ---------------------------------------
    if (!gladLoadGLLoader((GLADloadproc)glfwGetProcAddress))
    {
        std::cout << "Failed to initialize GLAD" << std::endl;
        return -1;
    }

    // tell stb_image.h to flip loaded texture's on the y-axis (before loading model).
    stbi_set_flip_vertically_on_load(true);

    // configure global opengl state
    // -----------------------------
    glEnable(GL_DEPTH_TEST);

    // build and compile shaders
    // -------------------------
    Shader objectShader("src/shaders/object.vs", "src/shaders/object.fs");
    Shader cubeShader("src/shaders/cube.vs", "src/shaders/cube.fs");

    // set up vertex data (and buffer(s)) and configure vertex attributes
    // ------------------------------------------------------------------
    float vertices[] = {
        // positions          // normals           // texture coords
        -0.5f, -0.5f, -0.5f,  0.0f,  0.0f, -1.0f,  0.0f,  0.0f,
         0.5f, -0.5f, -0.5f,  0.0f,  0.0f, -1.0f,  1.0f,  0.0f,
         0.5f,  0.5f, -0.5f,  0.0f,  0.0f, -1.0f,  1.0f,  1.0f,
         0.5f,  0.5f, -0.5f,  0.0f,  0.0f, -1.0f,  1.0f,  1.0f,
        -0.5f,  0.5f, -0.5f,  0.0f,  0.0f, -1.0f,  0.0f,  1.0f,
        -0.5f, -0.5f, -0.5f,  0.0f,  0.0f, -1.0f,  0.0f,  0.0f,

        -0.5f, -0.5f,  0.5f,  0.0f,  0.0f,  1.0f,  0.0f,  0.0f,
         0.5f, -0.5f,  0.5f,  0.0f,  0.0f,  1.0f,  1.0f,  0.0f,
         0.5f,  0.5f,  0.5f,  0.0f,  0.0f,  1.0f,  1.0f,  1.0f,
         0.5f,  0.5f,  0.5f,  0.0f,  0.0f,  1.0f,  1.0f,  1.0f,
        -0.5f,  0.5f,  0.5f,  0.0f,  0.0f,  1.0f,  0.0f,  1.0f,
        -0.5f, -0.5f,  0.5f,  0.0f,  0.0f,  1.0f,  0.0f,  0.0f,

        -0.5f,  0.5f,  0.5f, -1.0f,  0.0f,  0.0f,  1.0f,  0.0f,
        -0.5f,  0.5f, -0.5f, -1.0f,  0.0f,  0.0f,  1.0f,  1.0f,
        -0.5f, -0.5f, -0.5f, -1.0f,  0.0f,  0.0f,  0.0f,  1.0f,
        -0.5f, -0.5f, -0.5f, -1.0f,  0.0f,  0.0f,  0.0f,  1.0f,
        -0.5f, -0.5f,  0.5f, -1.0f,  0.0f,  0.0f,  0.0f,  0.0f,
        -0.5f,  0.5f,  0.5f, -1.0f,  0.0f,  0.0f,  1.0f,  0.0f,

         0.5f,  0.5f,  0.5f,  1.0f,  0.0f,  0.0f,  1.0f,  0.0f,
         0.5f,  0.5f, -0.5f,  1.0f,  0.0f,  0.0f,  1.0f,  1.0f,
         0.5f, -0.5f, -0.5f,  1.0f,  0.0f,  0.0f,  0.0f,  1.0f,
         0.5f, -0.5f, -0.5f,  1.0f,  0.0f,  0.0f,  0.0f,  1.0f,
         0.5f, -0.5f,  0.5f,  1.0f,  0.0f,  0.0f,  0.0f,  0.0f,
         0.5f,  0.5f,  0.5f,  1.0f,  0.0f,  0.0f,  1.0f,  0.0f,

        -0.5f, -0.5f, -0.5f,  0.0f, -1.0f,  0.0f,  0.0f,  1.0f,
         0.5f, -0.5f, -0.5f,  0.0f, -1.0f,  0.0f,  1.0f,  1.0f,
         0.5f, -0.5f,  0.5f,  0.0f, -1.0f,  0.0f,  1.0f,  0.0f,
         0.5f, -0.5f,  0.5f,  0.0f, -1.0f,  0.0f,  1.0f,  0.0f,
        -0.5f, -0.5f,  0.5f,  0.0f, -1.0f,  0.0f,  0.0f,  0.0f,
        -0.5f, -0.5f, -0.5f,  0.0f, -1.0f,  0.0f,  0.0f,  1.0f,

        -0.5f,  0.5f, -0.5f,  0.0f,  1.0f,  0.0f,  0.0f,  1.0f,
         0.5f,  0.5f, -0.5f,  0.0f,  1.0f,  0.0f,  1.0f,  1.0f,
         0.5f,  0.5f,  0.5f,  0.0f,  1.0f,  0.0f,  1.0f,  0.0f,
         0.5f,  0.5f,  0.5f,  0.0f,  1.0f,  0.0f,  1.0f,  0.0f,
        -0.5f,  0.5f,  0.5f,  0.0f,  1.0f,  0.0f,  0.0f,  0.0f,
        -0.5f,  0.5f, -0.5f,  0.0f,  1.0f,  0.0f,  0.0f,  1.0f
    };

    //fill in cubes_AABB array
    cubes_AABB.resize(cubePositions.size());
    for(int i = 0; i < cubePositions.size(); i++){
        cubes_AABB[i] = {
            .min = glm::vec2(cubePositions[i].x - cubeBaseHalfSize, cubePositions[i].z - cubeBaseHalfSize), 
            .max = glm::vec2(cubePositions[i].x + cubeBaseHalfSize, cubePositions[i].z + cubeBaseHalfSize)
        };
    }


    // first, configure the cube's VAO (and VBO)
    unsigned int VBO, cubeVAO;
    glGenVertexArrays(1, &cubeVAO);
    glGenBuffers(1, &VBO);

    glBindBuffer(GL_ARRAY_BUFFER, VBO);
    glBufferData(GL_ARRAY_BUFFER, sizeof(vertices), vertices, GL_STATIC_DRAW);

    glBindVertexArray(cubeVAO);
    glVertexAttribPointer(0, 3, GL_FLOAT, GL_FALSE, 8 * sizeof(float), (void*)0);
    glEnableVertexAttribArray(0);
    glVertexAttribPointer(1, 3, GL_FLOAT, GL_FALSE, 8 * sizeof(float), (void*)(3 * sizeof(float)));
    glEnableVertexAttribArray(1);
    glVertexAttribPointer(2, 2, GL_FLOAT, GL_FALSE, 8 * sizeof(float), (void*)(6 * sizeof(float)));
    glEnableVertexAttribArray(2);

    // load models
    // -----------
    Model charModel("resources/objects/minotaur/minotaur.obj");
    Model enemyModel("resources/objects/minotaur/minotaur.obj");

    
    // draw in wireframe
    //glPolygonMode(GL_FRONT_AND_BACK, GL_LINE);

    // load textures (we now use a utility function to keep the code more organized)
    // -----------------------------------------------------------------------------
    unsigned int diffuseMap = loadTexture("resources/images/container2.png");
    unsigned int specularMap = loadTexture("resources/images/container2_specular.png");

    //cube shader
    cubeShader.use();
    cubeShader.setInt("material.diffuse", 0);
    cubeShader.setInt("material.specular", 1);



    // render loop
    // -----------
    while (!glfwWindowShouldClose(window))
    {
        // per-frame time logic
        // --------------------
        float currentFrame = static_cast<float>(glfwGetTime());
        deltaTime = currentFrame - lastFrame;
        lastFrame = currentFrame;

        // input
        // -----
        processInput(window);


        //enemy movement
        // -----
        glm::vec3 enemyToChar = charPosition - enemyPosition;
        enemyYaw = atan2(enemyToChar.x, enemyToChar.z) * 180.0f / 3.14f;

        if (!grid.path.empty()) {
            // Get the next node in the path
            Node& targetNode = grid.path.front();
            
            // Calculate direction to the next node
            glm::vec3 targetPos(targetNode.gridX, 0.0f, targetNode.gridY);
            glm::vec3 direction = targetPos - enemyPosition;
            
            // Check if we've reached the node
            if (glm::length(direction) < 0.05f) {
                // Remove the node we've reached
                grid.path.pop_front();
            } else {
                // Move towards the node
                direction = glm::normalize(direction);
                enemyPosition += direction * enemySpeed * deltaTime;
                
                // Update enemy orientation
                //enemyYaw = atan2(direction.x, direction.z) * 180.0f / 3.14f;
            }
        }

        // Recalculate path if it's empty or every few seconds
        static float pathTimer = 0.0f;
        pathTimer += deltaTime;
        if (grid.path.empty() || pathTimer > 1.0f) {
            findPath();
            pathTimer = 0.0f;
        }

        // render
        // ------
        glClearColor(0.1f, 0.1f, 0.1f, 1.0f);
        glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);

        //Object Shader
        // don't forget to enable shader before setting uniforms
        objectShader.use();

        // Light properties (directional)
        objectShader.setVec3("light.direction", lightDirection);  // Light points downward
        objectShader.setVec3("light.ambient", lightAmbient);
        objectShader.setVec3("light.diffuse", lightDiffuse);
        objectShader.setVec3("light.specular", lightSpecular);

        // Material properties (hardcoded colors)
        objectShader.setVec3("material.diffuse", 0.7f, 0.7f, 0.7f);  // Gray base color
        objectShader.setVec3("material.specular", 0.2f, 0.2f, 0.2f); // Medium specular
        objectShader.setFloat("material.shininess", 8.0f);


        // Camera/view position
        objectShader.setVec3("viewPos", camera.Position);

        // view/projection transformations
        glm::mat4 projection = glm::perspective(glm::radians(camera.Zoom), (float)SCR_WIDTH / (float)SCR_HEIGHT, 0.1f, 100.0f);
        glm::mat4 view = camera.GetViewMatrix();
        objectShader.setMat4("projection", projection);
        objectShader.setMat4("view", view);

        // render the character model
        glm::mat4 model = glm::mat4(1.0f);

        model = glm::translate(model, charPosition); // translate it down so it's at the center of the scene
        model = glm::rotate(model, glm::radians(charYaw), glm::vec3(0.0f, 1.0f, 0.0f));
        model = glm::rotate(model, glm::radians(camera.Pitch),glm::vec3(1.0f, 0.0f, 0.0f));
        model = glm::translate(model, glm::vec3(0.0f, 0.1f, -0.3f));
        model = glm::rotate(model, glm::radians(180.0f), glm::vec3(0.0f, 1.0f, 0.0f));
        model = glm::scale(model, glm::vec3(0.01f, 0.01f, 0.01f));	// it's a bit too big for our scene, so scale it down

        objectShader.setMat4("model", model);
        charModel.Draw(objectShader);

        //render the enemy model
        glm::mat4 model1 = glm::mat4(1.0f);

        model1 = glm::translate(model1, enemyPosition);
        model1 = glm::rotate(model1, glm::radians(enemyYaw), glm::vec3(0.0f, 1.0f, 0.0f));
        model1 = glm::translate(model1, glm::vec3(0.0f, 0.1f, -0.3f));
        model1 = glm::scale(model1, glm::vec3(0.01f, 0.01f, 0.01f));

        objectShader.setMat4("model", model1);
        enemyModel.Draw(objectShader);
    

        // Cube Shader
        cubeShader.use();
        cubeShader.setVec3("viewPos", camera.Position);
        cubeShader.setVec3("light.direction", lightDirection);
        cubeShader.setVec3("light.ambient", lightAmbient);
        cubeShader.setVec3("light.diffuse", lightDiffuse);
        cubeShader.setVec3("light.specular", lightSpecular);
        cubeShader.setFloat("material.shininess", 32.0f);

        // Projection/View
        cubeShader.setMat4("projection", projection); // Use the same projection as before
        cubeShader.setMat4("view", view); // Use the same view as before

        // Model Matrix
        glm::mat4 cubeModel = glm::mat4(1.0f);
        cubeShader.setMat4("model", cubeModel);

        // Bind Textures
        glActiveTexture(GL_TEXTURE0);
        glBindTexture(GL_TEXTURE_2D, diffuseMap);
        glActiveTexture(GL_TEXTURE1);
        glBindTexture(GL_TEXTURE_2D, specularMap);
        glBindVertexArray(cubeVAO);
        for (unsigned int i = 0; i < cubePositions.size(); i++)
        {
            // calculate the model matrix for each object and pass it to shader before drawing
            glm::mat4 cubeModel = glm::mat4(1.0f);
            cubeModel = glm::translate(cubeModel, cubePositions[i]);
            cubeShader.setMat4("model", cubeModel);
            glDrawArrays(GL_TRIANGLES, 0, 36);
        }

        // glfw: swap buffers and poll IO events (keys pressed/released, mouse moved etc.)
        // -------------------------------------------------------------------------------
        glfwSwapBuffers(window);
        glfwPollEvents();
    }

    // glfw: terminate, clearing all previously allocated GLFW resources.
    // ------------------------------------------------------------------
    glfwTerminate();
    return 0;
}






// process all input: query GLFW whether relevant keys are pressed/released this frame and react accordingly
// ---------------------------------------------------------------------------------------------------------
void processInput(GLFWwindow *window)
{
    //exit
    if (glfwGetKey(window, GLFW_KEY_ESCAPE) == GLFW_PRESS)
        glfwSetWindowShouldClose(window, true);

    //movement
    float frontx = cos(glm::radians(charYaw));
    float frontz = sin(glm::radians(charYaw));
    glm::vec3 front = glm::normalize(glm::vec3(-frontz, 0.0f, -frontx));
    glm::vec3 right = glm::normalize(glm::vec3(frontx, 0.0f, -frontz));

    glm::vec3 newPosition = charPosition;

    if (glfwGetKey(window, GLFW_KEY_W) == GLFW_PRESS){
        newPosition += front * speed * deltaTime;
    }
    if (glfwGetKey(window, GLFW_KEY_S) == GLFW_PRESS){
        newPosition -= front * speed * deltaTime;
    }
    if (glfwGetKey(window, GLFW_KEY_A) == GLFW_PRESS){
        newPosition -= right * speed * deltaTime;
    }
    if (glfwGetKey(window, GLFW_KEY_D) == GLFW_PRESS){
        newPosition += right * speed * deltaTime;
    }

     //collision with cubes
    AABB proposedCharAABB;
    proposedCharAABB.min = glm::vec2(newPosition.x - charBaseHalfSize, 
        newPosition.z - charBaseHalfSize);
    proposedCharAABB.max = glm::vec2(newPosition.x + charBaseHalfSize, 
        newPosition.z + charBaseHalfSize);
 
    bool collisionDetected = false;
    for(int i = 0; i < cubes_AABB.size(); i++){
        AABB currentCube = cubes_AABB[i];
        if (proposedCharAABB.collidesWith(currentCube)) {
            collisionDetected = true;
            break;
        }
    }
    if(!collisionDetected){
        if(newPosition.x > 0.05f && newPosition.x < 24.95f && newPosition.z > 0.05f && newPosition.z < 24.95f){
            charPosition = newPosition;
        }
    }

    char_AABB.min = glm::vec2(charPosition.x - charBaseHalfSize, charPosition.z - charBaseHalfSize);
    char_AABB.max = glm::vec2(charPosition.x + charBaseHalfSize, charPosition.z + charBaseHalfSize);

    /// Calculate camera position with both yaw and pitch
    float pitchRadians = -glm::radians(cameraPitch);
    
    // Calculate camera offset using spherical coordinates
    float horizontalDistance = cameraToChar * cos(pitchRadians);
    float verticalDistance = cameraToChar * sin(pitchRadians);
    
    // Calculate camera position
    glm::vec3 cameraOffset = -front * horizontalDistance + glm::vec3(0.0f, verticalDistance, 0.0f);
    camera.Position = charPosition + cameraOffset;
    
    glm::vec3 newFront = glm::normalize(charPosition - camera.Position);
    glm::vec3 newRight = glm::normalize(glm::cross(newFront, glm::vec3(0.0f, 1.0f, 0.0f)));
    glm::vec3 newUp = glm::normalize(glm::cross(newRight, newFront));
    camera.SetVectors(newFront, newRight, newUp);
}



// glfw: whenever the window size changed (by OS or user resize) this callback function executes
// ---------------------------------------------------------------------------------------------
void framebuffer_size_callback(GLFWwindow* window, int width, int height)
{
    // make sure the viewport matches the new window dimensions; note that width and 
    // height will be significantly larger than specified on retina displays.
    glViewport(0, 0, width, height);
}

// glfw: whenever the mouse moves, this callback is called
// -------------------------------------------------------
void mouse_callback(GLFWwindow* window, double xposIn, double yposIn)
{
    float xpos = static_cast<float>(xposIn);
    float ypos = static_cast<float>(yposIn);

    if (firstMouse)
    {
        lastX = xpos;
        lastY = ypos;
        firstMouse = false;
    }

    float xoffset = xpos - lastX;
    float yoffset = lastY - ypos; // reversed since y-coordinates go from bottom to top
    
    lastX = xpos;
    lastY = ypos;

    // Update character yaw (horizontal rotation)
    charYaw -= xoffset * sensitivity;

    // Keep character yaw in [0, 360] range
    if (charYaw > 360.0f)
        charYaw -= 360.0f;
    if (charYaw < 0.0f)
        charYaw += 360.0f;
    
    // Update camera pitch (vertical rotation)
    cameraPitch += yoffset * sensitivity;
    
    // Clamp camera pitch to avoid flipping
    if (cameraPitch > 20.0f)
        cameraPitch = 20.0f;
    if (cameraPitch < -20.0f)
        cameraPitch = -20.0f;

}

// glfw: whenever the mouse scroll wheel scrolls, this callback is called
// ----------------------------------------------------------------------
void scroll_callback(GLFWwindow* window, double xoffset, double yoffset)
{
    camera.ProcessMouseScroll(static_cast<float>(yoffset));
}

// utility function for loading a 2D texture from file
// ---------------------------------------------------
unsigned int loadTexture(char const * path)
{
    unsigned int textureID;
    glGenTextures(1, &textureID);

    int width, height, nrComponents;
    unsigned char *data = stbi_load(path, &width, &height, &nrComponents, 0);
    if (data)
    {
        GLenum format;
        if (nrComponents == 1)
            format = GL_RED;
        else if (nrComponents == 3)
            format = GL_RGB;
        else if (nrComponents == 4)
            format = GL_RGBA;

        glBindTexture(GL_TEXTURE_2D, textureID);
        glTexImage2D(GL_TEXTURE_2D, 0, format, width, height, 0, format, GL_UNSIGNED_BYTE, data);
        glGenerateMipmap(GL_TEXTURE_2D);

        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_REPEAT);
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_REPEAT);
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR_MIPMAP_LINEAR);
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_LINEAR);

        stbi_image_free(data);
    }
    else
    {
        std::cout << "Texture failed to load at path: " << path << std::endl;
        stbi_image_free(data);
    }

    return textureID;
}


void findPath()
{
    // Get reference positions in the grid
    int startX = static_cast<int>(std::round(enemyPosition.x));
    int startZ = static_cast<int>(std::round(enemyPosition.z));
    int targetX = static_cast<int>(std::round(charPosition.x));
    int targetZ = static_cast<int>(std::round(charPosition.z));
    
    // Boundary checks
    if (startX < 0 || startX >= grid.gridSizeX || startZ < 0 || startZ >= grid.gridSizeY ||
        targetX < 0 || targetX >= grid.gridSizeX || targetZ < 0 || targetZ >= grid.gridSizeY) {
        std::cout << "Start or target position out of grid bounds" << std::endl;
        return;
    }
    
    // Reset grid node costs for new search
    for (int x = 0; x < grid.gridSizeX; x++) {
        for (int y = 0; y < grid.gridSizeY; y++) {
            grid.grid[x][y].gCost = 0;
            grid.grid[x][y].hCost = 0;
            grid.grid[x][y].parent = nullptr;
        }
    }
    
    // Use indices to reference nodes instead of copying
    vector<std::pair<int, int>> openSetIndices;
    unordered_set<std::pair<int, int>, PairHash> closedSetIndices;
    
    openSetIndices.push_back(std::make_pair(startX, startZ));
    
    // Set initial values for start node
    grid.grid[startX][startZ].gCost = 0;
    grid.grid[startX][startZ].hCost = getDistance(grid.grid[startX][startZ], grid.grid[targetX][targetZ]);
    
    while (!openSetIndices.empty())
    {
        // Find lowest F cost node
        int lowestIndex = 0;
        for (int i = 1; i < openSetIndices.size(); i++)
        {
            int x1 = openSetIndices[i].first;
            int y1 = openSetIndices[i].second;
            int x2 = openSetIndices[lowestIndex].first;
            int y2 = openSetIndices[lowestIndex].second;
            
            if (grid.grid[x1][y1].fCost() < grid.grid[x2][y2].fCost() || 
                (grid.grid[x1][y1].fCost() == grid.grid[x2][y2].fCost() && 
                 grid.grid[x1][y1].hCost < grid.grid[x2][y2].hCost))
            {
                lowestIndex = i;
            }
        }
        
        // Get current node indices
        int currentX = openSetIndices[lowestIndex].first;
        int currentY = openSetIndices[lowestIndex].second;
        
        // Remove from open set and add to closed set
        openSetIndices.erase(openSetIndices.begin() + lowestIndex);
        closedSetIndices.insert(std::make_pair(currentX, currentY));
        
        // Check if we reached the target
        if (currentX == targetX && currentY == targetZ)
        {
            retracePath(startX, startZ, targetX, targetZ);
            return;
        }
        
        // Process neighbors
        for (auto& neighborPos : getNeighborPositions(currentX, currentY, grid.gridSizeX, grid.gridSizeY))
        {
            int neighborX = neighborPos.first;
            int neighborY = neighborPos.second;
            
            // Skip if not walkable or in closed set
            if (!grid.grid[neighborX][neighborY].walkable || 
                closedSetIndices.find(std::make_pair(neighborX, neighborY)) != closedSetIndices.end())
            {
                continue;
            }
            
            // Calculate new path cost
            int newCostToNeighbor = grid.grid[currentX][currentY].gCost + 
                getDistance(grid.grid[currentX][currentY], grid.grid[neighborX][neighborY]);
            
            // Check if this is a better path to the neighbor
            bool inOpenSet = false;
            for (const auto& pos : openSetIndices) {
                if (pos.first == neighborX && pos.second == neighborY) {
                    inOpenSet = true;
                    break;
                }
            }
            
            if (newCostToNeighbor < grid.grid[neighborX][neighborY].gCost || !inOpenSet)
            {
                // Update the neighbor's values
                grid.grid[neighborX][neighborY].gCost = newCostToNeighbor;
                grid.grid[neighborX][neighborY].hCost = getDistance(
                    grid.grid[neighborX][neighborY], grid.grid[targetX][targetZ]);
                grid.grid[neighborX][neighborY].parent = &grid.grid[currentX][currentY];
                
                // Add to open set if not already there
                if (!inOpenSet)
                {
                    openSetIndices.push_back(std::make_pair(neighborX, neighborY));
                }
            }
        }
    }
    
    std::cout << "No path found!" << std::endl;
}

// Helper function to get valid neighbor positions
vector<std::pair<int, int>> getNeighborPositions(int x, int y, int maxX, int maxY) {
    vector<std::pair<int, int>> neighbors;
    
    for (int dx = -1; dx <= 1; dx++) {
        for (int dy = -1; dy <= 1; dy++) {
            if (dx == 0 && dy == 0) continue;
            
            int checkX = x + dx;
            int checkY = y + dy;
            
            if (checkX >= 0 && checkX < maxX && checkY >= 0 && checkY < maxY) {
                neighbors.push_back(std::make_pair(checkX, checkY));
            }
        }
    }
    
    return neighbors;
}



void retracePath(int startX, int startZ, int endX, int endZ) {
    std::cout << "Path found!" << std::endl;
    
    // Clear the previous path
    grid.path.clear();
    
    // Start from the end node and work backwards
    int currentX = endX;
    int currentY = endZ;
    
    while (!(currentX == startX && currentY == startZ)) {
        // Add current node to path
        grid.path.push_front(grid.grid[currentX][currentY]);
        
        // Move to parent node
        Node* parent = grid.grid[currentX][currentY].parent;
        if (!parent) {
            std::cout << "Error: Broken path at (" << currentX << "," << currentY << ")" << std::endl;
            return;
        }
        
        currentX = parent->gridX;
        currentY = parent->gridY;
    }
    
    // Add start node to the path
    grid.path.push_front(grid.grid[startX][startZ]);
    
    std::cout << "Path length: " << grid.path.size() << std::endl;
}

int getDistance(Node nodeA, Node nodeB){
    int dstX = abs(nodeA.gridX - nodeB.gridX);
    int dstY = abs(nodeA.gridY - nodeB.gridY);
    if(dstX > dstY)
        return 14*dstY + 10*(dstX - dstY);
    return 14*dstX + 10*(dstY - dstX);
}