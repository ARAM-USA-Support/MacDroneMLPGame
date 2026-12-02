#include "environment.h"

#ifndef ENVIRONMENT_C
#define ENVIRONMENT_C

double _xSize;
double _ySize;
int _meshXLength;
int _meshYLength;
double _deltaX;
double _deltaY;
double _deltaTime;
double _mass;
void initDefaultVars(){
 _xSize = 0;
 _ySize = 0;
 _meshXLength = 0;
 _meshYLength = 0;
 _deltaX = 0;
 _deltaY = 0;
 _deltaTime = 1;
 _mass = 1;
}



void initEnvironment(double xSize, double ySize, int meshXLength, int meshYLength, double deltaTime, double mass){

    initDefaultVars();

    _xSize = xSize;
    _ySize = ySize;
    _meshXLength = meshXLength;
    _meshYLength = meshYLength;
    _deltaTime = deltaTime;

    _deltaX = xSize/meshXLength;
    _deltaY = ySize/meshYLength;

    _mass = mass;

}


void freeEnvironment(){

}



#endif