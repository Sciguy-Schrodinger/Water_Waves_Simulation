#include <stdio.h>
#include <stdlib.h>
#include <iostream>
#include <cmath>
#include <ctime>
#include <vector>
#include <cstdlib>
#include <algorithm>
#include <GL/glew.h>
#include <GLFW/glfw3.h>
#include <glm/glm.hpp>
#include <glm/gtc/matrix_transform.hpp>
#include <glm/gtc/type_ptr.hpp>

#define N 10

using namespace std;
using namespace glm;

// 1. Write shaders
const char* WaterVertexShader = R"(
   #version 330 core
   layout (location = 0) in vec3 Pos;

   uniform float A1;
   uniform float A2;
   uniform float A3;
   uniform float A4;
   uniform float k1;
   uniform float k2;
   uniform float k3;
   uniform float k4;
   uniform float omega1;
   uniform float omega2;
   uniform float omega3;
   uniform float omega4;

   uniform float u_time;
   uniform mat4 view;
   uniform mat4 projection;
   
   out float Height;

   void main(){
   vec3 wavePos = Pos;
   float wave1 = A1 * sin(k1 * (wavePos.x + wavePos.z) + omega1 * u_time);
   float wave2 = A2 * sin(k2 * (wavePos.x - wavePos.z) + omega2 * u_time);
   float wave3 = A3 * sin(k3 * (-wavePos.x + wavePos.z) + omega3 * u_time);
   float wave4 = A4 * sin(k4 * (-wavePos.x - wavePos.z) + omega4 * u_time);

   wavePos.y = wave1 + wave2 + wave3 + wave4;

   Height = wavePos.y;
   gl_Position = projection * view * vec4(wavePos,1.0);
}
)";

const char* WaterFragmentShader = R"(
   #version 330 core

   in float Height;

   out vec4 FragColour;

   void main(){
   vec3 deepWater = vec3(0.0,0.2,0.5);
   vec3 shallowWater = vec3(0.1,0.7,0.9);
   float blend = clamp((Height + 0.2) / 0.4,0.0,1.0);

   FragColour = vec4(mix(deepWater,shallowWater,blend), 1.0);
}
)";

const char* WaveVertexShader = R"(
   #version 330 core
   # define N 10

   layout (location = 0) in vec3 Pos;

   uniform float u_time;
   uniform int rippleCount;
   uniform vec3 pos[N];
   uniform mat4 view;
   uniform mat4 projection;
   uniform float omega;
   uniform float A;
   uniform float k;
   uniform float rippleStartTime[N];

   float dist;

   void main(){
    float res_y = 0.0;

    for(int i = 0; i < rippleCount; i++){
   dist = length(Pos.xz - pos[i].xz);

   res_y += A * sin(k * dist - omega * (u_time - rippleStartTime[i]));
}
   gl_Position = projection * view * vec4(Pos.x, res_y, Pos.z, 1.0);
}
)";

const char* WaveFragmentShader = R"(
   #version 330 core

   out vec4 FragColour;

   void main(){
    FragColour = vec4(0.5,0.9,1.0,0.6);
}
)";

const char* RingVertexShader = R"(
   #version 330 core
   layout (location = 0) in vec3 Pos;
   uniform vec3 mouse_pos;
   uniform mat4 view;
   uniform mat4 projection;
   out float dist;

   void main(){
     dist = length(Pos.xz - mouse_pos.xz);
     gl_Position = projection * view * vec4(Pos.x, 0.02, Pos.z, 1.0);
}
)";

const char* RingFragmentShader = R"(
   #version 330 core
   in float dist;
   uniform float radius;
   out vec4 FragColour;

   void main(){
     if(abs(dist - radius) > 0.01){
       discard;
}
     FragColour = vec4(0.5, 1.0, 1.0, 0.8);
}
)";
   

float random_number(float min, float max){
return min + static_cast <float> (rand()) /( static_cast <float> (RAND_MAX/(max-min)));
}

int width = 2000;
int height = 2000;
float aspect = (float)width/(float)height;

struct Ring{
  vec3 pos;
  float speed;
  float creation_time;
  float life_time;
};

vector<Ring> rings;

int main(){

  srand(static_cast<unsigned int>(time(nullptr)));
  glfwInitHint(GLFW_PLATFORM, GLFW_PLATFORM_X11);
  
  if(!glfwInit()){
    fprintf(stderr, "Failed to initialize GLFW\n");
    return -1;
  }

  glfwWindowHint(GLFW_SAMPLES, 4);
  glfwWindowHint(GLFW_CONTEXT_VERSION_MAJOR,3);
  glfwWindowHint(GLFW_CONTEXT_VERSION_MINOR,3);
  glfwWindowHint(GLFW_OPENGL_PROFILE,GLFW_OPENGL_CORE_PROFILE);

  GLFWwindow* window;
  window = glfwCreateWindow(width,height,"Water Simulation!",NULL,NULL);
  
  if(window == NULL){
    fprintf(stderr,"Failed to open GLFW window\n");
    glfwTerminate();
    return -1;
  }
  
  glfwMakeContextCurrent(window);
  glewExperimental = true;

  if(glewInit() != GLEW_OK){
    fprintf(stderr,"Failed to initalize GLEW\n");
    return -1;
  }

  GLint success;
  GLchar infolog[512];
  
  // 2. Create and compile the shaders
  unsigned int WaterVertexShaderID = glCreateShader(GL_VERTEX_SHADER);
  glShaderSource(WaterVertexShaderID, 1, &WaterVertexShader, NULL);
  glCompileShader(WaterVertexShaderID);

  glGetShaderiv(WaterVertexShaderID, GL_COMPILE_STATUS, &success);

  if(!success){
    glGetShaderInfoLog(WaterVertexShaderID, 512, NULL, infolog);
    cerr << "Water vertex shader error:\n" << infolog << endl;
  }
  
  unsigned int WaterFragmentShaderID = glCreateShader(GL_FRAGMENT_SHADER);
  glShaderSource(WaterFragmentShaderID, 1, &WaterFragmentShader, NULL);
  glCompileShader(WaterFragmentShaderID);

  glGetShaderiv(WaterFragmentShaderID, GL_COMPILE_STATUS, &success);

  if(!success){
    glGetShaderInfoLog(WaterFragmentShaderID, 512, NULL, infolog);
    cerr << "Water fragment shader error:\n" << infolog << endl;
  }
  
  unsigned int WaveVertexShaderID = glCreateShader(GL_VERTEX_SHADER);
  glShaderSource(WaveVertexShaderID, 1, &WaveVertexShader, NULL);
  glCompileShader(WaveVertexShaderID);

  glGetShaderiv(WaveVertexShaderID, GL_COMPILE_STATUS, &success);

  if(!success){
    glGetShaderInfoLog(WaveVertexShaderID, 512, NULL, infolog);
    cerr << "Wave vertex shader error:\n" << infolog << endl;
  }
  
  unsigned int WaveFragmentShaderID = glCreateShader(GL_FRAGMENT_SHADER);
  glShaderSource(WaveFragmentShaderID, 1, &WaveFragmentShader, NULL);
  glCompileShader(WaveFragmentShaderID);

  glGetShaderiv(WaveFragmentShaderID, GL_COMPILE_STATUS, &success);

  if(!success){
    glGetShaderInfoLog(WaveFragmentShaderID, 512, NULL, infolog);
    cerr << "Wave fragment shader error:\n" << infolog << endl;
  }
  
  unsigned int RingVertexShaderID = glCreateShader(GL_VERTEX_SHADER);
  glShaderSource(RingVertexShaderID, 1, &RingVertexShader, NULL);
  glCompileShader(RingVertexShaderID);

  glGetShaderiv(RingVertexShaderID, GL_COMPILE_STATUS, &success);

  if(!success){
    glGetShaderInfoLog(RingVertexShaderID, 512, NULL, infolog);
    cerr << "Ring vertex shader error:\n" << infolog << endl;
  }
  
  unsigned int RingFragmentShaderID = glCreateShader(GL_FRAGMENT_SHADER);
  glShaderSource(RingFragmentShaderID, 1, &RingFragmentShader, NULL);
  glCompileShader(RingFragmentShaderID);
  
  glGetShaderiv(RingFragmentShaderID, GL_COMPILE_STATUS, &success);

  if(!success){
    glGetShaderInfoLog(RingFragmentShaderID, 512, NULL, infolog);
    cerr << "RInf fragment shader error:\n" << infolog << endl;
  }
  
  // 3. Create a shader program object
  unsigned int WatershaderPrograms = glCreateProgram();
  unsigned int WaveshaderPrograms = glCreateProgram();
  unsigned int RingshaderPrograms = glCreateProgram();
  
  // 4. Attach the compiled shaders to the program
  glAttachShader(WatershaderPrograms, WaterVertexShaderID);
  glAttachShader(WatershaderPrograms, WaterFragmentShaderID);
  glAttachShader(WaveshaderPrograms, WaveVertexShaderID);
  glAttachShader(WaveshaderPrograms, WaveFragmentShaderID);
  glAttachShader(RingshaderPrograms, RingVertexShaderID);
  glAttachShader(RingshaderPrograms, RingFragmentShaderID);
  
  // 5. Link the program
  glLinkProgram(WatershaderPrograms);
  glLinkProgram(WaveshaderPrograms);
  glLinkProgram(RingshaderPrograms);
  
  // 6. Check for linking errors
  glGetProgramiv(WatershaderPrograms, GL_LINK_STATUS, &success);
  if(!success){
    glGetProgramInfoLog(WatershaderPrograms, 512, NULL, infolog);
    cerr << "ERROR::WATER SHADER::PROGRAM::LINKING_FAILED\n" << infolog << endl;
}

  glGetProgramiv(WaveshaderPrograms, GL_LINK_STATUS, &success);
  if(!success){
    glGetProgramInfoLog(WaveshaderPrograms, 512, NULL, infolog);
    cerr << "ERROR::WAVE SHADER::PROGRAM::LINKING_FAILED\n" << infolog << endl;
}

    glGetProgramiv(RingshaderPrograms, GL_LINK_STATUS, &success);
  if(!success){
    glGetProgramInfoLog(RingshaderPrograms, 512, NULL, infolog);
    cerr << "ERROR::RING SHADER::PROGRAM::LINKING_FAILED\n" << infolog << endl;
}

  // 7. Clean up/delete individual shader objects (no longer needed once linked)
  glDeleteShader(WaterVertexShaderID);
  glDeleteShader(WaterFragmentShaderID);
  glDeleteShader(WaveVertexShaderID);
  glDeleteShader(WaveFragmentShaderID);
  glDeleteShader(RingVertexShaderID);
  glDeleteShader(RingFragmentShaderID);
  
  glEnable(GL_BLEND);
  glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);

  glEnable(GL_DEPTH_TEST);
  glDisable(GL_CULL_FACE);

  float lastFrame = 0.0;

  // Generate a 100x100 grid of triangles (waves) from -2.0 to +2.0 for vertex shader to run on...
  
  vector<float> wave_vertices;
  int gridSize = 100;
  float size = 4.0f;
  float step = size / gridSize;

  for(int i = 0; i < gridSize; i++){
    for(int j = 0; j < gridSize; j++){
      float x_0 = -size / 2.0f + i * step;
      float z_0 = - size / 2.0f + j * step;
      float x_1 = x_0 + step;
      float z_1 = z_0 + step;

      // Triangle 1
      wave_vertices.insert(wave_vertices.end(), {x_0, 0.0f, z_0, x_0, 0.0f, z_1, x_1, 0.0f, z_0});
      // Triangle 2
      wave_vertices.insert(wave_vertices.end(), {x_1, 0.0f, z_0, x_0, 0.0f, z_1, x_1, 0.0f, z_1});
	}
  }

  unsigned int VAO, VBO;
  glGenVertexArrays(1, &VAO);
  glGenBuffers(1, &VBO);

  glBindVertexArray(VAO);
  glBindBuffer(GL_ARRAY_BUFFER, VBO);
  glBufferData(GL_ARRAY_BUFFER, wave_vertices.size() * sizeof(float), wave_vertices.data(), GL_STATIC_DRAW);
  
  glVertexAttribPointer(0, 3, GL_FLOAT, GL_FALSE, 3 * sizeof(float), (void*)0);
  glEnableVertexAttribArray(0);
  
  double current_mouse_x;
  double current_mouse_y;
  int timeLoc;

  float A1 = random_number(0.05f, 0.2f);
  float A2 = random_number(0.05f, 0.2f);
  float A3 = random_number(0.05f, 0.2f);
  float A4 = random_number(0.05f, 0.2f);
 
  float k1 = random_number(1.0f, 3.0f);
  float k2 = random_number(1.0f, 3.0f);
  float k3 = random_number(1.0f, 3.0f);
  float k4 = random_number(1.0f, 3.0f);
 
  float omega1 = random_number(2.0f, 5.0f);
  float omega2 = random_number(2.0f, 5.0f);
  float omega3 = random_number(2.0f, 5.0f);
  float omega4 = random_number(2.0f, 5.0f);
 
  while(!glfwWindowShouldClose(window)){
    // ... input handling ...

    glClearColor(0.0f, 0.0f, 0.2f, 1.0f);
    glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);

    float currentFrame = glfwGetTime();
    float deltaTime = currentFrame - lastFrame;
    lastFrame = currentFrame;
      
    glUseProgram(WatershaderPrograms);

    // 1. Send parameters to shader
    timeLoc = glGetUniformLocation(WatershaderPrograms, "u_time");
    glUniform1f(timeLoc, currentFrame);
    glUniform1f(glGetUniformLocation(WatershaderPrograms, "A1"), A1);     // Wave 1 height
    glUniform1f(glGetUniformLocation(WatershaderPrograms, "A2"), A2);     // Wave 2 height
glUniform1f(glGetUniformLocation(WatershaderPrograms, "A3"), A3);      // Wave 3 height

glUniform1f(glGetUniformLocation(WatershaderPrograms, "k1"), k1);  // Wave 1 speed
glUniform1f(glGetUniformLocation(WatershaderPrograms, "k2"), k2);  // Wave 2 speed
 glUniform1f(glGetUniformLocation(WatershaderPrograms, "k3"), k3);     // Wave 3 speed
glUniform1f(glGetUniformLocation(WatershaderPrograms, "k4"), k4);     // Wave 4 speed
glUniform1f(glGetUniformLocation(WatershaderPrograms, "omega1"), omega1);      // Wave 1 frequency
glUniform1f(glGetUniformLocation(WatershaderPrograms, "omega2"), omega2);      // Wave 2 frequency
glUniform1f(glGetUniformLocation(WatershaderPrograms, "omega3"), omega3);  // Wave 3 frequency
 glUniform1f(glGetUniformLocation(WatershaderPrograms, "omega4"), omega4);  // Wave 4 freqency

    mat4 view = lookAt(vec3(0.0f, 5.0f, 0.0f), vec3(0.0f, 0.0f, 0.0f), vec3(0.0f, 0.0f, 1.0f));
    mat4 projection = perspective(radians(45.0f), aspect, 0.1f, 100.0f);
    
    // 2. Set up a 3D camera looking down at the water    
    glUniformMatrix4fv(glGetUniformLocation(WatershaderPrograms, "view"), 1, GL_FALSE, value_ptr(view));
    glUniformMatrix4fv(glGetUniformLocation(WatershaderPrograms, "projection"), 1, GL_FALSE, value_ptr(projection));

    // 3. Draw the water grid
    glBindVertexArray(VAO);
    glDrawArrays(GL_TRIANGLES, 0, wave_vertices.size() / 3);
      
      glUseProgram(WaveshaderPrograms);
      // 1. Send parameters to shader
      timeLoc = glGetUniformLocation(WaveshaderPrograms, "u_time");
      glUniform1f(glGetUniformLocation(WaveshaderPrograms, "A"), random_number(0.25,1.25));
      glUniform1f(glGetUniformLocation(WaveshaderPrograms, "k"), random_number(1.25,5.25));
      glUniform1f(glGetUniformLocation(WaveshaderPrograms, "omega"), random_number(2.0,4.0));
      glUniform1f(timeLoc, currentFrame);

      int count =std:: min((int)rings.size(), N);

      vector<float> positions;
      vector<float> startTimes;

      for(int i = 0; i < count; i++){
    positions.push_back(rings[i].pos.x);
    positions.push_back(rings[i].pos.y);
    positions.push_back(rings[i].pos.z);

    startTimes.push_back(rings[i].creation_time);
}
 
      glUniform1i(glGetUniformLocation(WaveshaderPrograms, "rippleCount"), count);

      if(count > 0){
    glUniform3fv(glGetUniformLocation(WaveshaderPrograms, "pos[0]"), count, positions.data());

    glUniform1fv(glGetUniformLocation(WaveshaderPrograms, "rippleStartTime[0]"), count, startTimes.data()
    );
}
      
      glUniformMatrix4fv(glGetUniformLocation(WaveshaderPrograms, "view"), 1, GL_FALSE, value_ptr(view));
      glUniformMatrix4fv(glGetUniformLocation(WaveshaderPrograms, "projection"), 1, GL_FALSE, value_ptr(projection));

    // 3. Draw the wave grid
      glBindVertexArray(VAO);
      glDrawArrays(GL_TRIANGLES, 0, wave_vertices.size() / 3);

      // ripple mouse press
      
    static bool was_pressed = false;

    bool is_pressed = (glfwGetMouseButton(window,GLFW_MOUSE_BUTTON_LEFT) == GLFW_PRESS);
    vec3 click_pos;
    
    if(is_pressed && !was_pressed){
      glfwGetCursorPos(window, &current_mouse_x, &current_mouse_y);
      float click_normX = 1.0 - current_mouse_x / width;
      float click_normY = 1.0 - current_mouse_y / height;
      click_pos = vec3(click_normX * size - size / 2.0f, 0.0f, click_normY * size - size);
      float speed = random_number(1,10);
      float life_time = random_number(1,2);
      rings.push_back({click_pos, speed, glfwGetTime(), life_time});
    }

    was_pressed = is_pressed;

    if(!rings.empty()){
    glUseProgram(RingshaderPrograms);

    for(auto& ring : rings){
      float age = currentFrame - ring.creation_time;
      float radius = age;
      
      // 2. upload the uniforms
      glUniform3fv(glGetUniformLocation(RingshaderPrograms, "mouse_pos"), 1, value_ptr(ring.pos));
      glUniform1f(glGetUniformLocation(RingshaderPrograms, "radius"), radius);
      glUniformMatrix4fv(glGetUniformLocation(RingshaderPrograms, "view"), 1, GL_FALSE, value_ptr(view));
      glUniformMatrix4fv(glGetUniformLocation(RingshaderPrograms, "projection"), 1, GL_FALSE, value_ptr(projection));

      // 3. draw
      glDisable(GL_DEPTH_TEST);
      glBindVertexArray(VAO);
      glDrawArrays(GL_TRIANGLES, 0, wave_vertices.size()/3);
      glEnable(GL_DEPTH_TEST);
    
      // expand
    }

    	rings.erase(remove_if(rings.begin(), rings.end(), [currentFrame](const Ring& ring){ // erase rings
            return currentFrame - ring.creation_time > ring.life_time;
        }), rings.end());
    
    glDisable(GL_DEPTH_TEST);          // ring on top
    glBindVertexArray(VAO);
    glEnable(GL_DEPTH_TEST);
    }
      
    glfwSwapBuffers(window);
    glfwPollEvents();
  }
  
    glfwDestroyWindow(window);
    glfwTerminate();
    return 0;
}
