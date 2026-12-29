#include "Main.h"
#include "API.h"

#define WALL 0
#define OPEN 1
#define UNVISITED 2

#define DIST_INF 65535
#define DIST_UNV 65534
/* apparently this is better than
 * 71 and 100 since the ratio between
 * 70 and 99 is 0.707 repeating
 * sqrt(2)/2 (the real diag distance) is roughly
 * 0.7071...
 */
#define DIST_DIAG 70
#define DIST_STRAIGHT 99

// generated from https://commentboxgenerator.lemonsite.uk/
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
 * bottom = 255
 * left = 500
 * |-------|
 * |  255, |
 * |  500  |
 * |-------|
 *
 * w and h are their respective width and height of the maze
 */

#define UNV_SYM "-2"
#define INF_SYM "-1"
void wall_statuses(uint8_t w, uint8_t h, uint8_t v_walls[h][w + 1],
                   uint8_t h_walls[h + 1][w]) {
  for (int y = 0; y < h; y++) {
    for (int x = 0; x < w; x++) {
      // API_setColor(x, y, 'G');
      char h_label[15];
      if (h_walls[y][x] == UNVISITED) {
        snprintf(h_label, sizeof(h_label), UNV_SYM);
      } else if (h_walls[y][x] == WALL) {
        snprintf(h_label, sizeof(h_label), INF_SYM);
      } else {
        snprintf(h_label, sizeof(h_label), "%" PRIu16, h_walls[y][x]);
      }

      char v_label[15];
      if (v_walls[y][x] == UNVISITED) {
        snprintf(v_label, sizeof(v_label), UNV_SYM);
      } else if (v_walls[y][x] == WALL) {
        snprintf(v_label, sizeof(v_label), INF_SYM);
      } else {
        snprintf(v_label, sizeof(v_label), "%" PRIu16, v_walls[y][x]);
      }
      char num[15];
      snprintf(num, sizeof(num), "%-5s,%s", h_label, v_label);
      API_setText(x, y, num);
    }
  }
}

void wall_distances(uint8_t w, uint8_t h, uint16_t v_dists[h][w + 1],
                    uint16_t h_dists[h + 1][w]) {
  for (int y = 0; y < h; y++) {
    for (int x = 0; x < w; x++) {
      // API_setColor(x, y, 'G');
      char h_label[15];
      uint8_t bad = 0;
      if (h_dists[y][x] == DIST_UNV) {
        bad = 1;
        snprintf(h_label, sizeof(h_label), UNV_SYM);
      } else if (h_dists[y][x] == DIST_INF) {
        snprintf(h_label, sizeof(h_label), INF_SYM);
      } else {
        snprintf(h_label, sizeof(h_label), "%" PRIu16, h_dists[y][x]);
      }

      char v_label[15];
      if (v_dists[y][x] == DIST_UNV) {
        bad = 1;
        snprintf(v_label, sizeof(v_label), UNV_SYM);
      } else if (v_dists[y][x] == DIST_INF) {
        snprintf(v_label, sizeof(v_label), INF_SYM);
      } else {
        snprintf(v_label, sizeof(v_label), "%" PRIu16, v_dists[y][x]);
      }

      if (bad) {
        API_setColor(x, y, 'R');
      }
      char num[15];
      snprintf(num, sizeof(num), "%-5s,%s", h_label, v_label);
      API_setText(x, y, num);
    }
  }
}

// ┌────────────────────────────────────┐
// │              HELPERS               │
// └────────────────────────────────────┘

/*
 * @brief Struct that contains the distances of each wall.
 *
 * params:
 * - w  Width of Field
 * - h  Height of Field
 * - *v_dists  ptr to 2D array of vertical walls
 * - *h_dists   ptr to 2D array of horizontal walls.
 */
typedef struct {
  // so uhh DON'T INITIALIZE DISTANCEFIELDS WITH 0 WIDTH AND 0 HEIGHT
  // YOU ARE BOZO IF YOU DO
  uint8_t w;
  uint8_t h;
  uint16_t *v_dists;
  uint16_t *h_dists;
} DistanceField;

/*
 * @brief Struct that contains the status of each wall.
 *
 * params:
 * - w  Width of Field
 * - h  Height of Field
 * - *v_walls  ptr to 2D array of vertical walls
 * - *h_walls   ptr to 2D array of horizontal walls.
 */
typedef struct {
  // so uhh DON'T INITIALIZE WITH 0 WIDTH AND 0 HEIGHT
  // YOU ARE BOZO IF YOU DO
  uint8_t w;
  uint8_t h;
  uint8_t *v_walls;
  uint8_t *h_walls;
} WallField;

void reset_dist_field(DistanceField *F) {
  uint8_t w = F->w;
  uint8_t h = F->h;

  uint16_t (*v_dists)[h][w + 1] = (uint16_t (*)[h][w + 1]) F->v_dists;
  uint16_t (*h_dists)[h + 1][w] = (uint16_t (*)[h + 1][w]) F->h_dists;

  for (int x = 0; x <= w; x++) {
    for (int y = 0; y <= h; y++) {
      if (y < h) {
        (*v_dists)[y][x] = DIST_UNV;
      }
      if (x < w) {
        (*h_dists)[y][x] = DIST_UNV;
      }
    }
  }

  for (int i = 0; i < w; i++) {
    (*h_dists)[0][i] = DIST_INF;
    (*h_dists)[h][i] = DIST_INF;

    (*v_dists)[i][0] = DIST_INF;
    (*v_dists)[i][w] = DIST_INF;
  }
}

void reset_wall_field(WallField *F) {
  uint8_t w = F->w;
  uint8_t h = F->h;

  uint8_t (*v_walls)[h][w + 1] = (uint8_t (*)[h][w + 1]) F->v_walls;
  uint8_t (*h_walls)[h + 1][w] = (uint8_t (*)[h + 1][w]) F->h_walls;

  for (int x = 0; x <= w; x++) {
    for (int y = 0; y <= h; y++) {
      if (y < h) {
        (*v_walls)[y][x] = UNVISITED;
      }
      if (x < w) {
        (*h_walls)[y][x] = UNVISITED;
      }
    }
  }

  for (int i = 0; i < w; i++) {
    (*h_walls)[0][i] = WALL;
    (*h_walls)[h][i] = WALL;

    (*v_walls)[i][0] = WALL;
    (*v_walls)[i][w] = WALL;
  }

  (*h_walls)[h / 2][w / 2 - 1] = OPEN;
  (*h_walls)[h / 2][w / 2] = OPEN;

  (*v_walls)[h / 2][w / 2] = OPEN;
  (*v_walls)[h / 2 - 1][w / 2] = OPEN;
}

typedef struct{
  uint8_t x;
  uint8_t y;
  uint16_t heading;
}MousePos;

// ┌────────────────────────────────────┐
// │                BFS                 │
// └────────────────────────────────────┘

/**
 * TODO: implement a wrapping buffer instead of sliding elements forward.
 * this way we avoid a queue overflow.
 *
 * TODO: refactor bfs methods to all use Queue struct.
 */

typedef struct {
  // 0 for horizontal
  // 1 for vertical
  // 2 for free space
  uint8_t type;
  uint8_t x;
  uint8_t y;
} QueueBlock;

typedef struct {
  QueueBlock *queue;
  uint16_t size;
} Queue;

/*
 * Removes the first element of queue, and shifts all subsequent elements up
 * by 1.
 *
 * returns 1 if good
 * returns 0 if first element of queue is empty
 */
uint8_t queue_pop(uint16_t size, QueueBlock (*queue)[]) {
  QueueBlock *deref = *queue;

  if (deref[0].type == 2) { // first element of the queue is empty
    // logger("QUEUE_POP: The first element is empty, yo");
    return 0;
  }
  uint8_t ok = 0;
  for (int i = 0; i < size - 1; i++) {
    deref[i] = deref[i + 1];
    if (deref[i + 1].type == 2) {
      ok = 1;
      break;
    }
  }
  if (!ok) {
    deref[size - 1] = (QueueBlock){2, 0, 0};
  }
  return 1;
}

/*
 * Adds *block to the first empty space in *queue.
 * returns 1 if happened.
 * returns 0 if didn't happen
 */
uint8_t queue_push(uint16_t size, QueueBlock (*queue)[], QueueBlock *block) {
  QueueBlock *deref = *queue;
  for (int i = 0; i < size; i++) {
    QueueBlock item = deref[i];

    if (deref[i].type == 2) {
      deref[i] = *block;
      return 1;
    }
  }

  return 0;
}

// Helper. pretty self explanatory
uint8_t in_bounds(uint8_t x, uint8_t y, uint8_t w, uint8_t h) {
  return 0 <= x && x < w && 0 <= y && y < h;
}

/*
 * Does some comparisons to see if the proposed new distance
 * step_dist + curr_dist
 * is a shorter path to the edge than the current one.
 * if true, replace. else do nothing.
 *
 * returns 1 if replaced
 * returns 0 if nothing happened.
 */
uint8_t calc_dist(uint8_t tx, uint8_t ty, uint8_t w, uint8_t h, uint16_t *arr,
                  uint16_t step_dist, uint16_t curr_dist) {
  if (!in_bounds(tx, ty, w, h)) {
    return 0;
  }

  uint16_t dist = step_dist + curr_dist;
  uint16_t (*rra)[h][w] = (uint16_t (*)[h][w])
      arr; // if you follow trace back, you'll notice how unsafe ts is hahaha
           // so uhh DON'T INITIALIZE DISTANCEFIELDS WITH 0 WIDTH AND 0 HEIGHT
  if ((*rra)[ty][tx] == DIST_INF || (*rra)[ty][tx] <= dist) {
    return 0;
  }

  (*rra)[ty][tx] = dist;

  return 1;
}

void bfs(DistanceField *F, Queue q) {
  // I know the size can be smaller, but I have no idea
  // exactly how small. and don't want to do the math rn.
  // assuming square field
  uint16_t size = F->w * (F->h + 1) * 2;
  QueueBlock queue[size];

  for (int i = 0; i < size; i++) {
    queue[i] = (QueueBlock){2, -1, -1};
  }

  for (int i = 0; i < q.size; i++) {
    queue_push(size, &queue, &q.queue[i]);
  }

  int8_t diag_shifts[][4][2] = {
      // or gay shifts?
      {
          {1, 0},
          {0, 0},
          {0, -1},
          {1, -1},
      },
      {
          {0, 0},
          {-1, 0},
          {0, 1},
          {-1, 1},
      },
  };

  int8_t straight_shifts[][2][2] = {
      {
          {0, 1},
          {0, -1},
      },
      {
          {1, 0},
          {-1, 0},
      },
  };

  int8_t dwdh[][2] = {{0, 1}, {1, 0}};

  uint16_t *wall_choser[] = {(uint16_t *)F->h_dists, (uint16_t *)F->v_dists};

  while (queue[0].type != 2) {
    QueueBlock qb = queue[0];
    uint8_t a = queue[0].type;

    for (int i = 0; i < 4; i++) {
      uint8_t dx = qb.x + diag_shifts[a][i][0];
      uint8_t dy = qb.y + diag_shifts[a][i][1];
      uint8_t is_real = calc_dist(
          dx, dy, F->w + dwdh[!a][0], F->h + dwdh[!a][1], wall_choser[!a],
          DIST_DIAG, wall_choser[a][qb.y * (F->w + dwdh[a][0]) + qb.x]);

      if (is_real)
        queue_push(size, &queue, &(QueueBlock){!a, dx, dy});
    }
    for (int i = 0; i < 2; i++) {
      uint8_t dx = qb.x + straight_shifts[a][i][0];
      uint8_t dy = qb.y + straight_shifts[a][i][1];
      uint8_t is_real = calc_dist(
          dx, dy, F->w + dwdh[a][0], F->h + dwdh[a][1], wall_choser[a],
          DIST_STRAIGHT, wall_choser[a][qb.y * (F->w + dwdh[a][0]) + qb.x]);
      if (is_real)
        queue_push(size, &queue, &(QueueBlock){a, dx, dy});
    }

    queue_pop(size, &queue);
  }
}

void propagate_from_goal(DistanceField *F) {

  uint8_t w = F->w;
  uint8_t h = F->h;

  // hmm yes 100% safe do not question
  uint16_t (*h_dis)[h + 1][w] = (uint16_t (*)[h + 1][w]) F->h_dists;
  uint16_t (*v_dis)[h][w + 1] = (uint16_t (*)[h][w + 1]) F->v_dists;

  (*h_dis)[h / 2][w / 2 - 1] = 0;
  (*h_dis)[h / 2][w / 2] = 0;

  (*v_dis)[h / 2][w / 2] = 0;
  (*v_dis)[h / 2 - 1][w / 2] = 0;

  QueueBlock queue[4] = {
      (QueueBlock){0, w / 2, h / 2},
      (QueueBlock){0, w / 2 - 1, h / 2},

      (QueueBlock){1, w / 2, h / 2},
      (QueueBlock){1, w / 2, h / 2 - 1},
  };

  bfs(F, (Queue){queue, 4});
}

void propagate_from_point(uint8_t x, uint8_t y, DistanceField *Dist_F,
                          WallField *Wall_F) {
  uint8_t count = 0;
  QueueBlock queue[4];
  uint8_t w = Wall_F->w;
  uint8_t h = Wall_F->h;
  uint8_t (*h_walls)[h + 1][w] = (uint8_t (*)[h + 1][w]) Wall_F->h_walls;
  uint8_t (*v_walls)[h][w + 1] = (uint8_t (*)[h + 1][w]) Wall_F->v_walls;
  uint16_t (*h_dists)[h + 1][w] = (uint16_t (*)[h + 1][w]) Dist_F->h_dists;
  uint16_t (*v_dists)[h][w + 1] = (uint16_t (*)[h + 1][w]) Dist_F->v_dists;

  for (int i = 0; i < 2; i++) {
    uint8_t h_wall = (*h_walls)[y + i][x];
    uint8_t v_wall = (*v_walls)[y][x + i];

    if (h_wall != WALL) {
      queue[count] = (QueueBlock){0, x, y + i};
      (*h_dists)[y + i][x] = 0;
      count++;
    }
    if (v_wall != WALL) {
      queue[count] = (QueueBlock){1, x + i, y};
      (*v_dists)[y][x + i] = 0;
      count++;
    }
  }

  bfs(Dist_F, (Queue){queue, count});
}

// ┌────────────────────────────────────┐
// │             FLOODFILL              │
// └────────────────────────────────────┘


void FloodFill(){

}

// ┌────────────────────────────────────┐
// │                MAIN                │
// └────────────────────────────────────┘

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
  uint8_t v_walls[h][w + 1];
  uint8_t h_walls[h + 1][w];

  uint16_t v_dists[h][w + 1];
  uint16_t h_dists[h + 1][w];

  DistanceField dist_field =
      (DistanceField){w, h, &v_dists[0][0], &h_dists[0][0]};
  WallField wall_field = (WallField){w, h, &v_walls[0][0], &h_walls[0][0]};

  reset_dist_field(&dist_field);
  reset_wall_field(&wall_field);

  propagate_from_goal(&dist_field);

  //propagate_from_point(0, 0, &dist_field, &wall_field);
  // wall_statuses(w, h, v_walls, h_walls);
  wall_distances(w, h, v_dists, h_dists);
  logger("Running...");

  //        if (!API_wallLeft()) {
  //            API_turnLeft();
  //        }
  //        while (API_wallFront()) {
  //            API_turnRight();
  //        }
  logger("poop");
  API_moveForwardHalf();

  API_turnRight45();
  while (1) {
    API_moveForwardHalf();
  }
}
