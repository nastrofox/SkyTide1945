#ifndef INPUT_H
#define INPUT_H

#include <stdbool.h>
#include "entities.h"

player_input_t input_player(void);

bool input_menu_up(void);
bool input_menu_down(void);
bool input_confirm(void);
bool input_pause(void);
bool input_back(void);
bool input_toggle_music(void);

#endif
