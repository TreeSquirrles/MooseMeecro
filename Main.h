#ifndef MAIN_H
#define MAIN_H

#include <inttypes.h>
#include <stdint.h>
#include <stdio.h>
#include <string.h>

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

#endif
