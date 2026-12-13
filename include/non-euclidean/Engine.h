#pragma once
#include "GameHeader.h"
#include "Camera.h"
#include "Input.h"
#include "Object.h"
#include "Portal.h"
#include "Player.h"
#include "Timer.h"
#include "Scene.h"
#include "Sky.h"
#include <GL/glew.h>
#include <GLFW/glfw3.h>
#include <memory>
#include <vector>

class Engine {
public:
  Engine();
  ~Engine();

  int Run();
  void Update();
  void Render(const Camera& cam, GLuint curFBO, const Portal* skipPortal);
  void LoadScene(int ix);

  const Player& GetPlayer() const { return *player; }
  float NearestPortalDist() const;

private:
  void CreateGLWindow();
  void InitGLObjects();
  void DestroyGLObjects();
  void SetupInputs();
  void ToggleFullscreen();

  static void FramebufferSizeCallback(GLFWwindow* window, int width, int height);
  static void KeyCallback(GLFWwindow* window, int key, int scancode, int action, int mods);
  static void CursorPosCallback(GLFWwindow* window, double xpos, double ypos);
  static void MouseButtonCallback(GLFWwindow* window, int button, int action, int mods);

  void OnFramebufferSize(int width, int height);
  void OnKey(int key, int action, int mods);
  void OnCursorPos(double xpos, double ypos);
  void OnMouseButton(int button, int action);

  GLFWwindow* window;

  int iWidth;         // window width
  int iHeight;        // window height
  bool isFullscreen;   // fullscreen state

  int windowedX;
  int windowedY;
  int windowedWidth;
  int windowedHeight;

  bool cursorPosValid;
  double lastCursorX;
  double lastCursorY;

  Camera main_cam;
  Input input;
  Timer timer;

  std::vector<std::shared_ptr<Object>> vObjects;
  std::vector<std::shared_ptr<Portal>> vPortals;
  std::shared_ptr<Sky> sky;
  std::shared_ptr<Player> player;

  GLint occlusionCullingSupported;

  std::vector<std::shared_ptr<Scene>> vScenes;
  std::shared_ptr<Scene> curScene;
};
