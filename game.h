
#include "environment.h"

#ifndef GAME_H
#define GAME_H

struct scene3D;
struct screen3D;
struct object3D;

void startGame(struct scene3D *, struct screen3D *);

void startTimeStep();

void middleTimeStep();

void endTimeStep();

#endif