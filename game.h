
#include "environment.h"
#include <string>

#ifndef GAME_H
#define GAME_H

struct scene3D;
struct screen3D;
struct object3D;

void startGame(struct scene3D *, struct screen3D *);

void startTimeStep();

void middleTimeStep();

void endTimeStep();

extern int screenState;
extern int screenMessageTimer;
extern std::string screenMessage;
extern std::string screenSubtitleMessage;

#endif