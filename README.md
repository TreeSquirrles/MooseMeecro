# MooseMeecro

The best algorithm you've ever seen to be run on mms.

Proudly handwritten.


# Documentation

The structs and some handy information about them. (try to use them as much as possible)
---

## Main.h

### WallField
```C
typedef struct {
  // so uhh DON'T INITIALIZE WITH 0 WIDTH AND 0 HEIGHT
  // YOU ARE BOZO IF YOU DO
  uint8_t w;
  uint8_t h;
  uint8_t *v_walls;
  uint8_t *h_walls;
} WallField;
```
Inside `Main.h,` `WallField` stores the information that refers to the state of each
wall within the maze. Mainly used to cross reference with `DistanceField`, which gets mutated
a lot and needs a solid reference to reset every so often.


### DistanceField
```C
typedef struct {
  uint8_t w;
  uint8_t h;
  uint16_t *v_dists;
  uint16_t *h_dists;
} DistanceField;
```
Also defined within `Main.h`, `DistanceField` is used to store the distance, or *cost* to travel to each
edge. 

## Main.c 

```C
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
```
Used to store the 8 directions a mouse can face. North will always face the positive Y direction.

```C
typedef struct {
  uint8_t x;
  uint8_t y;
  Headings heading;
} MousePos;
```
A struct that bundles the essental positional information a Mouse can have. 

Can also be used to encode positional information in general.
Crucially, the coordiantes are on a __*per-cell*__ basis, not per edge.


```C
typedef struct {
  // 0 for horizontal
  // 1 for vertical
  uint8_t type;
  uint8_t x;
  uint8_t y;
  uint8_t *wall;
} WallEdge;
```
A struct that bundles the information of an edge within a `WallField`.
0 for horizontal wall, 1 for vertical wall.


```C
typedef struct {
  // 0 for horizontal
  // 1 for vertical
  uint8_t type;
  uint8_t x;
  uint8_t y;
  uint16_t *dist;
} DistEdge;
```
A struct that bundles the information of an edge within a `DistanceField`.
0 for horizontal wall, 1 for vertical wall.
