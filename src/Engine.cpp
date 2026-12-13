#include "Engine.h"
#include "Physical.h"
#include "Level1.h"
#include "Level2.h"
#include "Level3.h"
#include "Level4.h"
#include "Level5.h"
#include "Level6.h"
#include <cassert>
#include <cmath>
#include <cfloat>
#include <iostream>
#include <algorithm>

Engine* GH_ENGINE = nullptr;
Player* GH_PLAYER = nullptr;
const Input* GH_INPUT = nullptr;
int GH_REC_LEVEL = 0;
int64_t GH_FRAME = 0;

Engine::Engine()
  : window(nullptr)
  , iWidth(GH_SCREEN_WIDTH)
  , iHeight(GH_SCREEN_HEIGHT)
  , isFullscreen(false)
  , windowedX(GH_SCREEN_X)
  , windowedY(GH_SCREEN_Y)
  , windowedWidth(GH_SCREEN_WIDTH)
  , windowedHeight(GH_SCREEN_HEIGHT)
  , cursorPosValid(false)
  , lastCursorX(0.0)
  , lastCursorY(0.0)
  , occlusionCullingSupported(0) {
  GH_ENGINE = this;
  GH_INPUT = &input;

  CreateGLWindow();
  InitGLObjects();
  SetupInputs();

  if (GH_START_FULLSCREEN) {
    ToggleFullscreen();
  }

  player.reset(new Player);
  GH_PLAYER = player.get();

  vScenes.push_back(std::shared_ptr<Scene>(new Level1));
  vScenes.push_back(std::shared_ptr<Scene>(new Level2(3)));
  vScenes.push_back(std::shared_ptr<Scene>(new Level2(6)));
  vScenes.push_back(std::shared_ptr<Scene>(new Level3));
  vScenes.push_back(std::shared_ptr<Scene>(new Level4));
  vScenes.push_back(std::shared_ptr<Scene>(new Level5));
  vScenes.push_back(std::shared_ptr<Scene>(new Level6));

  LoadScene(0);

  sky.reset(new Sky);
}

Engine::~Engine() {
  if (window) {
    glfwDestroyWindow(window);
    window = nullptr;
  }
  glfwTerminate();
}

int Engine::Run() {
  if (!window) {
    return 1;
  }

  //Setup the timer
  const int64_t ticks_per_step = timer.SecondsToTicks(GH_DT);
  int64_t cur_ticks = timer.GetTicks();
  GH_FRAME = 0;

  while (!glfwWindowShouldClose(window)) {
    glfwPollEvents();

    if (input.key_press['1']) {
      LoadScene(0);
    } else if (input.key_press['2']) {
      LoadScene(1);
    } else if (input.key_press['3']) {
      LoadScene(2);
    } else if (input.key_press['4']) {
      LoadScene(3);
    } else if (input.key_press['5']) {
      LoadScene(4);
    } else if (input.key_press['6']) {
      LoadScene(5);
    } else if (input.key_press['7']) {
      LoadScene(6);
    }

    //Used fixed time steps for updates
    const int64_t new_ticks = timer.GetTicks();
    for (int i = 0; cur_ticks < new_ticks && i < GH_MAX_STEPS; ++i) {
      Update();
      cur_ticks += ticks_per_step;
      GH_FRAME += 1;
      input.EndFrame();
    }
    cur_ticks = (cur_ticks < new_ticks ? new_ticks: cur_ticks);

    //Setup camera for rendering
    const float n = GH_CLAMP(NearestPortalDist() * 0.5f, GH_NEAR_MIN, GH_NEAR_MAX);
    main_cam.worldView = player->WorldToCam();
    main_cam.SetSize(iWidth, iHeight, n, GH_FAR);
    main_cam.UseViewport();

    //Render scene
    GH_REC_LEVEL = GH_MAX_RECURSION;
    Render(main_cam, 0, nullptr);
    glfwSwapBuffers(window);
  }

  DestroyGLObjects();
  return 0;
}

void Engine::LoadScene(int ix) {
  //Clear out old scene
  if (curScene) { curScene->Unload(); }
  vObjects.clear();
  vPortals.clear();
  player->Reset();

  //Create new scene
  curScene = vScenes[ix];
  curScene->Load(vObjects, vPortals, *player);
  vObjects.push_back(player);
}

void Engine::Update() {
  //Update
  for (size_t i = 0; i < vObjects.size(); ++i) {
    assert(vObjects[i].get());
    vObjects[i]->Update();
  }

  //Collisions
  //For each physics object
  for (size_t i = 0; i < vObjects.size(); ++i) {
    Physical* physical = vObjects[i]->AsPhysical();
    if (!physical) { continue; }
    Matrix4 worldToLocal = physical->WorldToLocal();

    //For each object to collide with
    for (size_t j = 0; j < vObjects.size(); ++j) {
      if (i == j) { continue; }
      Object& obj = *vObjects[j];
      if (!obj.mesh) { continue; }

      //For each hit sphere
      for (size_t s = 0; s < physical->hitSpheres.size(); ++s) {
        //Brings point from collider's local coordinates to hits's local coordinates.
        const Sphere& sphere = physical->hitSpheres[s];
        Matrix4 worldToUnit = sphere.LocalToUnit() * worldToLocal;
        Matrix4 localToUnit = worldToUnit * obj.LocalToWorld();
        Matrix4 unitToWorld = worldToUnit.Inverse();

        //For each collider
        for (size_t c = 0; c < obj.mesh->colliders.size(); ++c) {
          Vector3 push;
          const Collider& collider = obj.mesh->colliders[c];
          if (collider.Collide(localToUnit, push)) {
            //If push is too small, just ignore
            push = unitToWorld.MulDirection(push);
            vObjects[j]->OnHit(*physical, push);
            physical->OnCollide(*vObjects[j], push);

            worldToLocal = physical->WorldToLocal();
            worldToUnit = sphere.LocalToUnit() * worldToLocal;
            localToUnit = worldToUnit * obj.LocalToWorld();
            unitToWorld = worldToUnit.Inverse();
          }
        }
      }
    }
  }

  //Portals
  for (size_t i = 0; i < vObjects.size(); ++i) {
    Physical* physical = vObjects[i]->AsPhysical();
    if (physical) {
      for (size_t j = 0; j < vPortals.size(); ++j) {
        if (physical->TryPortal(*vPortals[j])) {
          break;
        }
      }
    }
  }
}

void Engine::Render(const Camera& cam, GLuint curFBO, const Portal* skipPortal) {
  //Clear buffers
  if (GH_USE_SKY) {
    glClear(GL_DEPTH_BUFFER_BIT);
    sky->Draw(cam);
  } else {
    glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);
  }

  //Create queries (if applicable)
  GLuint queries[GH_MAX_PORTALS];
  GLuint drawTest[GH_MAX_PORTALS];
  assert(vPortals.size() <= GH_MAX_PORTALS);
  if (occlusionCullingSupported) {
    glGenQueriesARB((GLsizei)vPortals.size(), queries);
  }

  //Draw scene
  for (size_t i = 0; i < vObjects.size(); ++i) {
    vObjects[i]->Draw(cam, curFBO);
  }

  //Draw portals if possible
  if (GH_REC_LEVEL > 0) {
    //Draw portals
    GH_REC_LEVEL -= 1;
    if (occlusionCullingSupported && GH_REC_LEVEL > 0) {
      glColorMask(GL_FALSE, GL_FALSE, GL_FALSE, GL_FALSE);
      glDepthMask(GL_FALSE);
      for (size_t i = 0; i < vPortals.size(); ++i) {
        if (vPortals[i].get() != skipPortal) {
          glBeginQueryARB(GL_SAMPLES_PASSED_ARB, queries[i]);
          vPortals[i]->DrawPink(cam);
          glEndQueryARB(GL_SAMPLES_PASSED_ARB);
        }
      }
      for (size_t i = 0; i < vPortals.size(); ++i) {
        if (vPortals[i].get() != skipPortal) {
          glGetQueryObjectuivARB(queries[i], GL_QUERY_RESULT_ARB, &drawTest[i]);
        }
      };
      glColorMask(GL_TRUE, GL_TRUE, GL_TRUE, GL_TRUE);
      glDepthMask(GL_TRUE);
      glDeleteQueriesARB((GLsizei)vPortals.size(), queries);
    }
    for (size_t i = 0; i < vPortals.size(); ++i) {
      if (vPortals[i].get() != skipPortal) {
        if (occlusionCullingSupported && (GH_REC_LEVEL > 0) && (drawTest[i] == 0)) {
          continue;
        } else {
          vPortals[i]->Draw(cam, curFBO);
        }
      }
    }
    GH_REC_LEVEL += 1;
  }
  
#if 0
  //Debug draw colliders
  for (size_t i = 0; i < vObjects.size(); ++i) {
    vObjects[i]->DebugDraw(cam);
  }
#endif
}

void Engine::CreateGLWindow() {
  if (!glfwInit()) {
    std::cerr << "Failed to initialize GLFW\n";
    return;
  }

  //Always start in windowed mode
  iWidth = GH_SCREEN_WIDTH;
  iHeight = GH_SCREEN_HEIGHT;

  glfwWindowHint(GLFW_CONTEXT_VERSION_MAJOR, 3);
  glfwWindowHint(GLFW_CONTEXT_VERSION_MINOR, 3);
  // This project makes use of legacy OpenGL features, so we cannot jump to using the core profile
  // yet. It would be nice to migrate to core later, but only once I understand everything going on
  // with the OpenGL code.
  glfwWindowHint(GLFW_OPENGL_PROFILE, GLFW_OPENGL_COMPAT_PROFILE);

  window = glfwCreateWindow(GH_SCREEN_WIDTH, GH_SCREEN_HEIGHT, GH_TITLE, nullptr, nullptr);
  if (!window) {
    std::cerr << "Failed to create GLFW window\n";
    glfwTerminate();
    return;
  }

  glfwSetWindowPos(window, GH_SCREEN_X, GH_SCREEN_Y);
  glfwMakeContextCurrent(window);
  glfwSetWindowUserPointer(window, this);
}

void Engine::InitGLObjects() {
  if (!window) {
    return;
  }

  //Initialize extensions (must be after a current context)
  glewExperimental = GL_TRUE;
  const GLenum glewErr = glewInit();
  if (glewErr != GLEW_OK) {
    std::cerr << "glewInit failed: " << glewGetErrorString(glewErr) << "\n";
  }
  // GLEW may leave a benign GL error after init on some drivers
  glGetError();

  //Basic global variables
  glClearColor(0.6f, 0.9f, 1.0f, 1.0f);
  glEnable(GL_CULL_FACE);
  glCullFace(GL_BACK);
  glEnable(GL_DEPTH_TEST);
  glDepthFunc(GL_LESS);
  glDepthMask(GL_TRUE);

  //Check GL functionality
  glGetQueryiv(GL_SAMPLES_PASSED_ARB, GL_QUERY_COUNTER_BITS_ARB, &occlusionCullingSupported);

  //Attempt to enable vsync (if failure then oh well)
  glfwSwapInterval(1);
}

void Engine::DestroyGLObjects() {
  if (curScene) {
    curScene->Unload();
  }
  vObjects.clear();
  vPortals.clear();
}

void Engine::SetupInputs() {
  if (!window) {
    return;
  }

  glfwSetFramebufferSizeCallback(window, FramebufferSizeCallback);
  glfwSetKeyCallback(window, KeyCallback);
  glfwSetCursorPosCallback(window, CursorPosCallback);
  glfwSetMouseButtonCallback(window, MouseButtonCallback);

  if (GH_HIDE_MOUSE) {
    glfwSetInputMode(window, GLFW_CURSOR, GLFW_CURSOR_DISABLED);
    if (glfwRawMouseMotionSupported()) {
      glfwSetInputMode(window, GLFW_RAW_MOUSE_MOTION, GLFW_TRUE);
    }
  }
}

float Engine::NearestPortalDist() const {
  float dist = FLT_MAX;
  for (size_t i = 0; i < vPortals.size(); ++i) {
    dist = GH_MIN(dist, vPortals[i]->DistTo(player->pos));
  }
  return dist;
}

void Engine::ToggleFullscreen() {
  if (!window) {
    return;
  }

  isFullscreen = !isFullscreen;
  if (isFullscreen) {
    glfwGetWindowPos(window, &windowedX, &windowedY);
    glfwGetWindowSize(window, &windowedWidth, &windowedHeight);

    GLFWmonitor* monitor = glfwGetPrimaryMonitor();
    const GLFWvidmode* mode = monitor ? glfwGetVideoMode(monitor) : nullptr;
    if (!monitor || !mode) {
      isFullscreen = false;
      return;
    }

    iWidth = mode->width;
    iHeight = mode->height;
    glfwSetWindowMonitor(window, monitor, 0, 0, iWidth, iHeight, mode->refreshRate);
    glfwSwapInterval(1);
  } else {
    iWidth = windowedWidth > 0 ? windowedWidth : GH_SCREEN_WIDTH;
    iHeight = windowedHeight > 0 ? windowedHeight : GH_SCREEN_HEIGHT;
    glfwSetWindowMonitor(window, nullptr, windowedX, windowedY, iWidth, iHeight, 0);
    glfwSwapInterval(1);
  }
}

void Engine::FramebufferSizeCallback(GLFWwindow* window, int width, int height) {
  Engine* engine = static_cast<Engine*>(glfwGetWindowUserPointer(window));
  if (engine) {
    engine->OnFramebufferSize(width, height);
  }
}

void Engine::KeyCallback(GLFWwindow* window, int key, int /*scancode*/, int action, int mods) {
  Engine* engine = static_cast<Engine*>(glfwGetWindowUserPointer(window));
  if (engine) {
    engine->OnKey(key, action, mods);
  }
}

void Engine::CursorPosCallback(GLFWwindow* window, double xpos, double ypos) {
  Engine* engine = static_cast<Engine*>(glfwGetWindowUserPointer(window));
  if (engine) {
    engine->OnCursorPos(xpos, ypos);
  }
}

void Engine::MouseButtonCallback(GLFWwindow* window, int button, int action, int /*mods*/) {
  Engine* engine = static_cast<Engine*>(glfwGetWindowUserPointer(window));
  if (engine) {
    engine->OnMouseButton(button, action);
  }
}

void Engine::OnFramebufferSize(int width, int height) {
  if (width <= 0 || height <= 0) {
    return;
  }
  iWidth = width;
  iHeight = height;
}

void Engine::OnKey(int key, int action, int mods) {
  // Ignore autorepeat (mirrors Win32 lParam 0x40000000 filter)
  if (action == GLFW_REPEAT) {
    return;
  }

  // GLFW_KEY_A..Z and 0..9 match ASCII, so Player/hotkeys keep working.
  if (key >= 0 && key < 256) {
    const bool pressed = (action == GLFW_PRESS);
    input.key[key] = pressed;
    if (pressed) {
      input.key_press[key] = true;
    }
  }

  if (key == GLFW_KEY_ESCAPE && action == GLFW_PRESS) {
    glfwSetWindowShouldClose(window, GLFW_TRUE);
    return;
  }

  // Alt+Enter toggles fullscreen (WM_SYSKEYDOWN + VK_RETURN)
  if (key == GLFW_KEY_ENTER && action == GLFW_PRESS && (mods & GLFW_MOD_ALT)) {
    ToggleFullscreen();
  }
}

void Engine::OnCursorPos(double xpos, double ypos) {
  if (!cursorPosValid) {
    lastCursorX = xpos;
    lastCursorY = ypos;
    cursorPosValid = true;
    return;
  }

  const float dx = static_cast<float>(xpos - lastCursorX);
  const float dy = static_cast<float>(ypos - lastCursorY);
  lastCursorX = xpos;
  lastCursorY = ypos;
  input.UpdateMouseMotion(dx, dy);
}

void Engine::OnMouseButton(int button, int action) {
  int mapped = -1;
  if (button == GLFW_MOUSE_BUTTON_LEFT) {
    mapped = 0;
  } else if (button == GLFW_MOUSE_BUTTON_MIDDLE) {
    mapped = 1;
  } else if (button == GLFW_MOUSE_BUTTON_RIGHT) {
    mapped = 2;
  }
  if (mapped >= 0) {
    input.UpdateMouseButton(mapped, action == GLFW_PRESS);
  }
}
