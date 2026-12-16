#include "game_logic.h"

/* Center-first column order. Alpha-beta prunes far more branches when the
 * strongest moves (center columns, statistically) are tried first, so the
 * AI reaches the same effective strength for fewer nodes visited - or a
 * deeper search for the same CPU budget. Written out for COLS == 7. */
static const u8 COLUMN_ORDER[COLS] = {3, 2, 4, 1, 5, 0, 6};

void Game_vInitBoard(u8 A_u8Board[ROWS][COLS]) {
    for(u8 r = 0; r < ROWS; r++) {
        for(u8 c = 0; c < COLS; c++) {
            A_u8Board[r][c] = EMPTY_PIECE;
        }
    }
}

u8 Game_u8IsValidLocation(u8 A_u8Board[ROWS][COLS], u8 A_u8Col) {
    return A_u8Board[0][A_u8Col] == EMPTY_PIECE;
}

s8 Game_s8GetNextOpenRow(u8 A_u8Board[ROWS][COLS], u8 A_u8Col) {
    for(s8 r = (s8)ROWS - 1; r >= 0; r--) {
        if(A_u8Board[r][A_u8Col] == EMPTY_PIECE) {
            return r;
        }
    }
    return -1;
}

void Game_vDropPiece(u8 A_u8Board[ROWS][COLS], u8 A_u8Row, u8 A_u8Col, u8 A_u8Piece) {
    A_u8Board[A_u8Row][A_u8Col] = A_u8Piece;
}

/* Walks one direction from (row, col), one step past the start cell,
 * counting matching pieces. Used by Game_u8CheckWinAt below. */
static u8 CountDirection(u8 A_u8Board[ROWS][COLS], u8 A_u8Row, u8 A_u8Col, s8 A_s8DRow, s8 A_s8DCol, u8 A_u8Piece) {
    u8 count = 0;
    s8 r = (s8)A_u8Row + A_s8DRow;
    s8 c = (s8)A_u8Col + A_s8DCol;

    while(r >= 0 && r < (s8)ROWS && c >= 0 && c < (s8)COLS && A_u8Board[r][c] == A_u8Piece) {
        count++;
        r += A_s8DRow;
        c += A_s8DCol;
    }
    return count;
}

/* One entry per axis: horizontal, vertical, and the two diagonals.
 * Looping over this table (instead of writing out all 8 CountDirection
 * calls by hand) keeps only one copy of the call-site code in flash. */
static const s8 AXIS_DROW[4] = {0, 1, 1,  1};
static const s8 AXIS_DCOL[4] = {1, 0, 1, -1};

u8 Game_u8CheckWinAt(u8 A_u8Board[ROWS][COLS], u8 A_u8Row, u8 A_u8Col, u8 A_u8Piece) {
    for(u8 i = 0; i < 4; i++) {
        s8 dr = AXIS_DROW[i];
        s8 dc = AXIS_DCOL[i];
        u8 count = 1u + CountDirection(A_u8Board, A_u8Row, A_u8Col, dr, dc, A_u8Piece)
                       + CountDirection(A_u8Board, A_u8Row, A_u8Col, (s8)-dr, (s8)-dc, A_u8Piece);
        if(count >= 4u) return 1;
    }
    return 0;
}

u8 Game_u8IsTerminalNode(u8 A_u8Board[ROWS][COLS], u8 A_u8LastRow, u8 A_u8LastCol, u8 A_u8LastPiece) {
    if(Game_u8CheckWinAt(A_u8Board, A_u8LastRow, A_u8LastCol, A_u8LastPiece)) {
        return 1;
    }
    for(u8 c = 0; c < COLS; c++) {
        if(A_u8Board[0][c] == EMPTY_PIECE) {
            return 0;
        }
    }
    return 1;
}

static s32 EvaluateWindow(u8 p1, u8 p2, u8 p3, u8 p4, u8 piece) {
    u8 opp = (piece == AI_PIECE) ? HUMAN_PIECE : AI_PIECE;
    u8 pc = 0, ec = 0, oc = 0;
    u8 window[4] = {p1, p2, p3, p4};

    for(u8 i = 0; i < 4; i++) {
        if(window[i] == piece) pc++;
        else if(window[i] == EMPTY_PIECE) ec++;
        else if(window[i] == opp) oc++;
    }

    s32 score = 0;
    if(pc == 4) score += 100;
    else if(pc == 3 && ec == 1) score += 5;
    else if(pc == 2 && ec == 2) score += 2;

    if(oc == 3 && ec == 1) score -= 4;

    return score;
}

static s32 ScorePosition(u8 A_u8Board[ROWS][COLS], u8 A_u8Piece) {
    s32 score = 0;

    u8 center_count = 0;
    for(u8 r = 0; r < ROWS; r++) {
        if(A_u8Board[r][COLS/2] == A_u8Piece) center_count++;
    }
    score += center_count * 3;

    for(u8 r = 0; r < ROWS; r++) {
        for(u8 c = 0; c < COLS - 3; c++) {
            score += EvaluateWindow(A_u8Board[r][c], A_u8Board[r][c+1], A_u8Board[r][c+2], A_u8Board[r][c+3], A_u8Piece);
        }
    }

    for(u8 c = 0; c < COLS; c++) {
        for(u8 r = 0; r < ROWS - 3; r++) {
            score += EvaluateWindow(A_u8Board[r][c], A_u8Board[r+1][c], A_u8Board[r+2][c], A_u8Board[r+3][c], A_u8Piece);
        }
    }

    for(u8 r = 0; r < ROWS - 3; r++) {
        for(u8 c = 0; c < COLS - 3; c++) {
            score += EvaluateWindow(A_u8Board[r][c], A_u8Board[r+1][c+1], A_u8Board[r+2][c+2], A_u8Board[r+3][c+3], A_u8Piece);
        }
    }

    for(u8 r = 0; r < ROWS - 3; r++) {
        for(u8 c = 3; c < COLS; c++) {
            score += EvaluateWindow(A_u8Board[r][c], A_u8Board[r+1][c-1], A_u8Board[r+2][c-2], A_u8Board[r+3][c-3], A_u8Piece);
        }
    }

    return score;
}

static s32 AlphaBeta(u8 A_u8Board[ROWS][COLS], u8 A_u8LastRow, u8 A_u8LastCol, u8 A_u8LastPiece,
                      u8 A_u8Depth, s32 A_s32Alpha, s32 A_s32Beta, u8 A_u8IsMaximizing) {
    if(Game_u8IsTerminalNode(A_u8Board, A_u8LastRow, A_u8LastCol, A_u8LastPiece)) {
        if(Game_u8CheckWinAt(A_u8Board, A_u8LastRow, A_u8LastCol, A_u8LastPiece)) {
            /* +/- A_u8Depth: a win found with more depth left over happened
             * sooner, so it outscores a win only barely reached at depth 0 -
             * this is what makes the AI grab an immediate win instead of
             * shrugging between several moves that all eventually win. */
            return (A_u8LastPiece == AI_PIECE) ? (GAME_SCORE_WIN + A_u8Depth) : -(GAME_SCORE_WIN + A_u8Depth);
        }
        return 0; /* board full: draw */
    }
    if(A_u8Depth == 0) {
        return ScorePosition(A_u8Board, AI_PIECE) - ScorePosition(A_u8Board, HUMAN_PIECE);
    }

    if(A_u8IsMaximizing) {
        s32 value = -GAME_SCORE_INF;
        for(u8 i = 0; i < COLS; i++) {
            u8 c = COLUMN_ORDER[i];
            if(Game_u8IsValidLocation(A_u8Board, c)) {
                s8 row = Game_s8GetNextOpenRow(A_u8Board, c);
                A_u8Board[row][c] = AI_PIECE;

                s32 new_score = AlphaBeta(A_u8Board, (u8)row, c, AI_PIECE, A_u8Depth - 1, A_s32Alpha, A_s32Beta, 0);

                A_u8Board[row][c] = EMPTY_PIECE; /* UNDO! backtrack, no board copies */

                if(new_score > value) value = new_score;
                if(value > A_s32Alpha) A_s32Alpha = value;
                if(A_s32Alpha >= A_s32Beta) break;
            }
        }
        return value;
    } else {
        s32 value = GAME_SCORE_INF;
        for(u8 i = 0; i < COLS; i++) {
            u8 c = COLUMN_ORDER[i];
            if(Game_u8IsValidLocation(A_u8Board, c)) {
                s8 row = Game_s8GetNextOpenRow(A_u8Board, c);
                A_u8Board[row][c] = HUMAN_PIECE;

                s32 new_score = AlphaBeta(A_u8Board, (u8)row, c, HUMAN_PIECE, A_u8Depth - 1, A_s32Alpha, A_s32Beta, 1);

                A_u8Board[row][c] = EMPTY_PIECE;

                if(new_score < value) value = new_score;
                if(value < A_s32Beta) A_s32Beta = value;
                if(A_s32Alpha >= A_s32Beta) break;
            }
        }
        return value;
    }
}

u8 Game_u8GetBestMove(u8 A_u8Board[ROWS][COLS], u8 A_u8Depth) {
    u8 best_col = 0;
    s32 best_score = -GAME_SCORE_INF;
    s32 alpha = -GAME_SCORE_INF;
    s32 beta  =  GAME_SCORE_INF;

    if(A_u8Depth == 0) A_u8Depth = 1; /* guard against an accidental 0-depth call */

    for(u8 c = 0; c < COLS; c++) {
        if(Game_u8IsValidLocation(A_u8Board, c)) {
            best_col = c; /* fallback: first legal column */
            break;
        }
    }

    for(u8 i = 0; i < COLS; i++) {
        u8 c = COLUMN_ORDER[i];
        if(Game_u8IsValidLocation(A_u8Board, c)) {
            s8 row = Game_s8GetNextOpenRow(A_u8Board, c);
            A_u8Board[row][c] = AI_PIECE;

            s32 score = AlphaBeta(A_u8Board, (u8)row, c, AI_PIECE, A_u8Depth - 1, alpha, beta, 0);

            A_u8Board[row][c] = EMPTY_PIECE;

            if(score > best_score) {
                best_score = score;
                best_col = c;
            }
            if(best_score > alpha) alpha = best_score;
        }
    }
    return best_col;
}
