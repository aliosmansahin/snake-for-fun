#if defined(_WIN32) || defined(_WIN64)
#define IS_WINDOWS
#endif

/* Standard includes */
#include <iostream>
#include <vector>
#include <thread>

#ifdef IS_WINDOWS
#include <conio.h>	 // For _kbhit() and _getch() functions to handle keyboard input
#include <Windows.h> // For console cursor manipulation
#else
#include <ncurses.h> // Terminal manipulation for other platforms
#endif

#include <string>

/* Screen variables */
const int WIDTH = 40;
const int HEIGHT = 20;

// We do NOT need the screen buffer, ncurses handles all
#ifdef IS_WINDOWS
/* Screen data */
char screen[HEIGHT][WIDTH];
#endif

/* Drawing materials */
const char SNAKE_HEAD = 'O';
const char SNAKE_BODY = 'o';
const char FOOD = '*';
const char EMPTY = ' ';
const char WALL = '#';

/* Game state */
enum GameState
{
	PLAYING,
	GAME_OVER // This state will be used as not playing state
};
GameState currentState = GAME_OVER;

/* Types */
struct Position
{
	int x;
	int y;
};

struct Direction
{
	int dx;
	int dy;
};

/* Positions */
Position foodPos;
std::vector<Position> snakeBody; // This will hold the positions of the snake's body segments first element will be the head, followed by the body segments

/* Snake head direction */
Direction snakeDirection;

/* Snake tail */
const int initialSnakeLength = 5; // Initial length of the snake
int snakeLength = 0;

/* Current key */
char currentKey = ' ';

/* Hold running state */
bool isRunning = true;

#ifdef IS_WINDOWS
/* Console font data */
CONSOLE_FONT_INFOEX cfi = {};
#endif

/* Forward declarations */
void clearScreen();
void drawSnake();
void drawFood();
void drawScreen();
void handleInput();
void update();
void draw();
void initializeGame();
void setupConsole();
void resetConsole();
void drawText(Position startPosition, const std::string &text);
void setDirection(char key);
void runGame();
void drawScore();

#ifdef IS_WINDOWS
void setCursorPosition(Position pos);
#endif

#ifdef IS_WINDOWS
/*
	Sets the cursor position in the console to the specified coordinates using the Windows API function SetConsoleCursorPosition.
*/
void setCursorPosition(Position pos)
{
	COORD coord;
	coord.X = pos.x;
	coord.Y = pos.y;
	SetConsoleCursorPosition(GetStdHandle(STD_OUTPUT_HANDLE), coord);
}
#endif

/*
	Clears the screen by filling it with empty spaces and walls on the borders.
*/
void clearScreen()
{
#ifdef IS_WINDOWS
	for (int i = 0; i < HEIGHT; i++)
	{
		for (int j = 0; j < WIDTH; j++)
		{
			if (i == 0 || i == HEIGHT - 1 || j == 0 || j == WIDTH - 1)
			{
				screen[i][j] = WALL;
			}
			else
			{
				screen[i][j] = EMPTY;
			}
		}
	}
#else
	clear();

	for (int i = 0; i < HEIGHT; i++)
	{
		for (int j = 0; j < WIDTH; j++)
		{
			if (i == 0 || i == HEIGHT - 1 || j == 0 || j == WIDTH - 1)
			{
				mvprintw(i, j, "%c", WALL);
			}
		}
	}
#endif
}

/*
	Draws text on the screen starting from the specified position.
	It iterates through each character in the text string and updates the corresponding position in the screen array with that character,
	ensuring it does not go out of bounds.
*/
void drawText(Position startPosition, const std::string &text)
{
#ifdef IS_WINDOWS
	for (int i = 0; i < text.size(); i++)
	{
		if (startPosition.x + i < WIDTH)
		{ // Ensure we don't go out of bounds
			screen[startPosition.y][startPosition.x + i] = text[i];
		}
	}
#else
	mvprintw(startPosition.y, startPosition.x, "%s", text.c_str());
#endif
}

/*
	Draws the snake on the screen by updating the screen array with the appropriate characters for the head and body segments.
*/
void drawSnake()
{
	for (int i = 0; i < snakeBody.size(); i++)
	{
#ifdef IS_WINDOWS
		if (i == 0) // Head
			screen[snakeBody[i].y][snakeBody[i].x] = SNAKE_HEAD;
		else // Body
			screen[snakeBody[i].y][snakeBody[i].x] = SNAKE_BODY;
#else
		if (i == 0)
			mvprintw(snakeBody[i].y, snakeBody[i].x, "%c", SNAKE_HEAD);
		else
			mvprintw(snakeBody[i].y, snakeBody[i].x, "%c", SNAKE_BODY);
#endif
	}
}

/*
	Draws the apple on the screen by updating the screen array at the apple's position with the FOOD character.
*/
void drawFood()
{
#ifdef IS_WINDOWS
	screen[foodPos.y][foodPos.x] = FOOD;
#else
	mvprintw(foodPos.y, foodPos.x, "%c", FOOD);
#endif
}

/*
	Draws the score
*/
void drawScore()
{
	int score = snakeLength - initialSnakeLength; // Calculate score based on the length of the snake

	std::string scoreText = "Score: " + std::to_string(score) + " ";

	// Display the score at the top left corner of the screen
	drawText({0, 0}, scoreText);
}

/*
	Draws the screen by printing the contents of the screen array to the console.

	This function has different approaches for the platforms:
	On Windows, draws the screen data,
	On other platforms, refreshes the ncurses buffer.
	But logic is the same: draw the buffer.
*/
void drawScreen()
{
#ifdef IS_WINDOWS
	// Set the position of the cursor before drawing the new frame via windows API
	setCursorPosition({0, 0});

	for (int i = 0; i < HEIGHT; i++)
	{
		for (int j = 0; j < WIDTH; j++)
		{
			std::cout << screen[i][j];
		}
		std::cout << std::endl;
	}
#else
	refresh(); // Refresh the ncurses screen buffer
#endif
}

/*
	Handles user input for controlling the snake's direction and restarting the game.
*/
void handleInput()
{
#ifdef IS_WINDOWS
	if (_kbhit())
	{
		currentKey = _getch(); // Get the key pressed by the user
	}
	else
		currentKey = ' '; // No key pressed
#else
	int ch = getch();
	if (ch != ERR)
	{
		currentKey = (char)ch;
	}
	else
	{
		currentKey = ' ';
	}
#endif
}

/*
	Sets the direction of the snake based on the key input,
	ensuring that the snake cannot reverse direction directly.
*/
void setDirection(char key)
{
	if ((key == 'w' || key == 'W') && snakeDirection.dy != 1)
	{
		snakeDirection = {0, -1}; // Up
	}
	else if ((key == 's' || key == 'S') && snakeDirection.dy != -1)
	{
		snakeDirection = {0, 1}; // Down
	}
	else if ((key == 'a' || key == 'A') && snakeDirection.dx != 1)
	{
		snakeDirection = {-1, 0}; // Left
	}
	else if ((key == 'd' || key == 'D') && snakeDirection.dx != -1)
	{
		snakeDirection = {1, 0}; // Right
	}
}

/*
	Updates the game state, including snake movement, food generation, and collision detection.
*/
void update()
{
	handleInput();

	if (currentState == GAME_OVER)
	{
		// Handle quit condition
		if (currentKey == 'q' || currentKey == 'Q')
			isRunning = false; // Exit the game when 'q' is pressed

		// Handle game over state (e.g., wait for user input to restart)
		if (currentKey != ' ')
			currentState = PLAYING; // Start the game when 'd' is pressed

		/* Direction set */
		setDirection(currentKey);
	}
	else if (currentState == PLAYING)
	{
		/* Direction set */
		setDirection(currentKey);

		/* Move snake */
		Position newHead = {snakeBody[0].x + snakeDirection.dx, snakeBody[0].y + snakeDirection.dy};

		if (newHead.x < 1)
		{
			newHead.x = WIDTH - 2; // Wrap around to the right side
		}
		if (newHead.x > WIDTH - 2)
		{
			newHead.x = 1; // Wrap around to the left side
		}
		if (newHead.y < 1)
		{
			newHead.y = HEIGHT - 2; // Wrap around to the bottom
		}
		if (newHead.y > HEIGHT - 2)
		{
			newHead.y = 1; // Wrap around to the top
		}

		snakeBody.insert(snakeBody.begin(), newHead); // Add new head position to the snake body vector
		if (snakeBody.size() > snakeLength)
		{
			snakeBody.erase(snakeBody.end() - 1); // Remove the tail segment if the snake exceeds its current length
		}

		/* Check for collisions with self */
		for (int i = 1; i < snakeBody.size(); ++i)
		{
			if (snakeBody[0].x == snakeBody[i].x && snakeBody[0].y == snakeBody[i].y)
			{
				initializeGame(); // Reset the game state
				return;
			}
		}

		/* Check for collisions with the food */
		if (snakeBody[0].x == foodPos.x && snakeBody[0].y == foodPos.y)
		{
			snakeLength++; // Increase the length of the snake
			// Generate new food position (ensure it doesn't spawn on the snake)
			do
			{
				foodPos = {rand() % (WIDTH - 2) + 1, rand() % (HEIGHT - 2) + 1};
			} while (std::find_if(snakeBody.begin(), snakeBody.end(), [&](const Position &pos)
								  { return pos.x == foodPos.x && pos.y == foodPos.y; }) != snakeBody.end());
		}
	}
}

/*
	Draws entire game screen based on the current game state, including the snake, food, and any other elements.
*/
void draw()
{
	clearScreen();

	/* Drawing here */
	drawSnake();
	drawFood();
	drawScore();

	if (currentState == GAME_OVER)
	{
#ifdef IS_WINDOWS
		drawText({0, 0}, "Snake Game by adrendev");
		drawText({0, 1}, "'Q': Quit, WASD: Start");
#else
		// We can show initals in the end of the map with no error
		drawText({0, HEIGHT + 1}, "Snake Game by adrendev");
		drawText({0, HEIGHT + 2}, "'Q': Quit, Press any WASD key to Start");
#endif
	}

	drawScreen();
}

/*
	Sets up the console window, including the title and hiding the cursor for a cleaner game experience.
*/
void setupConsole()
{
#ifdef IS_WINDOWS
	// Set the console title
	SetConsoleTitleA("Snake Game Console");
	// Hide the cursor
	HANDLE hConsole = GetStdHandle(STD_OUTPUT_HANDLE);
	CONSOLE_CURSOR_INFO cursorInfo;
	GetConsoleCursorInfo(hConsole, &cursorInfo);
	cursorInfo.bVisible = false; // Hide the cursor
	SetConsoleCursorInfo(hConsole, &cursorInfo);
#else
	initscr();			   // Start ncurses mode
	cbreak();			   // Line buffering disabled
	noecho();			   // Don't echo while we do getch
	keypad(stdscr, TRUE);  // Enable special keys if needed
	nodelay(stdscr, TRUE); // Make getch non-blocking
	curs_set(0);		   // Hide cursor
#endif
}

/*
	Resets the console settings, such as showing the cursor again when the game ends.
*/
void resetConsole()
{
#ifdef IS_WINDOWS
	// Show the cursor again when the game ends
	HANDLE hConsole = GetStdHandle(STD_OUTPUT_HANDLE);
	CONSOLE_CURSOR_INFO cursorInfo;
	GetConsoleCursorInfo(hConsole, &cursorInfo);
	cursorInfo.bVisible = true; // Show the cursor
	SetConsoleCursorInfo(hConsole, &cursorInfo);
#else
	endwin(); // End ncurses mode
#endif
}

/*
	Initialize game state, snake position, food position, etc.
*/
void initializeGame()
{
	srand((int)time(NULL));						  // Seed the random number generator
	currentState = GAME_OVER;					  // Set to GAME_OVER to indicate that the game is not currently active
	Position snakeHead = {WIDTH / 2, HEIGHT / 2}; // Start in the middle of the screen
	snakeBody.clear();							  // Clear any existing snake body segments
	snakeBody.push_back(snakeHead);				  // Add the head to the snake body vector
	foodPos = {5, 5};							  // Initial position of the apple (can be randomized later)
	snakeLength = initialSnakeLength;			  // Set the initial length of the snake
	snakeDirection = {0, 0};					  // Initial direction: moving right
}

/*
	Runs the update and draw functions
*/
void runGame()
{
	while (isRunning)
	{
		update();
		draw();

		std::this_thread::sleep_for(std::chrono::duration<float>(1.0f / 45.0f));
	}
}

int main()
{
	setupConsole();
	initializeGame();

	runGame();
	resetConsole(); // Reset console settings when the game ends

	return 0;
}