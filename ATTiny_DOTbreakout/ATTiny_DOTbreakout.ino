/**
 * DOTbreakout - Classic Breakout game for 8x8 LED Matrix
 *
 * Hardware: ATtiny85 + MAX7219 LED Matrix
 * Controls: LEFT/RIGHT buttons to move paddle, CHORD to pause/restart
 *
 * Display Layout (8x8) - rotated 180 degrees:
 *   Row 0 (top):    Paddle
 *   Rows 1-4:       Play area
 *   Row 5:          Bricks row 1
 *   Row 6:          Bricks row 2
 *   Row 7 (bottom): Bricks row 3
 */

#include <DotPlatform.h>

// Game states
#define STATE_PLAYING   0
#define STATE_PAUSED    1
#define STATE_DEAD      2
#define STATE_WON       3

// Directions for ball movement
#define DIR_UP_LEFT     0
#define DIR_UP_RIGHT    1
#define DIR_DOWN_LEFT   2
#define DIR_DOWN_RIGHT  3

// Game constants
#define PADDLE_Y        0       // Paddle on bottom row
#define PADDLE_WIDTH    2       // Paddle is 2 pixels wide
#define BRICK_ROWS      3       // 3 rows of bricks at top
#define BRICK_START_Y   5       // Bricks start at row 5 (top is row 7)

// Ball movement deltas: [direction] = {dx, dy}
const int8_t BALL_DX[] = {-1, 1, -1, 1};   // Left, Right, Left, Right
const int8_t BALL_DY[] = {1, 1, -1, -1};   // Up, Up, Down, Down

// Helper to draw pixel with 180-degree rotation
#define drawPixel(px, py) Dot.display.setPixel(7 - (px), 7 - (py), true)

// Speed progression (ms per tick) - gets faster as bricks are cleared
const uint16_t SPEEDS[] PROGMEM = {300, 260, 220, 180, 150};

// Game state variables
uint8_t gameState = STATE_PLAYING;
uint8_t bricks[BRICK_ROWS];     // Each byte is a row of 8 bricks (1 bit per brick)
int8_t paddleX;                 // Paddle left edge position (0-6)
int8_t ballX, ballY;            // Ball position
uint8_t ballDir;                // Ball direction (0-3)
uint8_t bricksRemaining;        // Count of remaining bricks
uint32_t lastTick;              // Last game tick time
uint8_t frame;                  // Frame counter for animations

/**
 * Get tick interval based on bricks cleared
 */
uint16_t getTickInterval() {
    uint8_t cleared = (BRICK_ROWS * 8) - bricksRemaining;
    uint8_t speedIndex = cleared / 5;
    if (speedIndex > 4) speedIndex = 4;
    return pgm_read_word(&SPEEDS[speedIndex]);
}

/**
 * Initialize/reset the game state
 */
void resetGame() {
    // Fill all brick rows (all 8 bits set = all bricks present)
    for (uint8_t i = 0; i < BRICK_ROWS; i++) {
        bricks[i] = 0xFF;
    }
    bricksRemaining = BRICK_ROWS * 8;

    // Center the paddle
    paddleX = 3;

    // Start ball above paddle, moving up-right
    ballX = 4;
    ballY = 2;
    ballDir = DIR_UP_RIGHT;

    gameState = STATE_PLAYING;
    lastTick = millis();
    frame = 0;
}

/**
 * Check if a brick exists at the given position
 */
bool hasBrick(int8_t x, int8_t y) {
    if (y < BRICK_START_Y || y > 7 || x < 0 || x > 7) return false;
    uint8_t row = y - BRICK_START_Y;
    return (bricks[row] & (1 << x)) != 0;
}

/**
 * Remove a brick at the given position
 */
void removeBrick(int8_t x, int8_t y) {
    if (y < BRICK_START_Y || y > 7) return;
    uint8_t row = y - BRICK_START_Y;
    if (bricks[row] & (1 << x)) {
        bricks[row] &= ~(1 << x);
        bricksRemaining--;
    }
}

/**
 * Move the ball and handle collisions
 */
void moveBall() {
    int8_t dx = BALL_DX[ballDir];
    int8_t dy = BALL_DY[ballDir];
    int8_t newX = ballX + dx;
    int8_t newY = ballY + dy;

    // Wall collision (left/right)
    if (newX < 0 || newX > 7) {
        // Reverse horizontal direction
        ballDir ^= 0x01;  // Toggle bit 0: left<->right
        dx = -dx;
        newX = ballX + dx;
    }

    // Ceiling collision (top)
    if (newY > 7) {
        ballDir ^= 0x02;  // Toggle bit 1: up<->down
        dy = -dy;
        newY = ballY + dy;
    }

    // Floor collision (bottom) - lose condition
    if (newY < 0) {
        gameState = STATE_DEAD;
        return;
    }

    // Paddle collision
    if (newY == PADDLE_Y) {
        if (newX >= paddleX && newX < paddleX + PADDLE_WIDTH) {
            // Ball hit paddle - bounce up
            ballDir ^= 0x02;  // Toggle vertical direction

            // Add some angle variation based on where ball hits paddle
            if (newX == paddleX && dx > 0) {
                // Hit left edge while moving right - bounce left
                ballDir ^= 0x01;
            } else if (newX == paddleX + PADDLE_WIDTH - 1 && dx < 0) {
                // Hit right edge while moving left - bounce right
                ballDir ^= 0x01;
            }

            dy = -dy;
            newY = ballY + dy;
        }
    }

    // Brick collision
    if (hasBrick(newX, newY)) {
        removeBrick(newX, newY);

        // Determine which direction to bounce
        bool hitFromSide = hasBrick(ballX, newY) == false && hasBrick(newX, ballY) == true;
        bool hitFromTop = hasBrick(ballX, newY) == true && hasBrick(newX, ballY) == false;

        if (hitFromSide) {
            ballDir ^= 0x01;  // Reverse horizontal
            newX = ballX;
        } else if (hitFromTop) {
            ballDir ^= 0x02;  // Reverse vertical
            newY = ballY;
        } else {
            // Corner hit or both clear - reverse both
            ballDir ^= 0x03;
            newX = ballX;
            newY = ballY;
        }

        // Check win condition
        if (bricksRemaining == 0) {
            gameState = STATE_WON;
            return;
        }
    }

    // Update ball position
    ballX = newX;
    ballY = newY;
}

/**
 * Handle button input
 */
void handleInput() {
    if (Dot.input.pressed(BTN_LEFT)) {
        if (gameState == STATE_PLAYING && paddleX > 0) {
            paddleX--;
        }
    }

    if (Dot.input.pressed(BTN_RIGHT)) {
        if (gameState == STATE_PLAYING && paddleX < 8 - PADDLE_WIDTH) {
            paddleX++;
        }
    }

    // Chord (both buttons) = pause/resume/restart
    if (Dot.input.pressed(BTN_CHORD)) {
        if (gameState == STATE_DEAD || gameState == STATE_WON) {
            resetGame();
        } else if (gameState == STATE_PLAYING) {
            gameState = STATE_PAUSED;
        } else if (gameState == STATE_PAUSED) {
            gameState = STATE_PLAYING;
            lastTick = millis();
        }
    }
}

/**
 * Render the game state to the display
 */
void render() {
    Dot.display.clear();

    // Draw bricks
    for (uint8_t row = 0; row < BRICK_ROWS; row++) {
        for (uint8_t x = 0; x < 8; x++) {
            if (bricks[row] & (1 << x)) {
                drawPixel(x, BRICK_START_Y + row);
            }
        }
    }

    // Draw paddle
    for (uint8_t i = 0; i < PADDLE_WIDTH; i++) {
        drawPixel(paddleX + i, PADDLE_Y);
    }

    // Draw ball (blink when paused)
    if (gameState != STATE_PAUSED || (frame & 0x04)) {
        drawPixel(ballX, ballY);
    }

    Dot.display.show();
}

/**
 * Render win animation - all LEDs blink
 */
void renderWin() {
    if (frame & 0x08) {
        // All LEDs on
        for (uint8_t y = 0; y < 8; y++) {
            for (uint8_t x = 0; x < 8; x++) {
                drawPixel(x, y);
            }
        }
    } else {
        Dot.display.clear();
    }
    Dot.display.show();
}

/**
 * Render death animation - show remaining bricks as score
 */
void renderDead() {
    Dot.display.clear();

    // Show how many bricks were cleared as filled rows from bottom
    uint8_t cleared = (BRICK_ROWS * 8) - bricksRemaining;
    uint8_t fullRows = cleared / 8;
    uint8_t partialBits = cleared % 8;

    // Blink the display
    if (frame & 0x08) {
        // Draw full rows
        for (uint8_t y = 0; y < fullRows && y < 8; y++) {
            for (uint8_t x = 0; x < 8; x++) {
                drawPixel(x, y);
            }
        }
        // Draw partial row
        if (fullRows < 8) {
            for (uint8_t x = 0; x < partialBits; x++) {
                drawPixel(x, fullRows);
            }
        }
    }

    Dot.display.show();
}

void setup() {
    Dot.begin();
    randomSeed(analogRead(0));
    resetGame();
}

void loop() {
    Dot.update();
    handleInput();

    if (gameState == STATE_PLAYING) {
        // Check if it's time for a game tick
        uint32_t now = millis();
        if (now - lastTick >= getTickInterval()) {
            lastTick = now;
            moveBall();
        }
    }

    // Render based on game state
    if (gameState == STATE_WON) {
        renderWin();
    } else if (gameState == STATE_DEAD) {
        renderDead();
    } else {
        render();
    }

    frame++;
    Dot.waitFrame(30);  // 30 FPS
}
