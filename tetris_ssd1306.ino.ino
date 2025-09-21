#include <SPI.h>
#include <Wire.h>
#include <Adafruit_GFX.h>
#include <Adafruit_SSD1306.h>

#define SCREEN_WIDTH 128
#define SCREEN_HEIGHT 64
#define OLED_RESET     -1
#define SCREEN_ADDRESS 0x3C

Adafruit_SSD1306 display(SCREEN_WIDTH, SCREEN_HEIGHT, &Wire, OLED_RESET);

// Game constants
#define GRID_WIDTH 10
#define GRID_HEIGHT 16
#define CELL_SIZE 4
#define GRID_OFFSET_X 34
#define GRID_OFFSET_Y 0

// Control pins
#define POT_PIN A0    // Potentiometer for left/right control
#define ROTATE_BTN 2  // Push button for rotation

// Tetromino shapes - each shape has 4 rotations (4x4 grid)
const uint8_t PROGMEM shapes[7][4][4][4] = {
  { // I
    {
      {0,0,0,0},
      {1,1,1,1},
      {0,0,0,0},
      {0,0,0,0}
    },
    {
      {0,0,1,0},
      {0,0,1,0},
      {0,0,1,0},
      {0,0,1,0}
    },
    {
      {0,0,0,0},
      {0,0,0,0},
      {1,1,1,1},
      {0,0,0,0}
    },
    {
      {0,1,0,0},
      {0,1,0,0},
      {0,1,0,0},
      {0,1,0,0}
    }
  },
  { // J
    {
      {1,0,0,0},
      {1,1,1,0},
      {0,0,0,0},
      {0,0,0,0}
    },
    {
      {0,1,1,0},
      {0,1,0,0},
      {0,1,0,0},
      {0,0,0,0}
    },
    {
      {0,0,0,0},
      {1,1,1,0},
      {0,0,1,0},
      {0,0,0,0}
    },
    {
      {0,1,0,0},
      {0,1,0,0},
      {1,1,0,0},
      {0,0,0,0}
    }
  },
  { // L
    {
      {0,0,1,0},
      {1,1,1,0},
      {0,0,0,0},
      {0,0,0,0}
    },
    {
      {0,1,0,0},
      {0,1,0,0},
      {0,1,1,0},
      {0,0,0,0}
    },
    {
      {0,0,0,0},
      {1,1,1,0},
      {1,0,0,0},
      {0,0,0,0}
    },
    {
      {1,1,0,0},
      {0,1,0,0},
      {0,1,0,0},
      {0,0,0,0}
    }
  },
  { // O
    {
      {0,1,1,0},
      {0,1,1,0},
      {0,0,0,0},
      {0,0,0,0}
    },
    {
      {0,1,1,0},
      {0,1,1,0},
      {0,0,0,0},
      {0,0,0,0}
    },
    {
      {0,1,1,0},
      {0,1,1,0},
      {0,0,0,0},
      {0,0,0,0}
    },
    {
      {0,1,1,0},
      {0,1,1,0},
      {0,0,0,0},
      {0,0,0,0}
    }
  },
  { // S
    {
      {0,1,1,0},
      {1,1,0,0},
      {0,0,0,0},
      {0,0,0,0}
    },
    {
      {0,1,0,0},
      {0,1,1,0},
      {0,0,1,0},
      {0,0,0,0}
    },
    {
      {0,0,0,0},
      {0,1,1,0},
      {1,1,0,0},
      {0,0,0,0}
    },
    {
      {1,0,0,0},
      {1,1,0,0},
      {0,1,0,0},
      {0,0,0,0}
    }
  },
  { // T
    {
      {0,1,0,0},
      {1,1,1,0},
      {0,0,0,0},
      {0,0,0,0}
    },
    {
      {0,1,0,0},
      {0,1,1,0},
      {0,1,0,0},
      {0,0,0,0}
    },
    {
      {0,0,0,0},
      {1,1,1,0},
      {0,1,0,0},
      {0,0,0,0}
    },
    {
      {0,1,0,0},
      {1,1,0,0},
      {0,1,0,0},
      {0,0,0,0}
    }
  },
  { // Z
    {
      {1,1,0,0},
      {0,1,1,0},
      {0,0,0,0},
      {0,0,0,0}
    },
    {
      {0,0,1,0},
      {0,1,1,0},
      {0,1,0,0},
      {0,0,0,0}
    },
    {
      {0,0,0,0},
      {1,1,0,0},
      {0,1,1,0},
      {0,0,0,0}
    },
    {
      {0,1,0,0},
      {1,1,0,0},
      {1,0,0,0},
      {0,0,0,0}
    }
  }
};

// Game variables
uint8_t grid[GRID_WIDTH][GRID_HEIGHT] = {0};
int8_t currentX, currentY;
uint8_t currentShape;
uint8_t currentRotation;
uint8_t nextShape;
unsigned long lastDropTime;
unsigned long lastMoveTime;
uint16_t dropSpeed = 500; // ms
uint16_t score = 0;
bool gameOver = false;
bool btnPressed = false;

void setup() {
  Serial.begin(9600);
  
  // Initialize button
  pinMode(ROTATE_BTN, INPUT_PULLUP);
  
  // Initialize display
  if(!display.begin(SSD1306_SWITCHCAPVCC, SCREEN_ADDRESS)) {
    Serial.println(F("SSD1306 allocation failed"));
    for(;;);
  }
  
  display.clearDisplay();
  display.setTextSize(1);
  display.setTextColor(SSD1306_WHITE);
  
  randomSeed(analogRead(A1)); // Use an unused analog pin for better randomness
  
  newGame();
}

void loop() {
  if (gameOver) {
    // Check for button press to restart
    if (digitalRead(ROTATE_BTN) == LOW && !btnPressed) {
      btnPressed = true;
      delay(200); // Debounce
      newGame();
    } else if (digitalRead(ROTATE_BTN) == HIGH) {
      btnPressed = false;
    }
    
    drawGame();
    return;
  }
  
  handleInput();
  
  if (millis() - lastDropTime > dropSpeed) {
    moveDown();
    lastDropTime = millis();
  }
  
  drawGame();
}

void newGame() {
  // Clear grid
  memset(grid, 0, sizeof(grid));
  
  // Initialize game variables
  score = 0;
  gameOver = false;
  dropSpeed = 500;
  
  // Generate first pieces
  currentShape = random(7);
  nextShape = random(7);
  
  spawnNewPiece();
  
  lastDropTime = millis();
  lastMoveTime = millis();
}

void spawnNewPiece() {
  currentShape = nextShape;
  nextShape = random(7);
  currentRotation = 0;
  currentX = GRID_WIDTH / 2 - 2;
  currentY = 0;
  
  // Check if game over (piece can't be placed)
  if (checkCollision(currentX, currentY, currentShape, currentRotation)) {
    gameOver = true;
  }
}

void handleInput() {
  // Read potentiometer for left/right control
  int potValue = analogRead(POT_PIN);
  int targetX = map(potValue, 0, 1023, 0, GRID_WIDTH - 4);
  
  // Smooth movement with timing control
  if (millis() - lastMoveTime > 100) {
    if (targetX > currentX) {
      if (!checkCollision(currentX + 1, currentY, currentShape, currentRotation)) {
        currentX++;
      }
    } else if (targetX < currentX) {
      if (!checkCollision(currentX - 1, currentY, currentShape, currentRotation)) {
        currentX--;
      }
    }
    lastMoveTime = millis();
  }
  
  // Rotation button
  if (digitalRead(ROTATE_BTN) == LOW && !btnPressed) {
    btnPressed = true;
    
    // Try to rotate with wall kick (try moving left/right if rotation causes collision)
    uint8_t newRotation = (currentRotation + 1) % 4;
    
    // First try the rotation without moving
    if (!checkCollision(currentX, currentY, currentShape, newRotation)) {
      currentRotation = newRotation;
    } 
    // If that doesn't work, try moving left
    else if (!checkCollision(currentX - 1, currentY, currentShape, newRotation)) {
      currentRotation = newRotation;
      currentX--;
    } 
    // If that doesn't work, try moving right
    else if (!checkCollision(currentX + 1, currentY, currentShape, newRotation)) {
      currentRotation = newRotation;
      currentX++;
    }
    // For I piece, sometimes need to move two spaces
    else if (currentShape == 0 && !checkCollision(currentX - 2, currentY, currentShape, newRotation)) {
      currentRotation = newRotation;
      currentX -= 2;
    }
    else if (currentShape == 0 && !checkCollision(currentX + 2, currentY, currentShape, newRotation)) {
      currentRotation = newRotation;
      currentX += 2;
    }
    
    delay(100); // Debounce
  } else if (digitalRead(ROTATE_BTN) == HIGH) {
    btnPressed = false;
  }
}

void moveDown() {
  if (!checkCollision(currentX, currentY + 1, currentShape, currentRotation)) {
    currentY++;
  } else {
    // Lock the piece in place
    lockPiece();
    clearLines();
    spawnNewPiece();
  }
}

void lockPiece() {
  for (uint8_t y = 0; y < 4; y++) {
    for (uint8_t x = 0; x < 4; x++) {
      if (getShapeCell(currentShape, currentRotation, x, y)) {
        grid[currentX + x][currentY + y] = currentShape + 1;
      }
    }
  }
}

void clearLines() {
  uint8_t linesCleared = 0;
  
  for (int8_t y = GRID_HEIGHT - 1; y >= 0; y--) {
    bool lineComplete = true;
    
    for (uint8_t x = 0; x < GRID_WIDTH; x++) {
      if (grid[x][y] == 0) {
        lineComplete = false;
        break;
      }
    }
    
    if (lineComplete) {
      // Remove the line
      for (int8_t y2 = y; y2 > 0; y2--) {
        for (uint8_t x = 0; x < GRID_WIDTH; x++) {
          grid[x][y2] = grid[x][y2 - 1];
        }
      }
      
      // Clear the top line
      for (uint8_t x = 0; x < GRID_WIDTH; x++) {
        grid[x][0] = 0;
      }
      
      linesCleared++;
      y++; // Check the same line again (now with new content)
    }
  }
  
  // Update score
  if (linesCleared > 0) {
    score += linesCleared * linesCleared * 100;
    
    // Increase speed slightly for each line cleared
    dropSpeed = max(100, dropSpeed - 10);
  }
}

bool checkCollision(int8_t x, int8_t y, uint8_t shape, uint8_t rotation) {
  for (uint8_t py = 0; py < 4; py++) {
    for (uint8_t px = 0; px < 4; px++) {
      if (getShapeCell(shape, rotation, px, py)) {
        int8_t gridX = x + px;
        int8_t gridY = y + py;
        
        // Check if out of bounds or colliding with placed pieces
        if (gridX < 0 || gridX >= GRID_WIDTH || gridY >= GRID_HEIGHT || 
            (gridY >= 0 && grid[gridX][gridY] != 0)) {
          return true;
        }
      }
    }
  }
  return false;
}

uint8_t getShapeCell(uint8_t shape, uint8_t rotation, uint8_t x, uint8_t y) {
  return pgm_read_byte(&(shapes[shape][rotation][y][x]));
}

void drawGame() {
  display.clearDisplay();
  
  // Draw border
  display.drawRect(GRID_OFFSET_X - 1, GRID_OFFSET_Y - 1, 
                   GRID_WIDTH * CELL_SIZE + 2, GRID_HEIGHT * CELL_SIZE + 2, 
                   SSD1306_WHITE);
  
  // Draw grid
  for (uint8_t y = 0; y < GRID_HEIGHT; y++) {
    for (uint8_t x = 0; x < GRID_WIDTH; x++) {
      if (grid[x][y] != 0) {
        display.fillRect(GRID_OFFSET_X + x * CELL_SIZE, 
                         GRID_OFFSET_Y + y * CELL_SIZE, 
                         CELL_SIZE, CELL_SIZE, SSD1306_WHITE);
      }
    }
  }
  
  // Draw current piece
  for (uint8_t y = 0; y < 4; y++) {
    for (uint8_t x = 0; x < 4; x++) {
      if (getShapeCell(currentShape, currentRotation, x, y)) {
        display.fillRect(GRID_OFFSET_X + (currentX + x) * CELL_SIZE, 
                         GRID_OFFSET_Y + (currentY + y) * CELL_SIZE, 
                         CELL_SIZE, CELL_SIZE, SSD1306_WHITE);
      }
    }
  }
  
  // Draw next piece preview
  display.setCursor(0, 10);
  display.print("Next:");
  for (uint8_t y = 0; y < 4; y++) {
    for (uint8_t x = 0; x < 4; x++) {
      if (getShapeCell(nextShape, 0, x, y)) {
        display.fillRect(5 + x * CELL_SIZE, 20 + y * CELL_SIZE, 
                         CELL_SIZE, CELL_SIZE, SSD1306_WHITE);
      }
    }
  }
  
  // Draw score
  display.setCursor(0, 0);
  display.print("Score:");
  display.setCursor(40, 0);
  display.print(score);
  
  // Draw game over message
  if (gameOver) {
    display.setTextSize(1);
    display.setCursor(GRID_OFFSET_X + 5, GRID_OFFSET_Y + GRID_HEIGHT * CELL_SIZE / 2 - 8);
    display.print("GAME OVER");
    display.setCursor(GRID_OFFSET_X, GRID_OFFSET_Y + GRID_HEIGHT * CELL_SIZE / 2);
    display.print("Press to restart");
  }
  
  display.display();
}