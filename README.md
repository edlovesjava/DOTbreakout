# DOTbreakout

A classic Breakout game for the DOT platform - an 8x8 LED matrix powered by ATtiny85.

## Hardware

- ATtiny85 microcontroller
- MAX7219 LED matrix driver
- 8x8 LED matrix display
- 2 buttons (LEFT/RIGHT)
- 3xAAA batteries

## Dependencies

This project requires the [DOTplatform](https://github.com/yourusername/DOTplatform) library.

## Controls

| Input | Action |
|-------|--------|
| LEFT button | Move paddle left |
| RIGHT button | Move paddle right |
| BOTH buttons (chord) | Pause/Resume/Restart |

## Game Rules

- Break all 24 bricks (3 rows of 8) to win
- Don't let the ball fall below the paddle
- Ball speeds up as you clear more bricks
- Press both buttons to restart after game over

## Display Layout

```
Row 7: ████████  <- Bricks (row 3)
Row 6: ████████  <- Bricks (row 2)
Row 5: ████████  <- Bricks (row 1)
Row 4: ........  <- Play area
Row 3: ........
Row 2: ....●...  <- Ball
Row 1: ........
Row 0: ...██...  <- Paddle
```

## Building

1. Install Arduino IDE
2. Add ATtiny85 board support
3. Install the DOTplatform library
4. Open `ATTiny_DOTbreakout/ATTiny_DOTbreakout.ino`
5. Select ATtiny85 @ 8MHz (internal)
6. Upload via ISP programmer
