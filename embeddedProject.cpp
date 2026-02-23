/* 
 *  
 *  Exercise Description: Embedded LCD game on Arduino. A player character (W) moves
 *  between the top and bottom row of a 16x2 LCD. Obstacles scroll from right to left.
 *  Buttons: A0 = move to top row, A1 = move to bottom row, A2 = reset game. Collision
 *  with an obstacle ends the round and displays distance (steps) on the second row.
 */

#include <LiquidCrystal.h>
#include <stdio.h>

// LCD interface pins (rs, en, d4, d5, d6, d7)
const int rs = 12, en = 11, d4 = 5, d5 = 4, d6 = 3, d7 = 2;
LiquidCrystal lcd(rs, en, d4, d5, d6, d7);

// LCD dimensions and game layout
const int LCD_COLS = 16;
const int LCD_ROWS = 2;
const int OBSTACLE_START_COL = 15;
const int OBSTACLE_SPAWN_GAP = 10;   // spawn next obstacle when leading one is at or past this column
const int NUM_OBSTACLES = 5;
const int TASK_PERIOD_MS = 50;
const int DIFFICULTY_INIT = 6;
const int DIFFICULTY_MIN = 0;
const int STEPS_PER_DIFFICULTY_DECREMENT = 100;
const int CRASH_FLASH_TICKS = 60;
const int SCORE_ROW = 1;             // row for "DIST: N" on 16x2 LCD (0 or 1)

// Obstacle character drawn on LCD (indexed by column)
char obstacleChar[LCD_COLS] = {'L','L','L','L','L','L','L','L','L','L','L','L','L','L','L','L'};

// Global variables for game
bool resetGame = false;
int column = 0;
int row = 0;
unsigned char player = 'W';
int LeTime = 0;
int difficulty = DIFFICULTY_INIT;
int steps = 0;
int count = 0;
bool collision = false;
int crashCounter = 0;

// Task structure definitions
typedef struct task 
{
    int state;
    unsigned long period;
    unsigned long elapsedTime;
    int (*TickFct)(int);
} task;

// Task amount with array
const unsigned short tasksNum = 2;
task tasks[tasksNum];

// The play game function
enum Play_States { Play_Start, Play_Begin, Play_Top, Play_Bot, Play_Reset, Play_Crash };
int TickFct_PlayGame(int State)
{
  static int lastCol = 0;
  static int lastRow = 0;
  // State Transitions
  switch (State)
  {
    case Play_Start:
      State = Play_Begin;
      break;
    case Play_Begin:
      State = Play_Top;
      break;
    case Play_Top:
      if (digitalRead(A1) == HIGH)
      {
        State = Play_Bot;
        row = 1;
      }
      else if (collision == true)
      {
        State = Play_Crash;
      }
      else if (digitalRead(A2) == HIGH)
      {
        State = Play_Reset;
      }
      else 
      {
        State = Play_Top;
      }
      break;
    case Play_Bot:
      if (digitalRead(A0) == HIGH)
      {
        State = Play_Top;
        row = 0;
      }
      else if (collision == true)
      {
        State = Play_Crash;
      }
      else if (digitalRead(A2) == HIGH)
      {
        State = Play_Reset;
      }
      else 
      {
        State = Play_Bot;
      }
      break;
    case Play_Reset:
      if (digitalRead(A2) == HIGH)
      {
        State = Play_Reset;
      }
      else if (digitalRead(A2) == LOW)
      {
        collision = false;
        resetGame = false;
        steps = 0;
        crashCounter = 0;
        difficulty = DIFFICULTY_INIT;
        State = Play_Begin;
      }
      break;
    case Play_Crash:
      if (digitalRead(A2) == HIGH)
      {
        State = Play_Reset;
      }
      else
      {
        State = Play_Crash;
      } 
      break;
  }
  // State Actions
  switch (State)
  {
    case Play_Start:
      resetGame = 0;
      break;
    case Play_Begin:
      lcd.clear();
      lcd.setCursor(column, row);
      lcd.write(player);
      lastCol = column;
      lastRow = row;
      break;
    case Play_Top:
    case Play_Bot:
      lcd.setCursor(lastCol, lastRow);
      lcd.write(' ');
      lcd.setCursor(column, row);
      lcd.write(player);
      lastCol = column;
      lastRow = row;
      break;
    case Play_Reset:
      resetGame = true;
      row = 0;
      column = 0;
      break;
    case Play_Crash:
      if (crashCounter < CRASH_FLASH_TICKS)
      {
        crashCounter++;
        lcd.setCursor(column, row);
        lcd.write('F');
      }
      else
      {
        lcd.setCursor(column, row);
        lcd.write(player);
      }
  }
  return State;
}

// The obstacle fuction
enum Obst_States { Obst_Start, Obst_Buffer, Obst_Move, Obst_Lose, Obst_Dead};
int TickFct_Obstacles(int State)
{
  static int obstacleCol[NUM_OBSTACLES] = { OBSTACLE_START_COL, OBSTACLE_START_COL, OBSTACLE_START_COL, OBSTACLE_START_COL, OBSTACLE_START_COL };
  static int obstacleRow[NUM_OBSTACLES] = { 0, 1, 0, 1, 0 };

  // State Transitions
  switch (State)
  {
    case Obst_Start:
    State = Obst_Buffer;
    break;
  case Obst_Buffer:
    if (count >= difficulty)
    {
      State = Obst_Move;
      count = 0;
    }
    else if (digitalRead(A2) == HIGH)
    {
      State = Obst_Dead;
    }
    else 
    {
      State = Obst_Buffer;
    }
    break;
  case Obst_Move:
    steps++;
    if (collision == true)
    {
      State = Obst_Lose;
    }
    else if (digitalRead(A2) == HIGH)
    {
      State = Obst_Dead;
    }
    else 
    {
      State = Obst_Buffer;
    }
    break;
  case Obst_Lose:
    if (resetGame == 1)
    {
      for (int i = 0; i < NUM_OBSTACLES; i++)
      {
        obstacleCol[i] = OBSTACLE_START_COL;
        obstacleRow[i] = i % LCD_ROWS;
      }
      lcd.clear();
      State = Obst_Start;
    }
    else 
    {
      State = Obst_Lose;
    }
    break;
  case Obst_Dead:
    if (digitalRead(A2) == HIGH)
    {
      for (int i = 0; i < NUM_OBSTACLES; i++)
      {
        obstacleCol[i] = OBSTACLE_START_COL;
        obstacleRow[i] = i % LCD_ROWS;
      }
      lcd.clear();
      State = Obst_Start;
    }
    break;
  }

  // State Actions
  switch (State)
  {
    case Obst_Start:
      break;
    case Obst_Buffer:
      if (steps % STEPS_PER_DIFFICULTY_DECREMENT == 0)
      {
        difficulty--;
      }
      if (difficulty < DIFFICULTY_MIN)
      {
        difficulty = DIFFICULTY_MIN;
      }
      count++;
      break;
    case Obst_Move:
      {
        for (int i = 0; i < NUM_OBSTACLES; i++)
        {
          if (column == obstacleCol[i] && row == obstacleRow[i])
            collision = true;
        }
        for (int i = 0; i < NUM_OBSTACLES; i++)
        {
          bool active = (i == 0) || (obstacleCol[i - 1] <= OBSTACLE_SPAWN_GAP || obstacleCol[i] < OBSTACLE_START_COL);
          if (!active) continue;
          if (obstacleCol[i] < 0)
          {
            obstacleRow[i] = random(100) % LCD_ROWS;
            obstacleCol[i] = OBSTACLE_START_COL;
          }
          if (obstacleCol[i] < OBSTACLE_START_COL)
          {
            lcd.setCursor(obstacleCol[i] + 1, obstacleRow[i]);
            lcd.write(' ');
          }
          lcd.setCursor(obstacleCol[i], obstacleRow[i]);
          lcd.write(obstacleChar[obstacleCol[i]]);
          obstacleCol[i]--;
        }
      }
      break;
    case Obst_Lose:
      for (int i = 0; i < NUM_OBSTACLES; i++)
      {
        obstacleCol[i] = OBSTACLE_START_COL;
        obstacleRow[i] = i % LCD_ROWS;
      }
      lcd.setCursor(2, SCORE_ROW);
      lcd.write('D');
      lcd.setCursor(3, SCORE_ROW);
      lcd.write('I');
      lcd.setCursor(4, SCORE_ROW);
      lcd.write('S');
      lcd.setCursor(5, SCORE_ROW);
      lcd.write('T');
      lcd.setCursor(6, SCORE_ROW);
      lcd.write(':');
      {
        char scoreBuf[8];
        snprintf(scoreBuf, sizeof(scoreBuf), "%d", steps);
        lcd.setCursor(7, SCORE_ROW);
        lcd.print(scoreBuf);
      }
      break;
    case Obst_Dead:
      for (int i = 0; i < NUM_OBSTACLES; i++)
      {
        obstacleCol[i] = OBSTACLE_START_COL;
        obstacleRow[i] = i % LCD_ROWS;
      }
      collision = false;
      resetGame = false;
      steps = 0;
      crashCounter = 0;
      difficulty = DIFFICULTY_INIT;
      break;
  }
  return State;
}

// Setup function for initialization
void setup() 
{
  Serial.begin(9600);
  randomSeed(analogRead(3));
  lcd.begin(LCD_COLS, LCD_ROWS);

  // Task setup
  unsigned char i = 0;
  tasks[i].state = Play_Start;
  tasks[i].period = TASK_PERIOD_MS;
  tasks[i].elapsedTime = 0;
  tasks[i].TickFct = &TickFct_PlayGame;
  i++;
  tasks[i].state = Obst_Start;
  tasks[i].period = TASK_PERIOD_MS;
  tasks[i].elapsedTime = 0;
  tasks[i].TickFct = &TickFct_Obstacles;
}

// Main loop
void loop() 
{
    unsigned char i;
    for (i = 0; i < tasksNum; ++i) 
    {
        if ( (millis() - tasks[i].elapsedTime) >= tasks[i].period) 
        {
            tasks[i].state = tasks[i].TickFct(tasks[i].state);
            tasks[i].elapsedTime = millis();
        }
    }
    delay(TASK_PERIOD_MS);
}