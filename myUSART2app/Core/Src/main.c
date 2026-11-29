/* USER CODE BEGIN Header */
/**
  ******************************************************************************
  * @file           : main.c
  * @brief          : Mystic Match UART and Menu Test
  ******************************************************************************
  * @attention
  *
  * This is the UART/menu test for Mystic Match. The user can reset the
  * program with the on-board RESET button of the NUCLEO board.
  * Baud Rate = 115200
  *
  * Copyright (c) 2023 STMicroelectronics.
  * Copyright (c) 2023 Dr. Billy Kihei, for CPE 2200
  * All rights reserved.
  *
  * This software is licensed under terms that can be found in the LICENSE file
  * in the root directory of this software component.
  * If no LICENSE file comes with this software, it is provided AS-IS.
  *
  ******************************************************************************
  */
/* USER CODE END Header */
/* Includes ------------------------------------------------------------------*/
#include "main.h"

/* Private includes ----------------------------------------------------------*/
/* USER CODE BEGIN Includes */
#include <string.h>
/* USER CODE END Includes */

/* Private typedef -----------------------------------------------------------*/
/* USER CODE BEGIN PTD */

/* USER CODE END PTD */

/* Private define ------------------------------------------------------------*/
/* USER CODE BEGIN PD */
/* USER CODE END PD */

/* Private macro -------------------------------------------------------------*/
/* USER CODE BEGIN PM */

/* USER CODE END PM */

/* Private variables ---------------------------------------------------------*/
UART_HandleTypeDef huart2;
DMA_HandleTypeDef hdma_usart2_rx;
DMA_HandleTypeDef hdma_usart2_tx;

/* USER CODE BEGIN PV */

/* USER CODE END PV */

/* Private function prototypes -----------------------------------------------*/
void SystemClock_Config(void);
static void MX_GPIO_Init(void);
static void MX_USART2_UART_Init(void);
static void MX_DMA_Init(void);
/* USER CODE BEGIN PFP */

/* USER CODE END PFP */

/* Private user code ---------------------------------------------------------*/
/* USER CODE BEGIN 0 */
extern int asm_starting_mana(int difficulty, int character);
extern int asm_shot_success(int angle, int character);

typedef enum{
	  MAIN_MENU,
	  SELECT_DIFFICULTY,
	  SELECT_CHARACTER,
	  EXPLORATION,
	  MIRROR_RIFT,
	  ASTRAL_TUNNEL,
	  VAR_PUZZLE,
	  REFEREE_RIDDLE,
	  PITCH_DEFEND,
	  PITCH_ATTACK,
	  SHOOTOUT_RESULT,
	  VICTORY,
	  GAME_OVER,
	  GAME_EXIT
  } GameState;
/* Send text to PuTTY through USART2. */
static void uart_print(const char *message)
{
  HAL_UART_Transmit(&huart2, (uint8_t *)message,
                    (uint16_t)strlen(message), HAL_MAX_DELAY);
}

//ASCII opening art
static void show_title_art(void)
{
    uart_print("\r\n");
    uart_print("               *          .      *         .\r\n");
    uart_print("       .-==========================================-.\r\n");
    uart_print("     .'       .        .-\"\"\"\"\"\"\"\"\"-.         *        '.\r\n");
    uart_print("    /       *         /  .--. .--.   \\                \\\r\n");
    uart_print("   |                 |  / /\\ V /\\ \\   |       .       |\r\n");
    uart_print("   |    *            | |  \\/   \\/  |   |               |\r\n");
    uart_print("   |                 |  \\  /\\  /   |          *       |\r\n");
    uart_print("    \\          .     \\  '--'      /                 /\r\n");
    uart_print("     '.                '-.______.-'               .'\r\n");
    uart_print("       '-=========================================-'\r\n");
    uart_print("\r\n");
    uart_print("                M Y S T I C   M A T C H\r\n");
    uart_print("                   THE MULTIVERSE CUP\r\n");
    uart_print("               EARTH-616  vs  DARK DIMENSION\r\n");
    uart_print("\r\n");
}

/* Read a whole number. The player types digits, then presses Enter.
 * Return -1 for empty, non-numeric, or excessively long input.
 */
static int read_number(void)
{
  char input[12];
  unsigned int count = 0;
  uint8_t ch = 0;
  int overflow = 0;

  while (1)
  {
    if (HAL_UART_Receive(&huart2, &ch, 1, HAL_MAX_DELAY) != HAL_OK)
      continue;

    if (ch == '\r' || ch == '\n')
    {
      uart_print("\r\n");
      if (count == 0 && !overflow)
        continue; /* Ignore a blank line or the LF from CR+LF. */
      break;
    }

    if (ch == 8 || ch == 127) /* Backspace / Delete */
    {
      if (count > 0)
      {
        count--;
        uart_print("\b \b");
      }
      else if (overflow)
      {
        overflow = 0;
      }
      continue;
    }

    if (ch >= 32 && ch <= 126)
    {
      if (count < sizeof(input) - 1 && !overflow)
      {
        input[count++] = (char)ch;
        HAL_UART_Transmit(&huart2, &ch, 1, HAL_MAX_DELAY);
      }
      else
      {
        overflow = 1; /* Discard excess characters until Enter. */
      }
    }
  }

  if (overflow)
    return -1;

  int result = 0;
  for (unsigned int i = 0; i < count; i++)
  {
    if (input[i] < '0' || input[i] > '9')
      return -1;

    result = result * 10 + (input[i] - '0');
    if (result > 9999)
      return -1;
  }
  return result;
}

static void show_eye_art(void)
{
    uart_print("\r\n");
    uart_print("       .-----------------.\r\n");
    uart_print("     .'  EYE OF AGAMOTTO  '.\r\n");
    uart_print("    /     .---------.     \\\r\n");
    uart_print("   |     (   (O)     )     |\r\n");
    uart_print("    \\     '---------'     /\r\n");
    uart_print("     '.                 .'\r\n");
    uart_print("       '---------------'\r\n");
    uart_print("\r\n");
}

static void show_cleats_art(void)
{
    uart_print("          . * .   RIFT-RUNNER SLING-CLEATS   . * .\r\n");
    uart_print("\r\n");
    uart_print("       ________                        ________\r\n");
    uart_print("     _/  ____  \\__                  _/  ____  \\__\r\n");
    uart_print("    /___/____\\____\\__              /___/____\\____\\__\r\n");
    uart_print("   /  // \\  // \\   \\            /  // \\  // \\   \\\r\n");
    uart_print("  |  //___\\//___\\   |          |  //___\\//___\\   |\r\n");
    uart_print("  |   o     o     o   |___       |   o     o     o   |___\r\n");
    uart_print("  |    S L I N G      /   \\__   |    C L E A T S    /   \\__\r\n");
    uart_print("   \\_________________/       \\   \\_________________/       \\\r\n");
    uart_print("    \\________________________/    \\________________________/\r\n");
    uart_print("       V   V   V   V   V            V   V   V   V   V\r\n");
    uart_print("\r\n");
    uart_print("                +  PORTAL GRIP ACTIVATED  +\r\n");
}

static void show_cup_art(void)
{
	uart_print("                 *     .     *     .     *\r\n");
	uart_print("              .===========================.\r\n");
	uart_print("        .-----|     THE MULTIVERSE CUP    |-----.\r\n");
	uart_print("       /      |                           |      \\\r\n");
	uart_print("      /   .---|       .-----------.       |---.   \\\r\n");
	uart_print("     |   /    |      /   EARTH     \\      |    \\   |\r\n");
	uart_print("     |  |     |     |     616       |     |     |  |\r\n");
	uart_print("     |  |      \\     \\  CHAMPIONS  /     /      |  |\r\n");
	uart_print("     |   \\      \\     '-----------'     /      /   |\r\n");
	uart_print("      \\   '------\\                   /------'   /\r\n");
	uart_print("       '----------'.               .'----------'\r\n");
	uart_print("                    '-._________.-'\r\n");
	uart_print("                         |   |\r\n");
	uart_print("                         |   |\r\n");
	uart_print("                     ____|___|____\r\n");
	uart_print("                    /             \\\r\n");
	uart_print("                   |  MYSTIC MATCH |\r\n");
	uart_print("                   |   VICTORY!    |\r\n");
    uart_print("                   '==============='\r\n");
}

static void show_pitch_intro(void)
{
	uart_print("\r\n====================================\r\n");
	uart_print("        THE MULTIVERSE PITCH\r\n");
	uart_print("====================================\r\n");

	uart_print("\r\nThe portal tears open!\r\n");

	uart_print("\r\nYou emerge into a stadium suspended between dimensions.\r\n");
	uart_print("Thousands roar beneath a shattered, star-filled sky.\r\n");

	uart_print("\r\nAcross the penalty area, Kaecilius waits.\r\n");
	uart_print("\"You should have stayed in the locker room.\"\r\n");

	uart_print("\r\nThe Eye begins to glow.\r\n");
	uart_print("Your Sling-Cleats grip the shifting ground.\r\n");

	uart_print("\r\nThe crowd falls silent.\r\n");
	uart_print("The final shootout begins!\r\n");
}

/* USER CODE END 0 */

/**
  * @brief  The application entry point.
  * @retval int
  */
#include <stdio.h>
int main(void)
{
  /* USER CODE BEGIN 1 */

  /* USER CODE END 1 */

  /* MCU Configuration--------------------------------------------------------*/

  /* Reset of all peripherals, Initializes the Flash interface and the Systick. */
  HAL_Init();

  /* USER CODE BEGIN Init */

  /* USER CODE END Init */

  /* Configure the system clock */
  SystemClock_Config();

  /* USER CODE BEGIN SysInit */

  /* USER CODE END SysInit */

  /* Initialize all configured peripherals */
  MX_GPIO_Init();
  MX_USART2_UART_Init();
  MX_DMA_Init();
  /* USER CODE BEGIN 2 */

  show_title_art();

  /* UART is initialized above. No receive interrupt is needed:
     read_number() uses blocking receive in this turn-based game. */
  /* USER CODE END 2 */

  int difficulty = 0; /*select 1 for easy, 2 for hard mode*/
  int character = 0;  /*1 for chronos striker and 2 for portal playmaker */
  int mana = 0;   //initialize mana
  int gameStarted = 0;

  int lockerPosition = 0; //keeps track of the position of the player in the map
  int manaFlaskTaken = 0;  // records whether the player has already collected the mana flask. 0 for uncollected and 1 for collected and used.
  int slingCleatsTaken = 0; // records whether the player has obtained the cleats or not.
  int astralPosition = 0; // keeps track of the position of the player in the astral tunnel
  int varCleansed = 0;  // records whether the astral var has been restored
  int eyeObtained = 0;  // checks if the player obtained the eye of agamotto
  int chronosRetryUsed = 0;  // whether the chronos character has already used the free riddle retry

  int penaltyRound = 1; // tracks the current shootout round
  int opponentDirection = 0;  // the direction the opponent shoots
  int playerSaved = 0;  // whether you stopped the opponent's shot or not
  int playerScored = 0;  // whether you scored or not
  int rewindUsed = 0;  // for the chronos striker's power

  GameState currentState = MAIN_MENU;
  GameState savedExploreState = EXPLORATION; // remembers which room the player should return to when they choose continue in main menu

  while (1)
	  switch (currentState)
	      {
	          case MAIN_MENU:
	          {
	              uart_print("\r\n====================================\r\n");
	              uart_print("          MYSTIC MATCH\r\n");
	              uart_print("         THE MULTIVERSE CUP\r\n");
	              uart_print("====================================\r\n");
	              uart_print("1. New Game\r\n");
	              uart_print("2. Continue\r\n");
	              uart_print("3. How to Play\r\n");
	              uart_print("4. Quit\r\n");
	              uart_print("Enter your choice: ");

	              int choice = read_number();

	              if (choice == 1)
	              {
	                  uart_print("\r\nStarting a new game...\r\n");

	                  difficulty = 0;
	                  character = 0;
	                  mana = 0;
	                  gameStarted = 0;
	                  lockerPosition = 0;
	                  manaFlaskTaken = 0;
	                  slingCleatsTaken = 0;
	                  astralPosition = 0;
	                  varCleansed = 0;
	                  eyeObtained = 0;
	                  chronosRetryUsed = 0;
	                  penaltyRound = 1;
	                  opponentDirection = 0;
	                  playerSaved = 0;
	                  playerScored = 0;
	                  rewindUsed = 0;
	                  savedExploreState = EXPLORATION;

	                  currentState = SELECT_DIFFICULTY;
	              }
	              else if (choice == 2)
	              {
	                  if (gameStarted == 1)
	                  {
	                      currentState = savedExploreState;
	                  }
	                  else
	                  {
	                      uart_print("\r\nNo active game to continue.\r\n");
	                  }
	              }
	              else if (choice == 3)
	              {
	                  uart_print("\r\nHOW TO PLAY\r\n");
	                  uart_print("Explore the mystical stadium.\r\n");
	                  uart_print("Collect items and solve three challenges.\r\n");
	                  uart_print("Manage your mana and win the final shootout.\r\n");
	                  uart_print("Type a number and press Enter to choose.\r\n");
	              }
	              else if (choice == 4)
	              {
	                  currentState = GAME_EXIT;
	              }
	              else
	              {
	                  uart_print("\r\nInvalid choice. Try again.\r\n");
	              }

	              break;
	          }

	          case SELECT_DIFFICULTY:
	          {
	              uart_print("\r\n====================================\r\n");
	              uart_print("         SELECT DIFFICULTY\r\n");
	              uart_print("====================================\r\n");
	              uart_print("1. Easy  - 100 starting mana\r\n");
	              uart_print("2. Hard  - 50 starting mana\r\n");
	              uart_print("3. Back to Main Menu\r\n");
	              uart_print("Enter your choice: ");

	              int choice = read_number();

	              if (choice == 1)
	              {
	                  difficulty = 1;
	                  currentState = SELECT_CHARACTER;
	              }
	              else if (choice == 2)
	              {
	                  difficulty = 2;
	                  currentState = SELECT_CHARACTER;
	              }
	              else if (choice == 3)
	              {
	                  currentState = MAIN_MENU;
	              }
	              else
	              {
	                  uart_print("\r\nInvalid choice. Try again.\r\n");
	              }

	              break;
	          }

	          case SELECT_CHARACTER:
	          {
	              uart_print("\r\n====================================\r\n");
	              uart_print("        SELECT YOUR CHARACTER\r\n");
	              uart_print("====================================\r\n");

	              uart_print("1. Chronos Striker\r\n");
	              uart_print("   - Time magic specialist\r\n");
	              uart_print("   - 20 bonus mana\r\n");
	              uart_print("   - One free riddle retry\r\n");
	              uart_print("   - One defensive rewind\r\n\r\n");

	              uart_print("2. Portal Playmaker\r\n");
	              uart_print("   - Space magic specialist\r\n");
	              uart_print("   - Early Mirror Rift hint\r\n");
	              uart_print("   - Wider shooting angle\r\n\r\n");

	              uart_print("3. Back to Difficulty Selection\r\n");
	              uart_print("Enter your choice: ");

	              int choice = read_number();

	              if (choice == 1 || choice == 2)
	              {
	                  character = choice;
	                  if (character == 1) {uart_print("\r\nChronos Striker selected\r\n");}
	                  else if (character == 2) {uart_print("\r\nPortal Playmaker selected\r\n");}

	                  // Calculate starting mana from difficulty; Assembly implementation
	                  mana = asm_starting_mana(difficulty, character);

	                  uart_print("\r\n====================================\r\n");
	                  uart_print("       THE FINAL WHISTLE\r\n");
	                  uart_print("====================================\r\n");

	                  uart_print("\r\n120TH MINUTE - MULTIVERSE CUP FINAL\r\n");
	                  uart_print("EARTH-616  2 - 2  DARK DIMENSION\r\n");

	                  uart_print("\r\nThe final whistle echoes across the stadium.\r\n");
	                  uart_print("After 120 minutes, the Cup will be decided by penalties.\r\n");

	                  uart_print("\r\nBut beneath the stands, dark magic tears through\r\n");
	                  uart_print("the Sanctum Locker Room. Your enchanted equipment\r\n");
	                  uart_print("vanishes behind a cursed seal!\r\n");

	                  uart_print("\r\nCoach Wong emerges from the shadows.\r\n");
	                  uart_print("\"Kaecilius has sabotaged our final chance!\r\n");
	                  uart_print("Recover your relics before the shootout begins!\"\r\n");

	                  gameStarted = 1;
	                  currentState = EXPLORATION;
	              }
	              else if (choice == 3)
	              {
	                  currentState = SELECT_DIFFICULTY;
	              }
	              else
	              {
	                  uart_print("\r\nInvalid character choice.\r\n");
	              }

	              break;
	          }

	          case EXPLORATION:
	          {
	              uart_print("\r\n====================================\r\n");
	              uart_print("        SANCTUM LOCKER ROOM\r\n");
	              uart_print("====================================\r\n");

	              // Characters used to show the player's position
	              char entrance = ' ';
	              char wong = ' ';
	              char flask = ' ';
	              char rift = ' ';

	              // Place P at the player's current location
	              if (lockerPosition == 0)
	              {
	                  entrance = 'P';
	              }
	              else if (lockerPosition == 1)
	              {
	                  wong = 'P';
	              }
	              else if (lockerPosition == 2)
	              {
	                  flask = 'P';
	              }
	              else if (lockerPosition == 3)
	              {
	                  rift = 'P';
	              }

	              // Display the room map
	              char line[100];

	              uart_print("+------------------+------------------+\r\n");

	              snprintf(line, sizeof(line),
	                       "| %c Entrance       | %c Coach Wong     |\r\n",
	                       entrance, wong);
	              uart_print(line);

	              uart_print("+------------------+------------------+\r\n");

	              snprintf(line, sizeof(line),
	                       "| %c Mana Flask     | %c Mirror Rift    |\r\n",
	                       flask, rift);
	              uart_print(line);

	              uart_print("+------------------+------------------+\r\n");

	              uart_print("P = Your current position\r\n");

	              // Display current mana
	              snprintf(line, sizeof(line),
	                       "Current Mana: %d\r\n", mana);
	              uart_print(line);

	              // Show available controls
	              uart_print("\r\nACTIONS\r\n");
	              uart_print("1. Move North\r\n");
	              uart_print("2. Move East\r\n");
	              uart_print("3. Move South\r\n");
	              uart_print("4. Move West\r\n");
	              uart_print("5. Inspect Location\r\n");
	              uart_print("6. Return to Main Menu\r\n");
	              uart_print("7. View Inventory\r\n");
	              uart_print("8. Enter Astral Tunnel\r\n");
	              uart_print("Enter your choice: ");

	              int choice = read_number();

	              // Move North
	              if (choice == 1)
	              {
	                  if (lockerPosition == 2)
	                  {
	                      lockerPosition = 0;
	                  }
	                  else if (lockerPosition == 3)
	                  {
	                      lockerPosition = 1;
	                  }
	                  else
	                  {
	                      uart_print("You cannot move north.\r\n");
	                  }
	              }

	              // Move East
	              else if (choice == 2)
	              {
	                  if (lockerPosition == 0)
	                  {
	                      lockerPosition = 1;
	                  }
	                  else if (lockerPosition == 2)
	                  {
	                      lockerPosition = 3;
	                  }
	                  else
	                  {
	                      uart_print("You cannot move east.\r\n");
	                  }
	              }

	              // Move South
	              else if (choice == 3)
	              {
	                  if (lockerPosition == 0)
	                  {
	                      lockerPosition = 2;
	                  }
	                  else if (lockerPosition == 1)
	                  {
	                      lockerPosition = 3;
	                  }
	                  else
	                  {
	                      uart_print("You cannot move south.\r\n");
	                  }
	              }

	              // Move West
	              else if (choice == 4)
	              {
	                  if (lockerPosition == 1)
	                  {
	                      lockerPosition = 0;
	                  }
	                  else if (lockerPosition == 3)
	                  {
	                      lockerPosition = 2;
	                  }
	                  else
	                  {
	                      uart_print("You cannot move west.\r\n");
	                  }
	              }

	              // Inspect current location
	              else if (choice == 5)
	              {
	                  if (lockerPosition == 0)
	                  {
	                      uart_print("\r\nYou are at the locker room entrance.\r\n");
	                      uart_print("Your magical equipment was sabotaged.\r\n");
	                      uart_print("Find a way to repair it before the final shootout.\r\n");
	                  }

	                  else if (lockerPosition == 1)
	                  {
	                      uart_print("\r\nCOACH WONG:\r\n");
	                      uart_print("\"The curse shattered our protective locker seals.\r\n");
						  uart_print("But the ancient prime wards survived.\"\r\n");

	                      uart_print("Their numbers cannot be divided evenly\r\n");
	                      uart_print("except by themselves and one.\"\r\n");
	                      uart_print("Find the missing ward to restore the Mirror Rift and release your sling-cleats\"\r\n");

	                      if (difficulty == 1)
	                      {
	                          uart_print("\r\nWong: \"Look beyond ordinary counting patterns.\"\r\n");
	                      }


	                      if (character == 2)
	                      {
	                          uart_print("\r\nYour portal senses reveal an additional clue:\r\n");
	                          uart_print("The surviving ward numbers have no smaller factors.\r\n");
	                      }
	                  }

	                  else if (lockerPosition == 2)
	                  {
	                      if (manaFlaskTaken == 0)
	                      {
	                          uart_print("\r\nYou discovered a glowing Mana Flask!\r\n");
	                          uart_print("You drink it and restore 25 mana.\r\n");

	                          mana = mana + 25;
	                          manaFlaskTaken = 1;
	                      }
	                      else
	                      {
	                          uart_print("\r\nThe Mana Flask has already been used.\r\n");
	                          uart_print("There is nothing else to collect here.\r\n");
	                      }
	                  }

	                  else if (lockerPosition == 3)
	                  {
	                      if (slingCleatsTaken == 1)
	                      {
	                          uart_print("\r\nThe Mirror Rift has already been restored.\r\n");
	                          uart_print("You already have the Sling-Cleats.\r\n");
	                      }
	                      else
	                      {
	                          uart_print("\r\nYou approach the unstable Mirror Rift.\r\n");
	                          uart_print("A magical sequence appears before you!\r\n");

	                          currentState = MIRROR_RIFT;
	                      }
	                  }
	              }
	              // Return to main menu
	              else if (choice == 6)
	              {
	                  currentState = MAIN_MENU;
	              }

	              else if (choice == 7)
	              {
	                  uart_print("\r\n========== INVENTORY ==========\r\n");

	                  if (manaFlaskTaken == 1)
	                  {
	                      uart_print("Mana Flask: Collected and used\r\n");
	                  }
	                  else
	                  {
	                      uart_print("Mana Flask: Not collected\r\n");
	                  }

	                  if (slingCleatsTaken == 1)
	                  {
	                      uart_print("Sling-Cleats: Obtained\r\n");
	                  }
	                  else
	                  {
	                      uart_print("Sling-Cleats: Not obtained\r\n");
	                  }

	                  if (eyeObtained == 1)
	                  {
	                      uart_print("Eye of Agamotto: Obtained\r\n");
	                  }
	                  else
	                  {
	                      uart_print("Eye of Agamotto: Not obtained\r\n");
	                  }

	                  char inventoryText[60];

	                  snprintf(inventoryText, sizeof(inventoryText),
	                           "Current Mana: %d\r\n", mana);

	                  uart_print(inventoryText);
	                  uart_print("===============================\r\n");
	              }
	              else if (choice == 8)
	              {
	                  if (lockerPosition == 3 && slingCleatsTaken == 1)
	                  {
	                      uart_print("\r\nThe Sling-Cleats activate!\r\n");
	                      uart_print("A portal opens to the Astral Tunnel.\r\n");

	                      uart_print("\r\n====================================\r\n");
	                      uart_print("         THE ASTRAL TUNNEL\r\n");
	                      uart_print("====================================\r\n");

	                      uart_print("\r\nYour Sling-Cleats carry you through the fractured doorway.\r\n");
	                      uart_print("The stadium's roar fades into silence.\r\n");

	                      uart_print("\r\nBroken clocks float along a dark corridor,\r\n");
	                      uart_print("their hands spinning backward through time.\r\n");

	                      uart_print("\r\nAhead, the Eye of Agamotto flickers behind a golden seal.\r\n");
	                      uart_print("But Kaecilius's curse has corrupted the stadium's VAR.\r\n");

	                      uart_print("\r\nRestore its judgment and recover the Eye\r\n");
	                      uart_print("before reaching the Multiverse Pitch.\r\n");

	                      astralPosition = 0;
	                      savedExploreState = ASTRAL_TUNNEL;
	                      currentState = ASTRAL_TUNNEL;
	                  }
	                  else if (slingCleatsTaken == 0)
	                  {
	                      uart_print("\r\nThe passage is locked.\r\n");
	                      uart_print("Restore the Mirror Rift first.\r\n");
	                  }
	                  else
	                  {
	                      uart_print("\r\nMove to the Mirror Rift to enter the tunnel.\r\n");
	                  }
	              }

	              else
	              {
	                  uart_print("\r\nInvalid choice. Try again.\r\n");
	              }

	              break;
	          }
	          case MIRROR_RIFT:
	          {
	              uart_print("\r\n====================================\r\n");
	              uart_print("           THE MIRROR RIFT\r\n");
	              uart_print("====================================\r\n");
	              uart_print("\r\nThe Mirror Rift pulses with corrupted magic.\r\n");
	              uart_print("Shattered locker plates float around the portal.\r\n");
	              uart_print("The surviving prime wards begin to align.\r\n");

	              uart_print("\r\nOne final rune is missing.\r\n");
	              uart_print("Restore the correct number to break the curse!\r\n");
	              int correctAnswer = 0;

	              // Choose puzzle based on difficulty
	              if (difficulty == 1)
	              {
	                  uart_print("\r\nSURVIVING WARDS: 2, 3, 5, 7, ?\r\n");
	                  correctAnswer = 11;
	              }
	              else
	              {
	                  uart_print("\r\nSURVIVING WARDS: 11, 13, 17, 19, ?\r\n");
	                  correctAnswer = 23;
	              }

	              // Portal Playmaker has a special clue
	              if (character == 2)
	              {
	                  uart_print("\r\nYour portal magic detects a clue:\r\n");
	                  uart_print("The missing rune is an odd prime number.\r\n");
	              }

	              uart_print("\r\nEnter the missing number.\r\n");
	              uart_print("Enter 0 to return to the room.\r\n");
	              uart_print("Your answer: ");

	              int answer = read_number();

	              if (answer == 0)
	              {
	                  uart_print("\r\nYou step away from the Mirror Rift.\r\n");

	                  currentState = EXPLORATION;
	              }
	              else if (answer == -1)
	              {
	                  uart_print("\r\nInvalid input. Enter a valid number.\r\n");
	              }
	              else if (answer == correctAnswer)
	              {
	                  uart_print("\r\nCORRECT!\r\n");
	                  uart_print("The Mirror Rift begins to glow.\r\n");
	                  uart_print("Its magical energy has been restored!\r\n");

	                  uart_print("\r\nITEM OBTAINED: SLING-CLEATS!\r\n");
	                  show_cleats_art();
	                  uart_print("The path to the Astral Tunnel is unlocked.\r\n");

	                  slingCleatsTaken = 1;
	                  currentState = EXPLORATION;
	              }
	              else
	              {
	                  uart_print("\r\nIncorrect answer!\r\n");
	                  uart_print("The unstable magic drains 10 mana.\r\n");

	                  mana = mana - 10;

	                  // Prevent mana from becoming negative
	                  if (mana < 0)
	                  {
	                      mana = 0;
	                  }
	                  char message[50];
	                  snprintf(message, sizeof(message),
	                           "Remaining Mana: %d\r\n", mana);

	                  uart_print(message);

	                  // Stay in MIRROR_RIFT to try again
	              }

	              break;
	          }

	          case ASTRAL_TUNNEL:
	          {
	              uart_print("\r\n====================================\r\n");
	              uart_print("            ASTRAL TUNNEL\r\n");
	              uart_print("====================================\r\n");

	              // Variables for displaying the player's position
	              char entrance = ' ';
	              char varConsole = ' ';
	              char referee = ' ';
	              char portal = ' ';

	              if (astralPosition == 0)
	              {
	                  entrance = 'P';
	              }
	              else if (astralPosition == 1)
	              {
	                  varConsole = 'P';
	              }
	              else if (astralPosition == 2)
	              {
	                  referee = 'P';
	              }
	              else if (astralPosition == 3)
	              {
	                  portal = 'P';
	              }

	              // Display the map
	              char line[100];

	              uart_print("+------------------+------------------+\r\n");

	              snprintf(line, sizeof(line),
	                       "| %c Entrance       | %c Astral VAR     |\r\n",
	                       entrance, varConsole);
	              uart_print(line);

	              uart_print("+------------------+------------------+\r\n");

	              snprintf(line, sizeof(line),
	                       "| %c Referee        | %c Pitch Portal   |\r\n",
	                       referee, portal);
	              uart_print(line);

	              uart_print("+------------------+------------------+\r\n");

	              uart_print("P = Your current position\r\n");

	              snprintf(line, sizeof(line), "Current Mana: %d\r\n", mana);
	              uart_print(line);

	              // Actions
	              uart_print("\r\nACTIONS\r\n");
	              uart_print("1. Move North\r\n");
	              uart_print("2. Move East\r\n");
	              uart_print("3. Move South\r\n");
	              uart_print("4. Move West\r\n");
	              uart_print("5. Inspect Location\r\n");
	              uart_print("6. Return to Main Menu\r\n");
	              uart_print("7. View Inventory\r\n");
	              uart_print("8. Return to Sanctum\r\n");
	              uart_print("9. Enter Multiverse Pitch\r\n");
	              uart_print("Enter your choice: ");

	              int choice = read_number();

	              // Movement: North
	              if (choice == 1)
	              {
	                  if (astralPosition == 2)
	                      astralPosition = 0;
	                  else if (astralPosition == 3)
	                      astralPosition = 1;
	                  else
	                      uart_print("You cannot move north.\r\n");
	              }

	              // Movement: East
	              else if (choice == 2)
	              {
	                  if (astralPosition == 0)
	                      astralPosition = 1;
	                  else if (astralPosition == 2)
	                      astralPosition = 3;
	                  else
	                      uart_print("You cannot move east.\r\n");
	              }

	              // Movement: South
	              else if (choice == 3)
	              {
	                  if (astralPosition == 0)
	                      astralPosition = 2;
	                  else if (astralPosition == 1)
	                      astralPosition = 3;
	                  else
	                      uart_print("You cannot move south.\r\n");
	              }

	              // Movement: West
	              else if (choice == 4)
	              {
	                  if (astralPosition == 1)
	                      astralPosition = 0;
	                  else if (astralPosition == 3)
	                      astralPosition = 2;
	                  else
	                      uart_print("You cannot move west.\r\n");
	              }

	              // Inspect current location
	              else if (choice == 5)
	              {
	                  if (astralPosition == 0)
	                  {
	                      uart_print("\r\nYou are at the Astral Tunnel entrance.\r\n");
	                      uart_print("The Sanctum portal glows behind you.\r\n");
	                  }
	                  else if (astralPosition == 1)
	                  {
	                      if (varCleansed == 1)
	                      {
	                          uart_print("\r\nThe Astral VAR has already been restored.\r\n");
	                      }
	                      else
	                      {
	                    	  uart_print("\r\nYou approach the Astral VAR console.\r\n");

	                    	  uart_print("\r\nIts screens flicker with altered match replays.\r\n");
	                    	  uart_print("Goals appear where none were scored.\r\n");

	                    	  uart_print("\r\nWARNING: MATCH RECORDS CORRUPTED!\r\n");

	                    	  uart_print("\r\nKaecilius has manipulated the officiating system.\r\n");
	                    	  uart_print("Identify the legitimate goal to restore its judgment.\r\n");

	                          currentState = VAR_PUZZLE;
	                      }
	                  }
	                  else if (astralPosition == 2)
	                  {
	                      if (eyeObtained == 1)
	                      {
	                          uart_print("\r\nThe Referee has already surrendered the Eye.\r\n");
	                      }
	                      else
	                      {
	                    	  uart_print("\r\nA sharp whistle pierces the silence.\r\n");

	                    	  uart_print("\r\nA spectral referee emerges from the shadows.\r\n");
	                    	  uart_print("A shattered clock hangs where his heart should be.\r\n");

	                    	  uart_print("\r\nINQUISITOR REFEREE:\r\n");
	                    	  uart_print("\"Kaecilius trapped me in an endless time loop.\r\n");
	                    	  uart_print("I have officiated this final a thousand times.\"\r\n");

	                    	  uart_print("\r\nAbove him, the Eye of Agamotto floats within golden runes.\r\n");

	                    	  uart_print("\r\n\"Answer my riddle, break the cycle,\r\n");
	                    	  uart_print("and the Eye shall be yours.\"\r\n");

	                          currentState = REFEREE_RIDDLE;
	                      }
	                  }
	                  else if (astralPosition == 3)
	                  {
	                      uart_print("\r\nYou approach the Multiverse Pitch Portal.\r\n");

	                      if (varCleansed == 0)
	                      {
	                          uart_print("The portal is sealed!\r\n");
	                          uart_print("You must cleanse the Astral VAR first.\r\n");
	                      }
	                      else if (eyeObtained == 0)
	                      {
	                          uart_print("The portal is sealed!\r\n");
	                          uart_print("You must obtain the Eye of Agamotto first.\r\n");
	                      }
	                      else
	                      {
	                          uart_print("The Eye of Agamotto begins to glow!\r\n");
	                          uart_print("The Sling-Cleats activate!\r\n");
	                          uart_print("The portal opens before you...\r\n");
	                          uart_print("Entering the Multiverse Pitch!\r\n");

	                          show_pitch_intro();
	                          penaltyRound = 1;
	                          rewindUsed = 0;

	                          currentState = PITCH_DEFEND;
	                      }
	                  }
	              }

	              // Return to Main Menu
	              else if (choice == 6)
	              {
	                  savedExploreState = ASTRAL_TUNNEL;
	                  currentState = MAIN_MENU;
	              }

	              // View Inventory
	              else if (choice == 7)
	              {
	                  uart_print("\r\n========== INVENTORY ==========\r\n");

	                  if (manaFlaskTaken == 1)
	                      uart_print("Mana Flask: Used\r\n");
	                  else
	                      uart_print("Mana Flask: Not collected\r\n");

	                  if (slingCleatsTaken == 1)
	                      uart_print("Sling-Cleats: Obtained\r\n");
	                  else
	                      uart_print("Sling-Cleats: Not obtained\r\n");

	                  if (eyeObtained == 1)
	                  {
	                      uart_print("Eye of Agamotto: Obtained\r\n");
	                  }
	                  else
	                  {
	                      uart_print("Eye of Agamotto: Not obtained\r\n");
	                  }

	                  snprintf(line, sizeof(line),
	                           "Current Mana: %d\r\n", mana);
	                  uart_print(line);
	              }

	              // Return to Sanctum Locker Room
	              else if (choice == 8)
	              {
	                  if (astralPosition == 0)
	                  {
	                      uart_print("\r\nYou return to the Sanctum.\r\n");

	                      lockerPosition = 3;
	                      savedExploreState = EXPLORATION;
	                      currentState = EXPLORATION;
	                  }
	                  else
	                  {
	                      uart_print("\r\nReturn to the tunnel entrance first.\r\n");
	                  }
	              }

	              else if (choice == 9)
	              {
	                  if (astralPosition != 3)
	                  {
	                      uart_print("\r\nYou must reach the Pitch Portal first.\r\n");
	                  }
	                  else if (varCleansed == 0 || eyeObtained == 0)
	                  {
	                      uart_print("\r\nThe Pitch Portal is still sealed!\r\n");
	                      uart_print("Restore the Astral VAR and obtain the Eye.\r\n");
	                  }
	                  else
	                  {
	                      uart_print("\r\nThe Eye of Agamotto begins to glow!\r\n");
	                      uart_print("The Sling-Cleats activate beneath your feet.\r\n");
	                      uart_print("You step through the portal...\r\n");

	                      show_pitch_intro();
	                      penaltyRound = 1;
	                      rewindUsed = 0;

	                      currentState = PITCH_DEFEND;
	                  }
	              }

	              else
	              {
	                  uart_print("\r\nInvalid choice. Try again.\r\n");
	              }

	              break;
	          }

	          case VAR_PUZZLE:
	          {
	              uart_print("\r\n====================================\r\n");
	              uart_print("        ASTRAL VAR CHALLENGE\r\n");
	              uart_print("====================================\r\n");

	              uart_print("The cursed VAR has mixed several match replays!\r\n");
	              uart_print("Only ONE replay shows a valid goal.\r\n");

	              int correctAnswer = 0;
	              int numberOfOptions = 0;

	              if (difficulty == 1)
	              {
	                  uart_print("\r\nEASY - REPLAY REVIEW\r\n");
	                  uart_print("A valid goal requires:\r\n");
	                  uart_print("- Ball crossed the goal line\r\n");
	                  uart_print("- Attacker was NOT offside\r\n\r\n");

	                  uart_print("Replay 1: Crossed YES, Offside YES\r\n");
	                  uart_print("Replay 2: Crossed NO,  Offside NO\r\n");
	                  uart_print("Replay 3: Crossed YES, Offside NO\r\n");

	                  correctAnswer = 3;
	                  numberOfOptions = 3;
	              }
	              else
	              {
	                  uart_print("\r\nHARD - ADVANCED REVIEW\r\n");
	                  uart_print("A valid goal requires:\r\n");
	                  uart_print("- Ball crossed the goal line\r\n");
	                  uart_print("- Attacker was NOT offside\r\n");
	                  uart_print("- NO attacking foul occurred\r\n\r\n");

	                  uart_print("           Crossed  Offside  Foul\r\n");
	                  uart_print("Replay 1:    YES      NO     YES\r\n");
	                  uart_print("Replay 2:    YES      YES    NO\r\n");
	                  uart_print("Replay 3:    NO       NO     NO\r\n");
	                  uart_print("Replay 4:    YES      NO     NO\r\n");

	                  correctAnswer = 4;
	                  numberOfOptions = 4;
	              }

	              uart_print("\r\nWhich replay shows a valid goal?\r\n");
	              uart_print("Enter 0 to leave the puzzle.\r\n");
	              uart_print("Your decision: ");

	              int answer = read_number();

	              if (answer == 0)
	              {
	                  currentState = ASTRAL_TUNNEL;
	              }
	              else if (answer == correctAnswer)
	              {
	                  uart_print("\r\nCORRECT DECISION!\r\n");
	                  uart_print("The corrupted replays disappear!\r\n");
	                  uart_print("The Astral VAR has been cleansed.\r\n");
	                  uart_print("You receive 15 bonus mana!\r\n");

	                  mana = mana + 15;
	                  varCleansed = 1;

	                  currentState = ASTRAL_TUNNEL;
	              }
	              else if (answer >= 1 && answer <= numberOfOptions)
	              {
	                  uart_print("\r\nINCORRECT DECISION!\r\n");
	                  uart_print("The corrupted VAR drains 10 mana.\r\n");

	                  mana = mana - 10;

	                  if (mana < 0)
	                  {
	                      mana = 0;
	                  }
	              }
	              else
	              {
	                  uart_print("\r\nInvalid choice. Try again.\r\n");
	              }

	              break;
	          }

	          case REFEREE_RIDDLE:
	          {
	              uart_print("\r\n====================================\r\n");
	              uart_print("       INQUISITOR REFEREE\r\n");
	              uart_print("====================================\r\n");

	              uart_print("The Referee blocks your path.\r\n");
	              uart_print("Solve my riddle to claim the Eye!\r\n\r\n");

	              uart_print("I have no feet, yet I run for 90 minutes.\r\n");
	              uart_print("I can be stopped, but never tackled.\r\n");
	              uart_print("What am I?\r\n\r\n");

	              int correctAnswer = 0;
	              int numberOfOptions = 0;

	              if (difficulty == 1)
	              {
	                  uart_print("1. Match Clock\r\n");
	                  uart_print("2. Soccer Ball\r\n");

	                  correctAnswer = 1;
	                  numberOfOptions = 2;
	              }
	              else
	              {
	                  uart_print("1. Whistle\r\n");
	                  uart_print("2. Goalpost\r\n");
	                  uart_print("3. Match Clock\r\n");
	                  uart_print("4. Referee\r\n");

	                  correctAnswer = 3;
	                  numberOfOptions = 4;
	              }

	              uart_print("0. Leave riddle\r\n");
	              uart_print("Your answer: ");

	              int answer = read_number();

	              if (answer == 0)
	              {
	                  currentState = ASTRAL_TUNNEL;
	              }
	              else if (answer == correctAnswer)
	              {
	                  uart_print("\r\nCORRECT!\r\n");
	                  uart_print("\r\nThe referee's shattered clock begins to turn.\r\n");
	                  uart_print("The time loop collapses around you!\r\n");
	                  uart_print("The Eye of Agamotto floats into your hands.\r\n");

	                  show_eye_art();

	                  eyeObtained = 1;

	                  currentState = ASTRAL_TUNNEL;
	              }
	              else if (answer >= 1 && answer <= numberOfOptions)
	              {
	                  uart_print("\r\nWrong answer!\r\n");

	                  if (character == 1 && chronosRetryUsed == 0)
	                  {
	                      uart_print("Chronos rewinds time!\r\n");
	                      uart_print("Your first mistake costs no mana.\r\n");

	                      chronosRetryUsed = 1;
	                  }
	                  else
	                  {
	                      uart_print("The Referee drains 20 mana!\r\n");

	                      mana = mana - 20;

	                      if (mana < 0)
	                      {
	                          mana = 0;
	                      }
	                  }

	                  char message[60];

	                  snprintf(message, sizeof(message),
	                           "Current Mana: %d\r\n", mana);

	                  uart_print(message);
	              }
	              else
	              {
	                  uart_print("\r\nInvalid choice. Try again.\r\n");
	              }

	              break;
	          }

	          case PITCH_DEFEND:
	          {
	              uart_print("\r\n====================================\r\n");
	              uart_print("       MULTIVERSE CUP SHOOTOUT\r\n");
	              uart_print("====================================\r\n");

	              char message[80];

	              snprintf(message, sizeof(message),
	                       "Penalty Round: %d\r\n", penaltyRound);
	              uart_print(message);

	              uart_print("\r\nKaecilius prepares to shoot!\r\n");

	              // Select a predictable shot direction for each round
	              if (penaltyRound % 3 == 1)
	              {
	                  opponentDirection = 2;
	              }
	              else if (penaltyRound % 3 == 2)
	              {
	                  opponentDirection = 1;
	              }
	              else
	              {
	                  opponentDirection = 3;
	              }

	              // The Eye eliminates one incorrect direction.
				  // The player must choose between the remaining two.

				  uart_print("\r\nThe Eye of Agamotto begins to glow...\r\n");
				  uart_print("A fragmented vision reveals a clue:\r\n");

				  if (opponentDirection == 1)
				  {
					  uart_print("The shot will NOT go CENTER.\r\n");
				  }
				  else if (opponentDirection == 2)
				  {
					  uart_print("The shot will NOT go RIGHT.\r\n");
				  }
				  else
				  {
					  uart_print("The shot will NOT go LEFT.\r\n");
				  }

				  uart_print("Use the vision to predict the shot!\r\n");

	              uart_print("\r\nChoose where to dive:\r\n");
	              uart_print("1. Left\r\n");
	              uart_print("2. Center\r\n");
	              uart_print("3. Right\r\n");
	              uart_print("Your choice: ");

	              int choice = read_number();

	              if (choice < 1 || choice > 3)
	              {
	                  uart_print("\r\nInvalid direction. Try again.\r\n");
	              }
	              else if (choice == opponentDirection)
	              {
	                  uart_print("\r\nINCREDIBLE SAVE!\r\n");
	                  uart_print("You stopped Kaecilius's penalty!\r\n");

	                  playerSaved = 1;
	                  currentState = PITCH_ATTACK;
	              }
	              else if (character == 1 && rewindUsed == 0)
	              {
	                  uart_print("\r\nKaecilius scores... but TIME REWINDS!\r\n");
	                  uart_print("Chronos has activated his defensive rewind!\r\n");
	                  uart_print("You get one more chance to save the penalty.\r\n");

	                  rewindUsed = 1;

	                  // Stay in PITCH_DEFEND to try again
	              }
	              else
	              {
	                  uart_print("\r\nGOAL FOR THE DARK DIMENSION!\r\n");
	                  uart_print("Kaecilius has beaten your defense.\r\n");

	                  playerSaved = 0;
	                  currentState = PITCH_ATTACK;
	              }

	              break;
	          }

	          case PITCH_ATTACK:
	          {
	              uart_print("\r\n====================================\r\n");
	              uart_print("          YOUR FINAL SHOT\r\n");
	              uart_print("====================================\r\n");

	              // At least 30 mana is required to attempt a shot
	              if (mana < 30)
	              {
	                  uart_print("\r\nYou do not have enough mana to shoot!\r\n");
	                  currentState = GAME_OVER;
	                  break;
	              }

	              char message[80];

	              snprintf(message, sizeof(message),
	                       "Available Mana: %d\r\n", mana);
	              uart_print(message);

	              uart_print("\r\nAim your magical portal shot.\r\n");

	              if (character == 1)
	              {
	                  uart_print("Chronos requires perfect alignment.\r\n");
	              }
	              else
	              {
	                  uart_print("Playmaker can tolerate an error of 5 degrees.\r\n");
	              }

	              uart_print("Calculate your angle carefully.\r\n");

	              uart_print("\r\nEnter shot angle (1 to 90): ");
	              int angle = read_number();

	              if (angle < 1 || angle > 90)
	              {
	                  uart_print("\r\nInvalid angle. Try again.\r\n");
	                  break;
	              }

	              uart_print("Invest mana in your shot (minimum 30): ");
	              int manaSpent = read_number();

	              if (manaSpent < 30 || manaSpent > mana)
	              {
	                  uart_print("\r\nInvalid mana amount.\r\n");
	                  uart_print("You must spend at least 30, but not more than you have.\r\n");
	                  break;
	              }

	              // Deduct the mana used in this shot
	              mana = mana - manaSpent;

	              // Calculate whether the shot succeeds; shot result implemented in assembly
	                  playerScored = asm_shot_success(angle, character);

	              if (playerScored == 1)
	              {
	                  uart_print("\r\nGOOOOOAL!\r\n");
	                  uart_print("Your shot tears through the magical portal!\r\n");
	              }
	              else
	              {
	                  uart_print("\r\nSHOT MISSED!\r\n");
	                  uart_print("The ball disappears into the wrong dimension!\r\n");
	              }

	              snprintf(message, sizeof(message),
	                       "Remaining Mana: %d\r\n", mana);
	              uart_print(message);

	              currentState = SHOOTOUT_RESULT;

	              break;
	          }

	          case SHOOTOUT_RESULT:
	          {
	              uart_print("\r\n====================================\r\n");
	              uart_print("          ROUND RESULT\r\n");
	              uart_print("====================================\r\n");

	              if (playerSaved == 1 && playerScored == 1)
	              {
	                  uart_print("You saved the enemy's shot and scored yours!\r\n");
	                  currentState = VICTORY;
	              }
	              else if (playerSaved == 0 && playerScored == 0)
	              {
	                  uart_print("Kaecilius scored, and you missed your shot!\r\n");
	                  currentState = GAME_OVER;
	              }
	              else
	              {
	                  uart_print("\r\nThe shootout is still tied!\r\n");
	                  uart_print("Another sudden-death round is required.\r\n");

	                  penaltyRound = penaltyRound + 1;

	                  if (mana >= 30)
	                  {
	                      currentState = PITCH_DEFEND;
	                  }
	                  else
	                  {
	                      uart_print("You have insufficient mana for another shot.\r\n");
	                      currentState = GAME_OVER;
	                  }
	              }

	              break;
	          }


	          case VICTORY:
	          {
	              uart_print("\r\n====================================\r\n");
	              uart_print("              VICTORY!\r\n");
	              uart_print("====================================\r\n");

	              show_cup_art();

	              uart_print("\r\nThe stadium erupts in celebration!\r\n");

	              uart_print("\r\nYour final shot tears through Kaecilius's defenses.\r\n");
	              uart_print("The ball strikes the net as the portal collapses.\r\n");

	              uart_print("\r\nThe darkness fades as the shattered sky heals.\r\n");

	              uart_print("\r\nThe Eye of Agamotto glows one final time.\r\n");

	              uart_print("\r\nCoach Wong appears at the edge of the pitch.\r\n");
	              uart_print("\"You did it. You restored balance to the game.\"\r\n");

	              uart_print("\r\nEARTH-616 ARE THE MULTIVERSE CHAMPIONS!\r\n");
	              uart_print("The Cup is yours. The multiverse is safe.\r\n");


	              gameStarted = 0;

	              uart_print("\r\n1. Return to Main Menu\r\n");
	              uart_print("2. Quit\r\n");
	              uart_print("Your choice: ");

	              int choice = read_number();

	              if (choice == 1)
	              {
	                  currentState = MAIN_MENU;
	              }
	              else if (choice == 2)
	              {
	                  currentState = GAME_EXIT;
	              }
	              else
	              {
	                  uart_print("\r\nInvalid choice.\r\n");
	              }

	              break;
	          }

	          case GAME_OVER:
	          {
	              uart_print("\r\n====================================\r\n");
	              uart_print("             GAME OVER\r\n");
	              uart_print("====================================\r\n");

	              uart_print("The Dark Dimension claims the Multiverse Cup.\r\n");
	              uart_print("Earth-616 has fallen in the final shootout.\r\n");
	              uart_print("But the multiverse offers another chance...\r\n");

	              gameStarted = 0;

	              uart_print("\r\n1. Return to Main Menu\r\n");
	              uart_print("2. Quit\r\n");
	              uart_print("Your choice: ");

	              int choice = read_number();

	              if (choice == 1)
	              {
	                  currentState = MAIN_MENU;
	              }
	              else if (choice == 2)
	              {
	                  currentState = GAME_EXIT;
	              }
	              else
	              {
	                  uart_print("\r\nInvalid choice.\r\n");
	              }

	              break;
	          }

	          case GAME_EXIT:
	          {
	              uart_print("\r\nThanks for playing Mystic Match!\r\n");

	              while (1)
	              {
	                  HAL_Delay(1000);
	              }
	              break;
	          }

	          default:
	          {
	              currentState = MAIN_MENU;
	              break;
	          }
	      }
	  }

/**
  * @brief System Clock Configuration
  * @retval None
  */
void SystemClock_Config(void)
{
  RCC_OscInitTypeDef RCC_OscInitStruct = {0};
  RCC_ClkInitTypeDef RCC_ClkInitStruct = {0};

  /** Configure the main internal regulator output voltage
  */
  if (HAL_PWREx_ControlVoltageScaling(PWR_REGULATOR_VOLTAGE_SCALE1) != HAL_OK)
  {
    Error_Handler();
  }
  /** Initializes the RCC Oscillators according to the specified parameters
  * in the RCC_OscInitTypeDef structure.
  */
  RCC_OscInitStruct.OscillatorType = RCC_OSCILLATORTYPE_HSI;
  RCC_OscInitStruct.HSIState = RCC_HSI_ON;
  RCC_OscInitStruct.HSICalibrationValue = RCC_HSICALIBRATION_DEFAULT;
  RCC_OscInitStruct.PLL.PLLState = RCC_PLL_ON;
  RCC_OscInitStruct.PLL.PLLSource = RCC_PLLSOURCE_HSI;
  RCC_OscInitStruct.PLL.PLLM = 1;
  RCC_OscInitStruct.PLL.PLLN = 10;
  RCC_OscInitStruct.PLL.PLLP = RCC_PLLP_DIV7;
  RCC_OscInitStruct.PLL.PLLQ = RCC_PLLQ_DIV2;
  RCC_OscInitStruct.PLL.PLLR = RCC_PLLR_DIV2;
  if (HAL_RCC_OscConfig(&RCC_OscInitStruct) != HAL_OK)
  {
    Error_Handler();
  }
  /** Initializes the CPU, AHB and APB buses clocks
  */
  RCC_ClkInitStruct.ClockType = RCC_CLOCKTYPE_HCLK|RCC_CLOCKTYPE_SYSCLK
                              |RCC_CLOCKTYPE_PCLK1|RCC_CLOCKTYPE_PCLK2;
  RCC_ClkInitStruct.SYSCLKSource = RCC_SYSCLKSOURCE_PLLCLK;
  RCC_ClkInitStruct.AHBCLKDivider = RCC_SYSCLK_DIV1;
  RCC_ClkInitStruct.APB1CLKDivider = RCC_HCLK_DIV1;
  RCC_ClkInitStruct.APB2CLKDivider = RCC_HCLK_DIV1;

  if (HAL_RCC_ClockConfig(&RCC_ClkInitStruct, FLASH_LATENCY_4) != HAL_OK)
  {
    Error_Handler();
  }
}

/**
  * @brief USART2 Initialization Function
  * @param None
  * @retval None
  */
static void MX_USART2_UART_Init(void)
{

  /* USER CODE BEGIN USART2_Init 0 */

  /* USER CODE END USART2_Init 0 */

  /* USER CODE BEGIN USART2_Init 1 */

  /* USER CODE END USART2_Init 1 */
  huart2.Instance = USART2;
  huart2.Init.BaudRate = 115200;
  huart2.Init.WordLength = UART_WORDLENGTH_8B;
  huart2.Init.StopBits = UART_STOPBITS_1;
  huart2.Init.Parity = UART_PARITY_NONE;
  huart2.Init.Mode = UART_MODE_TX_RX;
  huart2.Init.HwFlowCtl = UART_HWCONTROL_NONE;
  huart2.Init.OverSampling = UART_OVERSAMPLING_16;
  huart2.Init.OneBitSampling = UART_ONE_BIT_SAMPLE_DISABLE;
  huart2.AdvancedInit.AdvFeatureInit = UART_ADVFEATURE_NO_INIT;
  if (HAL_UART_Init(&huart2) != HAL_OK)
  {
    Error_Handler();
  }
  /* USER CODE BEGIN USART2_Init 2 */

  /* USER CODE END USART2_Init 2 */

}

/**
  * Enable DMA controller clock
  */
static void MX_DMA_Init(void)
{

  /* DMA controller clock enable */
  __HAL_RCC_DMA1_CLK_ENABLE();

  /* DMA interrupt init */
  /* DMA1_Channel6_IRQn interrupt configuration */
  HAL_NVIC_SetPriority(DMA1_Channel6_IRQn, 0, 0);
  HAL_NVIC_EnableIRQ(DMA1_Channel6_IRQn);
  /* DMA1_Channel7_IRQn interrupt configuration */
  HAL_NVIC_SetPriority(DMA1_Channel7_IRQn, 0, 0);
  HAL_NVIC_EnableIRQ(DMA1_Channel7_IRQn);

}

/**
  * @brief GPIO Initialization Function
  * @param None
  * @retval None
  */
static void MX_GPIO_Init(void)
{
  GPIO_InitTypeDef GPIO_InitStruct = {0};

  /* GPIO Ports Clock Enable */
  __HAL_RCC_GPIOC_CLK_ENABLE();
  __HAL_RCC_GPIOH_CLK_ENABLE();
  __HAL_RCC_GPIOA_CLK_ENABLE();
  __HAL_RCC_GPIOB_CLK_ENABLE();

  /*Configure GPIO pin Output Level */
  HAL_GPIO_WritePin(LD2_GPIO_Port, LD2_Pin, GPIO_PIN_RESET);

  /*Configure GPIO pin : B1_Pin */
  GPIO_InitStruct.Pin = B1_Pin;
  GPIO_InitStruct.Mode = GPIO_MODE_IT_FALLING;
  GPIO_InitStruct.Pull = GPIO_NOPULL;
  HAL_GPIO_Init(B1_GPIO_Port, &GPIO_InitStruct);

  /*Configure GPIO pin : LD2_Pin */
  GPIO_InitStruct.Pin = LD2_Pin;
  GPIO_InitStruct.Mode = GPIO_MODE_OUTPUT_PP;
  GPIO_InitStruct.Pull = GPIO_NOPULL;
  GPIO_InitStruct.Speed = GPIO_SPEED_FREQ_LOW;
  HAL_GPIO_Init(LD2_GPIO_Port, &GPIO_InitStruct);

}

/* USER CODE BEGIN 4 */
/* No UART receive callback needed in blocking mode. */
/* USER CODE END 4 */

/**
  * @brief  This function is executed in case of error occurrence.
  * @retval None
  */
void Error_Handler(void)
{
  /* USER CODE BEGIN Error_Handler_Debug */
  /* User can add his own implementation to report the HAL error return state */
  __disable_irq();
  while (1)
  {
  }
  /* USER CODE END Error_Handler_Debug */
}

#ifdef  USE_FULL_ASSERT
/**
  * @brief  Reports the name of the source file and the source line number
  *         where the assert_param error has occurred.
  * @param  file: pointer to the source file name
  * @param  line: assert_param error line source number
  * @retval None
  */
void assert_failed(uint8_t *file, uint32_t line)
{
  /* USER CODE BEGIN 6 */
  /* User can add his own implementation to report the file name and line number,
     ex: printf("Wrong parameters value: file %s on line %d\r\n", file, line) */
  /* USER CODE END 6 */
}
#endif /* USE_FULL_ASSERT */

