// ============================================================
//  game.cpp  –  Rush Hour Game
//  Department of Computing
//
//  HOW TO BUILD AND RUN:
//    1. bash install-libraries.sh   (only needed once)
//    2. make
//    3. ./game
//
//  This is the main file you will edit to build your game.
//  Read the comments carefully – every section is explained.
// ============================================================

#include "util.h"    // drawing helpers (DrawCircle, DrawSquare, etc.)
#include <iostream>  // for cout / cin
#include <string>    // for string
#include <cmath>     // for cos, sin, sqrt, etc.
// Added by Muhammad Hassaan - 260201040
// Library for reading and writing high scores
#include <fstream>

using namespace std;
// ==================================================
// Student 2: Muhammad Hassaan
// Student ID: 260201040
// Added Game Constants and Global Variables
// ==================================================
// Game Constants
const int MAX_CARS = 12;
const int GAME_SECONDS = 180;
const int WIN_SCORE = 100;
const int END_ON_WIN = 0;

// Taxi Types
const int VEHICLE_RED_TAXI = 0;
const int VEHICLE_YELLOW_TAXI = 1;

// Game Variables
int taxiColor;
int timeLeft;
string playerName;

// Leaderboard Variables
string names[5];
int scores[5];
int entryCount;

// Game Flow
int gameState = 0;
int startTime;
int gameId;
int hitUntil;
string msg;
int msgUntil;
// Added by Muhammad Hassaan - 260201040
// Traffic car variables
int npcX[MAX_CARS], npcY[MAX_CARS];
int carDir[MAX_CARS], carColor[MAX_CARS];
int carCool[MAX_CARS];
int carCount, carSpeedMs;

// 20x20 board constants, core state variables, and dynamic memory allocation
const int GRID = 20;
const int CELL = 30;
const int BOARD_PX = GRID * CELL;
const int SIDE_W = 190;
const int HUD_H = 70;
const int BOARD_X0 = SIDE_W;
const int BOARD_Y0 = 0;
const int WIN_W = BOARD_PX + SIDE_W * 2;
const int WIN_H = BOARD_PX + HUD_H;

const int MAX_PASS = 5;
const int NUM_OBS = 8;

const int DX[4] = {0, 0, -1, 1};
const int DY[4] = {-1, 1, 0, 0};

int** board;
int patternCounter;
int taxiX, taxiY;
int lastMove, autoMode, holdDX, holdDY;
int passX[MAX_PASS], passY[MAX_PASS], passActive[MAX_PASS];
int carrying, destX, destY, pickX, pickY, dropCount;
int obsX[NUM_OBS], obsY[NUM_OBS], obsType[NUM_OBS];

// Added by Muhammad Hassaan - 260201040
// Connected existing gameplay functions

void allocateBoard();
void generateBoard();
void spawnObstacles();
void spawnPassenger();
void movePlayer(int dx, int dy);
void pickupOrDrop();
float tilePX(int x);
float tilePY(int y);
int moveDelay();
// Connects existing driving and graphics functions
void autoDriveStep();
void clearHoldKeys();
void special(int k, int x, int y);
void specialUp(int k, int x, int y);
void drawNPCCar(int x, int y, int color);
void drawBorder();
void switchVehicleInGame(int v);
void drawDetailedBoard();
void drawDestination();
int passengerAt(int x, int y);
int obstacleAt(int x, int y);
void drawObstacle(int x, int y, int type);
void drawPassenger(int x, int y);
void drawTaxi();
// Added by Muhammad Hassaan - 260201040
// Checks whether a traffic car occupies a position
int carAt(int x, int y, int skip) {
    for (int i = 0; i < carCount; i++) {
        if (i != skip && npcX[i] == x && npcY[i] == y) {
            return i;
        }
    }
    return -1;
}
// Added by Muhammad Hassaan - 260201040
// Generated traffic cars
void spawnCar() {
    if (carCount >= MAX_CARS) return;

    for (int t = 0; t < 2000; t++) {
        int x = rand() % 20;
        int y = rand() % 20;

        if (x + y < 4) continue;
        // Added by Muhammad Hassaan - 260201040
// Prevented traffic from spawning on buildings or the taxi

if (board != NULL && board[y][x] == 1) continue;
if (x == taxiX && y == taxiY) continue;
        if (carAt(x, y, -1) >= 0) continue;
        // Prevents traffic from spawning on passengers and obstacles
if (passengerAt(x, y) >= 0) continue;
if (obstacleAt(x, y) >= 0) continue;
if (carrying && x == destX && y == destY) continue;

        npcX[carCount] = x;
        npcY[carCount] = y;
        carDir[carCount] = rand() % 4;
        carColor[carCount] = rand() % 4;
        carCool[carCount] = 0;

        carCount++;
        return;
    }
}
// Added by Muhammad Hassaan - 260201040
// Initializes traffic cars at the beginning of the game
void initTraffic() {
    carCount = 0;
    carSpeedMs = 460;

    for (int i = 0; i < 4; i++) {
        spawnCar();
    }
}
// Added by Muhammad Hassaan - 260201040
// Displayed traffic cars on the screen
// Displays NPC traffic using detailed car graphics
void drawTraffic() {
    for (int i = 0; i < carCount; i++) {
        drawNPCCar(npcX[i], npcY[i], carColor[i]);
    }
}

   

// Added by Hassaan - 260201040
// Returns the selected taxi name
string vehicleName(int v) {
    if (v == VEHICLE_RED_TAXI) {
        return "Red Taxi";
    }
    return "Yellow Taxi";
}
// Added by Muhammad Hassaan - 260201040
// Number and time formatting functions for HUD

// Converts an integer into a string for displaying the score
string toStr(int n) {
    if (n == 0) return "0";
    string s = "";
    int neg = 0;
    if (n < 0) { neg = 1; n = -n; }
    while (n > 0) {
        s = string(1, (char)('0' + n % 10)) + s;
        n = n / 10;
    }
    if (neg) s = "-" + s;
    return s;
}

// Converts remaining seconds into minutes and seconds
string formatTimeStr(int totalSec) {
    if (totalSec < 0) totalSec = 0;
    int sec = totalSec % 60;
    return toStr(totalSec / 60) + ":" +
           (sec < 10 ? "0" : "") + toStr(sec);
}

//  GLOBAL VARIABLES 
//  Variables declared here are accessible from every function.
//  Think of them as the "memory" of your game.


// Position of the player's car (x = horizontal, y = vertical).
// (0, 0) is the bottom-left corner of the window.
int carX = 400;
int carY = 400;

// The player's score (increases as the game progresses).
int score = 0;

// Controls which direction the demo car is moving.
// true  -> moving left
// false -> moving right
bool movingLeft = true;


// ============================================================
//  SetCanvasSize
//
//  Sets up the coordinate system for the game window.
//  After this call, positions go from (0,0) at the
//  bottom-left to (width-1, height-1) at the top-right.
//
//  You do NOT need to change this function.
// ============================================================
void SetCanvasSize(int width, int height) {
    glMatrixMode(GL_PROJECTION);
    glLoadIdentity();
    glOrtho(0, width, 0, height, -1, 1);  // map pixels to screen coordinates
    glMatrixMode(GL_MODELVIEW);
    glLoadIdentity();
}
// Added by Muhammad Hassaan - 260201040
// Maintains the game layout when the window is resized
void reshape(int w, int h) {
    if (w < 1) w = 1;
    if (h < 1) h = 1;

    float ratio = 980.0f / 740.0f;

    int newW = w;
    int newH = w / ratio;

    if (newH > h) {
        newH = h;
        newW = h * ratio;
    }

    glViewport((w - newW) / 2,
               (h - newH) / 2,
               newW, newH);

    SetCanvasSize(980, 740);
    glutPostRedisplay();
}

// ============================================================
//  drawCar
//
//  Draws the player's car as a white square at (carX, carY).
//  To change the car's appearance, modify what's inside here.
// ============================================================
// Added by Muhammad Hassaan - 260201040
// Displayed the selected taxi on the city grid

void drawCar() {
    float px = tilePX(taxiX);
    float py = tilePY(taxiY);

    DrawRoundRect(px + 2, py + 5, 26, 20,
        taxiColor == VEHICLE_RED_TAXI
            ? colors[RED] : colors[YELLOW], 4);

    DrawRoundRect(px + 8, py + 12, 14, 8,
                  colors[WHITE], 2);
}

// ============================================================
//  moveDemoCar
//
//  Automatically bounces the car left and right across the
//  screen to demonstrate the Timer function.
//  This is just an example – you can replace it with your
//  own movement logic.
// ============================================================
void moveDemoCar() {
    if (movingLeft) {
        carX -= 10;             // move left by 10 pixels
        if (carX < 100) {
            movingLeft = false; // reverse direction at the left edge
        }
    } else {
        carX += 10;             // move right by 10 pixels
        if (carX > 900) {
            movingLeft = true;  // reverse direction at the right edge
        }
    }
}
// Added by Muhammad Hassaan - 260201040
// Loading, saving and ranking high scores

void loadHighScores() {
    entryCount = 0;
    ifstream file("highscores.txt");

    if (!file) return;

    while (entryCount < 5 &&
           (file >> names[entryCount] >> scores[entryCount])) {
        entryCount++;
    }

    file.close();
}

void saveHighScores() {
    ofstream file("highscores.txt");

    for (int i = 0; i < entryCount; i++) {
        file << names[i] << " " << scores[i] << "\n";
    }

    file.close();
}

void updateLeaderboard() {
    if (entryCount == 5 && score < scores[4]) return;

    int pos = (entryCount < 5) ? entryCount : 4;

    names[pos] = playerName;
    scores[pos] = score;

    for (int i = 0; i < names[pos].length(); i++) {
        if (names[pos][i] == ' ')
            names[pos][i] = '_';
    }

    if (entryCount < 5) entryCount++;

    while (pos > 0 && scores[pos] > scores[pos - 1]) {
        int ts = scores[pos];
        scores[pos] = scores[pos - 1];
        scores[pos - 1] = ts;

        string tn = names[pos];
        names[pos] = names[pos - 1];
        names[pos - 1] = tn;

        pos--;
    }

    saveHighScores();
}
// Integrated by Muhammad Hassaan - 260201040
// Main Menu added

// Added by Muhammad Hassaan - 260201040
// Initializes the complete game environment
void initGame() {
    if (board == NULL) {
        allocateBoard();
    }

    generateBoard();

    taxiX = 0;
    taxiY = 0;
    score = 0;
    carrying = 0;
    dropCount = 0;
    carCount = 0;
    lastMove = 0;
    // Resets driving controls when a new game starts
autoMode = 0;
clearHoldKeys();
    hitUntil = 0;
    msg = "";
    msgUntil = 0;

    for (int i = 0; i < MAX_PASS; i++) {
        passActive[i] = 0;
    }

    for (int i = 0; i < NUM_OBS; i++) {
        obsX[i] = -1;
        obsY[i] = -1;
    }

    spawnObstacles();

    for (int i = 0; i < 4; i++) {
        spawnPassenger();
    }

    initTraffic();

    timeLeft = GAME_SECONDS;
    startTime = glutGet(GLUT_ELAPSED_TIME);
    gameState = 3;
}
// Draws numbered menu badges
void drawNumberBadge(float x, float y, float w, float h,
                     string number, int active) {

    DrawRoundRect(x, y, w, h,
        active ? colors[YELLOW] : colors[DARK_OLIVE_GREEN], 5);

    DrawString(x + 11, y + 7, number,
        active ? colors[BLACK] : colors[WHITE]);
}

// Draws selectable side menu buttons
void drawSideButton(float x, float y, float w, float h,
                    string label, int active) {

    DrawRoundRect(x, y, w, h,
        active ? colors[YELLOW] : colors[BLACK], 5);

    DrawString(x + 7, y + 6, label,
        active ? colors[BLACK] : colors[WHITE]);
}
void drawMenu() {
    DrawString(365, 574, "R U S H   H O U R", colors[YELLOW]);

    DrawString(405, 538, "CITY PICKUP & DROP CHALLENGE",
               colors[WHITE]);

    drawNumberBadge(355, 425, 36, 32, "1", 0);
DrawString(405, 431, "Start Game", colors[WHITE]);

drawNumberBadge(355, 371, 36, 32, "2", 0);
DrawString(405, 377, "View Leaderboard", colors[WHITE]);

drawNumberBadge(355, 317, 36, 32, "3", 0);
DrawString(405, 323, "Exit", colors[WHITE]);

    DrawString(295, 235, "Press 1, 2 or 3 to select",
               colors[YELLOW]);
}
// Added by Muhammad Hassaan - 260201040
// Taxi selection screen

void drawTaxiScreen() {
    DrawString(355, 580, "SELECT YOUR VEHICLE",
               colors[YELLOW]);

    DrawString(335, 550, "Choose your taxi",
               colors[WHITE]);

DrawRoundRect(220, 405, 100, 55, colors[RED], 10);
DrawString(380, 430, "1. Red Taxi", colors[WHITE]);

DrawRoundRect(220, 305, 100, 55, colors[YELLOW], 10);
DrawString(380, 330, "2. Yellow Taxi", colors[WHITE]);

    DrawString(380, 230, "3. Random Taxi", colors[WHITE]);

    DrawString(335, 130, "Press ESC to go back",
               colors[YELLOW]);
}

// Added by Muhammad Hassaan - 260201040
// Player name screen 

void drawNameScreen() {
    DrawString(355, 580, "ENTER PLAYER NAME",
               colors[YELLOW]);

    DrawString(300, 510, "Selected Taxi: " + vehicleName(taxiColor),
               colors[WHITE]);

    DrawString(300, 430, "Enter your name:",
               colors[WHITE]);

    DrawRoundRect(290, 340, 440, 60, colors[WHITE], 10);

    DrawString(310, 360, playerName + "_",
               colors[BLACK]);

    DrawString(300, 260, "Press ENTER to start",
               colors[YELLOW]);

    DrawString(300, 210, "Press ESC to go back",
               colors[WHITE]);
}


// ============================================================
//  GameDisplay
//
//  This function is called automatically every frame to draw
//  everything on screen.
//
//  ORDER MATTERS: things drawn later appear on top of things
//  drawn earlier (like layers of paper).
//
//  To add new objects, call drawing functions from util.h here.
// ============================================================
// Added by Muhammad Hassaan - 260201040
// Displays player information, score, taxi and remaining time

void drawHUD() {
    DrawRoundRect(190, 610, 600, 70,
                  colors[DARK_OLIVE_GREEN], 10);

    DrawString(205, 650, "Player: " + playerName,
               colors[WHITE]);

    DrawString(590, 650, "Score: " + toStr(score),
               colors[YELLOW]);

    DrawString(205, 620, "Taxi: " + vehicleName(taxiColor),
               colors[WHITE]);

   // Added by Muhammad Hassaan - 260201040
// Changed the timer color when time is running out

if (timeLeft <= 20) {
    DrawString(590, 620, "Time: " + formatTimeStr(timeLeft),
               colors[RED]);
}
else {
    DrawString(590, 620, "Time: " + formatTimeStr(timeLeft),
               colors[YELLOW]);
}
}

// Added by Muhammad Hassaan - 260201040
// Displays game controls and scoring rules in the left menu

void drawLeftMenu() {
    DrawRoundRect(5, 10, 180, 590,
                  colors[DARK_OLIVE_GREEN], 10);

    DrawString(20, 565, "DISPATCH", colors[YELLOW]);

    DrawString(20, 515, "CONTROLS", colors[YELLOW]);
    DrawString(20, 480, "Arrows: Move", colors[WHITE]);
    drawSideButton(13, 445, 164, 29, "Space: P/D", 0);

drawSideButton(13, 415, 164, 29,
               autoMode ? "A: Auto ON" : "A: Auto OFF",
               autoMode);

    DrawString(20, 390, "SCORING", colors[YELLOW]);
    DrawString(20, 350, "Delivery: +10", colors[WHITE]);
    DrawString(20, 320, "Overtake: +1", colors[WHITE]);
    DrawString(20, 290, "Hit Person: -5", colors[WHITE]);

    DrawString(20, 230, "RED TAXI", colors[RED]);
    DrawString(20, 200, "Obstacle: -2", colors[WHITE]);
    DrawString(20, 170, "Hit Car: -3", colors[WHITE]);

    DrawString(20, 110, "YELLOW TAXI", colors[YELLOW]);
    DrawString(20, 80, "Obstacle: -4", colors[WHITE]);
    DrawString(20, 50, "Hit Car: -2", colors[WHITE]);
}


// Added by Muhammad Hassaan - 260201040
// Displays taxi information and game status in the right menu

void drawRightMenu() {
    DrawRoundRect(795, 10, 180, 590,
                  colors[DARK_OLIVE_GREEN], 10);

    DrawString(810, 565, "DRIVER", colors[YELLOW]);

    DrawString(810, 515, "Your TAXI", colors[WHITE]);

    if (taxiColor == VEHICLE_RED_TAXI) {
        DrawRoundRect(825, 440, 120, 50, colors[RED], 10);
        DrawString(830, 410, "Red Taxi", colors[WHITE]);
    }
    else {
        DrawRoundRect(825, 440, 120, 50, colors[YELLOW], 10);
        DrawString(830, 410, "Yellow Taxi", colors[WHITE]);
    }
// Added by Muhammad Hassaan - 260201040
// Displays taxi switching controls and top five leaderboard entries

drawSideButton(803, 365, 164, 29, "1: Red Taxi",
               taxiColor == VEHICLE_RED_TAXI);

drawSideButton(803, 335, 164, 29, "2: Yellow Taxi",
               taxiColor == VEHICLE_YELLOW_TAXI);

DrawString(810, 300, "TOP SCORES", colors[YELLOW]);

for (int i = 0; i < 5; i++) {
    string row = toStr(i + 1) + ". ";

    if (i < entryCount) {
        row += names[i].substr(0, 8) + " - " + toStr(scores[i]);
    }
    else {
        row += "---";
    }

    DrawString(810, 260 - i * 35, row, colors[WHITE]);
}
}
   // Added by Muhammad Hassaan - 260201040
// Displays the top five players and their scores

void drawLeaderboard() {
    DrawString(370, 650, "LEADERBOARD", colors[YELLOW]);

    DrawString(270, 570, "RANK", colors[WHITE]);
    DrawString(420, 570, "PLAYER", colors[WHITE]);
    DrawString(700, 570, "SCORE", colors[WHITE]);

    for (int i = 0; i < 5; i++) {
        int y = 510 - i * 70;

        DrawString(280, y, toStr(i + 1), colors[YELLOW]);

        if (i < entryCount) {
            DrawString(420, y, names[i], colors[WHITE]);
            DrawString(700, y, toStr(scores[i]), colors[WHITE]);
        }
        else {
            DrawString(420, y, "---", colors[WHITE]);
            DrawString(700, y, "---", colors[WHITE]);
        }
    }

    DrawString(350, 100, "Press ESC to go back",
               colors[YELLOW]);
}
// Added by Muhammad Hassaan - 260201040
// Displayed roads, buildings, passengers and obstacles

void drawBoard() {
    float roadColor[] = {0.20f, 0.22f, 0.25f};
    float buildingColor[] = {0.40f, 0.45f, 0.50f};

    for (int y = 0; y < GRID; y++) {
        for (int x = 0; x < GRID; x++) {
            if (board[y][x] == 1) {
                DrawSquare(tilePX(x), tilePY(y), 29,
                           buildingColor);
            }
            else {
                DrawSquare(tilePX(x), tilePY(y), 29,
                           roadColor);
            }
        }
    }

    if (carrying) {
        DrawSquare(tilePX(destX), tilePY(destY), 29,
                   colors[GREEN]);
    }

    for (int i = 0; i < MAX_PASS; i++) {
        if (passActive[i]) {
            DrawCircle(tilePX(passX[i]) + 15,
                       tilePY(passY[i]) + 20, 4,
                       colors[YELLOW]);

            DrawSquare(tilePX(passX[i]) + 11,
                       tilePY(passY[i]) + 5, 8,
                       colors[YELLOW]);
        }
    }

    for (int i = 0; i < NUM_OBS; i++) {
        if (obsX[i] >= 0 && obsY[i] >= 0) {
            DrawSquare(tilePX(obsX[i]) + 7,
                       tilePY(obsY[i]) + 7, 16,
                       colors[RED]);
        }
    }
}

void GameDisplay() {


    // --- Set background color (Red, Green, Blue, Alpha) ---
    // All values are between 0.0 (dark) and 1.0 (bright).
    // Currently set to solid black.
    glClearColor(0.0, 0.0, 0.0, 1.0);
    glClear(GL_COLOR_BUFFER_BIT);
    // Added by Muhammad Hassaan - 260201040
// Displays the leaderboard screen
if (gameState == 6) {
    drawLeaderboard();
    glutSwapBuffers();
    return;
}
       // apply the background color
       // Added by Muhammad Hassaan - 260201040
// Displays the final game result
if (gameState == 4 || gameState == 5) {
    if (gameState == 4) {
        DrawString(400, 500, "YOU WIN!", colors[GREEN]);
    } else {
        DrawString(400, 500, "GAME OVER!", colors[RED]);
    }


   // Added by Muhammad Hassaan - 260201040
// Displays detailed results after the game ends

DrawString(400, 450, "Player: " + playerName, colors[WHITE]);
DrawString(400, 410, "Taxi: " + vehicleName(taxiColor), colors[WHITE]);
DrawString(400, 370, "Final Score: " + toStr(score), colors[YELLOW]);
// Added by Muhammad Hassaan - 260201040
// Displays replay and menu controls

DrawString(350, 310, "ENTER: Main Menu", colors[WHITE]);
DrawString(350, 270, "R: Play Again", colors[YELLOW]);
DrawString(350, 230, "ESC: Exit", colors[WHITE]);

    glutSwapBuffers();
    return;
}
// Added by Muhammad Hassaan - 260201040
// Display the main menu
if (gameState == 0) {
    drawMenu();
    glutSwapBuffers();
    return;
}
    // Added by Muhammad Hassaan - 260201040
    // Displayed the taxi selection screen
    if (gameState == 2) {
        drawTaxiScreen();
        glutSwapBuffers();
        return;
    }
    // Added by Muhammad Hassaan - 260201040
    // Display the player name screen
    if (gameState == 1) {
        drawNameScreen();
        glutSwapBuffers();
        return;
    }
    // Added by Muhammad Hassaan - 260201040
// Displays the generated city board
drawDetailedBoard();
drawDestination();

for (int i = 0; i < NUM_OBS; i++) {
    if (obsX[i] >= 0 && obsY[i] >= 0)
        drawObstacle(obsX[i], obsY[i], obsType[i]);
}

for (int i = 0; i < MAX_PASS; i++) {
    if (passActive[i])
        drawPassenger(passX[i], passY[i]);
}

drawTraffic();
drawTaxi();
drawBorder();
    // Added by Muhammad Hassaan - 260201040
    // Displays HUD and both side menus during gameplay
    if (gameState == 3) {
        drawHUD();
        drawLeftMenu();
        drawRightMenu();
        // Added by Muhammad Hassaan - 260201040
// Shows gameplay notifications above the HUD

if (glutGet(GLUT_ELAPSED_TIME) < msgUntil) {
    DrawString(200, 710, msg, colors[WHITE]);
}
    }
    // Show everything on screen (do not remove this line)
    glutSwapBuffers();
}


// ============================================================
//  NonPrintableKeys
//
//  Called automatically when an arrow key (or similar
//  non-letter key) is pressed.
//
//  key  -> which key was pressed (e.g. GLUT_KEY_LEFT)
//  x, y -> mouse position when the key was pressed (pixels)
// ============================================================
// Added by Muhammad Hassaan - 260201040
// Connects arrow keys with grid-based player movement

void NonPrintableKeys(int key, int x, int y) {
    if (gameState != 3) return;

    int now = glutGet(GLUT_ELAPSED_TIME);

    if (now - lastMove < moveDelay()) return;

    if (key == GLUT_KEY_LEFT)
        movePlayer(-1, 0);
    else if (key == GLUT_KEY_RIGHT)
        movePlayer(1, 0);
    else if (key == GLUT_KEY_UP)
        movePlayer(0, -1);
    else if (key == GLUT_KEY_DOWN)
        movePlayer(0, 1);
    else
        return;

    lastMove = now;
    glutPostRedisplay();
}


// ============================================================
//  PrintableKeys
//
//  Called automatically when a regular key (a letter, number,
//  Enter, Escape, etc.) is pressed.
//
//  key  -> ASCII code of the key pressed
//  x, y -> mouse position when the key was pressed (pixels)
// ============================================================
void PrintableKeys(unsigned char key, int x, int y) {
    // Added by Muhammad Hassaan - 260201040
// Returns from the leaderboard to the main menu
if (gameState == 6) {
    if (key == 27) {
        gameState = 0;
    }
    glutPostRedisplay();
    return;
}
    // Added by Muhammad Hassaan - 260201040
// Handles keyboard input after the game ends
// Added by Muhammad Hassaan - 260201040
// Allows replay or return to the main menu

if (gameState == 4 || gameState == 5) {
    if (key == 13) {
        gameState = 0;
    }
    else if (key == 'r' || key == 'R') {
        initGame();
    }
    else if (key == 27) {
        exit(0);
    }

    glutPostRedisplay();
    return;
}
    // Added by Muhammad Hassaan - 260201040
    // Main menu keyboard controls
    if (gameState == 0) {
        if (key == '1') {
            playerName = "";
            gameState = 2;
        }
        else if (key == '2') {
           // Added by Muhammad Hassaan - 260201040
// Opens the leaderboard screen
            gameState = 6;
        }
        else if (key == '3' || key == 27) {
            exit(0);
        }

        glutPostRedisplay();
        return;
    }
    // Added by Muhammad Hassaan - 260201040
    // Taxi selection keyboard controls

    if (gameState == 2) {
        if (key == '1') {
            taxiColor = VEHICLE_RED_TAXI;
            gameState = 1;
        }
        else if (key == '2') {
            taxiColor = VEHICLE_YELLOW_TAXI;
            gameState = 1;
        }
        else if (key == '3') {
            taxiColor = rand() % 2;
            gameState = 1;
        }
        else if (key == 27) {
            gameState = 0;
        }

        glutPostRedisplay();
        return;
    }
    // Added by Muhammad Hassaan - 260201040
    // Player name input 
    if (gameState == 1) {
        if (key == 27) {
            gameState = 2;
        }
      else if (key == 13) {
if (playerName.length() > 0) {
    // Added by Muhammad Hassaan - 260201040
    initGame();
}
}
        else if (key == 8 || key == 127) {
            if (!playerName.empty()) {
                playerName.pop_back();
            }
        }
        else if (key >= 32 && key <= 126) {
            if (playerName.length() < 20) {
                playerName += key;
            }
        }

        glutPostRedisplay();
        return;
    }


    // Press Escape (ASCII 27) to close the game
    if (key == 27) {
        exit(0);
    }

    // Added by Muhammad Hassaan - 260201040
// Handled passenger pickup and drop-off
// Toggles automatic driving during gameplay
if (gameState == 3 && (key == 'a' || key == 'A')) {
    autoMode = !autoMode;
    clearHoldKeys();
    lastMove = 0;

    msg = autoMode ? "Auto-Drive ON" : "Auto-Drive OFF";
    msgUntil = glutGet(GLUT_ELAPSED_TIME) + 1500;

    glutPostRedisplay();
    return;
}
if (gameState == 3 && key == ' ') {
    pickupOrDrop();
}
if (gameState == 3 && key == '1') {
    switchVehicleInGame(VEHICLE_RED_TAXI);
}

if (gameState == 3 && key == '2') {
    switchVehicleInGame(VEHICLE_YELLOW_TAXI);
}
    glutPostRedisplay();    // redraw the screen after the key press
}


// ============================================================
//  Timer
//
//  Called automatically at a regular interval (every 100 ms
//  by default, which is about 10 times per second).
//
//  Use this function to:
//    - Move objects automatically
//    - Check for collisions
//    - Update the score
//    - Spawn enemies
//
//  Do NOT remove the glutTimerFunc call at the bottom –
//  it schedules the next Timer call.
void moveTraffic();
bool trafficCollision();

// Muhammad Hassaan - 260201040
// Traffic movement and collision penalties
void Timer(int unused) {

    static int lastTrafficUpdate = 0;
    static bool wasColliding = false;

    int now = glutGet(GLUT_ELAPSED_TIME);

    if (gameState == 3) {
// Added by Muhammad Hassaan - 260201040
// Calculates the remaining gameplay time
int elapsedSeconds = (now - startTime) / 1000;
timeLeft = GAME_SECONDS - elapsedSeconds;

if (timeLeft < 0) {
    timeLeft = 0;
}
// Added by Muhammad Hassaan - 260201040
// Checks whether the game has ended
if ((END_ON_WIN && score >= WIN_SCORE) || timeLeft <= 0) {
    gameState = (score >= WIN_SCORE) ? 4 : 5;
    // Added by Muhammad Hassaan - 260201040
// Updates and saves the leaderboard after gameplay
updateLeaderboard();
    glutTimerFunc(16, Timer, 0);
glutPostRedisplay();
return;
}
// Updates automatic and continuous manual driving
if (autoMode) {
    autoDriveStep();
}
else if ((holdDX != 0 || holdDY != 0) &&
         now - lastMove >= moveDelay()) {

    lastMove = now;
    movePlayer(holdDX, holdDY);
}
        if (now - lastTrafficUpdate >= carSpeedMs) {
            moveTraffic();
            lastTrafficUpdate = now;
        }

        bool collision = trafficCollision();

        if (collision && !wasColliding) {

            if (taxiColor == VEHICLE_RED_TAXI) {
                score -= 3;
            }
            else {
                score -= 2;
            }
        }

        wasColliding = collision;
    }
    else {
        lastTrafficUpdate = now;
        wasColliding = false;
    }

    glutTimerFunc(16, Timer, 0);
    glutPostRedisplay();
}

// ============================================================
//  MouseMoved
//
//  Called automatically when the mouse moves inside the window
//  WITHOUT any button being held down.
//
//  x, y -> current mouse position in window pixels
//  Note: y = 0 is the TOP of the window (opposite of drawing coords)
// ============================================================
void MouseMoved(int x, int y) {
    // Uncomment the line below to print mouse position to the terminal:
    // cout << "Mouse at (" << x << ", " << y << ")" << endl;
    glutPostRedisplay();
}


// ============================================================
//  MousePressedAndMoved
//
//  Called automatically when the mouse moves inside the window
//  WITH a button held down (i.e. click-and-drag).
//
//  x, y -> current mouse position in window pixels
// ============================================================
void MousePressedAndMoved(int x, int y) {
    // Uncomment the line below to print mouse position to the terminal:
    // cout << "Dragging at (" << x << ", " << y << ")" << endl;
    glutPostRedisplay();
}


// ============================================================
//  MouseClicked
//
//  Called automatically when a mouse button is pressed or
//  released inside the game window.
//
//  button -> which button: GLUT_LEFT_BUTTON or GLUT_RIGHT_BUTTON
//  state  -> GLUT_DOWN (pressed) or GLUT_UP (released)
//  x, y   -> mouse position when the click happened (pixels)
// ============================================================


// Added by Muhammad Hassaan - 260201040
// Handles mouse clicks on game menus
void MouseClicked(int button, int state, int x, int y) {
    if (button != GLUT_LEFT_BUTTON || state != GLUT_DOWN)
        return;

    GLint vp[4];
    glGetIntegerv(GL_VIEWPORT, vp);

    if (vp[2] <= 0 || vp[3] <= 0) return;

    float gx = (x - vp[0]) * 980.0f / vp[2];
    float gy = (glutGet(GLUT_WINDOW_HEIGHT) - 1
                - y - vp[1]) * 740.0f / vp[3];

    if (gx < 0 || gx >= 980 || gy < 0 || gy >= 740)
        return;

    if (gameState == 0 && gx >= 350 && gx <= 650) {
        if (gy >= 425 && gy <= 460)
            PrintableKeys('1', x, y);
        else if (gy >= 370 && gy <= 405)
            PrintableKeys('2', x, y);
        else if (gy >= 315 && gy <= 350)
            PrintableKeys('3', x, y);
    }
    else if (gameState == 2 && gx >= 220 && gx <= 700) {
        if (gy >= 405 && gy <= 460)
            PrintableKeys('1', x, y);
        else if (gy >= 305 && gy <= 360)
            PrintableKeys('2', x, y);
        else if (gy >= 220 && gy <= 255)
            PrintableKeys('3', x, y);
        else if (gy >= 120 && gy <= 155)
            PrintableKeys(27, x, y);
    }
    else if (gameState == 3 && gx >= 795 && gx <= 975) {
        if (gy >= 365 && gy <= 395)
            PrintableKeys('1', x, y);
        else if (gy >= 335 && gy < 365)
            PrintableKeys('2', x, y);
    }
         else if (gameState == 3 && gx >= 13 && gx <= 177) {
    if (gy >= 445 && gy <= 474)
        PrintableKeys(' ', x, y);
    else if (gy >= 415 && gy <= 444)
        PrintableKeys('a', x, y);
}
else if (gameState == 1 && gx >= 290 && gx <= 730) {
    if (gy >= 250 && gy <= 290)
        PrintableKeys(13, x, y);
    else if (gy >= 200 && gy <= 240)
        PrintableKeys(27, x, y);
}
else if (gameState == 6 && gx >= 350 && gx <= 700) {
    if (gy >= 90 && gy <= 130)
        PrintableKeys(27, x, y);
}
else if ((gameState == 4 || gameState == 5) &&
         gx >= 350 && gx <= 700) {
    if (gy >= 300 && gy <= 335)
        PrintableKeys(13, x, y);
    else if (gy >= 260 && gy <= 295)
        PrintableKeys('r', x, y);
    else if (gy >= 220 && gy <= 255)
        PrintableKeys(27, x, y);
}
    glutPostRedisplay();
}


// ============================================================
//  main
//
//  This is where the program starts.
//  It sets up the window and registers all the callback
//  functions above so the library knows which function to call
//  for drawing, key presses, mouse events, and the timer.
//
//  You generally do NOT need to change this function.
// ============================================================
int main(int argc, char* argv[]) {

   int windowWidth = 980;
int windowHeight = 740;

    InitRandomizer();         
                     // seed the random number generator
                     // Added by Muhammad Hassaan - 260201040
// Loads saved high scores when the game opens
loadHighScores();

    glutInit(&argc, argv);                         // initialize the graphics library
    glutInitDisplayMode(GLUT_DOUBLE | GLUT_RGBA);  // use double-buffering for smooth animation
    glutInitWindowPosition(50, 50);                // position of the window on screen
    glutInitWindowSize(windowWidth, windowHeight); // size of the window in pixels
    glutCreateWindow("Rush Hour - Department of Computing"); // window title bar text
    SetCanvasSize(windowWidth, windowHeight);      // set up the coordinate system
glutIgnoreKeyRepeat(1);
    // Tell the library which functions to call for each event:
    glutDisplayFunc(GameDisplay);           // draw the scene
    glutReshapeFunc(reshape);
   glutSpecialFunc(special);
glutSpecialUpFunc(specialUp);     // arrow keys, F-keys, etc.
    glutKeyboardFunc(PrintableKeys);        // letters, numbers, Escape, etc.
    glutMouseFunc(MouseClicked);            // mouse button clicks
    glutPassiveMotionFunc(MouseMoved);      // mouse movement (no button held)
    glutMotionFunc(MousePressedAndMoved);   // mouse movement (button held down)
    glutTimerFunc(16, Timer, 0);           // start the timer (fires every 100 ms)

    // Hand control to the library – it will call our functions as needed.
    // This line never returns.
    glutMainLoop();

    return 0;
}


int isInside(int x, int y) {
    return (x >= 0 && x < GRID && y >= 0 && y < GRID);
}

void allocateBoard() {
    board = new int*[GRID];
    for (int y = 0; y < GRID; y++)
        board[y] = new int[GRID];
}

void freeBoard() {
    if (board == NULL) return;
    for (int y = 0; y < GRID; y++)
        delete[] board[y];
    delete[] board;
    board = NULL;
}

void cleanup() {
    freeBoard();
}
// Added by : Muhammad Ayan Bajwa
// I added Road and building layout generation + reachability balance
int countBuildings() {
    int c = 0;
    for (int y = 0; y < GRID; y++)
        for (int x = 0; x < GRID; x++)
            if (board[y][x] == 1) c++;
    return c;
}

void computeReachable(int vis[GRID][GRID]) {
    for (int y = 0; y < GRID; y++)
        for (int x = 0; x < GRID; x++)
            vis[y][x] = 0;

    if (board[0][0] != 0) return;

    int stackX[GRID * GRID], stackY[GRID * GRID];
    int top = 0;
    stackX[top] = 0; stackY[top] = 0; top++;
    vis[0][0] = 1;

    while (top > 0) {
        top--;
        int cx = stackX[top], cy = stackY[top];
        for (int d = 0; d < 4; d++) {
            int nx = cx + DX[d], ny = cy + DY[d];
            if (isInside(nx, ny) && board[ny][nx] == 0 && vis[ny][nx] == 0) {
                vis[ny][nx] = 1;
                stackX[top] = nx; stackY[top] = ny; top++;
            }
        }
    }
}

void makeAllReachable() {
    int vis[GRID][GRID];
    computeReachable(vis);
    for (int y = 0; y < GRID; y++)
        for (int x = 0; x < GRID; x++)
            if (board[y][x] == 0 && vis[y][x] == 0)
                board[y][x] = 1;
}

void balanceBuildings() {
    int target = GRID * GRID * 35 / 100;
    int count = countBuildings();

    int guard = 0;
    while (count > target && guard < 8000) {
        guard++;
        int x = rand() % GRID;
        int y = rand() % GRID;
       if (board[y][x] != 1) continue;

bool touchesRoad = false;

for (int d = 0; d < 4; d++) {
    int nx = x + DX[d];
    int ny = y + DY[d];

    if (isInside(nx, ny) && board[ny][nx] == 0) {
        touchesRoad = true;
    }
}

if (!touchesRoad) continue;

board[y][x] = 0;
count--;
    }

    guard = 0;
    while (count < target && guard < 8000) {
        guard++;
        int x = rand() % GRID;
        int y = rand() % GRID;
       // Prevents buildings from blocking boundary roads
if (x == 0 || x == GRID - 1 ||
    y == 0 || y == GRID - 1) continue;
        if (board[y][x] != 0) continue;

        board[y][x] = 1;
        int vis[GRID][GRID];
        computeReachable(vis);

        int disconnected = 0;
        for (int ry = 0; ry < GRID; ry++) {
            for (int rx = 0; rx < GRID; rx++) {
                if (board[ry][rx] == 0 && vis[ry][rx] == 0) {
                    disconnected = 1;
                    break;
                }
            }
            if (disconnected) break;
        }

        if (disconnected) board[y][x] = 0;
        else count++;
    }
}

void generateBoard() {
    patternCounter = (patternCounter + 1) % 3;
    int shiftX = rand() % 4;
    int shiftY = rand() % 4;

    for (int y = 0; y < GRID; y++) {
        for (int x = 0; x < GRID; x++) {
            int bx = (x + shiftX) % 4;
            int by = (y + shiftY) % 4;
            int isBlock = 0;

            if (patternCounter == 0) {
                isBlock = (bx < 2 && by < 2) ? 1 : 0;
                if (((x + y) % 5 == 0) && rand() % 100 < 45) isBlock = 1 - isBlock;
            } else if (patternCounter == 1) {
                int cx = (x + (y / 3) * 2) % 4;
                int cy = (y + (x / 3)) % 4;
                isBlock = ((cx < 2 && cy == 1) || (cx == 2 && cy < 2)) ? 1 : 0;
                if (rand() % 100 < 22) isBlock = 1 - isBlock;
            } else {
                isBlock = (((x % 3 != 1) && (y % 4 != 2)) && (rand() % 100 < 62)) ? 1 : 0;
            }

            board[y][x] = isBlock ? 1 : 0;
        }
    }

 // Keeps all four boundaries connected
for (int i = 0; i < GRID; i++) {
    board[0][i] = 0;
    board[GRID - 1][i] = 0;
    board[i][0] = 0;
    board[i][GRID - 1] = 0;
}

    makeAllReachable();
    balanceBuildings();
}
// Added by : Muhammad Ayan Bajwa
// I added Position helpers, tile queries, and random passenger/obstacle spawning
float tilePX(int x) {
    return (float)(BOARD_X0 + x * CELL);
}

float tilePY(int y) {
    return (float)(BOARD_Y0 + (GRID - 1 - y) * CELL);
}

int passengerAt(int x, int y) {
    for (int i = 0; i < MAX_PASS; i++)
        if (passActive[i] && passX[i] == x && passY[i] == y) return i;
    return -1;
}

int obstacleAt(int x, int y) {
    for (int i = 0; i < NUM_OBS; i++)
        if (obsX[i] == x && obsY[i] == y) return i;
    return -1;
}

int isTileFree(int x, int y) {
    if (!isInside(x, y)) return 0;
    if (board[y][x] != 0) return 0;
    if (x == taxiX && y == taxiY) return 0;
    // Prevents objects from spawning on traffic cars
if (carAt(x, y, -1) >= 0) return 0;
    if (passengerAt(x, y) >= 0) return 0;
    if (obstacleAt(x, y) >= 0) return 0;
    if (carrying && x == destX && y == destY) return 0;
    return 1;
}

int findFreeTile(int &x, int &y, int minDist) {
    for (int t = 0; t < 2000; t++) {
        int rx = rand() % GRID, ry = rand() % GRID;
        if (!isTileFree(rx, ry)) continue;
        if (abs(rx - taxiX) + abs(ry - taxiY) < minDist) continue;
        x = rx; y = ry;
        return 1;
    }
    return 0;
}

// Prevents passengers from blocking access to roads
bool passengerTileSafe(int x, int y) {
   // Keeps all four outer roads free of waiting passengers
if (x == 0 || y == 0 ||
    x == GRID - 1 || y == GRID - 1)
    return false;

    for (int i = 0; i < MAX_PASS; i++) {
        if (passActive[i])
            board[passY[i]][passX[i]] = 1;
    }

    board[y][x] = 1;

    int vis[GRID][GRID];
    computeReachable(vis);

    bool safe = true;

    for (int r = 0; r < GRID; r++) {
        for (int c = 0; c < GRID; c++) {
            if (board[r][c] == 0 && !vis[r][c])
                safe = false;
        }
    }
       // Ensures every waiting passenger has an accessible road
for (int i = -1; i < MAX_PASS; i++) {
    if (i >= 0 && !passActive[i]) continue;

    int px = (i == -1) ? x : passX[i];
    int py = (i == -1) ? y : passY[i];

    bool accessible = false;

    for (int d = 0; d < 4; d++) {
        int nx = px + DX[d];
        int ny = py + DY[d];

        if (isInside(nx, ny) && vis[ny][nx])
            accessible = true;
    }

    if (!accessible) safe = false;
}
    board[y][x] = 0;

    for (int i = 0; i < MAX_PASS; i++) {
        if (passActive[i])
            board[passY[i]][passX[i]] = 0;
    }

    return safe;
}
// Added by Muhammad Hassaan - 260201040
// Spawns passengers without disconnecting roads
void spawnPassenger() {
    for (int i = 0; i < MAX_PASS; i++) {
        if (!passActive[i]) {
            for (int t = 0; t < 2000; t++) {
                int x, y;

                if (!findFreeTile(x, y, 2)) return;
                if (!passengerTileSafe(x, y)) continue;

                passX[i] = x;
                passY[i] = y;
                passActive[i] = 1;
                return;
            }
            return;
        }
    }
}

void spawnObstacles() {
    for (int i = 0; i < NUM_OBS; i++) {
        obsX[i] = -1; obsY[i] = -1;
        obsType[i] = rand() % 2;
        int x, y;
        if (findFreeTile(x, y, 3)) { obsX[i] = x; obsY[i] = y; }
    }
}
// Added by: Muhammad Ayan Bajwa
// Added Player movement, collisions, overtaking, and passenger pickup/drop-off
#include <cstdlib>
#include <string>

// Added by Muhammad Hassaan - 260201040
// Displayed temporary gameplay messages
static void setMsg(const char* text) {
    msg = text;
    msgUntil = glutGet(GLUT_ELAPSED_TIME) + 1500;
}

static void setMsg(const std::string& text) {
    setMsg(text.c_str());
}
void switchVehicleInGame(int v) {
    if (gameState != 3) return;

    taxiColor = v;
    lastMove = 0;

    setMsg("Switched to " + vehicleName(v));
    glutPostRedisplay();
}
int moveDelay() {
    if (taxiColor == VEHICLE_YELLOW_TAXI) return 135;
    return 165;
}

void movePlayer(int dx, int dy) {
    int nx = taxiX + dx, ny = taxiY + dy;
    if (!isInside(nx, ny)) return;
    if (board[ny][nx] == 1) return;

    if (passengerAt(nx, ny) >= 0) {
        score -= 5;
        setMsg("You hit a person!  -5");
        return;
    }
// Applies a penalty when the taxi hits another car
if (carAt(nx, ny, -1) >= 0) {
    int penalty = (taxiColor == VEHICLE_RED_TAXI) ? 3 : 2;
    score -= penalty;
    setMsg("Hit car! -" + toStr(penalty));
    return;
}
    int ox = taxiX, oy = taxiY;
    taxiX = nx; taxiY = ny;

    int o = obstacleAt(nx, ny);
    if (o >= 0) {
       // Added by Muhammad Hassaan - 260201040
// Applied different penalties for each taxi

int penalty = (taxiColor == VEHICLE_RED_TAXI) ? 2 : 4;
score -= penalty;

setMsg("Hit obstacle! -" + toStr(penalty));

        int x, y;
        if (findFreeTile(x, y, 3)) {
           // Added by Muhammad Hassaan - 260201040
// Relocated the obstacles after a collision

obsX[o] = x;
obsY[o] = y;
        }
    }

  // Added by Muhammad Hassaan - 260201040
// Awards one point for overtaking traffic

int now = glutGet(GLUT_ELAPSED_TIME);

for (int i = 0; i < carCount; i++) {
    int aheadBefore = (npcX[i] - ox) * dx
                    + (npcY[i] - oy) * dy;

    int aheadAfter = (npcX[i] - taxiX) * dx
                   + (npcY[i] - taxiY) * dy;

    int lateral = abs((npcX[i] - taxiX) * dy)
                + abs((npcY[i] - taxiY) * dx);

    if (aheadBefore == 1 && aheadAfter == 0 &&
        lateral == 1 && now > carCool[i]) {

        score += 1;
        carCool[i] = now + 3000;
        setMsg("Overtake! +1");
    }
}
}

int findAdjacentPassenger(int x, int y) {
    for (int d = 0; d < 4; d++) {
        int p = passengerAt(x + DX[d], y + DY[d]);
        if (p >= 0) return p;
    }
    return -1;
}

int findStepToTile(int tx, int ty, int avoidCars,
                   int &sdx, int &sdy);

void pickupOrDrop() {
    if (carrying) {
        if (taxiX == destX && taxiY == destY) {
            carrying = 0;
            score += 10;
            dropCount++;
            spawnPassenger();
            setMsg("Passenger delivered!  +10");
            if (dropCount % 2 == 0) {
                spawnCar();
                if (carSpeedMs > 150) carSpeedMs -= 70;
                setMsg("Delivered! +10   Traffic is getting faster!");
            }
        } else {
            setMsg("Drop-off only on the GREEN tile!");
        }
    } else {
        int p = findAdjacentPassenger(taxiX, taxiY);
        if (p < 0) { setMsg("No passenger next to you"); return; }
       // Selects a valid destination before picking up a passenger
int start = rand() % (GRID * GRID);

for (int t = 0; t < GRID * GRID; t++) {
    int pos = (start + t) % (GRID * GRID);
    int rx = pos % GRID;
    int ry = pos / GRID;

    if (!isTileFree(rx, ry)) continue;
    if (carAt(rx, ry, -1) >= 0) continue;

    // Added by Muhammad Hassaan - 260201040
// Ensures the destination is reachable after pickup
int dx = 0, dy = 0;

passActive[p] = 0;
bool reachable = findStepToTile(rx, ry, 0, dx, dy);
passActive[p] = 1;

if (!reachable) continue;

    pickX = passX[p];
    pickY = passY[p];

    destX = rx;
    destY = ry;

    passActive[p] = 0;
    carrying = 1;

    setMsg("Picked up! Drive to the GREEN tile");
    return;
}

setMsg("No available destination. Try again!");
    }
}







// Restored original traffic functions - Muhammad Hassaan - 260201040
void moveTraffic() {
    for (int i = 0; i < carCount; i++) {
       // Added by Muhammad Hassaan - 260201040
// Allows traffic cars to change directions at intersections
int startDir = carDir[i];

if (rand() % 3 == 0) {
    startDir = rand() % 4;
}

for (int t = 0; t < 4; t++) {
    int dir = (startDir + t) % 4;
            int nx = npcX[i] + DX[dir];
            int ny = npcY[i] + DY[dir];

            if (!isInside(nx, ny))
                continue;

            // Avoid buildings when the board is initialized
            if (board != NULL && board[ny][nx] == 1)
                continue;

            // Avoid other traffic cars
            if (carAt(nx, ny, i) >= 0)
                continue;
// Prevents traffic from moving onto passengers and obstacles
if (passengerAt(nx, ny) >= 0) continue;
if (obstacleAt(nx, ny) >= 0) continue;
if (carrying && nx == destX && ny == destY) continue;
// Prevents NPC cars from occupying the player's taxi tile
if (nx == taxiX && ny == taxiY) {
    int now = glutGet(GLUT_ELAPSED_TIME);

    if (now >= hitUntil) {
        int penalty = (taxiColor == VEHICLE_RED_TAXI) ? 3 : 2;
        score -= penalty;
        hitUntil = now + 1000;
        setMsg("Car hit you! -" + toStr(penalty));
    }

    continue;
}
            npcX[i] = nx;
            npcY[i] = ny;
            carDir[i] = dir;
            break;
        }
    }
}
// Added by Muhammad Hassaan - 260201040
// Detects collisions using grid coordinates

bool trafficCollision() {
    return carAt(taxiX, taxiY, -1) >= 0;
}
// Added by :Muhammad Ayan Bajwa
// I added basic primitives, taxi art, board, destination, obstacles, passengers, and taxi drawing
void drawRect(float x1, float y1, float x2, float y2) {
    glBegin(GL_QUADS);
    glVertex2f(x1, y1); glVertex2f(x2, y1);
    glVertex2f(x2, y2); glVertex2f(x1, y2);
    glEnd();
}

void drawRectOutline(float x1, float y1, float x2, float y2, float lw) {
    glLineWidth(lw);
    glBegin(GL_LINE_LOOP);
    glVertex2f(x1, y1); glVertex2f(x2, y1);
    glVertex2f(x2, y2); glVertex2f(x1, y2);
    glEnd();
    glLineWidth(1);
}

void drawCircle(float cx, float cy, float r) {
    glBegin(GL_TRIANGLE_FAN);
    glVertex2f(cx, cy);
    for (int i = 0; i <= 24; i++) {
        float a = i * 2.0f * 3.14159f / 24.0f;
        glVertex2f(cx + r * cos(a), cy + r * sin(a));
    }
    glEnd();
}

void drawText(float x, float y, string s, void* font) {
    glRasterPos2f(x, y);
    for (int i = 0; i < (int)s.length(); i++)
        glutBitmapCharacter(font, s[i]);
}

void drawRedTaxiArt(float px, float py, float w, float h) {
    glColor3f(0.03f, 0.03f, 0.06f);
    drawRect(px + 0.08f * w, py + 0.05f * h, px + 0.94f * w, py + 0.12f * h);

    glColor3f(0.08f, 0.09f, 0.12f);
    drawRect(px + 0.13f * w, py + 0.56f * h, px + 0.17f * w, py + 0.72f * h);
    glColor3f(0.42f, 0.78f, 0.96f);
    drawRect(px + 0.06f * w, py + 0.70f * h, px + 0.22f * w, py + 0.77f * h);

    glColor3f(0.07f, 0.08f, 0.11f);
    drawRect(px + 0.07f * w, py + 0.20f * h, px + 0.95f * w, py + 0.48f * h);
    glColor3f(0.92f, 0.20f, 0.22f);
    drawRect(px + 0.09f * w, py + 0.23f * h, px + 0.93f * w, py + 0.45f * h);

    glColor3f(0.07f, 0.08f, 0.11f);
    drawRect(px + 0.24f * w, py + 0.46f * h, px + 0.66f * w, py + 0.74f * h);
    glColor3f(0.92f, 0.20f, 0.22f);
    drawRect(px + 0.26f * w, py + 0.48f * h, px + 0.63f * w, py + 0.71f * h);

    glColor3f(0.35f, 0.75f, 0.96f);
    drawRect(px + 0.31f * w, py + 0.50f * h, px + 0.46f * w, py + 0.67f * h);
    drawRect(px + 0.48f * w, py + 0.50f * h, px + 0.59f * w, py + 0.67f * h);

    glColor3f(1.0f, 0.85f, 0.25f);
    drawRect(px + 0.09f * w, py + 0.36f * h, px + 0.14f * w, py + 0.44f * h);
    glColor3f(0.75f, 0.93f, 1.0f);
    drawRect(px + 0.84f * w, py + 0.39f * h, px + 0.93f * w, py + 0.44f * h);

    float r = 0.16f * h;
    float wy = py + 0.22f * h;
    float wx1 = px + 0.25f * w;
    float wx2 = px + 0.77f * w;

    glColor3f(0.05f, 0.05f, 0.07f);
    drawCircle(wx1, wy, r);
    drawCircle(wx2, wy, r);

    glColor3f(0.95f, 0.52f, 0.05f);
    drawCircle(wx1, wy, r * 0.62f);
    drawCircle(wx2, wy, r * 0.62f);

    glColor3f(0.12f, 0.12f, 0.15f);
    drawCircle(wx1, wy, r * 0.22f);
    drawCircle(wx2, wy, r * 0.22f);
}

void drawYellowTaxiArt(float px, float py, float w, float h) {
    glColor3f(0.35f, 0.38f, 0.45f);
    drawRect(px + 0.08f * w, py + 0.06f * h, px + 0.92f * w, py + 0.11f * h);

    glColor3f(0.08f, 0.09f, 0.12f);
    drawRect(px + 0.10f * w, py + 0.72f * h, px + 0.28f * w, py + 0.80f * h);
    drawRect(px + 0.14f * w, py + 0.44f * h, px + 0.24f * w, py + 0.74f * h);
    glColor3f(1.0f, 0.82f, 0.18f);
    drawRect(px + 0.12f * w, py + 0.73f * h, px + 0.26f * w, py + 0.78f * h);
    drawRect(px + 0.16f * w, py + 0.46f * h, px + 0.22f * w, py + 0.72f * h);

    glColor3f(0.08f, 0.09f, 0.12f);
    drawRect(px + 0.22f * w, py + 0.24f * h, px + 0.92f * w, py + 0.48f * h);
    drawRect(px + 0.30f * w, py + 0.46f * h, px + 0.56f * w, py + 0.64f * h);

    glColor3f(1.0f, 0.80f, 0.15f);
    drawRect(px + 0.24f * w, py + 0.27f * h, px + 0.89f * w, py + 0.45f * h);
    drawRect(px + 0.32f * w, py + 0.46f * h, px + 0.54f * w, py + 0.60f * h);

    glColor3f(0.32f, 0.72f, 0.96f);
    drawRect(px + 0.36f * w, py + 0.48f * h, px + 0.54f * w, py + 0.58f * h);
    glColor3f(0.85f, 0.95f, 1.0f);
    drawRect(px + 0.48f * w, py + 0.50f * h, px + 0.55f * w, py + 0.66f * h);

    glColor3f(1.0f, 0.80f, 0.15f);
    drawRect(px + 0.84f * w, py + 0.24f * h, px + 0.94f * w, py + 0.34f * h);

    float r = 0.20f * h;
    float wy = py + 0.26f * h;
    float wx1 = px + 0.24f * w;
    float wx2 = px + 0.74f * w;

    glColor3f(0.07f, 0.08f, 0.12f);
    drawCircle(wx1, wy, r);
    drawCircle(wx2, wy, r);

    glColor3f(0.35f, 0.38f, 0.48f);
    drawCircle(wx1, wy, r * 0.62f);
    drawCircle(wx2, wy, r * 0.62f);

    glColor3f(0.92f, 0.94f, 0.98f);
    drawCircle(wx1, wy, r * 0.22f);
    drawCircle(wx2, wy, r * 0.22f);
}

void drawVehicleArt(int type, float px, float py, float w, float h) {
    if (type == VEHICLE_RED_TAXI) drawRedTaxiArt(px, py, w, h);
    else drawYellowTaxiArt(px, py, w, h);
}

void drawDetailedBoard() {
    for (int y = 0; y < GRID; y++) {
        for (int x = 0; x < GRID; x++) {
            float px = tilePX(x), py = tilePY(y);
            if (board[y][x] == 0) {
                glColor3f(1.0f, 1.0f, 1.0f);
                drawRect(px, py, px + CELL, py + CELL);
                glColor3f(0.88f, 0.88f, 0.88f);
                drawRectOutline(px, py, px + CELL, py + CELL, 1.0f);
            } else {
                glColor3f(0.0f, 0.0f, 0.0f);
                drawRect(px, py, px + CELL, py + CELL);
                glColor3f(0.30f, 0.30f, 0.38f);
                drawRect(px + 6, py + 6, px + 12, py + 12);
                drawRect(px + 18, py + 6, px + 24, py + 12);
                drawRect(px + 6, py + 18, px + 12, py + 24);
                drawRect(px + 18, py + 18, px + 24, py + 24);
                glColor3f(0.22f, 0.22f, 0.30f);
                drawRectOutline(px + 1, py + 1, px + CELL - 1, py + CELL - 1, 1.0f);
            }
        }
    }
}

void drawDestination() {
    if (!carrying) return;
    float px = tilePX(destX), py = tilePY(destY);
    glColor3f(0.15f, 0.85f, 0.15f);
    drawRect(px, py, px + CELL, py + CELL);
    glColor3f(0.0f, 0.5f, 0.0f);
    drawRectOutline(px + 1, py + 1, px + CELL - 1, py + CELL - 1, 2.0f);
}

void drawObstacle(int x, int y, int type) {
    float px = tilePX(x), py = tilePY(y);
    if (type == 0) {
        glColor3f(0.45f, 0.25f, 0.1f);
        drawRect(px + 13, py + 3, px + 17, py + 14);
        glColor3f(0.1f, 0.6f, 0.1f);
        drawCircle(px + 15, py + 19, 8);
    } else {
        glColor3f(0.85f, 0.6f, 0.3f);
        drawRect(px + 5, py + 5, px + 25, py + 25);
        glColor3f(0.5f, 0.3f, 0.1f);
        glBegin(GL_LINES);
        glVertex2f(px + 5, py + 15); glVertex2f(px + 25, py + 15);
        glVertex2f(px + 15, py + 5); glVertex2f(px + 15, py + 25);
        glEnd();
    }
}

void drawPassenger(int x, int y) {
    float px = tilePX(x), py = tilePY(y);
    glColor3f(0, 0, 0);
    drawCircle(px + 15, py + 23, 3.5f);
    glLineWidth(2);
    glBegin(GL_LINES);
    glVertex2f(px + 15, py + 19); glVertex2f(px + 15, py + 10);
    glVertex2f(px + 8,  py + 15); glVertex2f(px + 22, py + 15);
    glVertex2f(px + 15, py + 10); glVertex2f(px + 10, py + 3);
    glVertex2f(px + 15, py + 10); glVertex2f(px + 20, py + 3);
    glEnd();
    glLineWidth(1);
}

void drawTaxi() {
    float px = tilePX(taxiX), py = tilePY(taxiY);
    drawVehicleArt(taxiColor, px, py, (float)CELL, (float)CELL);
    if (carrying) {
        glColor3f(1.0f, 0.95f, 0.80f);
        drawCircle(px + 15, py + 24, 2.5f);
    }
}
// Day 6: Car graphics, board border, full game draw, and arrow-key controls
void drawCarShape(float px, float py, float size, float r, float g, float b) {
    glColor3f(r, g, b);
    drawRect(px + 0.10f * size, py + 0.25f * size, px + 0.90f * size, py + 0.65f * size);
    drawRect(px + 0.25f * size, py + 0.65f * size, px + 0.75f * size, py + 0.85f * size);
    glColor3f(0.7f, 0.9f, 1.0f);
    drawRect(px + 0.32f * size, py + 0.68f * size, px + 0.48f * size, py + 0.80f * size);
    drawRect(px + 0.52f * size, py + 0.68f * size, px + 0.68f * size, py + 0.80f * size);
    glColor3f(0.0f, 0.0f, 0.0f);
    drawCircle(px + 0.28f * size, py + 0.25f * size, 0.12f * size);
    drawCircle(px + 0.72f * size, py + 0.25f * size, 0.12f * size);
}

void drawNPCCar(int x, int y, int color) {
    float px = tilePX(x), py = tilePY(y);
    switch (color) {
        case 0:  drawCarShape(px, py, CELL, 0.2f, 0.4f, 0.9f); break;
        case 1:  drawCarShape(px, py, CELL, 0.2f, 0.7f, 0.2f); break;
        case 2:  drawCarShape(px, py, CELL, 0.6f, 0.2f, 0.7f); break;
        default: drawCarShape(px, py, CELL, 0.1f, 0.8f, 0.8f); break;
    }
}

void drawBorder() {
    float bx0 = (float)BOARD_X0;
    float bx1 = (float)(BOARD_X0 + BOARD_PX);
    float by0 = (float)BOARD_Y0;
    float by1 = (float)(BOARD_Y0 + BOARD_PX);

    glColor3f(0.10f, 0.10f, 0.16f);
    drawRect(bx0, by0, bx1, by0 + 5);
    drawRect(bx0, by1 - 5, bx1, by1);
    drawRect(bx0, by0, bx0 + 5, by1);
    drawRect(bx1 - 5, by0, bx1, by1);

    glColor3f(1.0f, 0.85f, 0.0f);
    drawRectOutline(bx0 + 5, by0 + 5, bx1 - 5, by1 - 5, 2.0f);
}

void drawGame() {
    drawLeftMenu();
    drawRightMenu();
    drawBoard();
    drawDestination();
    for (int i = 0; i < NUM_OBS; i++)
        if (obsX[i] >= 0) drawObstacle(obsX[i], obsY[i], obsType[i]);
    for (int i = 0; i < MAX_PASS; i++)
        if (passActive[i]) drawPassenger(passX[i], passY[i]);
    for (int i = 0; i < carCount; i++)
     drawNPCCar(npcX[i], npcY[i], carColor[i]);
    drawTaxi();
    drawBorder();
    drawHUD();
}

void clearHoldKeys() {
    holdDX = 0;
    holdDY = 0;
}

void special(int k, int x, int y) {
    (void)x; (void)y;
    if (gameState != 3 || autoMode) return;

    if      (k == GLUT_KEY_UP)    { holdDX = 0;  holdDY = -1; }
    else if (k == GLUT_KEY_DOWN)  { holdDX = 0;  holdDY = 1;  }
    else if (k == GLUT_KEY_LEFT)  { holdDX = -1; holdDY = 0;  }
    else if (k == GLUT_KEY_RIGHT) { holdDX = 1;  holdDY = 0;  }
    else return;

    int now = glutGet(GLUT_ELAPSED_TIME);
    if (now - lastMove >= moveDelay()) {
        lastMove = now;
        movePlayer(holdDX, holdDY);
        glutPostRedisplay();
    }
}

void specialUp(int k, int x, int y) {
    (void)x; (void)y;
    if      (k == GLUT_KEY_UP && holdDY == -1)    holdDY = 0;
    else if (k == GLUT_KEY_DOWN && holdDY == 1)     holdDY = 0;
    else if (k == GLUT_KEY_LEFT && holdDX == -1)    holdDX = 0;
    else if (k == GLUT_KEY_RIGHT && holdDX == 1)    holdDX = 0;
}
// Day 7: AUTO driving with BFS pathfinding
int findStep(int mode, int avoidCars, int &sdx, int &sdy) {
    int dist[GRID][GRID], parX[GRID][GRID], parY[GRID][GRID];
    int qx[GRID * GRID], qy[GRID * GRID];
    int head = 0, tail = 0;
    for (int y = 0; y < GRID; y++)
        for (int x = 0; x < GRID; x++)
            dist[y][x] = -1;

    dist[taxiY][taxiX] = 0;
    qx[tail] = taxiX; qy[tail] = taxiY; tail++;
    int fx = -1, fy = -1;

    while (head < tail) {
        int cx = qx[head], cy = qy[head]; head++;
        int isTarget = (mode == 1) ? (cx == destX && cy == destY)
                                   : (findAdjacentPassenger(cx, cy) >= 0);
        if (isTarget) { fx = cx; fy = cy; break; }
        for (int d = 0; d < 4; d++) {
            int nx = cx + DX[d], ny = cy + DY[d];
            if (!isInside(nx, ny) || board[ny][nx] != 0 || dist[ny][nx] != -1) continue;
            if (obstacleAt(nx, ny) >= 0 || passengerAt(nx, ny) >= 0) continue;
            if (avoidCars && carAt(nx, ny, -1) >= 0) continue;
            dist[ny][nx] = dist[cy][cx] + 1;
            parX[ny][nx] = cx; parY[ny][nx] = cy;
            qx[tail] = nx; qy[tail] = ny; tail++;
        }
    }
    if (fx < 0 || (fx == taxiX && fy == taxiY)) return 0;

    int x = fx, y = fy;
    while (!(parX[y][x] == taxiX && parY[y][x] == taxiY)) {
        int px = parX[y][x], py = parY[y][x];
        x = px; y = py;
    }
    sdx = x - taxiX;
    sdy = y - taxiY;
    return 1;
}

int findStepToTile(int tx, int ty, int avoidCars, int &sdx, int &sdy) {
    int dist[GRID][GRID], parX[GRID][GRID], parY[GRID][GRID];
    int qx[GRID * GRID], qy[GRID * GRID];
    int head = 0, tail = 0;
    for (int y = 0; y < GRID; y++)
        for (int x = 0; x < GRID; x++)
            dist[y][x] = -1;

    dist[taxiY][taxiX] = 0;
    qx[tail] = taxiX; qy[tail] = taxiY; tail++;
    int found = 0;

    while (head < tail) {
        int cx = qx[head], cy = qy[head]; head++;
        if (cx == tx && cy == ty) { found = 1; break; }
        for (int d = 0; d < 4; d++) {
            int nx = cx + DX[d], ny = cy + DY[d];
            if (!isInside(nx, ny) || board[ny][nx] != 0 || dist[ny][nx] != -1) continue;
            if (obstacleAt(nx, ny) >= 0 || passengerAt(nx, ny) >= 0) continue;
            if (avoidCars && carAt(nx, ny, -1) >= 0) continue;
            dist[ny][nx] = dist[cy][cx] + 1;
            parX[ny][nx] = cx; parY[ny][nx] = cy;
            qx[tail] = nx; qy[tail] = ny; tail++;
        }
    }
    if (!found || (tx == taxiX && ty == taxiY)) return 0;

    int x = tx, y = ty;
    while (!(parX[y][x] == taxiX && parY[y][x] == taxiY)) {
        int px = parX[y][x], py = parY[y][x];
        x = px; y = py;
    }
    sdx = x - taxiX;
    sdy = y - taxiY;
    return 1;
}

// Added by Muhammad Hassaan - 260201040
// automatic driving
void autoDriveStep() {
    int now = glutGet(GLUT_ELAPSED_TIME);

    if (now - lastMove < moveDelay())
        return;

    lastMove = now;

    int dx = 0, dy = 0;

    if (carrying) {
        if (taxiX == destX && taxiY == destY) {
            pickupOrDrop();
            return;
        }

        if (!findStepToTile(destX, destY, 0, dx, dy)) {
            setMsg("Auto: No available route");
            return;
        }
    }
    else {
        if (findAdjacentPassenger(taxiX, taxiY) >= 0) {
            pickupOrDrop();
            return;
        }

        if (!findStep(0, 0, dx, dy))
            return;
    }

    // Wait if traffic is blocking the next tile
    if (carAt(taxiX + dx, taxiY + dy, -1) >= 0)
        return;

    movePlayer(dx, dy);
}