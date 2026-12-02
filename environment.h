#include <math.h>
#include <stdlib.h>
#include <stdio.h>

#ifndef ENVIRONMENT_H
#define ENVIRONMENT_H


extern double _xSize;
extern double _ySize;
extern int _meshXLength;
extern int _meshYLength;
extern double _deltaX;
extern double _deltaY;
extern double _deltaTime ;
extern double _mass;

extern double * * startingMeshStatePhases;
extern double * * startingMeshStateMagnitudes;



void initEnvironment(double xSize, double ySize, int meshXLength, int meshYLength, double deltaTime, double mass);

void freeEnvironment();

#endif