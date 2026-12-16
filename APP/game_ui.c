#include "game_ui.h"

extern void LCD_vFillRect(u16 A_u16X, u16 A_u16Y, u16 A_u16W, u16 A_u16H, u16 A_u16Color);

#define COLOR_BACKGROUND   0x0000u

static u8 s_u8CursorCol = COLS / 2;

static void DrawCursorAt(u8 A_u8Col, u16 A_u16Color) {
    u16 x = (u16)(GAME_BOARD_ORIGIN_X + (A_u8Col * GAME_CELL_SIZE));
    LCD_vFillRect(x, 0, GAME_CELL_SIZE, GAME_CURSOR_HEIGHT, A_u16Color);
}

void Game_vCursorInit(u16 A_u16Color) {
    s_u8CursorCol = COLS / 2;
    DrawCursorAt(s_u8CursorCol, A_u16Color);
}

void Game_vCursorMoveLeft(u16 A_u16Color) {
    if(s_u8CursorCol > 0) {
        DrawCursorAt(s_u8CursorCol, COLOR_BACKGROUND);
        s_u8CursorCol--;
        DrawCursorAt(s_u8CursorCol, A_u16Color);
    }
}

void Game_vCursorMoveRight(u16 A_u16Color) {
    if(s_u8CursorCol < COLS - 1) {
        DrawCursorAt(s_u8CursorCol, COLOR_BACKGROUND);
        s_u8CursorCol++;
        DrawCursorAt(s_u8CursorCol, A_u16Color);
    }
}

void Game_vUpdateCursorColor(u16 A_u16Color) {
    DrawCursorAt(s_u8CursorCol, A_u16Color);
}

u8 Game_u8CursorGetColumn(void) {
    return s_u8CursorCol;
}
