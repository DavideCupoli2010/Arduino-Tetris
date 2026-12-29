#include <VGAX.h>
#include <string.h>

/*
    CONSTANTS
*/

#define JOYSTICK_BUTTON 8
#define LOAD_BUTTON 12
#define SAVE_BUTTON 13

#define JOYSTICK_X A2
#define JOYSTICK_Y A1
#define JOYSTICK_BOUND 500

#define BLACK 0
#define RED 1
#define GREEN 2
#define YELLOW 3

#define DELTA_TIME 500
#define DOWN_TIME 50
#define LR_TIME 125
#define HOLD_TIME 200

#define E 329.0
#define G_DIESIS 415.0
#define A 440.0
#define B 493.0
#define C 523.0
#define D 587.0
#define hE 659.0
#define hF 698.0
#define hG 783.0
#define hG_DIESIS 830.0
#define hA 880.0

#define PAUSA 0

#define STACCATO_TIME 0.05
#define HN (1.0/2.0)
#define QN (1.0/4.0)
#define EN (1.0/8.0)

#define BPM 150
#define BEAT (240000.0 / BPM)

#define LEFT_BORDER 10
#define TOP_BORDER 10
#define SCALE 2  // size of the block
#define WIDTH 10   // blocks per line
#define HEIGHT 20   // blocks per column
#define RIGHT_BORDER (LEFT_BORDER + SCALE * WIDTH)
#define BOTTOM_BORDER (TOP_BORDER + SCALE * HEIGHT)

#define NEXTBOX_CENTER_X WIDTH + 5
#define NEXTBOX_CENTER_Y 1

#define HOLDBOX_CENTER_X WIDTH + 5
#define HOLDBOX_CENTER_Y (1+6) + 2

#define LEFT 0
#define RIGHT 1
#define UP 2
#define DOWN 3
#define NODIRECTION 4

#define LINE_RISE_SCORE 20  // (+5 for placement)
#define PLACE_RISE_SCORE 5

/* 
    DATA STRUCTURES' DEFINITION
*/

struct Block {

  // char is used instead of byte because it is signed
  char x; 
  char y;
};

struct Tetromino {

  // first block is the origin and it never rotates
  struct Block blocks[4];
  byte color;
  byte type;
};

struct InputData {

  byte direction;  // from 0 to 3
  bool joystick_pressed; 
};

/*
    DATA SECTION/GLOBAL VARIABLES
*/

VGAX vga;

struct Tetromino tetromino;
struct Tetromino next_tetromino;
struct Tetromino hold_tetromino;
struct InputData input;

bool can_hold = true;

unsigned int lines = 0;
unsigned int score = 0;

const float phrase1_A[] PROGMEM = {
  hE, QN, B, EN, C, EN, D, QN, C, EN, B, EN,
  A, QN, A, EN, C, EN, hE, QN, D, EN, C, EN,
  B, QN, B, EN, C, EN, D, QN, hE, QN,
  C, QN, A, QN, A, HN,
  PAUSA, EN, D, QN, hF, EN, hA, QN, hG, EN, hF, EN,
  hE, QN+EN, C, EN, hE, QN, D, EN, C, EN,
  B, QN+EN, C, EN, D, QN, hE, QN,
  C, QN, A, QN, A, HN
};

const float phrase2_A[] PROGMEM = {
  hE, HN, C, HN,
  D, HN, B, HN,
  C, HN, A, HN,
  G_DIESIS, HN, E, HN,
  hE, HN, C, HN,
  D, HN, B, HN,
  A, QN, C, QN, hA, QN, hA, QN,
  hG_DIESIS, 1.0
};

const byte digits[] PROGMEM = {
  // 0
  0b0111111,
  // 1
  0b0000110,
  // 2
  0b1011011,
  // 3
  0b1001111,
  // 4
  0b1100110,
  // 5
  0b1101101,
  // 6
  0b1111101,
  // 7
  0b0000111,
  // 8
  0b1111111,
  // 9
  0b1101111,
};

/*
    INPUT
*/

void read_input() {

  int joystick_x = (1024/2) - analogRead(JOYSTICK_X);
  int joystick_y = analogRead(JOYSTICK_Y) - (1024/2);

  input.direction = NODIRECTION;

  if (joystick_x <= -JOYSTICK_BOUND) input.direction = LEFT;
  if (joystick_x >= JOYSTICK_BOUND) input.direction = RIGHT;
  
  if (joystick_y <= -JOYSTICK_BOUND) input.direction = UP;
  if (joystick_y >= JOYSTICK_BOUND) input.direction = DOWN;
  
  input.joystick_pressed = digitalRead(JOYSTICK_BUTTON) == LOW;
}

/*
    NUMBERS DISPLAY
*/

void draw_digit(byte x, byte y, byte digit, byte color) {

  byte num = pgm_read_byte_near(digits + digit);

  for (int i = 0; i < 7; i++) {

    if (num % 2 == 1) {

      switch (i) {

        case 0:
          vga.fillrect(x, y, 3, 1, color);
          break;
        case 1:
          vga.fillrect(x+2, y, 1, 3, color);
          break;
        case 2:
          vga.fillrect(x+2, y+2, 1, 3, color);
          break;
        case 3:
          vga.fillrect(x, y+4, 3, 1, color);
          break;
        case 4:
          vga.fillrect(x, y+2, 1, 3, color);
          break;
        case 5:
          vga.fillrect(x, y, 1, 3, color);
          break;
        case 6:
          vga.fillrect(x, y+2, 3, 1, color);
          break;
      }
    }

    num >>= 1;
  }
}

void draw_number(byte x, byte y, unsigned int number, byte digits, byte background_color, byte text_color) {

  // clear pixels
  vga.fillrect(x, y, digits * 4 + 1, 5 + 2, background_color);

  for (int i = digits - 1; i >= 0; i--) {

    byte digit = (byte) (number % 10);

    draw_digit(x + 4 * i + 1, y + 1, digit, text_color);

    number /= 10;
  }
}

void draw_letter(byte x, byte y, char letter, byte color) {
  
  unsigned int p;

  switch (letter) {

    case 'A':
      p = 0b111101111101101;
      break;
    case 'C':
      p = 0b111100100100111;
      break;
    case 'E':
      p = 0b111100111100111;
      break;
    case 'I': 
      p = 0b010010010010010;
      break;
    case 'G':
      p = 0b111100101101111;
      break;
    case 'L':
      p = 0b100100100100111;
      break;
    case 'M':
      p = 0b101111111101101;
      break;
    case 'N':
      p = 0b101111101101101;
      break;
    case 'O':
      p = 0b111101101101111;
      break;
    case 'S':
      p = 0b111100111001111;
      break;
    case 'T':
      p = 0b111010010010010;
      break;
    case 'R':
      p = 0b111101110101101;
      break;
    case 'V':
      p = 0b101101101101010;
      break;
    case 'Y':
      p = 0b101101010010010;
      break;
    default:
      return;
  }

  for (int i = 4; i >= 0; i--) {
    for (int j = 2; j >= 0; j--) {

      // i = row, j = column

      if (p % 2 == 1) vga.putpixel(x + j, y + i, color);

      p = p >> 1;
    }
  }
}

void draw_string(byte x, byte y, char *str, int size, byte background_color, byte text_color) {

  vga.fillrect(x, y, 4 * size + 1, 5 + 2, background_color);

  for (int i = 0; i < size; i++) {

    draw_letter(x + i * 4 + 1, y + 1, str[i], text_color);
  }
}

/*
    MUSIC PLAYER
*/

float play_note(float music[], int position, bool staccato) {

  int note = (int) pgm_read_float_near(music + position);
  float time = pgm_read_float_near(music + position + 1);

  if (note == PAUSA || staccato) {

    vga.noTone();

    if (staccato) return time * STACCATO_TIME;

  } else {

    vga.tone(note);
  }

  return time * (1 - STACCATO_TIME);
}

/*
    VIDEO DISPLAY
*/

void draw_borders() {

  // left border
  vga.fillrect(LEFT_BORDER-1, TOP_BORDER-1, 1, SCALE * HEIGHT +2, YELLOW);
  // right border
  vga.fillrect(RIGHT_BORDER, TOP_BORDER-1, 1, SCALE * HEIGHT +2, YELLOW);
  // top border
  vga.fillrect(LEFT_BORDER-1, TOP_BORDER-1, SCALE * WIDTH +2, 1, YELLOW);
  // bottop border
  vga.fillrect(LEFT_BORDER-1, BOTTOM_BORDER, SCALE * WIDTH +2, 1, YELLOW);
}

void draw_block(char x, char y, byte color) {

  vga.fillrect(LEFT_BORDER + SCALE*x, TOP_BORDER + SCALE*y, SCALE, SCALE, color);
}

byte get_color_block(byte x, byte y) {

  return vga.getpixel(LEFT_BORDER + SCALE*x, TOP_BORDER + SCALE*y);
}

void fill_tetromino(struct Tetromino *t, byte color) {

  char x, y;

  for (byte i = 0; i < 4; i++) {

    x = t->blocks[i].x;
    y = t->blocks[i].y;

    draw_block(x, y, color);
  }
}

void draw_next_tetromino() {

  char x = LEFT_BORDER + (NEXTBOX_CENTER_X-1)*SCALE;
  char y = TOP_BORDER + (NEXTBOX_CENTER_Y-1)*SCALE;

  // draw yellow border
  vga.fillrect(x - 1, y - 1, SCALE*4 + 2, SCALE*4 + 2, YELLOW);

  // fill the content with black
  vga.fillrect(x, y, SCALE * 4, SCALE * 4, BLACK);

  // draw the tetromino in the frame
  fill_tetromino(&next_tetromino, next_tetromino.color);
}

void draw_hold_tetromino() {

  char x = LEFT_BORDER + (HOLDBOX_CENTER_X-1)*SCALE;
  char y = TOP_BORDER + (HOLDBOX_CENTER_Y-1)*SCALE;

  // draw yellow border
  vga.fillrect(x - 1, y - 1, SCALE*4 + 2, SCALE*4 + 2, YELLOW);

  // fill the content with black
  vga.fillrect(x, y, SCALE * 4, SCALE * 4, BLACK);

  if (hold_tetromino.type == 7) return;

  // draw the tetromino in the frame
  fill_tetromino(&hold_tetromino, hold_tetromino.color);
}

void draw_score() {

  char str[] = "SCORE ";

  byte x = LEFT_BORDER + (NEXTBOX_CENTER_X-1) * SCALE - 1;
  byte y = BOTTOM_BORDER - 5 - 1;

  draw_string(x, y, str, strlen(str), BLACK, GREEN);
  draw_number(x + 4 * strlen(str), y, score, 6, BLACK, GREEN);
}

void draw_lines() {

  char str[] = "LINES ";

  byte x = LEFT_BORDER + (NEXTBOX_CENTER_X-1) * SCALE - 1;
  byte y = BOTTOM_BORDER - (2 * (5 + 1));

  draw_string(x, y, str, strlen(str), BLACK, YELLOW);
  draw_number(x + 4 * strlen(str), y, lines, 6, BLACK, YELLOW);
}

/*
    GAME LOGIC
*/

void increase_lines() {

  lines++;

  draw_lines();
}

void rise_score(unsigned int increase) {

  score += increase;

  draw_score();
}

byte get_type() {

  return (byte) (random() * vga.millis()) % 7; 
}

void copy_tetromino(struct Tetromino *dest, struct Tetromino *src) {

  memcpy(dest, src, sizeof(*src));
  
}

// blocks are rotated clockwise
void rotate_blocks(struct Tetromino *t) {

  char a = t->blocks[0].x;
  char b = t->blocks[0].y;
  char x, y, _x, _y;

  for (byte i = 1; i < 4; i++) {

    x = t->blocks[i].x;
    y = t->blocks[i].y;

    _x = -(y - b) + a;
    _y = (x - a) + b;

    t->blocks[i].x = _x;
    t->blocks[i].y = _y;
  }
}

// if it isn't, the function returns false
// if it is, the function returns true and it changes the vector
bool is_colliding(struct Tetromino *t, char *vector_x, char *vector_y) {

  bool collision = false;

  char o_x = t->blocks[0].x;
  char o_y = t->blocks[0].y;

  char x;
  char y;

  bool occupied;

  for (byte i = 1; i < 4; i++) {

    x = t->blocks[i].x;
    y = t->blocks[i].y;

    occupied = get_color_block(x, y) != BLACK;

    // UP
    if (HEIGHT - y <= 0) {

      *vector_y = min(*vector_y, HEIGHT - y - 1);
      collision = true;
    }
    else if (occupied && x == o_x && y > o_y) {

      *vector_y = min(*vector_y, o_y - y);
      collision = true;
    }

    // DOWN
    
    if (y < 0) {

      *vector_y = max(*vector_y, -y);
      collision = true;
    }
    else if (occupied && x == o_x && y < o_y) {

      *vector_y = max(*vector_y, o_y - y);
      collision = true;
    }
    
    // RIGHT
    if (x < 0) {

      *vector_x = max(*vector_x, -x);
      collision = true;
    }
    else if (occupied && x < o_x) {

      *vector_x = max(*vector_x, o_x - x);
      collision = true;
    }

    // LEFT

    if (WIDTH - x <= 0) {

      *vector_x = min(*vector_x, WIDTH - x - 1);
      collision = true;
    }
    else if (occupied && x > o_x) {

      *vector_x = min(*vector_x, o_x - x);
      collision = true;
    }
  }

  return collision;
}

bool can_move(struct Tetromino *t, char *vector_x, char *vector_y) {}

// it returns true if it can move the blocks
// it returns false if it can't
bool move_blocks(struct Tetromino *t, char vector_x, char vector_y) {

  bool out, occupied;

  for (byte i = 0; i < 4; i++) {

    t->blocks[i].x += vector_x;
    t->blocks[i].y += vector_y;

    out = t->blocks[i].x < 0 || t->blocks[i].x >= WIDTH || t->blocks[i].y >= HEIGHT;
    occupied = get_color_block(t->blocks[i].x, t->blocks[i].y) != BLACK;

    if (out || occupied) return false;
  }

  return true;
}

void rotate_tetromino(struct Tetromino *t) {

  fill_tetromino(t, BLACK);

  struct Tetromino copy;

  copy_tetromino(&copy, t);

  rotate_blocks(&copy);

  char vector_x = 0;
  char vector_y = 0;

  bool success = true;

  if (is_colliding(&copy, &vector_x, &vector_y)) {

    success = move_blocks(&copy, vector_x, vector_y);
  }

  if (success) copy_tetromino(t, &copy);

  fill_tetromino(t, t->color);
}

// it returns true if it has moved the tetromino
// it returns false if it hasn't
bool move_tetromino(struct Tetromino *t, byte direction) {

  // it clears the tetromino
  fill_tetromino(t, BLACK);

  struct Tetromino copy;
  copy_tetromino(&copy, t);

  bool out;
  bool occupied;

  for (byte i = 0; i < 4; i++) {
    
    switch (direction) { 

      case DOWN:
        t->blocks[i].y++;
        break;
      case LEFT:
        t->blocks[i].x--;
        break;
      case RIGHT:
        t->blocks[i].x++;
        break;
    }

    out = t->blocks[i].x < 0 || t->blocks[i].x >= WIDTH || t->blocks[i].y >= HEIGHT;
    occupied = get_color_block(t->blocks[i].x, t->blocks[i].y) != BLACK;

    if (out || occupied) {
      // the tetromino remains the same
      copy_tetromino(t, &copy);
      fill_tetromino(t, t->color);
      return false; 
    }
  }

  fill_tetromino(t, t->color);

  return true;
}

void remove_full_line(char line) {

  for (char y = line; y >= 0; y--) {

    for (char x = 0; x < WIDTH; x++) {

      if (y == 0) draw_block(x, y, BLACK);
      else draw_block(x, y, get_color_block(x, y-1));
    }
  }
}

bool is_full_line(char line) {

  for (char x = 0; x < WIDTH; x++) {

    if (get_color_block(x, line) == BLACK) return false;
  }

  return true;
}

void check_full_lines() {

  char l;

  for (l = HEIGHT-1; l >= 0; l--) {

    if (is_full_line(l)) {
      remove_full_line(l);
      rise_score(LINE_RISE_SCORE);
      increase_lines();

      l += 1;
    }
  }
}

void move_down(struct Tetromino *t) {

  bool success = move_tetromino(t, DOWN);

  if (!success) {

    rise_score(PLACE_RISE_SCORE);

    check_full_lines();
    
    generate_tetromino();

    can_hold = true;
  }
}

void create_tetromino(struct Tetromino *t, char origin_x, char origin_y, byte type) {

  // alligning all the blocks to the origin (in the right frame)
  for (byte i = 0; i < 4; i++) {

    t->blocks[i].x = origin_x;
    t->blocks[i].y = origin_y;
  }
  
  switch(type) {
    case 0: // square
    	t->blocks[1].x += 1;
      t->blocks[2].y += 1;
      t->blocks[3].x += 1;
      t->blocks[3].y += 1;
      t->color = YELLOW;
      t->type = 0;
      break;
    case 1:  // I
    	t->blocks[1].x -= 1;
    	t->blocks[2].x += 1;
    	t->blocks[3].x += 2;
      t->color = YELLOW;
      t->type = 1;
    	break;
    case 2:  // mirrored L
      t->blocks[1].x -= 1;
      t->blocks[2].x += 1;
      t->blocks[3].x += 1;
      t->blocks[3].y += 1;
      t->color = RED;
      t->type = 2;
      break;
    case 3:  // L
      t->blocks[1].x -= 1;
      t->blocks[1].y += 1;
      t->blocks[2].x += 1;
      t->blocks[3].x -= 1;
      t->color = GREEN;
      t->type = 3;
      break;
    case 4:  // S
      t->blocks[1].x += 1;
      t->blocks[2].y += 1;
      t->blocks[3].x -= 1;
      t->blocks[3].y += 1;
      t->color = RED;
      t->type = 4;
      break;
    case 5:   // mirrored S
      t->blocks[1].x -= 1;
      t->blocks[2].y += 1;
      t->blocks[3].x += 1;
      t->blocks[3].y += 1;
      t->color = GREEN;
      t->type = 5;
      break;
    case 6:   // T
      t->blocks[1].x -= 1;
      t->blocks[2].x += 1;
      t->blocks[3].y += 1;
      t->color = YELLOW;
      t->type = 6;
      break;
  }
}

void game_over() {

  vga.noTone();

  char str[] = "GAME OVER";

  draw_string(2, TOP_BORDER + 5, str, strlen(str), BLACK, RED);

  while (true) {

    vga.delay(1000);
  }
}

void update() {

  move_down(&tetromino);
}

// it returns true if swipe has succeded, otherwise it returns false
bool swipe_tetrominos() {

  // if there isn't hold tetromino
  if (hold_tetromino.type == 7) {

    fill_tetromino(&tetromino, BLACK);
    create_tetromino(&hold_tetromino, HOLDBOX_CENTER_X, HOLDBOX_CENTER_Y, tetromino.type);
    generate_tetromino();

    return true;
  }

  byte type = hold_tetromino.type;

  // tetrominos are cleared
  fill_tetromino(&hold_tetromino, BLACK);
  fill_tetromino(&tetromino, BLACK);

  // copies of tetrominos
  struct Tetromino _tetromino;
  struct Tetromino _hold_tetromino;

  copy_tetromino(&_tetromino, &tetromino);
  copy_tetromino(&_hold_tetromino, &hold_tetromino);

  // hold tetromino gets the same type of tetromino
  create_tetromino(&_hold_tetromino, HOLDBOX_CENTER_X, HOLDBOX_CENTER_Y, _tetromino.type);

  // current tetromino gets the same type of hold tetromino
  create_tetromino(&_tetromino, _tetromino.blocks[0].x, _tetromino.blocks[0].y, type);

  char v;

  for (byte i = 0; i < 3 && is_colliding(&_tetromino, &v, &v); i++) {

    rotate_blocks(&_tetromino);
  }
  if (is_colliding(&_tetromino, &v, &v)) {
  
    return false;
  }

  tetromino = _tetromino;
  hold_tetromino = _hold_tetromino;
}

void generate_tetromino() {

  create_tetromino(&tetromino, WIDTH/2, 0, next_tetromino.type);
  create_tetromino(&next_tetromino, NEXTBOX_CENTER_X, NEXTBOX_CENTER_Y, get_type());

  char v;

  if (is_colliding(&tetromino, &v, &v)) game_over();

  fill_tetromino(&tetromino, tetromino.color);
  draw_next_tetromino();
}

/*
    SETUP FUNCTION
*/

void setup() {
  // put your setup code here, to run once:
  
  vga.begin();
  
  pinMode(JOYSTICK_BUTTON, INPUT_PULLUP);
  pinMode(SAVE_BUTTON, INPUT);
  pinMode(LOAD_BUTTON, INPUT);

  draw_borders();
  draw_score();
  draw_lines();

  input.direction = NODIRECTION;

  create_tetromino(&next_tetromino, NEXTBOX_CENTER_X, NEXTBOX_CENTER_Y, get_type());
  draw_next_tetromino();
  draw_hold_tetromino();

  hold_tetromino.type = 7;

  // initial input
  do {

    read_input();

  } while (!input.joystick_pressed);

  generate_tetromino();

  // music setting
  const float *theme_A[] = {phrase1_A, phrase1_A, phrase2_A};
  const int lengths_A[] = {
    sizeof(phrase1_A) / sizeof(*phrase1_A),
    sizeof(phrase1_A) / sizeof(*phrase1_A),
    sizeof(phrase2_A) / sizeof(*phrase2_A)
  };

  int phrase = 0;

  float *music = theme_A[phrase];

  // variables to manage timing and controls

  unsigned int current = vga.millis();
  unsigned int last_update = current;
  unsigned int last_command = current;

  int position = 0;
  unsigned int last_note = last_update;
  float time_note = play_note(music, position, false);
  bool staccato = true;

  bool rotated = true;

  while (true) {

    current = vga.millis();
    
    read_input();

    if (!input.joystick_pressed) rotated = false;

    if (input.joystick_pressed && !rotated) {
      
      rotate_tetromino(&tetromino);

      rotated = true;
    }

    if (input.direction == UP && current - last_command >= HOLD_TIME && can_hold) {

      if (swipe_tetrominos()) {

        draw_hold_tetromino();
        fill_tetromino(&tetromino, tetromino.color);

        can_hold = false;

        last_command = current;
      }
    } 
    if (input.direction == DOWN && current - last_command >= DOWN_TIME) {

      move_down(&tetromino);

      last_command = current;
    }
    else if(input.direction != UP && input.direction != NODIRECTION && current - last_command >= LR_TIME) {

      move_tetromino(&tetromino, input.direction);

      last_command = current;
    }
    
    if (current - last_update >= DELTA_TIME) {

      update();
      last_update = current;
    }

    if (current - last_note >= (unsigned int) (BEAT * time_note)) {

      if (!staccato) {
        
        position += 2;

        if (position == lengths_A[phrase]) {

          position = 0;
          phrase = (phrase + 1) % (sizeof(theme_A) / sizeof(*theme_A));
          music = theme_A[phrase];
        }
      }

      time_note = play_note(music, position, staccato);

      last_note = current;

      staccato = !staccato;
    }

    vga.delay(1); 
  }
}

void loop() {}
