# Arduino VGA Tetris

A classic Tetris clone implemented in C++ for Arduino using the **VGAX** library for VGA video output and chiptune audio generation.

Demonstration video: https://www.youtube.com/shorts/cbLL6wUEB5Y?feature=share

## Features

* **Classic Gameplay**: Complete 10x20 grid with all 7 standard tetrominoes (O, I, J, L, S, Z, T), clockwise rotation with wall-kick collision detection, and line-clearing mechanics.
* **Next & Hold Boxes**: Dedicated UI panels displaying the upcoming piece and allowing the player to swap/hold the current piece once per drop.
* **Live Score & Line Counter**: Real-time tracking of cleared lines (+20 points per line) and placed blocks (+5 points per placement) rendered via a custom 3x5 bitmap font and 7-segment style digits.
* **Chiptune Soundtrack**: Built-in background music playing the iconic *Korobeiniki* (Tetris Theme A) at 150 BPM using PROGMEM note arrays and staccato phrasing.
* **Analog Joystick Controls**: Smooth movement, soft drop, hold action, and button-triggered rotation.

## Hardware Requirements & Pinout

To run this sketch, you need an Arduino board compatible with the `VGAX` library (such as Arduino Uno or Nano), a VGA breakout circuit, a piezo buzzer/speaker (handled by `VGAX`), and an analog joystick module.

| Component | Arduino Pin | Notes |
| :--- | :--- | :--- |
| **Joystick X-Axis** | `A2` | Horizontal movement (Left / Right)  |
| **Joystick Y-Axis** | `A1` | Vertical movement (Up = Hold, Down = Soft Drop)  |
| **Joystick Button** | `D8` | Configured with `INPUT_PULLUP` (Start game & Rotate) 

*(Note: Standard VGAX video and audio pins apply depending on your specific board configuration).*

## Controls

* **Press Joystick Button**: Start the game from the initial screen.
* **Joystick Left / Right**: Move the active tetromino horizontally.
* **Joystick Down**: Accelerate downward movement (soft drop).
* **Joystick Up**: Swap the current piece with the **Hold** slot (can be used once per piece drop).
* **Joystick Button (In-Game)**: Rotate the tetromino clockwise.
