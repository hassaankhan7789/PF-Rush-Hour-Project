// Day 1: 20x20 board constants, core state variables, and dynamic memory allocation
const int GRID = 20;
const int CELL = 30;
const int BOARD_PX = GRID * CELL;
const int SIDE_W = 190;
const int HUD_H = 70;
const int BOARD_X0 = SIDE_W;
const int BOARD_Y0 = 0;
const int WIN_W = BOARD_PX + SIDE_W * 2;
const int WIN_H = BOARD_PX + HUD_H;

const int MAX_CARS = 12;
const int MAX_PASS = 5;
const int NUM_OBS = 8;
const int GAME_SECONDS = 120;
const int WIN_SCORE = 100;
const int END_ON_WIN = 0;

const int VEHICLE_RED_TAXI = 0;
const int VEHICLE_YELLOW_TAXI = 1;

const int DX[4] = {0, 0, -1, 1};
const int DY[4] = {-1, 1, 0, 0};

int** board;
int patternCounter;
int taxiX, taxiY, taxiColor;
int score, timeLeft, lastMove, autoMode, holdDX, holdDY;
int passX[MAX_PASS], passY[MAX_PASS], passActive[MAX_PASS];
int carrying, destX, destY, pickX, pickY, dropCount;
int obsX[NUM_OBS], obsY[NUM_OBS], obsType[NUM_OBS];

int isInside(int x, int y) {
    return (x >= 0 && x < GRID && y >= 0 && y < GRID);
}

void allocateBoard() {
    board = new int*[GRID];
    for (int y = 0; y < GRID; y++)
        board[y] = new int[GRID];
}

void freeBoard() {
    if (board == nullptr) return;
    for (int y = 0; y < GRID; y++)
        delete[] board[y];
    delete[] board;
    board = nullptr;
}

void cleanup() {
    freeBoard();
}