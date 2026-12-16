#include "input.h"

#include "raylib.h"

#define GAMEPAD          0
#define STICK_DEADZONE   0.35f

static bool has_gamepad(void) {
    return IsGamepadAvailable(GAMEPAD);
}

static bool pad_down(int button) {
    return has_gamepad() && IsGamepadButtonDown(GAMEPAD, button);
}

static bool pad_pressed(int button) {
    return has_gamepad() && IsGamepadButtonPressed(GAMEPAD, button);
}

player_input_t input_player(void) {
    player_input_t input = { 0 };

    input.left  = IsKeyDown(KEY_LEFT)  || IsKeyDown(KEY_A);
    input.right = IsKeyDown(KEY_RIGHT) || IsKeyDown(KEY_D);
    input.up    = IsKeyDown(KEY_UP)    || IsKeyDown(KEY_W);
    input.down  = IsKeyDown(KEY_DOWN)  || IsKeyDown(KEY_S);
    input.fire  = IsKeyDown(KEY_SPACE) || IsKeyDown(KEY_J) || IsKeyDown(KEY_Z);

    if (has_gamepad()) {
        float x = GetGamepadAxisMovement(GAMEPAD, GAMEPAD_AXIS_LEFT_X);
        float y = GetGamepadAxisMovement(GAMEPAD, GAMEPAD_AXIS_LEFT_Y);

        input.left  = input.left  || x < -STICK_DEADZONE || pad_down(GAMEPAD_BUTTON_LEFT_FACE_LEFT);
        input.right = input.right || x >  STICK_DEADZONE || pad_down(GAMEPAD_BUTTON_LEFT_FACE_RIGHT);
        input.up    = input.up    || y < -STICK_DEADZONE || pad_down(GAMEPAD_BUTTON_LEFT_FACE_UP);
        input.down  = input.down  || y >  STICK_DEADZONE || pad_down(GAMEPAD_BUTTON_LEFT_FACE_DOWN);
        input.fire  = input.fire  || pad_down(GAMEPAD_BUTTON_RIGHT_FACE_DOWN) || pad_down(GAMEPAD_BUTTON_RIGHT_TRIGGER_2);
    }
    return input;
}

bool input_menu_up(void) {
    return IsKeyPressed(KEY_UP) || IsKeyPressed(KEY_W) || pad_pressed(GAMEPAD_BUTTON_LEFT_FACE_UP);
}

bool input_menu_down(void) {
    return IsKeyPressed(KEY_DOWN) || IsKeyPressed(KEY_S) || pad_pressed(GAMEPAD_BUTTON_LEFT_FACE_DOWN);
}

bool input_confirm(void) {
    return IsKeyPressed(KEY_ENTER) || IsKeyPressed(KEY_KP_ENTER) || IsKeyPressed(KEY_SPACE) ||
           pad_pressed(GAMEPAD_BUTTON_RIGHT_FACE_DOWN) || pad_pressed(GAMEPAD_BUTTON_MIDDLE_RIGHT);
}

bool input_pause(void) {
    return IsKeyPressed(KEY_P) || IsKeyPressed(KEY_ESCAPE) || pad_pressed(GAMEPAD_BUTTON_MIDDLE_RIGHT);
}

bool input_back(void) {
    return IsKeyPressed(KEY_ESCAPE) || pad_pressed(GAMEPAD_BUTTON_RIGHT_FACE_RIGHT);
}

bool input_toggle_music(void) {
    return IsKeyPressed(KEY_M);
}
