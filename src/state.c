/* The state of the game, in main memory, where the rules and the view both read it. */
#include "rules/rules.h"

state_t s;
uint8_t maze[24 * 32], rom_row[32];
uint8_t test_level, test_lives = 3;
