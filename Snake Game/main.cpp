#define GL_SILENCE_DEPRECATION
#include <GLUT/glut.h>
#include <cstdio>
#include <cstdlib>
#include <ctime>
#include <cstring>
#include <cmath>

// Game States
enum GameState { START_SCREEN, LEVEL_SELECT, PLAYING, PAUSED, GAME_OVER };
GameState currentState = START_SCREEN;

// Grid / Snake
const int GRID_SIZE = 20;
const float CELL = 2.0f / GRID_SIZE;   // NDC cell size (-1..1 range)

int snakeX[400], snakeY[400];
int snakeLength = 3;
int dirX = 1, dirY = 0;

int foodX, foodY;

int score = 0;
int highScore = 120;   // starting high score like the reference image
int level = 1;  
int selectedLevel = 0;   
int difficulty = 1; // 0-3 index for LEVEL_SELECT screen
int obstacleCount = 0;
int obstacleX[100], obstacleY[100];//for obstacles

const char* difficultyNames[3]  = { "EASY", "MEDIUM", "HARD" };

// Helper: Bitmap Text
void renderBitmapString(float x, float y, void *font, const char *string)
{
    glRasterPos2f(x, y);
    for (const char *c = string; *c != '\0'; c++) {
        glutBitmapCharacter(font, *c);
    }
}

// Helper: Bitmap text width (in NDC units)
float bitmapWidthNDC(void *font, const char *string, int windowSize)
{
    int pixelWidth = 0;
    for (const char *c = string; *c != '\0'; c++) {
        pixelWidth += glutBitmapWidth(font, *c);
    }
    return (pixelWidth * 2.0f) / windowSize; // convert pixels -> NDC (-1..1 spans windowSize px)
}

// Helper: Scalable Stroke Text
float strokeWidth(void *font, const char *string)
{
    float w = 0;
    for (const char *c = string; *c != '\0'; c++) {
        w += glutStrokeWidth(font, *c);
    }
    return w;
}

void renderStrokeString(float x, float y, float scale, void *font, const char *string)
{
    glPushMatrix();
    glTranslatef(x, y, 0);
    glScalef(scale, scale, 1.0f);
    for (const char *c = string; *c != '\0'; c++) {
        glutStrokeCharacter(font, *c);
    }
    glPopMatrix();
}

// Helper: grid -> NDC
float gx(int i) { return -1.0f + i * CELL; }
float gy(int j) { return -1.0f + j * CELL; }

// Food placement
void placeFood()
{
    foodX = rand() % GRID_SIZE;
    foodY = rand() % GRID_SIZE;
}

//Obstacles

void placeObstacles(){
    obstacleCount = level * 4;
    for (int i =0; i<obstacleCount;i++){
        obstacleX[i]= rand() % GRID_SIZE;
        obstacleY[i]= rand() % GRID_SIZE;


    }
}

// New Game
void newGame()
{
    snakeLength = 3;
    dirX = 1; 
    dirY = 0;

    snakeX[0] = GRID_SIZE / 2;     
    snakeY[0] = GRID_SIZE / 2;

    snakeX[1] = snakeX[0] - 1;    
    snakeY[1] = snakeY[0];

    snakeX[2] = snakeX[0] - 2;     
    snakeY[2] = snakeY[0];

    score = 0;
    difficulty = selectedLevel + 1;//easy 1,medium 2,hard 3
    
    level = 1;//start in this level
    placeFood();
    placeObstacles();
    obstacleCount = 0;
}

// Drawing: Generic filled circle
void drawCircle(float cx, float cy, float radius, GLfloat r, GLfloat g, GLfloat b)
{
    glPushMatrix();
    glTranslatef(cx, cy, 0);
    glBegin(GL_TRIANGLE_FAN);
        glColor3f(r, g, b);
        for (float t = 0; t <= 2 * 3.1416f; t += 0.2f) {
            glVertex2f(cos(t) * radius, sin(t) * radius);
        }
    glEnd();
    glPopMatrix();
}

// Drawing: Apple (circle fan)
void drawApple(float cx, float cy, float radius)
{
    drawCircle(cx, cy, radius, 0.9f, 0.1f, 0.1f);
}

// Drawing: snake mascot
void drawCuteSnake()
{
    float baseX = -0.15f, baseY = 0.55f;
    const int segments = 11;

    // body: coiled chain of circles, shrinking toward the tail
    for (int i = segments - 1; i >= 1; i--) {
        float t = i * 0.55f;
        float spiralR = 0.46f - i * 0.028f;
        float x = baseX + spiralR * cos(t);
        float y = baseY + spiralR * sin(t) * 0.85f;
        float segRadius = 0.125f - i * 0.006f;

        // alternate two shades of green for a friendly banded look
        if (i % 2 == 0) drawCircle(x, y, segRadius, 0.35f, 0.75f, 0.25f);
        else            drawCircle(x, y, segRadius, 0.25f, 0.60f, 0.20f);
    }

    // head (bigger circle at the front of the coil)
    float headX = baseX + 0.44f;
    float headY = baseY + 0.10f;
    drawCircle(headX, headY, 0.17f, 0.40f, 0.80f, 0.30f);

    // blush cheeks
    drawCircle(headX - 0.07f, headY - 0.04f, 0.028f, 1.0f, 0.6f, 0.6f);
    drawCircle(headX + 0.10f, headY - 0.04f, 0.028f, 1.0f, 0.6f, 0.6f);

    // eyes (white with black pupils)
    drawCircle(headX - 0.055f, headY + 0.09f, 0.042f, 1.0f, 1.0f, 1.0f);
    drawCircle(headX + 0.075f, headY + 0.09f, 0.042f, 1.0f, 1.0f, 1.0f);
    drawCircle(headX - 0.05f, headY + 0.09f, 0.020f, 0.0f, 0.0f, 0.0f);
    drawCircle(headX + 0.08f, headY + 0.09f, 0.020f, 0.0f, 0.0f, 0.0f);

    // forked tongue
    glBegin(GL_LINES);
        glColor3f(0.9f, 0.1f, 0.1f);
        glVertex2f(headX + 0.15f, headY - 0.03f);
        glVertex2f(headX + 0.22f, headY - 0.03f);
        glVertex2f(headX + 0.22f, headY - 0.03f);
        glVertex2f(headX + 0.34f, headY + 0.01f);
        glVertex2f(headX + 0.22f, headY - 0.03f);
        glVertex2f(headX + 0.34f, headY - 0.07f);
    glEnd();
}

// Drawing: Snake segment (quad)
void drawCell(int i, int j, GLfloat r, GLfloat g, GLfloat b)
{
    float x = gx(i), y = gy(j);
    float pad = CELL * 0.08f;
    glBegin(GL_QUADS);
        glColor3f(r, g, b);
        glVertex2f(x + pad,        y + pad);
        glVertex2f(x + CELL - pad, y + pad);
        glVertex2f(x + CELL - pad, y + CELL - pad);
        glVertex2f(x + pad,        y + CELL - pad);
    glEnd();
}

// Drawing: Grid lines
void drawGrid()
{
    glColor3f(0.15f, 0.15f, 0.15f);
    glBegin(GL_LINES);
    for (int i = 0; i <= GRID_SIZE; i++) {
        glVertex2f(gx(i), -1.0f);
        glVertex2f(gx(i),  1.0f);
        glVertex2f(-1.0f, gy(i));
        glVertex2f( 1.0f, gy(i));
    }
    glEnd();
}

// Screen: Start
void drawStartScreen()
{
    drawCuteSnake();

    // Title as one bigger line, still two-tone like the reference image
    float titleScale = 0.0018f;
    const char* part1 = "SNAKE ";
    const char* part2 = "GAME";
    float w1 = strokeWidth(GLUT_STROKE_ROMAN, part1) * titleScale;
    float w2 = strokeWidth(GLUT_STROKE_ROMAN, part2) * titleScale;
    float startX = -(w1 + w2) / 2.0f;
    float titleY = 0.05f;

    glLineWidth(3.0f);
    glColor3f(0.25f, 0.85f, 0.2f);
    renderStrokeString(startX, titleY, titleScale, GLUT_STROKE_ROMAN, part1);

    glColor3f(0.95f, 0.6f, 0.15f);
    renderStrokeString(startX + w1, titleY, titleScale, GLUT_STROKE_ROMAN, part2);
    glLineWidth(1.0f);

    // wooden-sign style box behind "PRESS ENTER TO START"
    glColor3f(0.35f, 0.22f, 0.1f);
    glBegin(GL_QUADS);
        glVertex2f(-0.35f, -0.42f);
        glVertex2f( 0.35f, -0.42f);
        glVertex2f( 0.35f, -0.18f);
        glVertex2f(-0.35f, -0.18f);
    glEnd();
    glColor3f(0.55f, 0.38f, 0.2f);
    glBegin(GL_LINE_LOOP);
        glVertex2f(-0.35f, -0.42f);
        glVertex2f( 0.35f, -0.42f);
        glVertex2f( 0.35f, -0.18f);
        glVertex2f(-0.35f, -0.18f);
    glEnd();

    glColor3f(1.0f, 1.0f, 0.2f);
    float line1W = bitmapWidthNDC(GLUT_BITMAP_HELVETICA_18, "PRESS ENTER", 900);
    float line2W = bitmapWidthNDC(GLUT_BITMAP_HELVETICA_18, "TO START", 900);
    renderBitmapString(-line1W / 2.0f, -0.24f, GLUT_BITMAP_HELVETICA_18, "PRESS ENTER");
    renderBitmapString(-line2W / 2.0f, -0.36f, GLUT_BITMAP_HELVETICA_18, "TO START");

    // controls pinned at the bottom
    glColor3f(0.8f, 0.8f, 0.8f);
    renderBitmapString(-0.1f, -0.7f, GLUT_BITMAP_HELVETICA_18, "CONTROLS");

    glColor3f(0.6f, 0.6f, 0.6f);
    renderBitmapString(-0.9f, -0.85f, GLUT_BITMAP_HELVETICA_12,
        "ARROWS - MOVE     P - PAUSE     ESC - EXIT");
}

// Screen: Level Select
void drawLevelSelectScreen()
{
    glColor3f(1.0f, 0.8f, 0.2f);
    renderBitmapString(-0.3f, 0.7f,GLUT_BITMAP_TIMES_ROMAN_24,"CHOOSE DIFFICULTY");

    float boxW = 0.45f;
    float boxH = 0.5f;
    float startX = -0.75f;
    float gap = 0.15f;

    for (int i = 0; i < 3; i++) {

        float x = startX + i * (boxW + gap);
        float y = -0.2f;

        // Highlight selected difficulty
        if (i == selectedLevel)
            glColor3f(1.0f, 1.0f, 1.0f);
        else
            glColor3f(0.4f, 0.4f, 0.4f);

        glBegin(GL_LINE_LOOP);
            glVertex2f(x, y);
            glVertex2f(x + boxW, y);
            glVertex2f(x + boxW, y + boxH);
            glVertex2f(x, y + boxH);
        glEnd();

        glColor3f(0.2f, 0.7f, 0.3f);

        glBegin(GL_QUADS);
            glVertex2f(x + 0.1f, y + 0.15f);
            glVertex2f(x + boxW - 0.1f, y + 0.15f);
            glVertex2f(x + boxW - 0.1f, y + 0.3f);
            glVertex2f(x + 0.1f, y + 0.3f);
        glEnd();

        glColor3f(1.0f, 1.0f, 1.0f);

        renderBitmapString(x + 0.08f,y - 0.1f,GLUT_BITMAP_HELVETICA_18,difficultyNames[i]);
    }

    glColor3f(0.7f, 0.7f, 0.7f);

    renderBitmapString(-0.35f, -0.75f, GLUT_BITMAP_HELVETICA_12,"LEFT/RIGHT TO SELECT - ENTER TO START");
}

// Screen: Playing
void drawPlayScreen()
{
    drawGrid();

    // Snake
    for (int i = 0; i < snakeLength; i++) {
        if (i == 0) drawCell(snakeX[i], snakeY[i], 0.3f, 0.9f, 0.3f); // head brighter
        else        drawCell(snakeX[i], snakeY[i], 0.2f, 0.6f, 0.2f);
    }
    // Obstacles
    for (int i = 0; i < obstacleCount; i++) {
    drawCell(obstacleX[i], obstacleY[i],
             0.6f, 0.3f, 0.1f);
    }

    // Food
    drawApple(gx(foodX) + CELL / 2, gy(foodY) + CELL / 2, CELL * 0.4f);

    // HUD text
    char buf[64];
    glColor3f(0.2f, 0.9f, 0.2f);
    sprintf(buf, "SCORE: %d", score);
    renderBitmapString(-0.95f, 0.9f, GLUT_BITMAP_HELVETICA_18, buf);

    glColor3f(1.0f, 0.9f, 0.2f);
    sprintf(buf, "HIGH SCORE: %d", highScore);
    renderBitmapString(-0.3f, 0.9f, GLUT_BITMAP_HELVETICA_18, buf);

    glColor3f(0.6f, 0.8f, 1.0f);
    sprintf(buf, "LEVEL: %d", level);
    renderBitmapString(0.55f, 0.9f, GLUT_BITMAP_HELVETICA_18, buf);
}

// Screen: Paused
void drawPauseScreen()
{
    drawPlayScreen(); // show frozen game underneath

    // dim overlay box
    glColor3f(0.0f, 0.05f, 0.1f);
    glBegin(GL_QUADS);
        glVertex2f(-0.5f, -0.4f);
        glVertex2f( 0.5f, -0.4f);
        glVertex2f( 0.5f,  0.4f);
        glVertex2f(-0.5f,  0.4f);
    glEnd();

    glColor3f(0.3f, 0.7f, 1.0f);
    glBegin(GL_LINE_LOOP);
        glVertex2f(-0.5f, -0.4f);
        glVertex2f( 0.5f, -0.4f);
        glVertex2f( 0.5f,  0.4f);
        glVertex2f(-0.5f,  0.4f);
    glEnd();

    glColor3f(0.3f, 0.7f, 1.0f);
    renderBitmapString(-0.2f, 0.25f, GLUT_BITMAP_TIMES_ROMAN_24, "PAUSED");

    glColor3f(1.0f, 1.0f, 1.0f);
    renderBitmapString(-0.35f, 0.05f, GLUT_BITMAP_HELVETICA_18, "P - RESUME");
    renderBitmapString(-0.35f, -0.1f, GLUT_BITMAP_HELVETICA_18, "N - NEW GAME");
    renderBitmapString(-0.35f, -0.25f, GLUT_BITMAP_HELVETICA_18, "Q - QUIT");
}

// Screen: Game Over (clean, simple version)
void drawGameOverScreen()
{
    // make sure nothing left over from another screen hides our shapes
    glDisable(GL_TEXTURE_2D);
    glDisable(GL_LIGHTING);
    glDisable(GL_BLEND);
    glLineWidth(1.0f);

    // solid dark navy background (no gradient, no alpha needed)
    glColor3f(0.06f, 0.05f, 0.14f);
    glBegin(GL_QUADS);
        glVertex2f(-1.0f, -1.0f);
        glVertex2f( 1.0f, -1.0f);
        glVertex2f( 1.0f,  1.0f);
        glVertex2f(-1.0f,  1.0f);
    glEnd();

    // "GAME OVER" title - simple shadow + main pass, no 4-layer glow
    float goScale = 0.0018f;
    const char* goText = "GAME OVER";
    float goW = strokeWidth(GLUT_STROKE_ROMAN, goText) * goScale;
    float goX = -goW / 2.0f;
    float goY = 0.56f;

    glLineWidth(2.5f);
    glColor3f(1.0f, 0.85f, 0.25f);                 // gold main
    renderStrokeString(goX, goY, goScale, GLUT_STROKE_ROMAN, goText);
    glLineWidth(1.0f);

    // panel behind score + buttons
    glColor3f(0.10f, 0.10f, 0.20f);
    glBegin(GL_QUADS);
        glVertex2f(-0.5f, -0.62f);
        glVertex2f( 0.5f, -0.62f);
        glVertex2f( 0.5f,  0.32f);
        glVertex2f(-0.5f,  0.32f);
    glEnd();

    glColor3f(0.35f, 0.6f, 0.95f);
    glLineWidth(2.0f);
    glBegin(GL_LINE_LOOP);
        glVertex2f(-0.5f, -0.62f);
        glVertex2f( 0.5f, -0.62f);
        glVertex2f( 0.5f,  0.32f);
        glVertex2f(-0.5f,  0.32f);
    glEnd();
    glLineWidth(1.0f);

    // score text
    char buf[64];
    glColor3f(0.5f, 1.0f, 0.6f);
    sprintf(buf, "SCORE: %d", score);
    renderBitmapString(-0.36f, 0.14f, GLUT_BITMAP_HELVETICA_18, buf);

    glColor3f(1.0f, 0.9f, 0.4f);
    sprintf(buf, "HIGH SCORE: %d", highScore);
    renderBitmapString(-0.36f, 0.00f, GLUT_BITMAP_HELVETICA_18, buf);

    // divider
    glColor3f(0.35f, 0.4f, 0.55f);
    glBegin(GL_LINES);
        glVertex2f(-0.42f, -0.10f);
        glVertex2f( 0.42f, -0.10f);
    glEnd();

    // three simple buttons: fill + border + label
    struct Btn { float y0, y1; float fr,fg,fb; float br,bg,bb; const char* label; float lx; };
    Btn buttons[3] = {
        { -0.24f, -0.14f, 0.10f,0.28f,0.14f, 0.35f,0.95f,0.5f, "N  -  NEW GAME",       -0.24f },
        { -0.38f, -0.28f, 0.28f,0.18f,0.03f, 0.95f,0.6f,0.15f, "ENTER  -  RESTART",    -0.28f },
        { -0.52f, -0.42f, 0.30f,0.05f,0.09f, 0.95f,0.25f,0.3f, "Q  -  QUIT",           -0.14f },
    };

    for (int i = 0; i < 3; i++) {
        glColor3f(buttons[i].fr, buttons[i].fg, buttons[i].fb);
        glBegin(GL_QUADS);
            glVertex2f(-0.42f, buttons[i].y0);
            glVertex2f( 0.42f, buttons[i].y0);
            glVertex2f( 0.42f, buttons[i].y1);
            glVertex2f(-0.42f, buttons[i].y1);
        glEnd();

        glColor3f(buttons[i].br, buttons[i].bg, buttons[i].bb);
        glLineWidth(2.0f);
        glBegin(GL_LINE_LOOP);
            glVertex2f(-0.42f, buttons[i].y0);
            glVertex2f( 0.42f, buttons[i].y0);
            glVertex2f( 0.42f, buttons[i].y1);
            glVertex2f(-0.42f, buttons[i].y1);
        glEnd();
        glLineWidth(1.0f);

        glColor3f(0.95f, 0.95f, 0.95f);
        renderBitmapString(buttons[i].lx, (buttons[i].y0 + buttons[i].y1) / 2.0f - 0.025f,
                            GLUT_BITMAP_HELVETICA_18, buttons[i].label);
    }
}

/* //Screen: Game Over
void drawGameOverScreen()
{
    glColor3f(0.9f, 0.1f, 0.1f);
    renderBitmapString(-0.35f, 0.4f, GLUT_BITMAP_TIMES_ROMAN_24, "GAME OVER");

    char buf[64];
    glColor3f(1.0f, 1.0f, 1.0f);
    sprintf(buf, "SCORE: %d", score);
    renderBitmapString(-0.3f, 0.1f, GLUT_BITMAP_HELVETICA_18, buf);

    sprintf(buf, "HIGH SCORE: %d", highScore);
    renderBitmapString(-0.3f, -0.05f, GLUT_BITMAP_HELVETICA_18, buf);

    glColor3f(0.9f, 0.4f, 0.4f);
    renderBitmapString(-0.3f, -0.3f, GLUT_BITMAP_HELVETICA_18, "N - NEW GAME");
    renderBitmapString(-0.3f, -0.45f, GLUT_BITMAP_HELVETICA_18, "ENTER - RESTART");
    renderBitmapString(-0.3f, -0.6f, GLUT_BITMAP_HELVETICA_18, "Q - QUIT");*/


// Display
void display()
{
    glClearColor(0.0f, 0.0f, 0.0f, 1.0f);
    glClear(GL_COLOR_BUFFER_BIT);

    switch (currentState) {
        case START_SCREEN:
            drawStartScreen();
            break;
        case LEVEL_SELECT:
            drawLevelSelectScreen();
            break;
        case PLAYING:
            drawPlayScreen();
            break;
        case PAUSED:
            drawPauseScreen();
            break;
        case GAME_OVER:
            drawGameOverScreen();
            break;
    }

    glFlush();
}

// Timer: Game Update
void updateGame(int value)
{
    if (currentState == PLAYING) {
        int newHeadX = snakeX[0] + dirX;
        int newHeadY = snakeY[0] + dirY;

        bool hitObstacle = false;

    for (int i = 0; i < obstacleCount; i++) {
        if (obstacleX[i] == newHeadX &&
        obstacleY[i] == newHeadY) {

        hitObstacle = true;
        break;
        }
    }       

        // wall collision or obstacle collison 
        if (newHeadX < 0 || newHeadX >= GRID_SIZE || newHeadY < 0 || newHeadY >= GRID_SIZE || hitObstacle) {
            if (score > highScore) highScore = score;
            currentState = GAME_OVER;
        } else {
            // self collision
            bool hitSelf = false;
            for (int i = 0; i < snakeLength; i++) {
                if (snakeX[i] == newHeadX && snakeY[i] == newHeadY) { hitSelf = true; break; }
            }
            if (hitSelf) {
                if (score > highScore) highScore = score;
                currentState = GAME_OVER;
            } else {
                bool grow = (newHeadX == foodX && newHeadY == foodY);
            if (grow && snakeLength < 400) {
                snakeLength++;
                score += 10;
                placeFood();

                // Level up every 50 points
                if (score % 50 == 0) {
                    level++;
                    placeObstacles();
                }
            }
                for (int i = snakeLength - 1; i > 0; i--) {
                    snakeX[i] = snakeX[i - 1];
                    snakeY[i] = snakeY[i - 1];
                }
                snakeX[0] = newHeadX;
                snakeY[0] = newHeadY;
            }
        }
    }

    glutPostRedisplay();

    int speed;

        if (difficulty == 1)
            speed = 300;       // Easy
        else if (difficulty == 2)
            speed = 220;       // Medium
        else
            speed = 150;       // Hard

        // Become faster after each level
        speed -= (level - 1) * 15;

        if (speed < 50)
            speed = 50;
            glutTimerFunc(speed, updateGame, 0);
}

// Keyboard: Regular keys
void keyboard(unsigned char key, int x, int y)
{
    switch (key)
    {
        case 13: // ENTER
            if (currentState == START_SCREEN) {
                currentState = LEVEL_SELECT;
            } else if (currentState == LEVEL_SELECT) {
                newGame();
                currentState = PLAYING;
            } else if (currentState == GAME_OVER) {
                newGame();
                currentState = PLAYING;
            }
            break;

        case 'p':
        case 'P':
            if (currentState == PLAYING) currentState = PAUSED;
            else if (currentState == PAUSED) currentState = PLAYING;
            break;

        case 'n':
        case 'N':
            if (currentState == PAUSED || currentState == GAME_OVER) {
                currentState = LEVEL_SELECT;
            }
            break;

        case 's':
        case 'S':
            // settings placeholder - reserved for future use
            break;

        case 'q':
        case 'Q':
            if (currentState == PAUSED || currentState == GAME_OVER) {
                exit(0);
            }
            break;

        case 27: // ESC
            exit(0);
            break;
    }

    glutPostRedisplay();
}

// Keyboard: Special keys (arrows)
void specialKeys(int key, int x, int y)
{
    switch (key)
    {
        case GLUT_KEY_LEFT:
            if (currentState == LEVEL_SELECT) {
                selectedLevel = (selectedLevel + 2) % 3;
            } else if (currentState == PLAYING && dirX != 1) {
                dirX = -1; dirY = 0;
            }
            break;

        case GLUT_KEY_RIGHT:
            if (currentState == LEVEL_SELECT) {
                selectedLevel = (selectedLevel + 1) % 3;
            } else if (currentState == PLAYING && dirX != -1) {
                dirX = 1; dirY = 0;
            }
            break;

        case GLUT_KEY_UP:
            if (currentState == PLAYING && dirY != -1) {
                dirX = 0; dirY = 1;
            }
            break;

        case GLUT_KEY_DOWN:
            if (currentState == PLAYING && dirY != 1) {
                dirX = 0; dirY = -1;
            }
            break;
    }

    glutPostRedisplay();
}

int main(int argc, char** argv)
{
    srand((unsigned int)time(0));

    glutInit(&argc, argv);
    glutInitDisplayMode(GLUT_SINGLE | GLUT_RGB);
    glutInitWindowSize(900, 900);
    glutInitWindowPosition(80, 50);
    glutCreateWindow("Snake Game");

    glClearColor(0.0f, 0.0f, 0.0f, 1.0f);

    glutDisplayFunc(display);
    glutKeyboardFunc(keyboard);
    glutSpecialFunc(specialKeys);
    glutTimerFunc(150, updateGame, 0);

    glutMainLoop();
    return 0;
}
