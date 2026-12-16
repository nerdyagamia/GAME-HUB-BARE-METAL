#include "../LIB/STD_TYPES.h"
#include "../LIB/BIT_MATH.h"

#include "../MCAL/RCC/RCC_int.h"
#include "../MCAL/GPIO/GPIO_int.h"
#include "../MCAL/SPI/SPI_int.h"
#include "../MCAL/SYSTICK/SYSTICK_int.h"
#include "../MCAL/UART/UART_int.h"

#include "../HAL/TFT/TFT_int.h"
#include "../APP/game_logic.h"
#include "../APP/game_ui.h"

/* --- Hardware Button Macros --- */
#define PIN_BTN_LEFT    GPIO_PIN3
#define PIN_BTN_RIGHT   GPIO_PIN2
#define PIN_BTN_DROP    GPIO_PIN4

/* --- Colors (RGB565) --- */
#define COLOR_BG        0x0000u
#define COLOR_BOARD     0x001Fu
#define COLOR_EMPTY     0xef5du
#define COLOR_P1        0xFFE0u /* Yellow */
#define COLOR_P2        0xF800u /* Red */
#define COLOR_DIM       0x7BEFu
#define COLOR_SI_SHIP   0x07E0u /* Green */
#define COLOR_SI_ALIEN  0xF800u /* Red */
#define COLOR_SI_LASER  0xFFE0u /* Yellow */
#define COLOR_SI_BOMB   0xF800u /* Red */
#define COLOR_STAR      0xFFFFu /* White */
#define COLOR_CYAN      0x07FFu

/* --- State Machine Definitions --- */
#define STATE_MASTER_MENU    0
#define STATE_C4_MENU        1
#define STATE_C4_PLAYING     2
#define STATE_C4_SCORE       3
#define STATE_SI_PLAYING     4
#define STATE_SI_SCORE       5
#define STATE_TETRIS_PLAYING 6
#define STATE_TETRIS_SCORE   7

#define SELECT_SI            0
#define SELECT_C4            1
#define SELECT_TETRIS        2

/* Macros for Connect 4 Sub-Menu */
#define SELECT_LEFT          0
#define SELECT_RIGHT         1

/* --- Global State --- */
static u8 G_u8GameState = STATE_MASTER_MENU;
static u8 G_u8MenuSelection = SELECT_SI;

/* Connect 4 Variables */
static u8 G_u8Board[ROWS][COLS];
static u8 G_u8CurrentPlayer = HUMAN_PIECE;
static u8 G_u8GameMode = SELECT_LEFT;
static u8 G_u8ScoreYellow = 0;
static u8 G_u8ScoreRed = 0;

/* Space Invaders Variables */
static u8  SI_PlayerX = 56;
static s16 SI_BulletX = -1, SI_BulletY = -1;
static s16 SI_AlienBombX = -1, SI_AlienBombY = -1;
static u8  SI_Aliens[3][4];
static u8  SI_AlienBaseX = 10, SI_AlienBaseY = 25;
static s8  SI_AlienDir = 2;
static u8  SI_Tick = 0;
static u8  SI_AliensAlive = 12;
static u8  SI_Lives = 3;
static u16 SI_Score = 0;
static u16 SI_RNG = 1234;
static u8  SI_StarsX[10];
static u8  SI_StarsY[10];

/* --- Tetris Variables & Assets --- */
static u8  T_Board[20][10] = {0};
static s8  T_PieceX, T_PieceY;
static u8  T_PieceID, T_PieceRot;
static u16 T_Score = 0;
static u8  T_Tick = 0;
static u8  T_LastCmd = 0;

static const u16 T_SHAPES[7][4] = {
    {0x0F00, 0x2222, 0x00F0, 0x4444},
    {0x44C0, 0x8E00, 0x6440, 0x0E20},
    {0x4460, 0x0E80, 0xC440, 0x2E00},
    {0xCC00, 0xCC00, 0xCC00, 0xCC00},
    {0x06C0, 0x8C40, 0x6C00, 0x4620},
    {0x0E40, 0x4C40, 0x4E00, 0x4640},
    {0x0C60, 0x4C80, 0xC600, 0x2640}
};

static const u16 T_COLORS[7] = {
    0x07FF, 0x001F, 0xFC00, 0xFFE0, 0x07E0, 0x8010, 0xF800
};

/* --- 3x5 Pixel Font Bitmaps --- */
#define GLYPH_0 0x7B6F
#define GLYPH_1 0x2C97
#define GLYPH_2 0x73E7
#define GLYPH_3 0x73CF
#define GLYPH_4 0x5BC9
#define GLYPH_5 0x79CF
#define GLYPH_6 0x79EF
#define GLYPH_7 0x7292
#define GLYPH_8 0x7BEF
#define GLYPH_9 0x7BCF
#define GLYPH_A 0x7BED
#define GLYPH_P 0x7BE4
#define GLYPH_S 0x79CF
#define GLYPH_C 0x7927
#define GLYPH_T 0x7492

static const u16 NUM_GLYPHS[10] = {GLYPH_0, GLYPH_1, GLYPH_2, GLYPH_3, GLYPH_4,
                                   GLYPH_5, GLYPH_6, GLYPH_7, GLYPH_8, GLYPH_9};

/* ---------------------------------------------------------------------
 * Graphics Helpers (WITH 180-DEGREE SOFTWARE FLIP)
 * ------------------------------------------------------------------- */
void LCD_vFillRect(u16 A_u16X, u16 A_u16Y, u16 A_u16W, u16 A_u16H, u16 A_u16Color) {
    u16 inverted_X = 128 - A_u16X - A_u16W;
    u16 inverted_Y = 160 - A_u16Y - A_u16H;
    HTFT_vSetXPos(inverted_X, inverted_X + A_u16W - 1u);
    HTFT_vSetYPos(inverted_Y, inverted_Y + A_u16H - 1u);
    HTFT_vFillRectangle(A_u16Color);
}

static void DrawGlyph(u16 x, u16 y, u16 glyph, u16 color, u8 scale) {
    for(s8 i = 14; i >= 0; i--) {
        if((glyph >> i) & 1) {
            u8 row = (14 - i) / 3;
            u8 col = (14 - i) % 3;
            LCD_vFillRect(x + (col * scale), y + (row * scale), scale, scale, color);
        }
    }
}

static void DrawNumber(u16 x, u16 y, u16 num, u16 color, u8 scale) {
    u8 digits[5];
    u8 count = 0;
    if (num == 0) { DrawGlyph(x, y, NUM_GLYPHS[0], color, scale); return; }
    u16 temp = num;
    while(temp > 0 && count < 5) {
        digits[count] = temp % 10;
        temp /= 10;
        count++;
    }
    for(u8 i = 0; i < count; i++) {
        DrawGlyph(x + (i * 4 * scale), y, NUM_GLYPHS[digits[count - 1 - i]], color, scale);
    }
}

/* ---------------------------------------------------------------------
 * Tetris Engine
 * ------------------------------------------------------------------- */
void T_DrawCell(s8 r, s8 c, u16 color) {
    if(r < 0) return;
    LCD_vFillRect(34 + (c * 6), 20 + (r * 6), 5, 5, color);
}

void T_DrawPiece(s8 x, s8 y, u8 id, u8 rot, u16 color) {
    u16 shape = T_SHAPES[id][rot];
    for(u8 r = 0; r < 4; r++) {
        for(u8 c = 0; c < 4; c++) {
            if((shape >> (15 - (r * 4 + c))) & 1) {
                T_DrawCell(y + r, x + c, color);
            }
        }
    }
}

u8 T_CheckCollision(s8 cx, s8 cy, u8 id, u8 rot) {
    u16 shape = T_SHAPES[id][rot];
    for(u8 r = 0; r < 4; r++) {
        for(u8 c = 0; c < 4; c++) {
            if((shape >> (15 - (r * 4 + c))) & 1) {
                s8 nx = cx + c;
                s8 ny = cy + r;
                if(nx < 0 || nx >= 10 || ny >= 20) return 1;
                if(ny >= 0 && T_Board[ny][nx]) return 1;
            }
        }
    }
    return 0;
}

void T_LockPiece(void) {
    u16 shape = T_SHAPES[T_PieceID][T_PieceRot];
    for(u8 r = 0; r < 4; r++) {
        for(u8 c = 0; c < 4; c++) {
            if((shape >> (15 - (r * 4 + c))) & 1) {
                s8 ny = T_PieceY + r;
                s8 nx = T_PieceX + c;
                if(ny >= 0 && ny < 20 && nx >= 0 && nx < 10) {
                    T_Board[ny][nx] = T_PieceID + 1;
                }
            }
        }
    }
}

void T_DrawBoard(void) {
    LCD_vFillRect(0, 0, 128, 160, COLOR_BG);
    LCD_vFillRect(32, 18, 2, 124, COLOR_DIM);
    LCD_vFillRect(94, 18, 2, 124, COLOR_DIM);
    LCD_vFillRect(32, 142, 64, 2, COLOR_DIM);
    DrawNumber(5, 5, T_Score, COLOR_STAR, 1);

    for(u8 r = 0; r < 20; r++) {
        for(u8 c = 0; c < 10; c++) {
            if(T_Board[r][c]) {
                T_DrawCell(r, c, T_COLORS[T_Board[r][c] - 1]);
            }
        }
    }
}

void T_ClearLines(void) {
    u8 linesCleared = 0;
    for(s8 r = 19; r >= 0; r--) {
        u8 full = 1;
        for(u8 c = 0; c < 10; c++) {
            if(T_Board[r][c] == 0) { full = 0; break; }
        }
        if(full) {
            linesCleared++;
            for(s8 rr = r; rr > 0; rr--) {
                for(u8 c = 0; c < 10; c++) T_Board[rr][c] = T_Board[rr-1][c];
            }
            for(u8 c = 0; c < 10; c++) T_Board[0][c] = 0;
            r++;
        }
    }
    if(linesCleared) {
        T_Score += linesCleared * 10;
        T_DrawBoard();
    }
}

u8 T_SpawnPiece(void) {
    SI_RNG = (SI_RNG * 32719 + 3) % 32749;
    T_PieceID = SI_RNG % 7;
    T_PieceRot = 0;
    T_PieceX = 3;
    T_PieceY = -2;
    if(T_CheckCollision(T_PieceX, T_PieceY, T_PieceID, T_PieceRot)) return 0;
    return 1;
}

/* ---------------------------------------------------------------------
 * Menus & Other Games
 * ------------------------------------------------------------------- */
static void RenderMasterMenu(void) {
    HTFT_vFillBackgroundColor(COLOR_BG);

    u16 cSI = (G_u8MenuSelection == SELECT_SI) ? COLOR_SI_SHIP : COLOR_DIM;
    u16 cC4 = (G_u8MenuSelection == SELECT_C4) ? COLOR_P1 : COLOR_DIM;
    u16 cT  = (G_u8MenuSelection == SELECT_TETRIS) ? COLOR_CYAN : COLOR_DIM;

    DrawGlyph(15, 50, GLYPH_S, cSI, 5);
    DrawGlyph(55, 50, GLYPH_C, cC4, 5);
    DrawGlyph(95, 50, GLYPH_T, cT, 5);

    if(G_u8MenuSelection == SELECT_SI) LCD_vFillRect(15, 85, 15, 4, COLOR_SI_SHIP);
    if(G_u8MenuSelection == SELECT_C4) LCD_vFillRect(55, 85, 15, 4, COLOR_P1);
    if(G_u8MenuSelection == SELECT_TETRIS) LCD_vFillRect(95, 85, 15, 4, COLOR_CYAN);
}

static void RenderC4Menu(void) {
    HTFT_vFillBackgroundColor(COLOR_BG);
    u16 color2P = (G_u8MenuSelection == SELECT_LEFT) ? COLOR_P1 : COLOR_DIM;
    u16 colorAI = (G_u8MenuSelection == SELECT_RIGHT) ? COLOR_P2 : COLOR_DIM;

    DrawGlyph(30, 50, GLYPH_2, color2P, 5);
    DrawGlyph(50, 50, GLYPH_P, color2P, 5);
    DrawGlyph(90, 50, GLYPH_A, colorAI, 5);

    if(G_u8MenuSelection == SELECT_LEFT) LCD_vFillRect(28, 85, 38, 4, COLOR_P1);
    if(G_u8MenuSelection == SELECT_RIGHT) LCD_vFillRect(88, 85, 19, 4, COLOR_P2);
}

static void DrawSlot(u8 row, u8 col, u16 color) {
    u16 xStart = GAME_BOARD_ORIGIN_X + (col * GAME_CELL_SIZE) + 2u;
    u16 yStart = GAME_BOARD_ORIGIN_Y + (row * GAME_CELL_SIZE) + 2u;
    u16 size   = GAME_CELL_SIZE - 4u;
    LCD_vFillRect(xStart, yStart, size, size, color);
}

static void RenderFullBoard(void) {
    LCD_vFillRect(GAME_BOARD_ORIGIN_X, GAME_BOARD_ORIGIN_Y,
                  COLS * GAME_CELL_SIZE, ROWS * GAME_CELL_SIZE, COLOR_BOARD);

    for(u8 r = 0; r < ROWS; r++) {
        for(u8 c = 0; c < COLS; c++) {
            u16 color = COLOR_EMPTY;
            if(G_u8Board[r][c] == HUMAN_PIECE) color = COLOR_P1;
            else if(G_u8Board[r][c] == AI_PIECE) color = COLOR_P2;
            DrawSlot(r, c, color);
        }
    }
}

static void SI_DrawHUD(void) {
    LCD_vFillRect(0, 0, 128, 15, COLOR_BG);

    /* NEW: On-Screen TFT Health Bar (3 Green Blocks) */
    for(u8 i = 0; i < SI_Lives; i++) {
        LCD_vFillRect(5 + (i * 12), 4, 8, 6, COLOR_SI_SHIP);
    }

    DrawNumber(85, 2, SI_Score, COLOR_P1, 2);
}

static void SI_InitWave(void) {
    SI_BulletY = -1;
    SI_AlienBombY = -1;
    SI_AlienBaseX = (SI_RNG % 30) + 5;
    SI_AlienBaseY = 25;
    SI_AlienDir = (SI_RNG % 2 == 0) ? 2 : -2;

    SI_AliensAlive = 0;
    for(u8 r = 0; r < 3; r++) {
        for(u8 c = 0; c < 4; c++) {
            if ((SI_RNG % 10) > 2) {
                SI_Aliens[r][c] = 1;
                SI_AliensAlive++;
            } else {
                SI_Aliens[r][c] = 0;
            }
            SI_RNG = (SI_RNG * 32719 + 3) % 32749;
        }
    }

    if(SI_AliensAlive == 0) { SI_Aliens[0][0] = 1; SI_AliensAlive = 1; }

    HTFT_vFillBackgroundColor(COLOR_BG);
    SI_DrawHUD();
    LCD_vFillRect(SI_PlayerX, 140, 15, 6, COLOR_SI_SHIP);
}

static void SI_InitGame(void) {
    SI_Lives = 3;
    SI_Score = 0;
    SI_PlayerX = 56;
    for(u8 i = 0; i < 10; i++) {
        SI_StarsX[i] = SI_RNG % 127;
        SI_StarsY[i] = (SI_RNG % 140) + 15;
        SI_RNG = (SI_RNG * 32719 + 3) % 32749;
    }
    SI_InitWave();
}

static void SI_DrawAliens(u16 color) {
    for(u8 r = 0; r < 3; r++) {
        for(u8 c = 0; c < 4; c++) {
            if(SI_Aliens[r][c]) {
                LCD_vFillRect(SI_AlienBaseX + (c*22), SI_AlienBaseY + (r*18), 12, 8, color);
            }
        }
    }
}

/* ---------------------------------------------------------------------
 * Main Application Loop
 * ------------------------------------------------------------------- */
int main(void) {
    MRCC_vInit();
    MRCC_vEnableCLK(RCC_AHB1, GPIO_PORTA);
    MRCC_vEnableCLK(RCC_APB2, 12);
    MRCC_vEnableCLK(RCC_APB2, 4);

    /* SPI1 Pins */
    GPIOx_PinConfig_t SPI_Pins = {
        .Port = GPIO_PORTA, .Mode = GPIO_MODE_ALF, .AltFunc = GPIO_AF5,
        .Speed = GPIO_SPEED_HIGH, .OutputType = GPIO_OT_PUSHPULL, .PullType = GPIO_NO_PULL
    };
    SPI_Pins.Pin = GPIO_PIN5; MGPIO_vPinInit(&SPI_Pins);
    SPI_Pins.Pin = GPIO_PIN7; MGPIO_vPinInit(&SPI_Pins);

    /* USART1 Pins (PA9 = TX, PA10 = RX) */
    GPIOx_PinConfig_t Usart_Pins = {
        .Port = GPIO_PORTA, .Mode = GPIO_MODE_ALF, .AltFunc = 7,
        .Speed = GPIO_SPEED_HIGH, .OutputType = GPIO_OT_PUSHPULL, .PullType = GPIO_PULL_UP
    };
    Usart_Pins.Pin = GPIO_PIN9;  MGPIO_vPinInit(&Usart_Pins);
    Usart_Pins.Pin = GPIO_PIN10; MGPIO_vPinInit(&Usart_Pins);

    MUSART_vInit();

    /* Physical Buttons */
    GPIOx_PinConfig_t BtnCfg = {
        .Port = GPIO_PORTA, .Mode = GPIO_MODE_INPUT, .PullType = GPIO_PULL_UP
    };
    BtnCfg.Pin = PIN_BTN_LEFT;  MGPIO_vPinInit(&BtnCfg);
    BtnCfg.Pin = PIN_BTN_RIGHT; MGPIO_vPinInit(&BtnCfg);
    BtnCfg.Pin = PIN_BTN_DROP;  MGPIO_vPinInit(&BtnCfg);

    HTFT_vInit();
    RenderMasterMenu();

    while(1) {

        /* 1. Fetch Remote Wi-Fi Command via Custom UART Driver */
        u8 remoteCmd = 0;
        MUSART_vReceive_synch(&remoteCmd);

        /* 2. GLOBAL SOFT RESET CHECK */
        if((MGPIO_u8GetPinValue(GPIO_PORTA, PIN_BTN_LEFT) == GPIO_LOW &&
            MGPIO_u8GetPinValue(GPIO_PORTA, PIN_BTN_RIGHT) == GPIO_LOW)) {

            u8 hold_timer = 0;
            while(MGPIO_u8GetPinValue(GPIO_PORTA, PIN_BTN_LEFT) == GPIO_LOW &&
                  MGPIO_u8GetPinValue(GPIO_PORTA, PIN_BTN_RIGHT) == GPIO_LOW) {

                MSYSTICK_vSetDelay_ms(25);
                hold_timer++;

                if(hold_timer >= 20) {
                    G_u8GameState = STATE_MASTER_MENU;
                    RenderMasterMenu();
                    while(MGPIO_u8GetPinValue(GPIO_PORTA, PIN_BTN_LEFT) == GPIO_LOW ||
                          MGPIO_u8GetPinValue(GPIO_PORTA, PIN_BTN_RIGHT) == GPIO_LOW);
                    break;
                }
            }
            if(G_u8GameState == STATE_MASTER_MENU && hold_timer >= 20) continue;
        }

        /* ==================== MASTER MENU ==================== */
        if (G_u8GameState == STATE_MASTER_MENU) {
            MSYSTICK_vSetDelay_ms(15);
            SI_RNG++;

            if(MGPIO_u8GetPinValue(GPIO_PORTA, PIN_BTN_LEFT) == GPIO_LOW || remoteCmd == 'L') {
                MSYSTICK_vSetDelay_ms(25);
                if(MGPIO_u8GetPinValue(GPIO_PORTA, PIN_BTN_LEFT) == GPIO_LOW || remoteCmd == 'L') {
                    G_u8MenuSelection = (G_u8MenuSelection + 2) % 3;
                    RenderMasterMenu();
                    while(MGPIO_u8GetPinValue(GPIO_PORTA, PIN_BTN_LEFT) == GPIO_LOW);
                }
            }
            else if(MGPIO_u8GetPinValue(GPIO_PORTA, PIN_BTN_RIGHT) == GPIO_LOW || remoteCmd == 'R') {
                MSYSTICK_vSetDelay_ms(25);
                if(MGPIO_u8GetPinValue(GPIO_PORTA, PIN_BTN_RIGHT) == GPIO_LOW || remoteCmd == 'R') {
                    G_u8MenuSelection = (G_u8MenuSelection + 1) % 3;
                    RenderMasterMenu();
                    while(MGPIO_u8GetPinValue(GPIO_PORTA, PIN_BTN_RIGHT) == GPIO_LOW);
                }
            }
            else if(MGPIO_u8GetPinValue(GPIO_PORTA, PIN_BTN_DROP) == GPIO_LOW || remoteCmd == 'D') {
                MSYSTICK_vSetDelay_ms(25);
                if(MGPIO_u8GetPinValue(GPIO_PORTA, PIN_BTN_DROP) == GPIO_LOW || remoteCmd == 'D') {
                    if(G_u8MenuSelection == SELECT_SI) {
                        SI_InitGame();
                        G_u8GameState = STATE_SI_PLAYING;
                    } else if(G_u8MenuSelection == SELECT_C4) {
                        G_u8MenuSelection = SELECT_LEFT;
                        RenderC4Menu();
                        G_u8GameState = STATE_C4_MENU;
                    } else if(G_u8MenuSelection == SELECT_TETRIS) {
                        for(u8 r=0; r<20; r++) for(u8 c=0; c<10; c++) T_Board[r][c] = 0;
                        T_Score = 0;
                        T_SpawnPiece();
                        T_DrawBoard();
                        T_Tick = 0;
                        G_u8GameState = STATE_TETRIS_PLAYING;
                    }
                    while(MGPIO_u8GetPinValue(GPIO_PORTA, PIN_BTN_DROP) == GPIO_LOW);
                }
            }
        }

        /* ==================== CONNECT 4 MENU ==================== */
        else if (G_u8GameState == STATE_C4_MENU) {
            SI_RNG++;
            if(MGPIO_u8GetPinValue(GPIO_PORTA, PIN_BTN_LEFT) == GPIO_LOW || remoteCmd == 'L') {
                MSYSTICK_vSetDelay_ms(25);
                if(MGPIO_u8GetPinValue(GPIO_PORTA, PIN_BTN_LEFT) == GPIO_LOW || remoteCmd == 'L') {
                    G_u8MenuSelection = SELECT_LEFT; RenderC4Menu();
                    while(MGPIO_u8GetPinValue(GPIO_PORTA, PIN_BTN_LEFT) == GPIO_LOW);
                }
            }
            else if(MGPIO_u8GetPinValue(GPIO_PORTA, PIN_BTN_RIGHT) == GPIO_LOW || remoteCmd == 'R') {
                MSYSTICK_vSetDelay_ms(25);
                if(MGPIO_u8GetPinValue(GPIO_PORTA, PIN_BTN_RIGHT) == GPIO_LOW || remoteCmd == 'R') {
                    G_u8MenuSelection = SELECT_RIGHT; RenderC4Menu();
                    while(MGPIO_u8GetPinValue(GPIO_PORTA, PIN_BTN_RIGHT) == GPIO_LOW);
                }
            }
            else if(MGPIO_u8GetPinValue(GPIO_PORTA, PIN_BTN_DROP) == GPIO_LOW || remoteCmd == 'D') {
                MSYSTICK_vSetDelay_ms(25);
                if(MGPIO_u8GetPinValue(GPIO_PORTA, PIN_BTN_DROP) == GPIO_LOW || remoteCmd == 'D') {
                    G_u8GameMode = G_u8MenuSelection;
                    Game_vInitBoard(G_u8Board);
                    HTFT_vFillBackgroundColor(COLOR_BG);
                    RenderFullBoard();
                    Game_vCursorInit(COLOR_P1);
                    G_u8CurrentPlayer = HUMAN_PIECE;
                    G_u8GameState = STATE_C4_PLAYING;
                    while(MGPIO_u8GetPinValue(GPIO_PORTA, PIN_BTN_DROP) == GPIO_LOW);
                }
            }
        }

        /* ==================== SPACE INVADERS PLAYING ==================== */
        else if (G_u8GameState == STATE_SI_PLAYING) {
            MSYSTICK_vSetDelay_ms(15);
            SI_Tick++;

            if (SI_Tick % 2 == 0) {
                for(u8 i = 0; i < 10; i++) {
                    LCD_vFillRect(SI_StarsX[i], SI_StarsY[i], 1, 1, COLOR_BG);
                    SI_StarsY[i]++;
                    if(SI_StarsY[i] > 155) {
                        SI_StarsY[i] = 15;
                        SI_StarsX[i] = SI_RNG % 127;
                        SI_RNG = (SI_RNG * 32719 + 3) % 32749;
                    }
                    LCD_vFillRect(SI_StarsX[i], SI_StarsY[i], 1, 1, COLOR_STAR);
                }
            }

            if((MGPIO_u8GetPinValue(GPIO_PORTA, PIN_BTN_LEFT) == GPIO_LOW || remoteCmd == 'L') && SI_PlayerX > 2) {
                LCD_vFillRect(SI_PlayerX, 140, 15, 6, COLOR_BG);
                SI_PlayerX -= 2;
                LCD_vFillRect(SI_PlayerX, 140, 15, 6, COLOR_SI_SHIP);
            }
            else if((MGPIO_u8GetPinValue(GPIO_PORTA, PIN_BTN_RIGHT) == GPIO_LOW || remoteCmd == 'R') && SI_PlayerX < (128 - 17)) {
                LCD_vFillRect(SI_PlayerX, 140, 15, 6, COLOR_BG);
                SI_PlayerX += 2;
                LCD_vFillRect(SI_PlayerX, 140, 15, 6, COLOR_SI_SHIP);
            }

            if((MGPIO_u8GetPinValue(GPIO_PORTA, PIN_BTN_DROP) == GPIO_LOW || remoteCmd == 'D') && SI_BulletY < 0) {
                SI_BulletX = SI_PlayerX + 6;
                SI_BulletY = 135;
            }

            if(SI_BulletY >= 0) {
                LCD_vFillRect(SI_BulletX, SI_BulletY, 3, 6, COLOR_BG);
                SI_BulletY -= 5;
                if(SI_BulletY < 15) {
                    SI_BulletY = -1;
                }
                else {
                    LCD_vFillRect(SI_BulletX, SI_BulletY, 3, 6, COLOR_SI_LASER);
                    for(u8 r = 0; r < 3; r++) {
                        for(u8 c = 0; c < 4; c++) {
                            if(SI_Aliens[r][c]) {
                                u8 aX = SI_AlienBaseX + (c*22);
                                u8 aY = SI_AlienBaseY + (r*18);
                                if(SI_BulletX >= aX && SI_BulletX <= aX+12 && SI_BulletY >= aY && SI_BulletY <= aY+8) {
                                    SI_Aliens[r][c] = 0;
                                    SI_BulletY = -1;
                                    LCD_vFillRect(SI_BulletX, SI_BulletY+5, 3, 6, COLOR_BG);
                                    LCD_vFillRect(aX, aY, 12, 8, COLOR_BG);
                                    SI_AliensAlive--;
                                    SI_Score += 10;
                                    SI_DrawHUD();
                                }
                            }
                        }
                    }
                }
            }

            /* Increased bomb probability to 25% for a harder challenge */
            if(SI_AlienBombY < 0 && (SI_RNG % 100) < 25 && SI_AliensAlive > 0) {
                u8 randCol = SI_RNG % 4;
                for(s8 r = 2; r >= 0; r--) {
                    if(SI_Aliens[r][randCol]) {
                        SI_AlienBombX = SI_AlienBaseX + (randCol * 22) + 5;
                        SI_AlienBombY = SI_AlienBaseY + (r * 18) + 8;
                        break;
                    }
                }
                SI_RNG = (SI_RNG * 32719 + 3) % 32749;
            }

            if (SI_AlienBombY >= 0) {
                LCD_vFillRect(SI_AlienBombX, SI_AlienBombY, 2, 4, COLOR_BG);
                SI_AlienBombY += 3;

                if (SI_AlienBombX + 2 >= SI_PlayerX && SI_AlienBombX <= SI_PlayerX + 15 &&
                    SI_AlienBombY + 4 >= 140 && SI_AlienBombY <= 146) {
                    SI_AlienBombY = -1;
                    SI_Lives--;
                    HTFT_vFillBackgroundColor(COLOR_SI_BOMB);
                    MSYSTICK_vSetDelay_ms(200);
                    if (SI_Lives > 0) SI_InitWave();
                    else G_u8GameState = STATE_SI_SCORE;
                } else if (SI_AlienBombY > 160) {
                    SI_AlienBombY = -1;
                } else {
                    LCD_vFillRect(SI_AlienBombX, SI_AlienBombY, 2, 4, COLOR_SI_BOMB);
                }
            }

            if(SI_Tick % 4 == 0) {
                SI_DrawAliens(COLOR_BG);
                SI_AlienBaseX += SI_AlienDir;
                if(SI_AlienBaseX > 40 || SI_AlienBaseX < 2) {
                    SI_AlienDir = -SI_AlienDir;
                    SI_AlienBaseY += 5;
                }
                SI_DrawAliens(COLOR_SI_ALIEN);

                if(SI_AliensAlive == 0) {
                    MSYSTICK_vSetDelay_ms(500);
                    SI_InitWave();
                }
                else if(SI_AlienBaseY > 115) {
                    SI_Lives--;
                    HTFT_vFillBackgroundColor(COLOR_SI_ALIEN);
                    MSYSTICK_vSetDelay_ms(200);
                    if (SI_Lives > 0) SI_InitWave();
                    else G_u8GameState = STATE_SI_SCORE;
                }
            }
        }

        /* ==================== SPACE INVADERS SCORE SCREEN ==================== */
        else if (G_u8GameState == STATE_SI_SCORE) {
            HTFT_vFillBackgroundColor(COLOR_BG);
            DrawGlyph(55, 40, GLYPH_S, COLOR_SI_SHIP, 5);
            DrawNumber(35, 90, SI_Score, COLOR_P1, 4);
            MSYSTICK_vSetDelay_ms(4000);
            G_u8GameState = STATE_MASTER_MENU;
        }

        /* ==================== TETRIS PLAYING ==================== */
        else if (G_u8GameState == STATE_TETRIS_PLAYING) {
            MSYSTICK_vSetDelay_ms(15);
            T_Tick++;

            u8 currentCmd = 0;
            if(MGPIO_u8GetPinValue(GPIO_PORTA, PIN_BTN_LEFT) == GPIO_LOW || remoteCmd == 'L') currentCmd = 'L';
            else if(MGPIO_u8GetPinValue(GPIO_PORTA, PIN_BTN_RIGHT) == GPIO_LOW || remoteCmd == 'R') currentCmd = 'R';
            else if(MGPIO_u8GetPinValue(GPIO_PORTA, PIN_BTN_DROP) == GPIO_LOW || remoteCmd == 'D') currentCmd = 'D';

            u8 triggerMove = 0;
            if(currentCmd != 0) {
                if(currentCmd != T_LastCmd || T_Tick % 8 == 0) {
                    triggerMove = currentCmd;
                }
            }
            T_LastCmd = currentCmd;

            u8 moveY = (T_Tick % 25 == 0) ? 1 : 0;

            if(triggerMove || moveY) {
                T_DrawPiece(T_PieceX, T_PieceY, T_PieceID, T_PieceRot, COLOR_BG);

                if(triggerMove == 'D') {
                    if(!T_CheckCollision(T_PieceX, T_PieceY, T_PieceID, (T_PieceRot + 1) % 4)) {
                        T_PieceRot = (T_PieceRot + 1) % 4;
                    }
                }
                if(triggerMove == 'L') {
                    if(!T_CheckCollision(T_PieceX - 1, T_PieceY, T_PieceID, T_PieceRot)) T_PieceX--;
                }
                if(triggerMove == 'R') {
                    if(!T_CheckCollision(T_PieceX + 1, T_PieceY, T_PieceID, T_PieceRot)) T_PieceX++;
                }

                if(moveY) {
                    if(!T_CheckCollision(T_PieceX, T_PieceY + 1, T_PieceID, T_PieceRot)) {
                        T_PieceY++;
                    } else {
                        T_DrawPiece(T_PieceX, T_PieceY, T_PieceID, T_PieceRot, T_COLORS[T_PieceID]);
                        T_LockPiece();
                        T_ClearLines();
                        if(!T_SpawnPiece()) {
                            G_u8GameState = STATE_TETRIS_SCORE;
                        }
                        continue;
                    }
                }
                T_DrawPiece(T_PieceX, T_PieceY, T_PieceID, T_PieceRot, T_COLORS[T_PieceID]);
            }
        }

        /* ==================== TETRIS SCORE SCREEN ==================== */
        else if (G_u8GameState == STATE_TETRIS_SCORE) {
            HTFT_vFillBackgroundColor(COLOR_BG);
            DrawGlyph(55, 40, GLYPH_T, COLOR_CYAN, 5);
            DrawNumber(35, 90, T_Score, COLOR_P1, 4);
            MSYSTICK_vSetDelay_ms(4000);
            G_u8GameState = STATE_MASTER_MENU;
        }

        /* ==================== CONNECT 4 PLAYING ==================== */
        else if (G_u8GameState == STATE_C4_PLAYING) {
            u16 cursorColor = (G_u8CurrentPlayer == HUMAN_PIECE) ? COLOR_P1 : COLOR_P2;

            if(G_u8GameMode == SELECT_LEFT || G_u8CurrentPlayer == HUMAN_PIECE) {
                if(MGPIO_u8GetPinValue(GPIO_PORTA, PIN_BTN_LEFT) == GPIO_LOW || remoteCmd == 'L') {
                    MSYSTICK_vSetDelay_ms(25);
                    if(MGPIO_u8GetPinValue(GPIO_PORTA, PIN_BTN_LEFT) == GPIO_LOW || remoteCmd == 'L') {
                        Game_vCursorMoveLeft(cursorColor);
                        while(MGPIO_u8GetPinValue(GPIO_PORTA, PIN_BTN_LEFT) == GPIO_LOW);
                    }
                }
                else if(MGPIO_u8GetPinValue(GPIO_PORTA, PIN_BTN_RIGHT) == GPIO_LOW || remoteCmd == 'R') {
                    MSYSTICK_vSetDelay_ms(25);
                    if(MGPIO_u8GetPinValue(GPIO_PORTA, PIN_BTN_RIGHT) == GPIO_LOW || remoteCmd == 'R') {
                        Game_vCursorMoveRight(cursorColor);
                        while(MGPIO_u8GetPinValue(GPIO_PORTA, PIN_BTN_RIGHT) == GPIO_LOW);
                    }
                }
                else if(MGPIO_u8GetPinValue(GPIO_PORTA, PIN_BTN_DROP) == GPIO_LOW || remoteCmd == 'D') {
                    MSYSTICK_vSetDelay_ms(25);
                    if(MGPIO_u8GetPinValue(GPIO_PORTA, PIN_BTN_DROP) == GPIO_LOW || remoteCmd == 'D') {
                        u8 col = Game_u8CursorGetColumn();
                        if(Game_u8IsValidLocation(G_u8Board, col)) {
                            s8 targetRow = Game_s8GetNextOpenRow(G_u8Board, col);
                            if(targetRow >= 0) {
                                for(s8 r = 0; r <= targetRow; r++) {
                                    DrawSlot(r, col, cursorColor);
                                    MSYSTICK_vSetDelay_ms(35);
                                    if(r != targetRow) DrawSlot(r, col, COLOR_EMPTY);
                                }
                                Game_vDropPiece(G_u8Board, (u8)targetRow, col, G_u8CurrentPlayer);

                                if(Game_u8IsTerminalNode(G_u8Board, (u8)targetRow, col, G_u8CurrentPlayer)) {
                                    if(Game_u8CheckWinAt(G_u8Board, (u8)targetRow, col, G_u8CurrentPlayer)) {
                                        if(G_u8CurrentPlayer == HUMAN_PIECE) G_u8ScoreYellow++;
                                        else G_u8ScoreRed++;
                                    }
                                    MSYSTICK_vSetDelay_ms(2000);
                                    G_u8GameState = STATE_C4_SCORE;
                                } else {
                                    G_u8CurrentPlayer = (G_u8CurrentPlayer == HUMAN_PIECE) ? AI_PIECE : HUMAN_PIECE;
                                    cursorColor = (G_u8CurrentPlayer == HUMAN_PIECE) ? COLOR_P1 : COLOR_P2;
                                    Game_vUpdateCursorColor(cursorColor);
                                }
                            }
                        }
                        while(MGPIO_u8GetPinValue(GPIO_PORTA, PIN_BTN_DROP) == GPIO_LOW);
                    }
                }
            }
            else if(G_u8GameMode == SELECT_RIGHT && G_u8CurrentPlayer == AI_PIECE) {
                MSYSTICK_vSetDelay_ms(100);

                /* AI is now easily tricked: Depth reduced from 4 to 1 */
                u8 aiCol = Game_u8GetBestMove(G_u8Board, 1);
                s8 targetRow = Game_s8GetNextOpenRow(G_u8Board, aiCol);

                if(targetRow >= 0) {
                    for(s8 r = 0; r <= targetRow; r++) {
                        DrawSlot(r, aiCol, COLOR_P2);
                        MSYSTICK_vSetDelay_ms(35);
                        if(r != targetRow) DrawSlot(r, aiCol, COLOR_EMPTY);
                    }
                    Game_vDropPiece(G_u8Board, targetRow, aiCol, AI_PIECE);

                    if(Game_u8IsTerminalNode(G_u8Board, targetRow, aiCol, AI_PIECE)) {
                        if(Game_u8CheckWinAt(G_u8Board, targetRow, aiCol, AI_PIECE)) {
                            G_u8ScoreRed++;
                        }
                        MSYSTICK_vSetDelay_ms(2000);
                        G_u8GameState = STATE_C4_SCORE;
                    } else {
                        G_u8CurrentPlayer = HUMAN_PIECE;
                        Game_vUpdateCursorColor(COLOR_P1);
                    }
                }
            }
        }

        /* ==================== CONNECT 4 SCORE SCREEN ==================== */
        else if (G_u8GameState == STATE_C4_SCORE) {
            HTFT_vFillBackgroundColor(COLOR_BG);
            DrawGlyph(25, 40, NUM_GLYPHS[G_u8ScoreYellow % 10], COLOR_P1, 6);
            LCD_vFillRect(20, 90, 28, 28, COLOR_P1);
            DrawGlyph(85, 40, NUM_GLYPHS[G_u8ScoreRed % 10], COLOR_P2, 6);
            LCD_vFillRect(80, 90, 28, 28, COLOR_P2);
            MSYSTICK_vSetDelay_ms(3000);
            G_u8GameState = STATE_MASTER_MENU;
        }
    }
    return 0;
}
