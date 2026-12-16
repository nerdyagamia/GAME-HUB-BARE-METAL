#ifndef APP_GAME_UI_H_
#define APP_GAME_UI_H_

#include "game_logic.h"

/* Pass the active color (Yellow or Red) when initializing and moving */
void Game_vCursorInit(u16 A_u16Color);
void Game_vCursorMoveLeft(u16 A_u16Color);
void Game_vCursorMoveRight(u16 A_u16Color);

/* Instantly updates the hovering cursor color when the turn switches */
void Game_vUpdateCursorColor(u16 A_u16Color);

u8 Game_u8CursorGetColumn(void);

#endif /* APP_GAME_UI_H_ */
