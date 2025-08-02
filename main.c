#include <stdio.h>
#include <stdlib.h>
#include <time.h>
#include <ncurses.h>
#include <string.h>
#include <unistd.h>
#include <assert.h>

#define WIDTH 30
#define HEIGHT 20
#define SNAKE 'x'
#define FOOD 'o'
#define FRAME_RATE 10
#define UP 'k'
#define DOWN 'j'
#define LEFT 'h'
#define RIGHT 'l'
#define QUIT 'q'
#define PAUSE 'p'
#define GAME_OVER_MSG "Game Over"
#define GAME_EXIT_MSG "Press q to exit" 
#define PAUSE_MSG "Paused, press p" 

static char pixels[WIDTH*HEIGHT] = {0};

typedef struct {
  int x;
  int y;
} Point;

typedef struct {
  Point body[WIDTH*HEIGHT];
  size_t capacity;
  size_t size;

  int vel_x;
  int vel_y;
} Snake;

typedef struct {
  Point point;
} Food;

typedef struct {
  int score;
} Score;

typedef struct {
  Snake snake;
  Food food;
  Score score;
} Game;

#define put_pixel_at(x, y, ch) pixels[((y) * WIDTH) + (x)] = ch
#define put_pixel_at_point(point, ch) pixels[((point.y) * WIDTH) + (point.x)] = ch

void draw_debug_info(WINDOW* win, Game game) {
  int column = 0; 
  mvwprintw(win, column++, WIDTH, "Score: %d", game.score.score); 
  mvwprintw(win, column++, WIDTH, "Snake: %2dx%2d %2ld", game.snake.body[0].x, game.snake.body[0].y, game.snake.size); 
  mvwprintw(win, column++, WIDTH, "Food: %2dx%2d", game.food.point.x, game.food.point.y); 

}

int point_equals(Point a, Point b) {
  return a.x == b.x && a.y == b.y; 
}

void generate_food(Game *game) {
  int hit_in_body = 0;
  do {
    int random_x = rand() % (WIDTH - 2) + 1;
    int random_y = rand() % (HEIGHT - 2) + 1;

    game->food.point.x= random_x;
    game->food.point.y = random_y;

    for (int i = 0; i < game->snake.size; i ++) {

      if (point_equals(game->food.point, game->snake.body[i])) {
        continue;
      }
    }

  } while (hit_in_body);
}

void update_pixels(Game game) {
  
  memset(pixels, ' ', WIDTH*HEIGHT);
  
  for (int i = 0; i < WIDTH; i++) {
   put_pixel_at(i, 0, '-');
  }

  for (int i = 0; i < WIDTH; i++) {
   put_pixel_at(i, HEIGHT - 1 , '-');
  }

  for (int i = 1; i < HEIGHT; i ++) {
   put_pixel_at(0, i, '|');
  }

  for (int i = 1; i < HEIGHT; i ++) {
   put_pixel_at(WIDTH - 1, i, '|');
  }

  put_pixel_at_point(game.food.point, FOOD); 

  for (int i = game.snake.size; i > 0; i--) {
    assert(i > 0);
    put_pixel_at_point(game.snake.body[i - 1], SNAKE); 
  }
}

void draw_pixels(WINDOW* win, Game game) {
  
  for (int i = 0; i < HEIGHT; i++) {
    for (int j = 0; j < WIDTH; j++) {
      mvwaddch(win, i, j, pixels[i * WIDTH + j]);
    }
  }
  draw_debug_info(win, game);
  wrefresh(win);
}

int move_snake(Game *game) {
  Snake* snake = &game->snake; 
  
  //left corner
  if (snake->body[0].x + snake->vel_x <= 0) {
    return 1;
  } 
  //top corner
  else if (snake->body[0].y + snake->vel_y <= 0) {
    return 1;
  }
  
  //right corner
  if (snake->body[0].x + snake->vel_x >= WIDTH - 1) {
    return 1;
  }
  //bottom
  else if (snake->body[0].y + snake->vel_y >= HEIGHT - 1) {
    return 1;
  }

  for (int i = game->snake.size - 1; i > 0; i--) game->snake.body[i] = game->snake.body[i - 1];

  snake->body[0].x += snake->vel_x;
  snake->body[0].y += snake->vel_y;

  for (int i = 1; i < game->snake.size; i++) {
    
    if (point_equals(game->snake.body[0], game->snake.body[i])) {
      return 1;
    }
  }
  
  if (point_equals(snake->body[0], game->food.point)) {
    game->snake.body[game->snake.size] = game->snake.body[game->snake.size - 1];
    game->snake.size++;

    game->score.score += 1;
    generate_food(game);
  }

  return 0;
}

int main() {
  initscr();
  int rows, cols;
  getmaxyx(stdscr, rows, cols);
  cbreak();
  noecho();
  keypad(stdscr, TRUE);
  srand(0);

  WINDOW* main_win = newwin(cols, rows, 0, 0);
  
  Game game = {0};

  game.snake.body[0].x= WIDTH / 2;
  game.snake.body[0].y= HEIGHT / 2;
  game.snake.capacity = WIDTH * HEIGHT;
  game.snake.size = 1;
  game.snake.vel_x = 1;

  generate_food(&game);
  update_pixels(game);
  draw_pixels(main_win, game);
  wtimeout(main_win, 100);
  
  int pause = 0;
  int quit = 0;
  int chr = 0;

  while (!quit) {
    chr = wgetch(main_win);
    
    usleep(1000 * 1000 / 60);

    if (chr == QUIT) {
      quit = 1;
      break;
    } else if (chr == PAUSE) {
      pause = !pause;
    }

    if (pause) continue;

    if (chr == LEFT) {
      game.snake.vel_x = -1;
      game.snake.vel_y = 0;
    } else if (chr == DOWN) {
      game.snake.vel_x = 0;
      game.snake.vel_y = 1;
    } else if (chr == UP) {
      game.snake.vel_x = 0;
      game.snake.vel_y = -1;
    } else if (chr == RIGHT) {
      game.snake.vel_x = 1;
      game.snake.vel_y = 0;
    }
    
    if (move_snake(&game)) {
      break;
    }

    update_pixels(game);
    draw_pixels(main_win, game);
  }

  mvwprintw(main_win, HEIGHT/2, WIDTH/2 - strlen(GAME_OVER_MSG) / 2, GAME_OVER_MSG);
  mvwprintw(main_win, HEIGHT/2 + 1, WIDTH/2 - strlen(GAME_EXIT_MSG) / 2, GAME_EXIT_MSG);
  while (!quit) {
    chr = wgetch(main_win);
    
    if (chr == QUIT) quit = 1;
    
    wrefresh(main_win);
  }

  endwin();
  return 0;
}
