# DOTbreakout - Game Design Document

## Overview

DOTbreakout is a simplified Breakout clone designed for an 8x8 LED matrix with only 2 input buttons. The game challenges players to clear all bricks by bouncing a ball off a paddle.

## Display Layout

The 8x8 matrix is divided into zones:

| Rows | Purpose |
|------|---------|
| 5-7 | Brick field (3 rows × 8 bricks = 24 total) |
| 1-4 | Play area for ball movement |
| 0 | Paddle zone |

## Game Elements

### Paddle
- Width: 2 pixels
- Position: Row 0 (bottom)
- Movement: Horizontal only (positions 0-6)
- Control: LEFT/RIGHT buttons move 1 pixel per press

### Ball
- Size: 1 pixel
- Movement: Diagonal in 4 directions
- Speed: Increases as bricks are cleared
- Starts above paddle, moving up-right

### Bricks
- Total: 24 bricks (3 rows of 8)
- Each brick is 1 pixel
- Destroyed on ball contact

## Game States

| State | Description | Transitions |
|-------|-------------|-------------|
| PLAYING | Normal gameplay | → PAUSED (chord), → DEAD (ball lost), → WON (all bricks) |
| PAUSED | Frozen, ball blinks | → PLAYING (chord) |
| DEAD | Game over | → PLAYING (chord restarts) |
| WON | Victory | → PLAYING (chord restarts) |

## Ball Physics

### Direction Encoding
The ball direction uses 2 bits:
- Bit 0: Horizontal (0=left, 1=right)
- Bit 1: Vertical (0=up, 1=down)

```
DIR_UP_LEFT     = 0b00
DIR_UP_RIGHT    = 0b01
DIR_DOWN_LEFT   = 0b10
DIR_DOWN_RIGHT  = 0b11
```

### Collision Response

| Surface | Response |
|---------|----------|
| Left/Right wall | Reverse horizontal (XOR bit 0) |
| Ceiling (top) | Reverse vertical (XOR bit 1) |
| Paddle | Reverse vertical + angle variation |
| Brick | Context-dependent (side/top/corner) |
| Floor (bottom) | Game over |

### Paddle Angle Variation
When the ball hits the paddle edge opposite to its direction, it reverses horizontal direction. This allows players to aim the ball.

## Difficulty Progression

Ball speed increases based on bricks cleared:

| Bricks Cleared | Tick Interval |
|----------------|---------------|
| 0-4 | 300ms |
| 5-9 | 260ms |
| 10-14 | 220ms |
| 15-19 | 180ms |
| 20+ | 150ms |

## Visual Feedback

### During Play
- Bricks: Solid lit pixels
- Paddle: 2 solid lit pixels
- Ball: Single lit pixel (blinks when paused)

### Game Over (DEAD)
- Display blinks showing score
- Score displayed as filled rows from bottom
- Each 8 bricks cleared = 1 full row

### Victory (WON)
- All 64 LEDs blink on/off

## Memory Budget

Running on ATtiny85 with 512 bytes RAM:

| Variable | Size | Purpose |
|----------|------|---------|
| bricks[3] | 3 bytes | Brick state (bit field) |
| paddleX | 1 byte | Paddle position |
| ballX, ballY | 2 bytes | Ball position |
| ballDir | 1 byte | Ball direction |
| bricksRemaining | 1 byte | Remaining brick count |
| gameState | 1 byte | Current game state |
| lastTick | 4 bytes | Timing |
| frame | 1 byte | Animation counter |
| **Total** | ~14 bytes | Game state |

Plus display buffer (8 bytes) and stack usage.

## Input Handling

### Button Mapping
- LEFT: Move paddle left (1 pixel)
- RIGHT: Move paddle right (1 pixel)
- CHORD (both): Pause/Resume/Restart

### Responsiveness
- Paddle movement is immediate (30 FPS responsive)
- Ball movement is tick-based (150-300ms)
- This allows precise paddle control at any ball speed

## Future Enhancements

Potential improvements within hardware constraints:
- Multiple lives (start with 3 balls)
- Power-ups (wider paddle, slow ball)
- Different brick patterns
- Sound effects via PWM
