#include "Main.h"
#include "API.h"

#define WALL 0
#define OPEN 1
#define UNVISITED 2

#define DIST_INF 65535
#define DIST_UNV 65534
#define DIST_UNB 65533
/* apparently this is better than
 * 71 and 100 since the ratio between
 * 70 and 99 is 0.707 repeating
 * sqrt(2)/2 (the real diag distance) is roughly
 * 0.7071...
 */
#define DIST_DIAG 70
#define DIST_STRAIGHT 99

#define MODE_OPTIMIST 0
#define MODE_PESSIMIST 1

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
      uint8_t bad = 0;
      char h_label[15];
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

void draw_boundary_walls(uint8_t w, uint8_t h) {
  for (int i = 0; i < w; i++) {
    API_setWall(i, 0, 's');
    API_setWall(i, h - 1, 'n');
  }
  for (int i = 0; i < h; i++) {
    API_setWall(0, i, 'w');
    API_setWall(w - 1, i, 'e');
  }
}

// ┌────────────────────────────────────┐
// │              HELPERS               │
// └────────────────────────────────────┘

// Resets the dist_field, then sets the walls marked in WF as DIST_INF
void reset_dist_field(DistanceField *F, WallField *WF) {
  uint8_t w = F->w;
  uint8_t h = F->h;

  uint16_t (*v_dists)[h][w + 1] = (uint16_t (*)[h][w + 1]) F->v_dists;
  uint16_t (*h_dists)[h + 1][w] = (uint16_t (*)[h + 1][w]) F->h_dists;
  uint8_t (*v_walls)[h][w + 1] = (uint8_t (*)[h][w + 1]) WF->v_walls;
  uint8_t (*h_walls)[h + 1][w] = (uint8_t (*)[h + 1][w]) WF->h_walls;

  for (int x = 0; x <= w; x++) {
    for (int y = 0; y <= h; y++) {
      if (x < w) {
        uint8_t wall_status = (*h_walls)[y][x];
        switch (wall_status) {
        case WALL:
          (*h_dists)[y][x] = DIST_INF;
          break;
        case OPEN:
          (*h_dists)[y][x] = DIST_UNB;
          break;
        default:
          (*h_dists)[y][x] = DIST_UNV;
          break;
        }
      }
      if (y < h) {
        uint8_t wall_status = (*v_walls)[y][x];
        switch (wall_status) {
        case WALL:
          (*v_dists)[y][x] = DIST_INF;
          break;
        case OPEN:
          (*v_dists)[y][x] = DIST_UNB;
          break;
        default:
          (*v_dists)[y][x] = DIST_UNV;
          break;
        }
      }
    }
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

  for (int i = 0; i <= w; i++) {
    if (i < w) {
      (*h_walls)[0][i] = WALL;
      (*h_walls)[h][i] = WALL;
    }

    (*v_walls)[i][0] = WALL;
    (*v_walls)[i][w] = WALL;
  }

  (*h_walls)[h / 2][w / 2 - 1] = OPEN;
  (*h_walls)[h / 2][w / 2] = OPEN;

  (*v_walls)[h / 2][w / 2] = OPEN;
  (*v_walls)[h / 2 - 1][w / 2] = OPEN;
}

/*
 * Used to store the 8 directions a mouse can face. North will always face the
 * positive Y direction.
 */
typedef enum {
  N = 0,
  NE = 1,
  E = 2,
  SE = 3,
  S = 4,
  SW = 5,
  W = 6,
  NW = 7,
} Headings;

/*
 * A struct that bundles the essental positional information a Mouse can have.
 *
 * Can also be used to encode positional information in general.
 * Crucially, the coordiantes are on aper-cell basis, not per edge.
 */
typedef struct {
  uint8_t x;
  uint8_t y;
  Headings heading;
} MousePos;

/*
 * A struct that bundles the information of an edge within a `WallField`.
 * 0 for horizontal wall, 1 for vertical wall.
 */
typedef struct {
  // 0 for horizontal
  // 1 for vertical
  uint8_t type;
  uint8_t x;
  uint8_t y;
  uint8_t *wall;
} WallEdge;

/*
 * A struct that bundles the information of an edge within a `DistanceField`.
 * 0 for horizontal wall, 1 for vertical wall.
 */
typedef struct {
  // 0 for horizontal
  // 1 for vertical
  uint8_t type;
  uint8_t x;
  uint8_t y;
  uint16_t *dist;
} DistEdge;

DistEdge get_dist_in_dir(MousePos *pos, DistanceField *F, Headings d) {
  d >>= 1;
  uint8_t w = F->w;
  uint8_t h = F->h;
  uint8_t x = pos->x;
  uint8_t y = pos->y;
  uint16_t (*h_dists)[h + 1][w] = (uint16_t (*)[h + 1][w]) F->h_dists;
  uint16_t (*v_dists)[h][w + 1] = (uint16_t (*)[h][w + 1]) F->v_dists;

  // north 0, then +1 +0 on H
  // east 1, then +0 +1 on V
  // south 2, then +0 +0 on H
  // west3, then +0 +0 on V

  return d & 1 ? (DistEdge){1, x + (d == 1), y, &(*v_dists)[y][x + (d == 1)]}
               : (DistEdge){0, x, y + (d == 0), &(*h_dists)[y + (d == 0)][x]};
}

WallEdge get_wall_in_dir(MousePos *pos, WallField *F, Headings d) {
  d >>= 1;
  uint8_t w = F->w;
  uint8_t h = F->h;
  uint8_t x = pos->x;
  uint8_t y = pos->y;
  uint8_t (*h_walls)[h + 1][w] = (uint8_t (*)[h + 1][w]) F->h_walls;
  uint8_t (*v_walls)[h][w + 1] = (uint8_t (*)[h][w + 1]) F->v_walls;

  // north 0, then +1 +0 on H
  // east 1, then +0 +1 on V
  // south 2, then +0 +0 on H
  // west3, then +0 +0 on V

  return d & 1 ? (WallEdge){1, x + (d == 1), y, &(*v_walls)[y][x + (d == 1)]}
               : (WallEdge){0, x, y + (d == 0), &(*h_walls)[y + (d == 0)][x]};
}

uint8_t read_wall_in_dir(MousePos *pos, Headings d) {
  Headings e = (d - pos->heading) & 7;

  switch (e) {
  case N:
    return API_wallFront();
  case E:
    return API_wallRight();
  case S:
    return API_wallBack(); // why are you doing this?
  case W:
    return API_wallLeft();
  default:
    return 255; // something went wrong
  }
}

/*
 * Used during "mapping" phase.
 * mimics the real bot's IR sensor.
 * Will return if there is a wall in front of it in the cell that it is in.
 *
 * returns a bool.
 */
uint8_t read_forward_wall(MousePos *pos) {
  Headings h = pos->heading;
  if (h & 1) {
    return 0;
  }
  return read_wall_in_dir(pos, h);
}

/*
 * Used during "mapping" phase.
 * mimics the real bot's IR sensor.
 * Will return a 2 bit number, first bit is left wall, second bit is right wall.
 */
uint8_t read_side_wall(MousePos *pos) {
  Headings h = pos->heading;
  if (h & 1) {
    return 0b00; // inconclusive reading for now.
  }

  Headings opposites[4][2] = {
      {W, E},
      {N, S},
      {E, W},
      {S, N},
  };

  uint8_t ret = 0;
  for (int i = 0; i < 2; i++) {
    ret |= (read_wall_in_dir(pos, opposites[h >> 1][i]) << i);
  }
  return ret;
}

/*
 * THIS IS VERY FAKE
 * WILL HAVE TO CHANGE WHEN WE GET THE REAL ROBOT
 */
uint8_t move_dir(MousePos *pos, Headings d) {
  Headings dir = (d - pos->heading) & 7;

  switch (dir) {
  case N:
    break;
  case NE:
    API_turnRight45();
    break;
  case E:
    API_turnRight();
    break;
  case SE:
    API_turnRight();
    API_turnRight45();
    break;
  case S:
    API_turnRight();
    API_turnRight();
    break;
  case SW:
    API_turnLeft();
    API_turnLeft45();
    break;
  case W:
    API_turnLeft();
    break;
  case NW:
    API_turnLeft45();
    break;
  }

  API_moveForward();
  return (uint8_t)dir;
}

// ┌────────────────────────────────────┐
// │                BFS                 │
// └────────────────────────────────────┘

/**
 * TODO: implement a wrapping buffer instead of sliding elements forward.
 * this way we avoid a queue overflow.
 *
 * TODO: refactor bfs methods to all use Queue struct.
 *
 * TOOOODO: add weighted BFS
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
                  uint16_t step_dist, uint16_t curr_dist,
                  uint8_t is_pessimist) {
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

  if (is_pessimist && (*rra)[ty][tx] == DIST_UNV) {
    (*rra)[ty][tx] = DIST_INF;
    return 0;
  }

  (*rra)[ty][tx] = dist;

  return 1;
}

void bfs(DistanceField *F, Queue q, uint8_t is_pessimist) {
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
      // horizontal wall shifts, vertical wall shifts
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
      // horizontal wall shifts, vertical wall shifts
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

  while (queue[0].type != 2) { // main bfs
    QueueBlock qb = queue[0];
    uint8_t a = queue[0].type;

    for (int i = 0; i < 4; i++) {
      uint8_t dx = qb.x + diag_shifts[a][i][0];
      uint8_t dy = qb.y + diag_shifts[a][i][1];
      uint8_t is_real = calc_dist(
          dx, dy, F->w + dwdh[!a][0], F->h + dwdh[!a][1], wall_choser[!a],
          DIST_DIAG, wall_choser[a][qb.y * (F->w + dwdh[a][0]) + qb.x],
          is_pessimist);

      if (is_real)
        queue_push(size, &queue, &(QueueBlock){!a, dx, dy});
    }
    for (int i = 0; i < 2; i++) {
      uint8_t dx = qb.x + straight_shifts[a][i][0];
      uint8_t dy = qb.y + straight_shifts[a][i][1];
      uint8_t is_real = calc_dist(
          dx, dy, F->w + dwdh[a][0], F->h + dwdh[a][1], wall_choser[a],
          DIST_STRAIGHT, wall_choser[a][qb.y * (F->w + dwdh[a][0]) + qb.x],
          is_pessimist);
      if (is_real)
        queue_push(size, &queue, &(QueueBlock){a, dx, dy});
    }

    queue_pop(size, &queue);
  }
}

/*
 * Remember to reset DistanceField first
 */
void propagate_from_goal(DistanceField *F, uint8_t is_pessimist) {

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

  bfs(F, (Queue){queue, 4}, is_pessimist);
}

/*
 * Remember to reset DistanceField first
 */
void propagate_from_point(uint8_t x, uint8_t y, DistanceField *Dist_F,
                          WallField *Wall_F, uint8_t is_pessimist) {
  uint8_t count = 0;
  QueueBlock queue[4];
  uint8_t w = Wall_F->w;
  uint8_t h = Wall_F->h;
  uint8_t (*h_walls)[h + 1][w] = (uint8_t (*)[h + 1][w]) Wall_F->h_walls;
  uint8_t (*v_walls)[h][w + 1] = (uint8_t (*)[h][w + 1]) Wall_F->v_walls;
  uint16_t (*h_dists)[h + 1][w] = (uint16_t (*)[h + 1][w]) Dist_F->h_dists;
  uint16_t (*v_dists)[h][w + 1] = (uint16_t (*)[h][w + 1]) Dist_F->v_dists;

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

  bfs(Dist_F, (Queue){queue, count}, is_pessimist);
}

// ╔════════════════════════════════════╗
// ║              Running               ║
// ╚════════════════════════════════════╝

/*
 * Runs bfs in pessimist and optimist mode and compares the distances at pos.
 * most likely pos will be at 0,0,N, but I can think of maybe one more use.
 *
 * returns the first point in the optimist's route where the wall is UNVISITED
 *
 * DistEdge.type = 2 if optimist mode and pessimist mode match in distance.
 */
DistEdge dist_diff_exists(MousePos *pos, WallField *WF, DistanceField *DF) {
  // run pessimist mode, note value at end.
  reset_dist_field(DF, WF);
  propagate_from_point(pos->x, pos->y, DF, WF, MODE_PESSIMIST);

  uint8_t w = WF->w;
  uint8_t h = WF->h;

  uint16_t (*h_dists)[h + 1][w] = (uint16_t (*)[h + 1][w]) DF->h_dists;
  uint16_t (*v_dists)[h][w + 1] = (uint16_t (*)[h][w + 1]) DF->v_dists;

  uint16_t pessimist_score = (*v_dists)[h / 2][w / 2];

  reset_dist_field(DF, WF);
  propagate_from_point(pos->x, pos->y, DF, WF, MODE_OPTIMIST);

  uint16_t optimist_score = (*v_dists)[h / 2][w / 2];

  if (pessimist_score <= optimist_score) { // ok how does pessimist < optimist
                                           // but gotta cover all cases amiright
    return (DistEdge){2, 0, 0};
  }

  // walk the optimist's path (what a wonderful lesson)

  DistEdge first = (DistEdge){2, 0, 0};

  while (0) {
  }
  return first;
}

void run_map_mode(MousePos *start_pos, WallField *WF, DistanceField *DF) {
  // Flood Maze. Go the shortest route.
  // rinse and repeat until at goal x, y.
  MousePos pos = (MousePos){start_pos->x, start_pos->y, start_pos->heading};
  uint8_t goal_x = WF->w / 2;
  uint8_t goal_y = WF->h / 2;
  uint8_t (*h_walls)[WF->w] = (uint8_t (*)[WF->w])WF->h_walls;
  uint8_t (*v_walls)[WF->w + 1] = (uint8_t (*)[WF->w + 1]) WF->v_walls;
  uint16_t (*h_dists)[WF->h + 1][WF->w] =
      (uint16_t (*)[WF->h + 1][WF->w]) DF->h_dists;
  uint16_t (*v_dists)[WF->h][WF->w + 1] =
      (uint16_t (*)[WF->h][WF->w + 1]) DF->v_dists;

  char API_dirMap[4] = {'n', 'e', 's', 'w'}; // REMOVE IF FOR REAL
  uint8_t ok = 0;

  while (1) {
    // 1. Map surrounding walls
    // if wall in front and hasn't been marked yet.
    WallEdge edge = get_wall_in_dir(&pos, WF, pos.heading);
    if (*edge.wall == UNVISITED) {
      if (read_forward_wall(&pos)) {
        // mark that wall.
        *edge.wall = WALL;
        logger("forward wall detected!");
        API_setWall(pos.x, pos.y, API_dirMap[pos.heading / 2]); // API
      } else {
        *edge.wall = OPEN;
      }
    }

    uint8_t lateral_walls = read_side_wall(&pos);
    WallEdge right_wall = get_wall_in_dir(&pos, WF, (pos.heading + 2) & 7);
    WallEdge left_wall = get_wall_in_dir(&pos, WF, (pos.heading + 6) & 7);

    if (*right_wall.wall == UNVISITED) {
      if (lateral_walls >> 1) {
        *right_wall.wall = WALL;
        logger("right wall detected!");
        API_setWall(pos.x, pos.y, API_dirMap[((pos.heading + 2) & 7) / 2]);
      } else {
        *right_wall.wall = OPEN;
      }
    }
    if (*left_wall.wall == UNVISITED) {
      if (lateral_walls & 1) {
        *left_wall.wall = WALL;
        logger("left wall detected!");
        API_setWall(pos.x, pos.y, API_dirMap[((pos.heading + 6) & 7) / 2]);
      } else {
        *left_wall.wall = OPEN;
      }
    }

    // 2. Flood Maze
    reset_dist_field(DF, WF);

    if (ok == 0) {
      propagate_from_goal(DF, MODE_OPTIMIST);
    } else {
      propagate_from_point(0, 0, DF, WF, MODE_OPTIMIST);
    }
    wall_distances(DF->w, DF->h, (uint16_t (*)[WF->w + 1]) v_dists,
                   (uint16_t (*)[WF->w])h_dists); // debug

    // 3. Find the direction that minimizes distance cost

    Headings lowest_dir = N;
    uint16_t dist = DIST_INF;
    for (uint8_t i = 0; i < 4; i++) {
      uint16_t measured = *get_dist_in_dir(&pos, DF, (i * 2) & 7).dist;
      if (dist > measured && measured != DIST_INF) {
        dist = measured;
        lowest_dir = (i << 1) & 7;
      }
    }

    // 4. Go to there.
    uint8_t moves[][2] = {
        {0, 1},
        {1, 0},
        {0, -1},
        {-1, 0},
    };

    move_dir(&pos, lowest_dir); // API

    pos.x += moves[lowest_dir >> 1][0];
    pos.y += moves[lowest_dir >> 1][1];
    pos.heading = lowest_dir;

    if ((*v_dists)[pos.y][pos.x] == 0 && !ok) {
      ok = 1;
    }
    if (pos.x == 0 && pos.y == 0 && ok) {
      break;
    }
  }
}

void run_speedrun_mode(MousePos *pos, WallField *WF, DistanceField *DF) {}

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

  reset_wall_field(&wall_field);
  reset_dist_field(&dist_field, &wall_field);

  propagate_from_goal(&dist_field, MODE_OPTIMIST);

  MousePos start = (MousePos){0, 0, N};

  draw_boundary_walls(w, h);

  // propagate_from_point(0, 0, &dist_field, &wall_field);
  //  wall_statuses(w, h, v_walls, h_walls);
  logger("Running...");
  run_map_mode(&start, &wall_field, &dist_field);
}
