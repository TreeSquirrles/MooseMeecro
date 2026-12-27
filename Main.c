#include "Main.h"
#include "API.h"

#define DIST_INF 255
#define DIST_UNV 500

// ┌────────────────────────────────────┐
// │               DEBUG                │
// └────────────────────────────────────┘

// Helper method for the mouse API
void logger(char *text) {
  fprintf(stderr, "%s\n", text);
  fflush(stderr);
}

/*
 * Each cell has wall information of wall distance
 * in the format of: bottom, left
 * e.g.
 * bottom = DIST_INF
 * left = DIST_UNV
 * |-------|
 * |  255, |
 * |  500  |
 * |-------|
 *
 * w and h are their respective width and height of the maze
 */
void wall_statuses(uint8_t w, uint8_t h, uint16_t v_walls[h][w + 1],
                   uint16_t h_walls[h + 1][w]) {
  for (int y = 0; y < h; y++) {
    for (int x = 0; x < w; x++) {
      // API_setColor(x, y, 'G');
      char num[10];
      snprintf(num, sizeof(num), "%" PRIu16 ", %" PRIu16, h_walls[y][x],
               v_walls[y][x]);
      API_setText(x, y, num);
    }
  }
}

// ┌────────────────────────────────────┐
// │                BFS                 │
// └────────────────────────────────────┘
//

/* apparently this is better than
 * 71 and 100 since the ratio between
 * 70 and 99 is 0.707 repeating
 * sqrt(2)/2 (the real diag distance) is roughly
 * 0.7071...
 */
#define DIST_DIAG 70
#define DIST_STRAIGHT 99

typedef struct {
  // 0 for horizontal
  // 1 for vertical
  // 2 for free space
  uint8_t type;
  uint8_t x;
  uint8_t y;
} QueueBlock;


void queue_pop() {}

void queue_push() {}
void propogate_from_goal(uint8_t w, uint8_t h, uint16_t v_walls[h][w + 1],
                         uint16_t h_walls[h + 1][w]) {


  QueueBlock queue[h * (w + 1) * 2]; // assuming square field
  uint8_t tail = 7;

  while (tail >= 0) {
  }
}

int main(int argc, char *argv[]) {
  uint8_t w = API_mazeWidth();
  uint8_t h = API_mazeHeight();

  //
  // bottom left wall is at (0,0)
  //  |
  //  |
  //  | <- this one is v_walls
  //   ----
  //   ^ this one is h_walls
  uint16_t v_walls[h][w + 1];

  uint16_t h_walls[h + 1][w];

  for (int x = 0; x <= w; x++) {
    for (int y = 0; y <= h; y++) {
      if (y < h) {
        v_walls[y][x] = DIST_UNV;
      }
      if (x < w) {
        h_walls[y][x] = DIST_UNV;
      }
    }
  }

  for (int i = 0; i < w; i++) {
    h_walls[0][i] = DIST_INF;
    h_walls[h][i] = DIST_INF;

    v_walls[i][0] = DIST_INF;
    v_walls[i][w] = DIST_INF;
  }

  h_walls[h / 2][w / 2 - 1] = 0;
  h_walls[h / 2][w / 2] = 0;

  v_walls[h / 2][w / 2] = 0;
  v_walls[h / 2 - 1][w / 2] = 0;

  wall_statuses(w, h, v_walls, h_walls);
  logger("Running...");

  //        if (!API_wallLeft()) {
  //            API_turnLeft();
  //        }
  //        while (API_wallFront()) {
  //            API_turnRight();
  //        }
  logger("poop");
  API_moveForward();
}
