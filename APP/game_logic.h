#ifndef APP_GAME_LOGIC_H_
#define APP_GAME_LOGIC_H_

#include "../LIB/STD_TYPES.h"

#define ROWS            6u
#define COLS            7u
#define WINDOW_SIZE     4u

#define EMPTY_PIECE     0u
#define HUMAN_PIECE     1u
#define AI_PIECE        2u

/* Score for a guaranteed win/loss. A small bonus/penalty equal to the
 * remaining search depth is added on top (see AlphaBeta in game_logic.c)
 * so the AI prefers the *fastest* win and the *slowest* loss, instead of
 * being indifferent between every winning line it can see.
 * GAME_SCORE_INF is only used to seed alpha/beta - it must stay further
 * from zero than GAME_SCORE_WIN plus the largest depth bonus possible
 * (up to 255, since depth is a u8), which the 2000-point margin covers. */
#define GAME_SCORE_WIN  30000
#define GAME_SCORE_INF  32000

/* ---------------------------------------------------------------------
 * Display layout for a 128x160 TFT, portrait orientation.
 * 7 columns * 18px = 126px, leaving a 1px margin each side.
 * One extra row (GAME_CURSOR_HEIGHT) is reserved above the board for the
 * column-select cursor drawn by game_ui.c.
 * 6 board rows * 18px = 108px -> board bottom lands at y=128,
 * leaving 32px of the 160px screen free for score/status text.
 * ------------------------------------------------------------------- */
#define TFT_WIDTH            128u
#define TFT_HEIGHT           160u
#define GAME_CELL_SIZE       18u
#define GAME_CURSOR_HEIGHT   18u
#define GAME_BOARD_ORIGIN_X  (u8)((TFT_WIDTH - (COLS * GAME_CELL_SIZE)) / 2u)
#define GAME_BOARD_ORIGIN_Y  (GAME_CURSOR_HEIGHT + 2u)

/* ---- Core Game Mechanics ---- */
void Game_vInitBoard(u8 A_u8Board[ROWS][COLS]);
u8   Game_u8IsValidLocation(u8 A_u8Board[ROWS][COLS], u8 A_u8Col);
s8   Game_s8GetNextOpenRow(u8 A_u8Board[ROWS][COLS], u8 A_u8Col);
void Game_vDropPiece(u8 A_u8Board[ROWS][COLS], u8 A_u8Row, u8 A_u8Col, u8 A_u8Piece);

/* Fast, localized win check: only looks through the piece that was just
 * dropped at (A_u8Row, A_u8Col), instead of rescanning the whole board.
 *
 * IMPORTANT: call this right after every Game_vDropPiece() (human move
 * AND AI move), passing the row Game_s8GetNextOpenRow() gave you. It
 * replaces the old full-board Game_u8CheckWin(board, piece) function -
 * it relies on the board having been non-terminal *before* this move,
 * which is always true if you check after every single move. */
u8 Game_u8CheckWinAt(u8 A_u8Board[ROWS][COLS], u8 A_u8Row, u8 A_u8Col, u8 A_u8Piece);

/* Terminal-node test used by the AI search - also O(1) thanks to the
 * last-move info, instead of scanning the whole board every node. */
u8 Game_u8IsTerminalNode(u8 A_u8Board[ROWS][COLS], u8 A_u8LastRow, u8 A_u8LastCol, u8 A_u8LastPiece);

/* ---- AI ---- */
u8 Game_u8GetBestMove(u8 A_u8Board[ROWS][COLS], u8 A_u8Depth);

#endif /* APP_GAME_LOGIC_H_ */
