#include "Input.h"
#include "GameHeader.h"
#include <cstring>

Input::Input() {
  memset(this, 0, sizeof(Input));
}

void Input::EndFrame() {
  memset(key_press, 0, sizeof(key_press));
  memset(mouse_button_press, 0, sizeof(mouse_button_press));
  mouse_dx = mouse_dx * GH_MOUSE_SMOOTH + mouse_ddx * (1.0f - GH_MOUSE_SMOOTH);
  mouse_dy = mouse_dy * GH_MOUSE_SMOOTH + mouse_ddy * (1.0f - GH_MOUSE_SMOOTH);
  mouse_ddx = 0.0f;
  mouse_ddy = 0.0f;
}

void Input::UpdateMouseMotion(float dx, float dy) {
  mouse_ddx += dx;
  mouse_ddy += dy;
}

void Input::UpdateMouseButton(int button, bool pressed) {
  if (button < 0 || button > 2) {
    return;
  }
  if (pressed) {
    mouse_button[button] = true;
    mouse_button_press[button] = true;
  } else {
    mouse_button[button] = false;
  }
}
