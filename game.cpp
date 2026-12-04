#include "game.h"
#include "screen3D.h"
#include "object3D.h"
#include <cstdlib>
#include <cmath>
#include <stdio.h>
#include <iostream>
#include "trackSymbolic.h"
#include "trackSymbolic_doubleVector.h"
#include <pthread.h>
#include <stdio.h>
#include <iostream>
#include <sstream>
#include <string>
#include <iomanip>

pthread_t networkThread;

#ifndef GAME_C
#define GAME_C

#define RANDOMSYM (1-2*(((double)rand())/RAND_MAX))


#define RANDOM (((double)rand())/RAND_MAX)


int screenState = 1;
int screenMessageTimer = 0;
std::string screenMessage = "Screen Message";
std::string screenSubtitleMessage = "Screen Message";
int defaultMessageTime = 120;

void newMessage(std::string newMessage, std::string newSubtitle, int time = defaultMessageTime){
    screenMessageTimer = defaultMessageTime;
    screenMessage = std::string(newMessage);
    screenSubtitleMessage = std::string(newSubtitle);
}




struct scene3D * currentScene;
struct screen3D * myWindow;

struct object3D * sunObject;
struct object3D *  ballObjects [10001];
struct object3D * * cells;

double sunTheta = 0;
double sunPhi = 0;

double sunRadius = 1200;
double sunX = 0;
double sunY = 0;
double sunZ = sunRadius;
double worldTime = 0;


int zeroProbColorCode [3] = {55,200,15};
int hundredProbColorCode [3] = {25,170,55};

double * * * probabilities;
int maxTimeSteps = 0;
double curTimeStep = 0;
long int intTimeStep;
double animationDeltaTimeStep = 0.05;

uint32_t getColorForProbability(double prob){

    //std::cout <<"probability "<<prob<<"\n";

    int rDis = hundredProbColorCode[0] - zeroProbColorCode[0];
    int gDis = hundredProbColorCode[1] - zeroProbColorCode[1];
    int bDis = hundredProbColorCode[2] - zeroProbColorCode[2];

    if(prob >1 ) prob = 1;


    //std::cout <<"red distance "<<rDis<<" green distance "<<gDis<<" blue distance "<<bDis<<"\n";

    //int rAdj = (int)(((double)rDis)*prob);
    double rAdj = (((double)rDis)*prob);
    int gAdj = (int)(((double)gDis)*prob);
    int bAdj = (int)(((double)bDis)*prob);

    //std::cout <<"red adjust "<<rAdj<<" green adjust "<<gAdj<<" blue adjust "<<bAdj<<"\n";

    int r = zeroProbColorCode[0] + rAdj;
    int g = zeroProbColorCode[1] + gAdj;
    int b = zeroProbColorCode[2] + bAdj;

    //std::cout <<" red "<<r<<" green "<<g<<" blue "<<b<<"\n";
    
    uint32_t probColor = getColorCode(255,r,g,b);
    return probColor;
}


double cellSize = 10;

#define COLOR_EXTRACT(col, colNum) ((int)((uint8_t)(col>>(8*(colNum)))))

uint32_t getColorForPercentage(double perc, uint32_t colA, uint32_t colB){

    //std::cout <<"probability "<<prob<<"\n";

    int rInd = 0;
    int gInd = 1;
    int bInd = 2;

    

    int rDis = COLOR_EXTRACT(colB,rInd) -  COLOR_EXTRACT(colA,rInd);
    int gDis = COLOR_EXTRACT(colB,gInd) -  COLOR_EXTRACT(colA,gInd);
    int bDis = COLOR_EXTRACT(colB,bInd) -  COLOR_EXTRACT(colA,bInd);
    if(perc >1 ) perc = 1;
    //std::cout <<"red distance "<<rDis<<" green distance "<<gDis<<" blue distance "<<bDis<<"\n";

    //int rAdj = (int)(((double)rDis)*prob);
    double rAdj = (((double)rDis)*perc);
    int gAdj = (int)(((double)gDis)*perc);
    int bAdj = (int)(((double)bDis)*perc);
    //std::cout <<"red adjust "<<rAdj<<" green adjust "<<gAdj<<" blue adjust "<<bAdj<<"\n";


    std::cout <<" red at 0 "<<COLOR_EXTRACT(colA,1)<<" adjust "<<rAdj<<"\n";
    std::cout <<" green at 0 "<<COLOR_EXTRACT(colA,2)<<" adjust "<<gAdj<<"\n";
    std::cout <<" blue at 0 "<<COLOR_EXTRACT(colA,3)<<" adjust "<<bAdj<<"\n";

    int r = COLOR_EXTRACT(colA,rInd) + rAdj;
    int g = COLOR_EXTRACT(colA,gInd) + gAdj;
    int b = COLOR_EXTRACT(colA,bInd) + bAdj;
    //std::cout <<" red "<<r<<" green "<<g<<" blue "<<b<<"\n";


    //r = COLOR_EXTRACT(colA,rInd);
    //g = COLOR_EXTRACT(colA,gInd);
    //b = COLOR_EXTRACT(colA,bInd);
    
    uint32_t probColor = getColorCode(255,r,g,b);
    return probColor;
}

struct object3D droneParts [5];

double sizeScalar = 1.5;
double droneCenterWidth = 10*sizeScalar;
double droneCenterLength = 20*sizeScalar;
double droneCenterHeight = 10*sizeScalar;

double dronePropWidth = 20*sizeScalar;
double dronePropLength = 20*sizeScalar;
double dronePropHeight = 5*sizeScalar;
double propSeperation = 2*sizeScalar;


int groundY = 100;

#define DRONE_DEATH_TIMER (defaultMessageTime)
#define DRONE_CIRCLING_CONST (0.1)

int droneWait = 0;
int droneIsDead = 0;
double droneX = -100;
double droneY = 0;
double droneFacingAngle = 10;
double droneXVelocity = 0;
double droneYVelocity = 0;
double droneHeightVelocity = 0;
double droneHoverHeight = 100;
double curDroneHoverHeight = droneHoverHeight;
double heightDependentVelocityEffector = 0.01;
double droneHeightAccel = 4;
double droneHeightAccelDirScalar = 0;

double droneTargetX = 100;
double droneTargetY = -10;

double maxAccel = 4;
double minAccel = 0;
double accelRate = 0;
double accelDelta = 0.1;


double airResistanceK = 0.1;
double springActionRadius = 30;

double droneForceX = 0;
double droneForceY = 0;

double droneDownVel = 0;
double droneDownAccel = 105;

double droneTargetHitRange = 20;
double droneTargetHitRangeSq = droneTargetHitRange*droneTargetHitRange;

int hasImpacted = 0;
int droneWasHit = 0;

double droneTargetAngle = 0;
double droneTargetAngleDelta = 0.05;
double droneTargetPosDelta = 0.5;

doubleVector * networkInputs = 0;
int posCurUsedIndex = 0;
int posCurReplaceIndex = 0;
int maxStoredPositions = NUM_POINT_INPUTS*2;
doubleVector * lastPositions =0;

//assumes double vector is correct size
void addPosition(double xIn, double yIn){
    if(lastPositions==0) lastPositions = newDoubleVector();
    while(lastPositions->occupied < maxStoredPositions*2)addElementDBL(lastPositions,0);
    int iA = 2*posCurReplaceIndex;
    lastPositions->values[iA] = xIn;
    lastPositions->values[iA+1] = yIn;

    if(posCurUsedIndex < maxStoredPositions) posCurUsedIndex++;
    posCurReplaceIndex ++;
    if(posCurReplaceIndex >= maxStoredPositions) posCurReplaceIndex = 0;
}

int gamePaused = 1;
int gameOver = 1;
int gameHasStarted = 0;

void togglePauseGame(){
    if(gameOver){
        gamePaused = 1;
        return;
    }
    if(!gamePaused) gamePaused = 1;
    else gamePaused = 0;
}

void endGame(){
    gameOver = 1;
    togglePauseGame();
    screenState = 2;
    intTimeStep = 0;
}



void adjustAccelRate(int button){
    double vectorX = 0;
    double vectorY = 0;
    double vecAngle = 0;
    if(button == 0){
        vectorY += 1;
        vectorY *= accelDelta;
        vecAngle = PI/2;
    }else if(button == 1){
        vectorY -= 1;
        vectorY *= accelDelta;
        vecAngle = 3*PI/2;
    }else if(button == 2){
        vectorX += 1;
        vectorX *= accelDelta;
        vecAngle = 0;
    }else if(button == 3){
        vectorX -= 1;
        vectorX *= accelDelta;
        vecAngle = PI;
    }
    else if(button == 4){
        droneHeightAccelDirScalar   += 0.5;
        if(droneHeightAccelDirScalar>1)droneHeightAccelDirScalar = 1;
        return;
    } if(button == 5){
        droneHeightAccelDirScalar   -= 0.5;
        if(droneHeightAccelDirScalar<-1)droneHeightAccelDirScalar = -1;
        return;
    }
    double curX = droneTargetX - droneX;
    double curY = droneTargetY - droneY;
    if((curX<0.01)&&(curX>-0.01)) curX = 0.01;
    double alignment = curX*vectorX+curY*vectorY;
    int mult = 1;
    if(alignment < 0) mult = -1;
    alignment *= alignment;
    alignment /= (curX*curX+curY*curY)*(accelDelta*accelDelta);
    alignment = mult*sqrt(alignment);
    accelRate += alignment*droneTargetPosDelta;
    double perpendicular = sqrt(1-alignment*alignment);
    while(droneTargetAngle > 2*PI) droneTargetAngle -= 2*PI;
    double dif = vecAngle - droneTargetAngle;
    if(dif <= -PI) dif = - dif;
    if(dif >= PI) dif = 2*PI - dif;
    if(dif < 0) perpendicular *= -1;
    droneTargetAngle += perpendicular*droneTargetAngleDelta;
    
    if(accelRate <= 0){
        accelRate = 0;
        droneTargetAngle += PI;
    }
    if(accelRate > maxAccel)accelRate = maxAccel;
}
int pressedButtons [6];
void changeButtonStates(int stateIndex, int stateAdj){
    for(int i = 0; i < 6; i++){
        pressedButtons[stateIndex] = 0;
    }
    pressedButtons[stateIndex] = stateAdj;
}

void restartGame();

void spaceBarPressed(){
    if(!gameHasStarted){
        gameHasStarted = 1;
        gameOver = 0;
        gamePaused = 0;
        screenState = 0;
        return;
    }
    if(gameOver){
        gameHasStarted = 1;
        gameOver = 0;
        gamePaused = 0;
        screenState = 0;
        restartGame();
        return;
    }
    if((gameHasStarted)&&(!gameOver)){
        togglePauseGame();
        if(gamePaused){
            screenState = 3;
        }else{
            screenState = 0;
        }
    }
}


void stepButtons(){
    if(pressedButtons[0]){
        adjustAccelRate(0);
    }else if(pressedButtons[1]){
        adjustAccelRate(1);
    }else if(pressedButtons[2]){
        adjustAccelRate(3);
    }else if(pressedButtons[3]){
        adjustAccelRate(2);
    }
    else if(pressedButtons[4]){
        adjustAccelRate(4);
    }
    else if(pressedButtons[5]){
        adjustAccelRate(5);
    }
}


#define DRONE_TARGET_RADIUS (75)

int droneHasHitTarget();
void doDroneImpactEvent( double xLoc, double yLoc);
void newTarget();

#define DRONE_START_X (0)
#define DRONE_START_Y (0)

#define MAX_TANKS (5)

typedef struct tank{

    object3D center;
    object3D centerB;
    object3D centerC;
    object3D centerD;
    object3D centerE;
    object3D centerF;
    object3D trackL;
    object3D trackL1;
    object3D trackL2;
    object3D trackL3;
    object3D trackR;
    object3D trackR1;
    object3D trackR2;
    object3D trackR3;
    object3D turret;
    object3D gun;

    double x;
    double y;
    double facingAngle;
    double turretFacingAnglePhi;
    double turretFacingAngleYaw;
    int isActive;

    double targetFacingAngle;
    double targetX;
    double targetY;
    double targetTurretAngle;

    double currentTurretBackX;
    double currentTurretBackZ;

}tank;

typedef struct positionReturn{
    double x;
    double y;
} positionReturn;


positionReturn getValidMoveToLocation();


#define DEFAULT_FIRE_TIMING 500
//Functions for drones which rely on tank struct
//for determining if this hit was sucessful
tank * droneTarget = 0;
void newFire(double x, double y, int time = DEFAULT_FIRE_TIMING);
void hideTank(tank * thisTank);
 
void calcForceMag(){
    double xDis = droneTargetX - droneX;
    double yDis = droneTargetY - droneY;
    double dis = sqrt(xDis*xDis + yDis*yDis);
    if(dis < 0.01) dis = 0.01;

    double disCos = xDis/dis;
    double disSin = yDis/dis;

    double velMagnitude = sqrt(droneXVelocity*droneXVelocity + droneYVelocity*droneYVelocity);
    if(velMagnitude < 0.01) velMagnitude = 0.01;
    double velCos = droneXVelocity/velMagnitude;
    double velSin = droneYVelocity/velMagnitude;

    droneForceX = 0;
    droneForceY = 0;

    //if outside of spring action distance
    double airResistanceForce = velMagnitude*airResistanceK;
    if(dis < springActionRadius){
        airResistanceForce *=10;
    }

    droneForceX -= velCos * airResistanceForce;
    droneForceY -= velSin * airResistanceForce;

    droneForceX += disCos*maxAccel*accelRate;
    droneForceY += disSin*maxAccel*accelRate;

    double velFacingAngle = atan2(droneXVelocity,droneYVelocity)*180/PI;
    droneFacingAngle = (9*droneFacingAngle + velFacingAngle)/10;
}

void calcVelocityMag(double timeStepSize){
    droneXVelocity += droneForceX*timeStepSize;
    droneYVelocity += droneForceY*timeStepSize;
    calcForceMag();
}


#define STEP_BETWEEN_LOG (10)
void logDroneLocation();


void updateDroneLocation(){
    struct object3D * centerCell = &(droneParts[0]);
    moveObjectToNewPositon(centerCell,droneX,groundY+curDroneHoverHeight,droneY);
    rotateObjectToNewPhi(centerCell,-droneFacingAngle);

    double radialDis = (dronePropWidth+propSeperation);
    double a = radialDis*cos((droneFacingAngle+45)*PI/180);
    double b = radialDis*sin((droneFacingAngle+45)*PI/180);
    for(int i = 1; i < 5; i++){
        struct object3D * propCell = &(droneParts[i]);
        int mulA = -1;
        if(i%2==0){
            mulA=1;
            double t = a;
            a = b;
            b = t;
        }
        int mulB = -1;
        if((i-1)/2==0) mulB = 1;
        moveObjectToNewPositon(propCell,droneX+mulA*a,groundY+curDroneHoverHeight+droneCenterHeight,droneY+mulB*b);
        rotateObjectToNewPhi(propCell,-droneFacingAngle);
    }
}

#define INVISIBLE_WALL_RADIUS  (1.5*_meshXLength*cellSize)
#define INVISIBLE_WALL_LOSS (0.85)


#define MAX_LAUNCHERS (5)

typedef struct missleLauncher{

    object3D center;
    object3D centerB;
    object3D centerC;
    object3D centerD;
    object3D centerE;
    object3D centerF;
    object3D trackL;
    object3D trackL1;
    object3D trackL2;
    object3D trackL3;
    object3D trackR;
    object3D trackR1;
    object3D trackR2;
    object3D trackR3;
    object3D turret;
    object3D pivot;

    double x;
    double y;
    double facingAngle;
    double turretFacingAnglePhi;
    double turretFacingAngleYaw;
    int isActive;


    double targetFacingAngle;
    double targetX;
    double targetY;
    double targetTurretAngle;
    double targetTurretAngleYaw;

    int missleTimer;

}missleLauncher;

missleLauncher allLaunchers [MAX_LAUNCHERS];
int newMissleLauncher(double x, double y);




void updateDroneStep(double timeStepSize){
    double rad = INVISIBLE_WALL_RADIUS;
    if(droneX*droneX+droneY*droneY>rad*rad){
        double dis = sqrt(droneX*droneX+droneY*droneY);
        double a = -2*droneX/dis;
        double b = -2*droneY/dis;
        double del = dis - rad;
        droneX += a*del;
        droneY += b*del;

        double velDis = sqrt(droneXVelocity*droneXVelocity+droneYVelocity*droneYVelocity);

        double dot = (droneX*droneXVelocity+droneY*droneYVelocity)/(velDis*dis);

        droneXVelocity -= dot*droneX;
        droneYVelocity -= dot*droneY;

        droneXVelocity*=1-INVISIBLE_WALL_LOSS;
        droneYVelocity*=1-INVISIBLE_WALL_LOSS;

    }
    droneX += droneXVelocity*timeStepSize;
    droneY += droneYVelocity*timeStepSize;
    updateDroneLocation();

    if(droneIsDead){
        droneXVelocity *= 0.75;
        droneYVelocity *= 0.75;
        double a = droneXVelocity;
        double b = droneXVelocity;
        double s = sin(DRONE_CIRCLING_CONST);
        double c = cos(DRONE_CIRCLING_CONST);
        droneXVelocity = a*c+s*b;
        droneYVelocity = b*c-a*s;
    }else{
        /*
            double heightDependentVelocityEffector = 0.5;
            double droneHeightAccel = 4;
            double droneHeightAccelDirScalar = 0;*/
        double disAboveNorm = curDroneHoverHeight - droneHoverHeight;
        if(disAboveNorm >= 0){
            droneHeightVelocity += droneHeightAccelDirScalar*droneHeightAccel*timeStepSize;
            if(droneHeightVelocity > 0){
                droneHeightVelocity *= (1-(heightDependentVelocityEffector*disAboveNorm));
                if(droneHeightVelocity<0.5){
                    droneHeightAccelDirScalar = 0;
                }
            }
            curDroneHoverHeight += droneHeightVelocity;
        }else{
            curDroneHoverHeight = droneHoverHeight;
            droneHeightVelocity = 0;
            droneHeightAccelDirScalar = 0;
        }
    }

    
    if(((droneHasHitTarget())||droneWasHit)&&(!droneIsDead)){
        droneIsDead = 1;
        droneWait = DRONE_DEATH_TIMER;
        hasImpacted = 0;
    }else calcVelocityMag(timeStepSize);

    int killedTank = 0;

    if(droneIsDead){
        if(!hasImpacted){
            curDroneHoverHeight -= droneDownVel*timeStepSize;
            droneDownVel += droneDownAccel*timeStepSize;
        }
        if((!hasImpacted)&&(curDroneHoverHeight < 0)){
            if((droneTarget!=0)&&(!droneWasHit)){//do impact for drone hitting it's target
                droneTarget->isActive = 0;
                doDroneImpactEvent(droneTarget->x,droneTarget->y);
                newFire(droneTarget->x,droneTarget->y);
                hideTank(droneTarget);
                addPoints();
                killedTank = 1;
                newTarget();
                std::ostringstream oss;
                oss <<std::setprecision(3)<< "TANK DESTROYED      +1 life";
                std::string newString = oss.str();
                std::ostringstream ossSub;
                ossSub <<std::setprecision(3)<< "Lives Remaining : "<<lives<< "       Points : "<<points;
                std::string newSubtitleString = ossSub.str();
                newMessage(newString,newSubtitleString);
            }else{
                doDroneImpactEvent(droneX,droneY);
                newFire(droneX,droneY);
                logDroneDeath();
                if(lives < 0){
                    lives = 0;
                    endGame();
                }else{
                    std::ostringstream oss;
                    oss <<std::setprecision(3)<< "DRONE DOWNED      -1 life";
                    std::string newString = oss.str();
                    std::ostringstream ossSub;
                    ossSub <<std::setprecision(3)<< "Lives Remaining : "<<lives;
                    std::string newSubtitleString = ossSub.str();
                    newMessage(newString,newSubtitleString);
                }
            }
            hasImpacted = 1;

            droneX = 0;
            droneY = 0;
            droneDownVel = 0;
            curDroneHoverHeight = -droneCenterHeight-groundY;
        }
    }

    if(curDroneHoverHeight <= -groundY){
        if(droneWait < 0){
            droneIsDead = 0;
            droneX = DRONE_START_X;
            droneY = DRONE_START_Y;
            curDroneHoverHeight = droneHoverHeight;
            droneDownVel = 0;
            hasImpacted = 0;
            droneWasHit = 0;
            droneWait = DRONE_DEATH_TIMER;
        }else{
            droneWait --;
        }
    } 
    
    if(killedTank){
        
        if(tanksKilled==4){
            
            int lIndex = newMissleLauncher(-60,-500);
            missleLauncher * launcher = &(allLaunchers[lIndex]);
            positionReturn posRet = getValidMoveToLocation();
            double newX = posRet.x;
            double newY = posRet.y;
            launcher->targetX = newX;
            launcher->targetY = newY;
        }

        if(tanksKilled==12){
            int lIndex = newMissleLauncher(-90,-500);
            missleLauncher * launcher = &(allLaunchers[lIndex]);
            positionReturn posRet = getValidMoveToLocation();
            double newX = posRet.x;
            double newY = posRet.y;
            launcher->targetX = newX;
            launcher->targetY = newY;
        }

        if(tanksKilled==20){
            int lIndex = newMissleLauncher(90,-500);
            missleLauncher * launcher = &(allLaunchers[lIndex]);
            positionReturn posRet = getValidMoveToLocation();
            double newX = posRet.x;
            double newY = posRet.y;
            launcher->targetX = newX;
            launcher->targetY = newY;
        }
    }

    

    double k = accelRate/maxAccel;
    if(k<=0.1) k = 0.1;
    if(isnan(k)) k = 0.1;

    droneTargetX = droneX+cos(droneTargetAngle)*DRONE_TARGET_RADIUS*k;
    droneTargetY = droneY+sin(droneTargetAngle)*DRONE_TARGET_RADIUS*k;
    if(droneTargetAngle >= 2*PI) droneTargetAngle -= 2*PI;
    if(droneTargetAngle < 0) droneTargetAngle += 2*PI;

    if(intTimeStep%STEP_BETWEEN_LOG==0){
        logDroneLocation();
        addPosition(droneX,droneY);
    }
    
}


void constructDrone(){
    uint32_t colorB = getColorCode(255,170,170,170);
    uint32_t colorA = getColorCode(255,180,180,180);
    struct object3D * centerCell = &(droneParts[0]);
    constructCubeObject(
        centerCell,
        droneCenterWidth,droneCenterHeight,droneCenterLength,
        0,0,0,
        colorA
    );
    addObject(centerCell,currentScene);
    for(int i = 1; i < 5; i++){
        struct object3D * propCell = &(droneParts[i]);
        int mulA = -1;
        if(i%2==0)mulA=1;
        int mulB = -1;
        if((i-1)/2==0) mulB = 1;
        constructCubeObject(
            propCell,
            dronePropWidth,dronePropHeight,dronePropLength,
            0,0,0,
            colorB
        );
        addObject(propCell,currentScene);
    }
    updateDroneLocation();
}

void setDroneLocation(int x, int y){
    droneX = x;
    droneY = y;

    updateDroneLocation();
}


#define MAX_SMOKE_BILLOWS (4)
#define MAX_CUBES_PER_SMOKE (40)

object3D smokeCubes [MAX_SMOKE_BILLOWS*MAX_CUBES_PER_SMOKE];

int isActiveSmokeCloud [MAX_SMOKE_BILLOWS];
double smokeX [MAX_SMOKE_BILLOWS];
double smokeY [MAX_SMOKE_BILLOWS];
int smokeCloudSteps = 10000;

double smokeCloudStartingSep = 20;
double smokeSizeK = 1.5;
double smokeRisingK = 0.05;
double maxSmokeHeight = 400;

double windAngle0 = 60;
double windAngle = 60;
double windSpeed = 1;

int newSmokeBillow(double x, double y, int time = smokeCloudSteps){
    int inActiveIndex  = 0;
    for(int i = 1; i < MAX_SMOKE_BILLOWS; i++){
        if(isActiveSmokeCloud[i]<=0){
            inActiveIndex = i;
            break;
        }
    }
    isActiveSmokeCloud[inActiveIndex] = time;
    smokeX[inActiveIndex] = x;
    smokeY[inActiveIndex] = y;
    for(int i = 0; i < MAX_CUBES_PER_SMOKE; i++){
        int curBoxIndex = i + MAX_CUBES_PER_SMOKE*inActiveIndex;
        //translate to given x, y
        moveObjectToNewPositon(&(smokeCubes[curBoxIndex]),x,groundY - smokeCloudStartingSep*(i+1),y);
    }
    return inActiveIndex;
}

void initSmokeBillows(){
    for(int i = 0; i < MAX_SMOKE_BILLOWS*MAX_CUBES_PER_SMOKE; i++){

        //generate color
        double randVal = RANDOMSYM*0.35+0.65;
        int colVal = 255*randVal;
        uint32_t colorA = getColorCode(255,colVal,colVal,colVal);

        //make box
        struct object3D * centerCell = &(smokeCubes[i]);
        constructCubeObject(
            centerCell,
            0,0,0,
            0,0,0,
            colorA
        );
        addObject(centerCell,currentScene);

        //translate to negative y to hide smoke
        moveObjectToNewPositon(&(smokeCubes[i]),0,groundY - smokeCloudStartingSep*(i+10),0);

        //apply random rotation in phi
        double angle = RANDOM*360;
        rotateObjectToNewPhi(&(smokeCubes[i]),angle);

        angle = RANDOM*360;
        rotateObjectToNewPsi(&(smokeCubes[i]),angle);

        angle = RANDOM*360;
        rotateObjectToNewTheta(&(smokeCubes[i]),angle);
    }
}

double smokeBillowSpeed(double height){
    double out = 1;
    if(height > 0) out = smokeRisingK*sqrt(height);
    out += RANDOMSYM*0.1*smokeCloudStartingSep;
    if(out < 1) return 1;
    if(out > 15) return 15;
    return out;
}

double smokeBillowSize(double height){
    double out = 0;
    //if(height > 0) out = smokeSizeK*sqrt(height);
    if(height > 0) out = smokeSizeK*pow(height,0.55);
    else return 0;
    out += RANDOMSYM*0.05*smokeSizeK*smokeCloudStartingSep;
    if(out < 3) return 3;
    return out;
}

double windVelX(){
    return cos((windAngle*PI/180))*windSpeed;
}
double windVelY(){
    return sin((windAngle*PI/180))*windSpeed;
}

void stepSmokeBillow(int smokeBillowIndex){

    int hasActive = 0;
    int stopNow = 0;
    
    for(int i = 0; i < MAX_CUBES_PER_SMOKE; i++){
        int curBoxIndex = i + MAX_CUBES_PER_SMOKE*smokeBillowIndex;


        double curX = smokeCubes[curBoxIndex].centerPoint.x;
        double curY = smokeCubes[curBoxIndex].centerPoint.y;
        double curZ = smokeCubes[curBoxIndex].centerPoint.z;
        double disFromGround = curY - groundY;

        if(disFromGround < 0){
            stopNow = 1;
        }

        if(curY > maxSmokeHeight){
            curY = groundY;
            disFromGround = smokeCloudStartingSep;
            uint32_t colorCode = smokeCubes[curBoxIndex].surfaces[0]->colorCode;
            reconstructCubeObject(&(smokeCubes[curBoxIndex]),1,1,1,colorCode);
            curX = smokeX[smokeBillowIndex] + 0.25*RANDOMSYM*smokeCloudStartingSep;
            curZ = smokeY[smokeBillowIndex] + 0.25*RANDOMSYM*smokeCloudStartingSep;
        }
        else if((isActiveSmokeCloud[smokeBillowIndex]>1)||((isActiveSmokeCloud[smokeBillowIndex]==1)&&(disFromGround>1))){
            curY += smokeBillowSpeed(disFromGround);
            double newSize = smokeBillowSize(disFromGround);
            uint32_t colorCode = smokeCubes[curBoxIndex].surfaces[0]->colorCode;
            reconstructCubeObject(&(smokeCubes[curBoxIndex]),newSize,newSize,newSize,colorCode);
            hasActive = 1;

            curX += windVelX();
            curZ += windVelY();
            

            curX += RANDOMSYM*smokeCloudStartingSep*0.025;
            curZ += RANDOMSYM*smokeCloudStartingSep*0.025;
        }

        //translate to given x, y
        moveObjectToNewPositon(&(smokeCubes[curBoxIndex]),curX,curY,curZ);
        if(stopNow) break;
    }
    if((isActiveSmokeCloud[smokeBillowIndex]==1)&&hasActive) isActiveSmokeCloud[smokeBillowIndex] = 2;
    isActiveSmokeCloud[smokeBillowIndex] --;

}

void stepAllSmoke(){
    for(int i = 0; i < MAX_SMOKE_BILLOWS; i++){
        if(isActiveSmokeCloud[i]>0){
            stepSmokeBillow(i);
        }
    }
}

object3D targetAtMarker;
object3D targetMarker;
object3D targetMarkerSpinnerA;
object3D targetMarkerSpinnerB;
object3D targetCircleMarkerSpinnerA;
object3D targetCircleMarkerSpinnerB;
object3D targetCircleMarkerSpinnerC;
object3D targetCircleMarkerSpinnerD;
double targetMarkerMax = groundY + 8*droneHoverHeight/9;
double targetMarkerMin = groundY + 2*droneHoverHeight/9;
double targetMarkerHeight = groundY + 5*droneHoverHeight/9;
double markerHeightSpeed = 1.5;
double markerSpinSpeed = 0.3;
int dirTargetMarker = 0;
double targetMarkerSize = 10;
double targetMarkerMainSize = 20;

object3D pathMarkerMain [NUM_POINT_INPUTS/2];
object3D pathMarkerSecondary [NUM_POINT_INPUTS];
object3D predictionMarkerMain [NUM_PREDICTIONS];
double predictedXs [NUM_PREDICTIONS];
double predictedZs [NUM_PREDICTIONS];
double findOptimalTargetHitTime();

double pathMarkerMainSize = 15;
double pathMarkerSecondarySize = 10;
double predictionMarkerSize = 10;

int pathMarkersActive = 0;
int predictionMarkersActive = 1;

#define NORMX(x) ((2*((double)x))/(_meshXLength*cellSize))
#define NORMY(y) ((2*((double)y))/(_meshYLength*cellSize))
#define DENORMX(x) ((((double)x))*(_meshXLength*cellSize/2))
#define DENORMY(y) ((((double)y))*(_meshYLength*cellSize/2))


void hidePathMarkers(){
    for(int i = 0 ; i < NUM_POINT_INPUTS/2; i++){
        struct object3D * pathMain = &(pathMarkerMain[i]);
        moveObjectToNewPositon(pathMain,0,-groundY,0);

        struct object3D * pathSecA = &(pathMarkerSecondary[2*i]);
        moveObjectToNewPositon(pathSecA,0,-groundY,0);

        struct object3D * pathSecB = &(pathMarkerSecondary[2*i+1]);
        moveObjectToNewPositon(pathSecB,0,-groundY,0);
    }
    pathMarkersActive = 0;
}

void hidePredictionMarkers(){
    for(int i = 0 ; i < NUM_PREDICTIONS; i++){
        struct object3D * cell = &(predictionMarkerMain[i]);
        moveObjectToNewPositon(cell,0,-groundY,0);
    }
    predictionMarkersActive = 0;
}


void togglePathMarkers(){
    if(pathMarkersActive){
        return hidePathMarkers();
    }
    pathMarkersActive = 1;
    
}

void togglePredictionMarkers(){
    if(predictionMarkersActive){
        return hidePredictionMarkers();
    }
    predictionMarkersActive = 1;
    
}

double predictedXInTwoSteps = 0;
double predictedZInTwoSteps = 0;

void stepPathMarkers(){
    int ind = posCurReplaceIndex;

    double pathStartX = lastPositions->values[2*ind];
    double pathStartZ = lastPositions->values[2*ind+1];
    double lastX = pathStartX;
    double lastZ = pathStartZ;
    for(int i = 0 ; i < NUM_POINT_INPUTS/2-1; i++){
        ind -=1;
        if(ind < 0) ind = maxStoredPositions-1;
        double pathX = lastPositions->values[2*ind];
        double pathZ = lastPositions->values[2*ind+1];

        if(pathMarkersActive){
            if(i!=NUM_POINT_INPUTS/2-2){
                struct object3D * pathMain = &(pathMarkerMain[i]);
                moveObjectToNewPositon(pathMain,pathX,groundY+curDroneHoverHeight,pathZ);
            }

            if(i!=0){
                struct object3D * pathSecA = &(pathMarkerSecondary[2*i]);
                moveObjectToNewPositon(pathSecA,(2*pathX+lastX)/3,groundY+curDroneHoverHeight,(2*pathZ+lastZ)/3);

                struct object3D * pathSecB = &(pathMarkerSecondary[2*i+1]);
                moveObjectToNewPositon(pathSecB,(pathX+2*lastX)/3,groundY+curDroneHoverHeight,(pathZ+2*lastZ)/3);
            }
        }

        lastX = pathX;
        lastZ = pathZ;
    }

    ind -=1;
    if(ind < 0) ind = maxStoredPositions-1;
    double recLastX = lastPositions->values[2*ind];
    double recLastZ = lastPositions->values[2*ind+1];
    recLastX = droneX;
    recLastZ = droneY;

    for(int i = 0 ; i < NUM_PREDICTIONS; i++){
        double pathX = 1*DENORMX(nextOutputs->values[2*i]);
        double pathZ = 1*DENORMY(nextOutputs->values[2*i+1]);
        struct object3D * pathMain = &(predictionMarkerMain[i]);

        if(predictionMarkersActive){
            moveObjectToNewPositon(pathMain,recLastX+pathX,groundY+curDroneHoverHeight,recLastZ+pathZ);
        }
        //moveObjectToNewPositon(pathMain,0,groundY+droneHoverHeight,0);
        recLastX = recLastX+pathX;
        recLastZ = recLastZ+pathZ;
        //printf("moving marker to : %f , %f\n",pathX,pathZ);
        predictedXs[i] = recLastX;
        predictedZs[i] = recLastZ;
        if(i==6){
            predictedXInTwoSteps = recLastX;
            predictedZInTwoSteps = recLastZ;
        }
    }
}

void initTargetMarker(){
    struct object3D * targetCell = &(targetMarker);
    uint32_t colorA = getColorCode(255,25,25,175);
    uint32_t colorB = getColorCode(255,150,45,255);
    uint32_t colorC = getColorCode(255,255,45,150);
    uint32_t colorPathMain = getColorCode(255,150,255,150);
    uint32_t colorPathSecondary = getColorCode(255,40,220,40);
    uint32_t colorPrediction = getColorCode(255,255,255,20);
    constructCubeObject(
        targetCell,
        targetMarkerMainSize,targetMarkerMainSize,targetMarkerMainSize,
        0,0,0,
        colorA
    );
    addObject(targetCell,currentScene);

    struct object3D * targetAtCell = &(targetAtMarker);
    constructCubeObject(
        targetAtCell,
        targetMarkerMainSize,targetMarkerMainSize,targetMarkerMainSize,
        0,0,0,
        colorC
    );
    addObject(targetAtCell,currentScene);

    for(int i = 0 ; i < NUM_PREDICTIONS; i++){
        struct object3D * predMain = &(predictionMarkerMain[i]);
        constructCubeObject(
            predMain,
            predictionMarkerSize,predictionMarkerSize,predictionMarkerSize,
            0,0,0,
            colorPrediction
        );
        addObject(predMain,currentScene);
    }

    for(int i = 0 ; i < NUM_POINT_INPUTS/2; i++){
        struct object3D * pathMain = &(pathMarkerMain[i]);
        constructCubeObject(
            pathMain,
            pathMarkerMainSize,pathMarkerMainSize,pathMarkerMainSize,
            0,0,0,
            colorPathMain
        );
        addObject(pathMain,currentScene);


        struct object3D * pathSecA = &(pathMarkerSecondary[2*i]);
        constructCubeObject(
            pathSecA,
            pathMarkerSecondarySize,pathMarkerSecondarySize,pathMarkerSecondarySize,
            0,0,0,
            colorPathSecondary
        );
        addObject(pathSecA,currentScene);

        struct object3D * pathSecB = &(pathMarkerSecondary[2*i+1]);
        constructCubeObject(
            pathSecB,
            pathMarkerSecondarySize,pathMarkerSecondarySize,pathMarkerSecondarySize,
            0,0,0,
            colorPathSecondary
        );
        addObject(pathSecB,currentScene);
    }

    struct object3D * targetCellB = &(targetMarkerSpinnerA);
    constructCubeObject(
        targetCellB,
        targetMarkerSize,targetMarkerSize,targetMarkerSize,
        0,0,0,
        colorA
    );
    addObject(targetCellB,currentScene);

    struct object3D * targetCellC = &(targetMarkerSpinnerB);
    constructCubeObject(
        targetCellC,
        targetMarkerSize,targetMarkerSize,targetMarkerSize,
        0,0,0,
        colorA
    );
    addObject(targetCellC,currentScene);

    struct object3D * targetCellD = &(targetCircleMarkerSpinnerA);
    constructCubeObject(
        targetCellD,
        targetMarkerSize,targetMarkerSize,targetMarkerSize,
        0,0,0,
        colorB
    );
    addObject(targetCellD,currentScene);

    struct object3D * targetCellE = &(targetCircleMarkerSpinnerB);
    constructCubeObject(
        targetCellE,
        targetMarkerSize,targetMarkerSize,targetMarkerSize,
        0,0,0,
        colorB
    );
    addObject(targetCellE,currentScene);

    struct object3D * targetCellF = &(targetCircleMarkerSpinnerC);
    constructCubeObject(
        targetCellF,
        targetMarkerSize,targetMarkerSize,targetMarkerSize,
        0,0,0,
        colorB
    );
    addObject(targetCellF,currentScene);

    struct object3D * targetCellG = &(targetCircleMarkerSpinnerD);
    constructCubeObject(
        targetCellG,
        targetMarkerSize,targetMarkerSize,targetMarkerSize,
        0,0,0,
        colorB
    );
    addObject(targetCellG,currentScene);

    hidePathMarkers();
    pathMarkersActive = 1;
}

void stepTargetMarker(){
    if(dirTargetMarker){
        targetMarkerHeight += markerHeightSpeed;
    }else{
        targetMarkerHeight -= markerHeightSpeed;
    }
    if(targetMarkerHeight>=targetMarkerMax) dirTargetMarker = 0;
    else if(targetMarkerHeight<=targetMarkerMin) dirTargetMarker = 1;
    rotateObjectToNewPhi(&(targetMarker),targetMarker.absolutePhiDegrees+markerSpinSpeed);
    //rotateObjectToNewPsi(&(targetMarker),targetMarker.absolutePsiDegrees+0.1);
    moveObjectToNewPositon(&(targetMarker),droneTargetX,targetMarkerHeight,droneTargetY);
    if(droneTarget!=0){
        rotateObjectToNewPhi(&(targetAtMarker),targetMarker.absolutePhiDegrees+2*markerSpinSpeed);
        moveObjectToNewPositon(&(targetAtMarker),droneTarget->x,targetMarkerHeight,droneTarget->y);
    }else{
        moveObjectToNewPositon(&(targetAtMarker),0,-groundY,0);
    }

    double a = cos(intTimeStep*markerHeightSpeed/10)*(targetMarkerHeight-targetMarkerMin)/2;
    double b = sin(intTimeStep*markerHeightSpeed/10)*(targetMarkerHeight-targetMarkerMin)/2;
    moveObjectToNewPositon(&(targetMarkerSpinnerA),droneTargetX+a,targetMarkerHeight,droneTargetY+b);
    moveObjectToNewPositon(&(targetMarkerSpinnerB),droneTargetX-a,targetMarkerHeight,droneTargetY-b);


    double k = accelRate/maxAccel;
    if(k<=0.1) k = 0.1;
    if(isnan(k)) k = 0.1;

    double c = cos(intTimeStep*markerHeightSpeed/14)*DRONE_TARGET_RADIUS*k;
    double d = sin(intTimeStep*markerHeightSpeed/14)*DRONE_TARGET_RADIUS*k;
    moveObjectToNewPositon(&(targetCircleMarkerSpinnerA),droneX+c,targetMarkerHeight,droneY+d);
    moveObjectToNewPositon(&(targetCircleMarkerSpinnerB),droneX-c,targetMarkerHeight,droneY-d);

    moveObjectToNewPositon(&(targetCircleMarkerSpinnerC),droneX-d,targetMarkerHeight,droneY+c);
    moveObjectToNewPositon(&(targetCircleMarkerSpinnerD),droneX+d,targetMarkerHeight,droneY-c);

}


#define MAX_EXPLOSION_PARTICLES (100)

#define EXPLOSION_GRAVITY (-12)

object3D explosionParticles [MAX_EXPLOSION_PARTICLES];
int explosionParticleActive [MAX_EXPLOSION_PARTICLES];
double explosionParticleVelX [MAX_EXPLOSION_PARTICLES];
double explosionParticleVelY [MAX_EXPLOSION_PARTICLES];
double explosionParticleVelZ [MAX_EXPLOSION_PARTICLES];
double explosionParticleAirResistance [MAX_EXPLOSION_PARTICLES];

double explosionParticleMedianSize = 10;
double explosionParticleSizeVariation = 6;

double explosionParticleMedianAirResistance = 0.015;
double explosionParticleAirResistanceVariation = 0.0125;

void initExplosionParticles(){

    uint32_t colA = getColorCode(255,255,255,0);
    uint32_t colB = getColorCode(255,240,10,30);
    for(int i = 0; i < MAX_EXPLOSION_PARTICLES; i++){
        explosionParticleActive[i] = 0;
        explosionParticleVelX[i] = 0;
        explosionParticleVelY[i] = 0;
        explosionParticleVelZ[i] = 0;

        explosionParticleAirResistance[i] = explosionParticleMedianAirResistance + RANDOMSYM*explosionParticleAirResistanceVariation;


        //generate color

        uint32_t colorA;
        /*if(RANDOM < 0.7){
            double randValRed = RANDOMSYM*0.35+0.65;
            int colValRed = 255*randValRed;
            double randValBlue = RANDOMSYM*0.05+0.05;
            int colValBlue = 255*randValBlue;
            double randValGreen = RANDOMSYM*0.05+0.05;
            int colValGreen = 255*randValGreen;
            colorA = getColorCode(255,colValRed,colValGreen,colValBlue);
        }else{
            double randValRed = RANDOMSYM*0.35+0.65;
            int colValRed = 255*randValRed;
            double randValBlue = RANDOMSYM*0.05+0.05;
            int colValBlue = 255*randValBlue;
            double randValGreen = RANDOMSYM*0.35+0.65;
            int colValGreen = 255*randValGreen;
            colorA = getColorCode(255,colValRed,colValGreen,colValBlue);
        }*/
        colorA = getColorForPercentage(RANDOM,colA,colB);

        double size = explosionParticleMedianSize + RANDOMSYM*explosionParticleSizeVariation;

        //make box
        struct object3D * cell = &(explosionParticles[i]);
        constructCubeObject(
            cell,
            size,size,size,
            0,0,0,
            colorA
        );
        addObject(cell,currentScene);

        //translate to negative y to hide smoke
        moveObjectToNewPositon(&(explosionParticles[i]),0,groundY - smokeCloudStartingSep,0);

        //apply random rotation
        double angle = RANDOM*360;
        rotateObjectToNewPhi(&(explosionParticles[i]),angle);

        angle = RANDOM*360;
        rotateObjectToNewPsi(&(explosionParticles[i]),angle);

        angle = RANDOM*360;
        rotateObjectToNewTheta(&(explosionParticles[i]),angle);
    }
}

void stepExplosionParticle(int index, double timeStep){

    object3D * particle = &(explosionParticles[index]);

    double xPos = particle->centerPoint.x;
    double yPos = particle->centerPoint.y;
    double zPos = particle->centerPoint.z;


    double velX = explosionParticleVelX[index];
    double velY = explosionParticleVelY[index];
    double velZ = explosionParticleVelZ[index];

    xPos += velX*timeStep;
    yPos += velY*timeStep;
    zPos += velZ*timeStep;

    
    moveObjectToNewPositon(particle,xPos,yPos,zPos);

    if(yPos < groundY - (explosionParticleMedianSize+explosionParticleSizeVariation)){
        explosionParticleActive[index] = 0;
    }

    //double velMag = sqrt(velX*velX+velY*velY+velZ*velZ);
    
    velX -= explosionParticleAirResistance[index]*velX;
    velY -= explosionParticleAirResistance[index]*velY;
    velZ -= explosionParticleAirResistance[index]*velZ;

    velY += EXPLOSION_GRAVITY*timeStep;

    explosionParticleVelX[index] = velX;
    explosionParticleVelY[index] = velY;
    explosionParticleVelZ[index] = velZ;
}

void stepParticles(double timeStep){
    for(int i = 0; i < MAX_EXPLOSION_PARTICLES; i++){
        if(explosionParticleActive[i]){
            stepExplosionParticle(i,timeStep);
        }
    }
}

int newExplosionParticle(double xPos, double yPos, double zPos, double xVel, double yVel, double zVel){
    for(int i = 0; i < MAX_EXPLOSION_PARTICLES; i++){
        if(!explosionParticleActive[i]){
            explosionParticleActive[i] = 1;
            explosionParticleVelX[i] = xVel;
            explosionParticleVelY[i] = yVel;
            explosionParticleVelZ[i] = zVel;
            moveObjectToNewPositon(&(explosionParticles[i]),xPos,yPos,zPos);
            return i;
        }
    }
    return -1;
}

double explosionSep = 5;

int numMedianParticles = 5;
int particleNumVariation = 2;

double explosionSideVelMedian = 17;
double explosionSideVelVariation = 8;




double explosionUpVelMedian = 20;
double explosionUpVelVariation = 5;

void newExplosion(double x, double y, double z){

    int numParticles = numMedianParticles + ((int)(RANDOMSYM*particleNumVariation));
    for(int i = 0; i < numParticles; i++){
        double sideVel = explosionSideVelMedian+RANDOMSYM*explosionSideVelVariation;
        double upVel = explosionUpVelMedian+RANDOMSYM*explosionUpVelVariation;
        double angle = RANDOM*2*PI;
        double xVel = sideVel*cos(angle);
        double yVel = sideVel*sin(angle);
        newExplosionParticle(x,y,z,xVel,upVel,yVel);
    }

}

int numMedianParticlesSparkler = 3;
int particleNumVariationSparkler = 2;

double sparklerSideVelVariation = 4;

double sparklerUpVelMedian = 40;
double sparklerUpVelVariation = 5;

void newSparkler(double x, double y, double z){

    int numParticles = numMedianParticlesSparkler + ((int)(RANDOMSYM*particleNumVariationSparkler));
    for(int i = 0; i < numParticles; i++){
        double upVel = sparklerUpVelMedian+RANDOMSYM*sparklerUpVelVariation;
        double xVel = RANDOMSYM*sparklerSideVelVariation;
        double yVel = RANDOMSYM*sparklerSideVelVariation;
        newExplosionParticle(x,y,z,xVel,upVel,yVel);
    }

}


double impactRadius = 70;
double impactCellVariation = 5;

void newImpact(double x, double y){
    int index = -1;
    double radSq = impactRadius*impactRadius;
    for(int i = 0; i < _meshXLength; i++){
        for(int j = 0; j < _meshYLength; j++){
            index ++;

            double squareX = i*cellSize - _meshXLength*cellSize/2;
            double squareY = j*cellSize - _meshYLength*cellSize/2;
            double disA = squareX - x;
            double disB = squareY - y;
            double disSq = disA*disA + disB*disB;
            if(radSq < disSq)continue;

            object3D * obj = cells[index];

            double size = cellSize + RANDOM*impactCellVariation;

            uint32_t colorA = obj->surfaces[0]->colorCode;
            uint32_t colorB = getColorCode(255,220,220,90);

            uint32_t color = getColorForPercentage(RANDOM,colorA,colorB);

            reconstructCubeObject(obj,size,size,size,color);
        }
    }

}

#define MAX_DEBRIS (25)

object3D debrisObj [MAX_DEBRIS];
int debrisTimer [MAX_DEBRIS];

double debrisMedianSize = 30;
double debrisSizeVariation = 8;
uint32_t debrisColA;
uint32_t debrisColB;

void initDebris(){
    debrisColA = getColorCode(255,40,40,30);
    debrisColB = getColorCode(255,210,210,190);
    for(int i = 0; i < MAX_DEBRIS; i++){
        //generate color
        
        uint32_t colorA = getColorForPercentage(RANDOM,debrisColA,debrisColB);

        double size = debrisMedianSize + RANDOMSYM*debrisSizeVariation;
        

        //make box
        struct object3D * centerCell = &(debrisObj[i]);
        constructCubeObject(
            centerCell,
            size,size,size,
            0,0,0,
            colorA
        );
        addObject(centerCell,currentScene);

        //translate to negative y to hide particles
        moveObjectToNewPositon(&(debrisObj[i]),0,groundY - 2*debrisMedianSize,0);

        //apply random rotation
        double angle = RANDOM*360;
        rotateObjectToNewPhi(&(debrisObj[i]),angle);

        angle = RANDOM*360;
        rotateObjectToNewPsi(&(debrisObj[i]),angle);

        angle = RANDOM*360;
        rotateObjectToNewTheta(&(debrisObj[i]),angle);
    }
}

int defaultDebrisTiming = smokeCloudSteps;

void newDebrisParticle(double x, double y, int time){
    double adj = RANDOM*0.5*debrisMedianSize;
    for(int i = 0; i < MAX_DEBRIS; i++){
        if(debrisTimer[i] <= 0){
            debrisTimer[i] = time*(1+0.1*RANDOM);
            moveObjectToNewPositon(&(debrisObj[i]),x,groundY+adj,y);
            return;
        }
    }
}

void stepDebrisParticles(){
    double adj = 4*debrisMedianSize;
    for(int i = 0; i < MAX_DEBRIS; i++){
        if(debrisTimer[i] > 0){
            debrisTimer[i] --;
            if(debrisTimer[i]==0){
                moveObjectToNewPositon(&(debrisObj[i]),0,groundY-adj,0);
            }
        }
    }
}

double medianDebrisFieldSize = 3.5;
double debrisFieldSizeVariation = 1.5;
double debrisMedianSeperation = 25;
double debrisSeperationVariation = 8;

void newDebrisField(double x, double y, int time = defaultDebrisTiming){

    int numDebris = (int)(medianDebrisFieldSize + RANDOMSYM*debrisFieldSizeVariation);
    for(int i = 0; i < numDebris;i++){
        double radialSep = debrisMedianSeperation + RANDOMSYM*debrisSeperationVariation;
        double angle = RANDOM*2*PI;
        double xDis = radialSep*cos(angle);
        double yDis = radialSep*sin(angle);
        newDebrisParticle(x+xDis,y+yDis,time);
    }

}




tank allTanks [MAX_TANKS];

double tScalar = 6.5;
double baseDims [3] = {9*tScalar,3*tScalar,6*tScalar};
double trackDims [3] = {2*tScalar,2*tScalar,1*tScalar};
double trackBackDims [3] = {8*tScalar,2.2*tScalar,0.5*tScalar};
double turretDims [3] = {4*tScalar,1.5*tScalar,4*tScalar};
double gunDims [3] = {5*tScalar,1*tScalar,1*tScalar};
double turretBackDis = 1*tScalar;

#define TANK_SPEED (1)
#define TANK_TURN_SPEED (0.03)
#define TANK_RECOIL_SPEED (0.3)

#define CHANCE_TANK_MOVE (0.0001)
#define CHANCE_TANK_ROTATE (0.001)
#define CHANCE_TANK_FIRE (0.005)

#define TANK_FIRING_SPEED (400)
#define TANK_SHED_SPEED (40)
#define TANK_SHED_FORWARDS_SPEED (10)

#define TANK_TURRET_RECOIL_AMT (5)
#define TANK_BODY_RECOIL_AMT (2)
#define TANK_BODY_TURN_RECOIL_AMT (0.005)

positionReturn getValidMoveToLocation(){
    double x;
    double y;
    int isVerified = 0;
    double minRadSq = 4*baseDims[0]*baseDims[0];
    int maxIts = 20;
    while((!isVerified)&&(maxIts>0)){
        isVerified = 1;
        x = RANDOMSYM*0.4*cellSize*_meshXLength;
        y = RANDOMSYM*0.4*cellSize*_meshYLength;

        if(x*x+y*y < minRadSq){
            isVerified = 0;
            continue;
        }

        for(int i = 0; i < MAX_TANKS;i++){
            tank * thisTank = &(allTanks[i]);
            double disA = thisTank->x - x;
            double disB = thisTank->y - y;
            double disSq = disA*disA + disB*disB;
            if(disSq < minRadSq){
                isVerified = 0;
                break;
            }
            disA = thisTank->targetX - x;
            disB = thisTank->targetY - y;
            disSq = disA*disA + disB*disB;
            if(disSq < minRadSq){
                isVerified = 0;
                break;
            }
        }
        if(!isVerified)continue;
        for(int i = 0; i < MAX_LAUNCHERS;i++){
            missleLauncher * thisLauncher = &(allLaunchers[i]);
            double disA = thisLauncher->x - x;
            double disB = thisLauncher->y - y;
            double disSq = disA*disA + disB*disB;
            if(disSq < minRadSq){
                isVerified = 0;
                break;
            }
            disA = thisLauncher->targetX - x;
            disB = thisLauncher->targetY - y;
            disSq = disA*disA + disB*disB;
            if(disSq < minRadSq){
                isVerified = 0;
                break;
            }
        }
        if(!isVerified)continue;
        for(int i = 0; i < MAX_DEBRIS;i++){
            if(debrisTimer[i]<0)continue;
            object3D * thisDebris = &(debrisObj[i]);
            double disA = thisDebris->centerPoint.x - x;
            double disB = thisDebris->centerPoint.y - y;
            double disSq = disA*disA + disB*disB;
            if(disSq < minRadSq){
                isVerified = 0;
                break;
            }
        }
        maxIts--;
    }
    positionReturn ret;
    ret.x = x;
    ret.y = y;
    return ret;
}

void updateTank(tank * thisTank){
    struct object3D * centerCellA = &(thisTank->center);
    struct object3D * centerCellB = &(thisTank->centerB);
    struct object3D * centerCellC = &(thisTank->centerC);
    struct object3D * centerCellD = &(thisTank->centerD);
    struct object3D * centerCellE = &(thisTank->centerE);
    struct object3D * centerCellF = &(thisTank->centerF);
    struct object3D * turret = &(thisTank->turret);
    struct object3D * gun = &(thisTank->gun);
    struct object3D * trackL = &(thisTank->trackL);
    struct object3D * trackL1 = &(thisTank->trackL1);
    struct object3D * trackL2 = &(thisTank->trackL2);
    struct object3D * trackL3 = &(thisTank->trackL3);
    struct object3D * trackR = &(thisTank->trackR);
    struct object3D * trackR1 = &(thisTank->trackR1);
    struct object3D * trackR2 = &(thisTank->trackR2);
    struct object3D * trackR3 = &(thisTank->trackR3);
    double x = thisTank->x;
    double y = thisTank->y;

    double baseHeight = baseDims[1]+groundY;
    double tankFacing = thisTank->facingAngle;

    double a = sin(tankFacing)*baseDims[2]/4;
    double b = cos(tankFacing)*baseDims[2]/4;

    double cenX = cos(tankFacing)*baseDims[0]*0.333333 - a;
    double cenY = sin(tankFacing)*baseDims[0]*0.333333 + b;

    double cenX2 = cos(tankFacing)*baseDims[0]*0.333333 + a;
    double cenY2 = sin(tankFacing)*baseDims[0]*0.333333 - b;

    moveObjectToNewPositon(centerCellA,x-a,baseHeight,y+b);
    rotateObjectToNewPhi(centerCellA,tankFacing*(180/PI));

    moveObjectToNewPositon(centerCellB,x+cenX,baseHeight,y+cenY);
    rotateObjectToNewPhi(centerCellB,tankFacing*(180/PI));

    moveObjectToNewPositon(centerCellC,x-cenX,baseHeight,y-cenY);
    rotateObjectToNewPhi(centerCellC,tankFacing*(180/PI));

    moveObjectToNewPositon(centerCellD,x+a,baseHeight,y-b);
    rotateObjectToNewPhi(centerCellD,tankFacing*(180/PI));

    moveObjectToNewPositon(centerCellE,x+cenX2,baseHeight,y+cenY2);
    rotateObjectToNewPhi(centerCellE,tankFacing*(180/PI));

    moveObjectToNewPositon(centerCellF,x-cenX2,baseHeight,y-cenY2);
    rotateObjectToNewPhi(centerCellF,tankFacing*(180/PI));

    double trackDis = baseDims[2]/2+trackBackDims[2]/2+1;
    double trackX = sin(tankFacing)*trackDis;
    double trackY = cos(tankFacing)*trackDis;
    double trackHeight = trackBackDims[1]+groundY;

    moveObjectToNewPositon(trackL,x+trackX,trackHeight,y-trackY);
    moveObjectToNewPositon(trackR,x-trackX,trackHeight,y+trackY);
    rotateObjectToNewPhi(trackR,tankFacing*(180/PI));
    rotateObjectToNewPhi(trackL,tankFacing*(180/PI));

    trackDis = baseDims[2]/2+trackDims[2]/2+1;
    trackX = sin(tankFacing)*trackDis;
    trackY = cos(tankFacing)*trackDis;
    trackHeight = trackDims[1]+groundY;

    double adjX = cos(tankFacing)*(1.5*trackDims[0]);
    double adjY = sin(tankFacing)*(1.5*trackDims[0]);

    moveObjectToNewPositon(trackL1,x+trackX,trackHeight,y-trackY);
    moveObjectToNewPositon(trackR1,x-trackX,trackHeight,y+trackY);
    rotateObjectToNewPhi(trackR1,tankFacing*(180/PI));
    rotateObjectToNewPhi(trackL1,tankFacing*(180/PI));

    moveObjectToNewPositon(trackL2,x+trackX-adjX,trackHeight,y-trackY-adjY);
    moveObjectToNewPositon(trackR2,x-trackX-adjX,trackHeight,y+trackY-adjY);
    rotateObjectToNewPhi(trackR2,tankFacing*(180/PI));
    rotateObjectToNewPhi(trackL2,tankFacing*(180/PI));

    moveObjectToNewPositon(trackL3,x+trackX+adjX,trackHeight,y-trackY+adjY);
    moveObjectToNewPositon(trackR3,x-trackX+adjX,trackHeight,y+trackY+adjY);
    rotateObjectToNewPhi(trackR3,tankFacing*(180/PI));
    rotateObjectToNewPhi(trackL3,tankFacing*(180/PI));

    double turretHeight = turretDims[1]+baseDims[1]+groundY+8;
    double turretAngle = thisTank->turretFacingAnglePhi;
    double turretX = x+cos(tankFacing)*turretBackDis - thisTank->currentTurretBackX;
    double turretY = y+sin(tankFacing)*turretBackDis - thisTank->currentTurretBackZ;
    moveObjectToNewPositon(turret,turretX,turretHeight,turretY);
    rotateObjectToNewPhi(turret,turretAngle*(180/PI));

    double gunHeight = turretHeight;
    double disToGun = turretDims[0]/2 + gunDims[0]/2;
    double gunX = turretX+cos(turretAngle)*disToGun;
    double gunY = turretY+sin(turretAngle)*disToGun;
    moveObjectToNewPositon(gun,gunX,gunHeight,gunY);
    rotateObjectToNewPhi(gun,turretAngle*(180/PI));

    //do recoil
    if(thisTank->currentTurretBackX > TANK_RECOIL_SPEED){
        thisTank->currentTurretBackX -= TANK_RECOIL_SPEED;
    }else if(thisTank->currentTurretBackX != 0) thisTank->currentTurretBackX = 0;

    if(thisTank->currentTurretBackZ > TANK_RECOIL_SPEED){
        thisTank->currentTurretBackZ -= TANK_RECOIL_SPEED;
    }else if(thisTank->currentTurretBackZ != 0) thisTank->currentTurretBackZ = 0;

    //rotate to targets
    if((thisTank->targetFacingAngle > (thisTank->facingAngle + TANK_TURN_SPEED))){
        thisTank->facingAngle += TANK_TURN_SPEED;
    }else if((thisTank->targetFacingAngle < thisTank->facingAngle - TANK_TURN_SPEED)){
        thisTank->facingAngle -= TANK_TURN_SPEED;
    }else{
        //thisTank->facingAngle = thisTank->targetFacingAngle;
    }

    if((thisTank->targetTurretAngle > thisTank->turretFacingAnglePhi + TANK_TURN_SPEED)){ 
        thisTank->turretFacingAnglePhi += TANK_TURN_SPEED;
    }else if((thisTank->targetTurretAngle < thisTank->turretFacingAnglePhi - TANK_TURN_SPEED)) thisTank->turretFacingAnglePhi -= TANK_TURN_SPEED;

    if( (abs(thisTank->targetX - thisTank->x) > TANK_SPEED) || (abs(thisTank->targetY - thisTank->y) > TANK_SPEED)){
        double vecAx = (x-thisTank->targetX);
        double vecAy = (y-thisTank->targetY);
        double vecBx = cos(thisTank->facingAngle);
        double vecBy = sin(thisTank->facingAngle);
        if(vecAx*vecBx+vecAy*vecBy > 0){
            thisTank->x -= TANK_SPEED*cos(thisTank->facingAngle);
            thisTank->y -= TANK_SPEED*sin(thisTank->facingAngle);
        }else{
            thisTank->x += TANK_SPEED*cos(thisTank->facingAngle);
            thisTank->y += TANK_SPEED*sin(thisTank->facingAngle);
        }
        double angle = atan2((y-thisTank->targetY),(x-thisTank->targetX));
        thisTank->targetFacingAngle = angle;
    }

    //test chances for change of targets (make the tank move, rotate, or shoot)
    if(RANDOM < CHANCE_TANK_FIRE){
        double a = cos(turretAngle);
        double b = sin(turretAngle);
        double gunEndX = gunX + a*gunDims[0];
        double gunEndY = gunY + b*gunDims[0];
        newExplosionParticle(gunEndX,gunHeight,gunEndY,a*TANK_FIRING_SPEED,0,b*TANK_FIRING_SPEED);
        double rand1 = RANDOMSYM*TANK_SHED_SPEED;
        newExplosionParticle(gunEndX,gunHeight,gunEndY,a*TANK_SHED_FORWARDS_SPEED+rand1*b,TANK_SHED_SPEED*0.1*RANDOM,b*TANK_SHED_FORWARDS_SPEED+rand1*a);
        newExplosionParticle(gunEndX,gunHeight,gunEndY,a*TANK_SHED_FORWARDS_SPEED+rand1*b,TANK_SHED_SPEED*0.1*RANDOM,b*TANK_SHED_FORWARDS_SPEED+rand1*a);
        newExplosionParticle(gunEndX,gunHeight,gunEndY,a*TANK_SHED_FORWARDS_SPEED+rand1*b,TANK_SHED_SPEED*0.1*RANDOM,b*TANK_SHED_FORWARDS_SPEED+rand1*a);
        //newExplosion(gunEndX,gunHeight,gunEndY);
        thisTank->currentTurretBackX = a*TANK_TURRET_RECOIL_AMT;
        thisTank->currentTurretBackZ = b*TANK_TURRET_RECOIL_AMT;
        thisTank->x -= a*TANK_BODY_RECOIL_AMT;
        thisTank->y -= b*TANK_BODY_RECOIL_AMT;
        thisTank->targetX -= a*TANK_BODY_RECOIL_AMT;
        thisTank->targetY -= b*TANK_BODY_RECOIL_AMT;
        double dif = thisTank->facingAngle-thisTank->turretFacingAnglePhi+PI;
        if((dif < -PI)||(dif > PI)) dif *= -1;
        dif *= TANK_BODY_TURN_RECOIL_AMT;
        thisTank->facingAngle += dif;
        thisTank->targetFacingAngle += dif;
    }else if(RANDOM < CHANCE_TANK_ROTATE){
        thisTank->targetTurretAngle = RANDOM*PI;
    }
    else if(RANDOM < CHANCE_TANK_MOVE){
        positionReturn posRet = getValidMoveToLocation();
        double newX = posRet.x;
        double newY = posRet.y;
        double angle = atan2((y-newY),(x-newX));
        thisTank->targetTurretAngle = angle + 0.1*PI*RANDOMSYM + PI;
        thisTank->targetFacingAngle = angle;
        thisTank->targetX = newX;
        thisTank->targetY = newY;
    }
}

void hideTank(tank* thisTank){

    struct object3D * centerCellA = &(thisTank->center);
    struct object3D * centerCellB = &(thisTank->centerB);
    struct object3D * centerCellC = &(thisTank->centerC);
    struct object3D * centerCellD = &(thisTank->centerD);
    struct object3D * centerCellE = &(thisTank->centerE);
    struct object3D * centerCellF = &(thisTank->centerF);
    struct object3D * turret = &(thisTank->turret);
    struct object3D * gun = &(thisTank->gun);
    struct object3D * trackL = &(thisTank->trackL);
    struct object3D * trackL1 = &(thisTank->trackL1);
    struct object3D * trackL2 = &(thisTank->trackL2);
    struct object3D * trackL3 = &(thisTank->trackL3);
    struct object3D * trackR = &(thisTank->trackR);
    struct object3D * trackR1 = &(thisTank->trackR1);
    struct object3D * trackR2 = &(thisTank->trackR2);
    struct object3D * trackR3 = &(thisTank->trackR3);
    //translate to negative y to hide particles
    moveObjectToNewPositon(centerCellA,0,-groundY,0);
    moveObjectToNewPositon(centerCellB,0,-groundY,0);
    moveObjectToNewPositon(centerCellC,0,-groundY,0);
    moveObjectToNewPositon(centerCellD,0,-groundY,0);
    moveObjectToNewPositon(centerCellE,0,-groundY,0);
    moveObjectToNewPositon(centerCellF,0,-groundY,0);
    moveObjectToNewPositon(turret,0,-groundY,0);
    moveObjectToNewPositon(gun,0,-groundY,0);
    moveObjectToNewPositon(trackL,0,-groundY,0);
    moveObjectToNewPositon(trackL1,0,-groundY,0);
    moveObjectToNewPositon(trackL2,0,-groundY,0);
    moveObjectToNewPositon(trackL3,0,-groundY,0);
    moveObjectToNewPositon(trackR,0,-groundY,0);
    moveObjectToNewPositon(trackR1,0,-groundY,0);
    moveObjectToNewPositon(trackR2,0,-groundY,0);
    moveObjectToNewPositon(trackR3,0,-groundY,0);
    thisTank->isActive = 0;
}

void constructTank(tank * thisTank){
    uint32_t colorBase = getColorCode(255,125,125,15);
    uint32_t colorTrack = getColorCode(255,30,30,25);
    uint32_t colorTrackBack = getColorCode(255,90,90,85);
    uint32_t colorTop = getColorCode(255,90,90,10);

    

    //make boxes first
    struct object3D * centerCellA = &(thisTank->center);
    constructCubeObject(
        centerCellA,
        baseDims[0]/3,baseDims[1],baseDims[2]/2,
        0,0,0,
        colorBase
    );
    addObject(centerCellA,currentScene);

    struct object3D * centerCellB = &(thisTank->centerB);
    constructCubeObject(
        centerCellB,
        baseDims[0]/3,baseDims[1],baseDims[2]/2,
        0,0,0,
        colorBase
    );
    addObject(centerCellB,currentScene);

    struct object3D * centerCellC = &(thisTank->centerC);
    constructCubeObject(
        centerCellC,
        baseDims[0]/3,baseDims[1],baseDims[2]/2,
        0,0,0,
        colorBase
    );
    addObject(centerCellC,currentScene);

    struct object3D * centerCellD = &(thisTank->centerD);
    constructCubeObject(
        centerCellD,
        baseDims[0]/3,baseDims[1],baseDims[2]/2,
        0,0,0,
        colorBase
    );
    addObject(centerCellD,currentScene);

    struct object3D * centerCellE = &(thisTank->centerE);
    constructCubeObject(
        centerCellE,
        baseDims[0]/3,baseDims[1],baseDims[2]/2,
        0,0,0,
        colorBase
    );
    addObject(centerCellE,currentScene);

    struct object3D * centerCellF = &(thisTank->centerF);
    constructCubeObject(
        centerCellF,
        baseDims[0]/3,baseDims[1],baseDims[2]/2,
        0,0,0,
        colorBase
    );
    addObject(centerCellF,currentScene);

    //make boxes first
    struct object3D * turret = &(thisTank->turret);
    constructCubeObject(
        turret,
        turretDims[0],turretDims[1],turretDims[2],
        0,0,0,
        colorTop
    );
    addObject(turret,currentScene);

    //make boxes first
    struct object3D * gun = &(thisTank->gun);
    constructCubeObject(
        gun,
        gunDims[0],gunDims[1],gunDims[2],
        0,0,0,
        colorTop
    );
    addObject(gun,currentScene);


    struct object3D * trackL = &(thisTank->trackL);
    constructCubeObject(
        trackL,
        trackBackDims[0],trackBackDims[1],trackBackDims[2],
        0,0,0,
        colorTrackBack
    );
    addObject(trackL,currentScene);

    struct object3D * trackL1 = &(thisTank->trackL1);
    constructCubeObject(
        trackL1,
        trackDims[0],trackDims[1],trackDims[2],
        0,0,0,
        colorTrack
    );
    addObject(trackL1,currentScene);

    struct object3D * trackL2 = &(thisTank->trackL2);
    constructCubeObject(
        trackL2,
        trackDims[0],trackDims[1],trackDims[2],
        0,0,0,
        colorTrack
    );
    addObject(trackL2,currentScene);

    struct object3D * trackL3 = &(thisTank->trackL3);
    constructCubeObject(
        trackL3,
        trackDims[0],trackDims[1],trackDims[2],
        0,0,0,
        colorTrack
    );
    addObject(trackL3,currentScene);


    struct object3D * trackR = &(thisTank->trackR);
    constructCubeObject(
        trackR,
        trackBackDims[0],trackBackDims[1],trackBackDims[2],
        0,0,0,
        colorTrackBack
    );
    addObject(trackR,currentScene);

    struct object3D * trackR1 = &(thisTank->trackR1);
    constructCubeObject(
        trackR1,
        trackDims[0],trackDims[1],trackDims[2],
        0,0,0,
        colorTrack
    );
    addObject(trackR1,currentScene);

    struct object3D * trackR2 = &(thisTank->trackR2);
    constructCubeObject(
        trackR2,
        trackDims[0],trackDims[1],trackDims[2],
        0,0,0,
        colorTrack
    );
    addObject(trackR2,currentScene);

    struct object3D * trackR3 = &(thisTank->trackR3);
    constructCubeObject(
        trackR3,
        trackDims[0],trackDims[1],trackDims[2],
        0,0,0,
        colorTrack
    );
    addObject(trackR3,currentScene);

    hideTank(thisTank);
}

void initAllTanks(){
    for(int i = 0; i < MAX_TANKS; i++){
        allTanks[i].x = 0;
        allTanks[i].y = 0;
        allTanks[i].facingAngle = -0.9*PI/2;
        allTanks[i].turretFacingAnglePhi = 0.2*PI/2;
        allTanks[i].turretFacingAngleYaw = 0.4*PI/2;
        allTanks[i].isActive = 0;
        allTanks[i].targetFacingAngle = allTanks[i].facingAngle;
        allTanks[i].targetTurretAngle = allTanks[i].turretFacingAnglePhi;
        allTanks[i].currentTurretBackX = 0;
        allTanks[i].currentTurretBackZ = 0;
        constructTank(&(allTanks[i]));
    }
}

int targetTankNum = 3;
double newTankChance = 0.3;
double extraNewTankChance = 0.03;
int newTank(double x, double y);

void stepTanks(){
    int activeNum = 0;
    for(int i = 0; i < MAX_TANKS; i++){
        if(allTanks[i].isActive){
            updateTank(&(allTanks[i]));
            activeNum++;
        }
    }
    //printf("active num %i\n",activeNum);
    if((activeNum==0)||(intTimeStep%30==0)){
        if((activeNum==0)||((activeNum < targetTankNum)&&(RANDOM < newTankChance))||((activeNum < MAX_TANKS-1)&&(RANDOM < extraNewTankChance))){
            int tIndex = newTank(cellSize*_meshXLength*RANDOMSYM*0.5,-500);
            tank * thisTank = &(allTanks[tIndex]);
            positionReturn posRet = getValidMoveToLocation();
            double newX = posRet.x;
            double newY = posRet.y;
            thisTank->targetX = newX;
            thisTank->targetY = newY;
        }
    }
}

int newTank(double x, double y){
    for(int i = 0; i < MAX_TANKS; i++){
        if(!allTanks[i].isActive){

            allTanks[i].x = x;
            allTanks[i].y = y;
            allTanks[i].isActive = 1;
            allTanks[i].targetX = allTanks[i].x;
            allTanks[i].targetY = allTanks[i].y;

            return i;
        }
    }
    return -1;
}



void logDroneLocation(){
    if(networkInputs==0) networkInputs = newDoubleVector();
    clearDoubleVector(networkInputs);
    double sx = 0;
    double sy = 0;
    int got = 0;
    int selIndex = posCurReplaceIndex;
    for(int i = 0; i < NUM_POINT_INPUTS/2; i++){
        selIndex --;
        if(selIndex < 0) selIndex = maxStoredPositions-1;
        if(got == 0){
            sx = lastPositions->values[2*selIndex];
            sy = lastPositions->values[2*selIndex+1];
            got = 1;
            addElementDBL(networkInputs,NORMX(lastPositions->values[2*selIndex]));
            addElementDBL(networkInputs,NORMY(lastPositions->values[2*selIndex+1]));
        }
        else{
            double a = lastPositions->values[2*selIndex];
            double b = lastPositions->values[2*selIndex+1];
            /*if((a==0)&&(b==0)){
                a = RANDOMSYM;
                b = RANDOMSYM;
                addElementDBL(networkInputs,a);
                addElementDBL(networkInputs,b);
            }else{*/
                addElementDBL(networkInputs,NORMX(a-sx));
                addElementDBL(networkInputs,NORMY(b-sy));
            //}
        }
        
    }
    for(int i = 0; i < NUM_TANK_INPUTS/3; i++){
        if((i >= MAX_TANKS)||(allTanks[i].isActive==0)){
            addElementDBL(networkInputs,RANDOMSYM);
            addElementDBL(networkInputs,RANDOMSYM);
            addElementDBL(networkInputs,-1);
        }else{
            addElementDBL(networkInputs,NORMX(allTanks[i].x));
            addElementDBL(networkInputs,NORMY(allTanks[i].y));
            addElementDBL(networkInputs,1);
        }
    }

    double xOut = NORMX(droneX-sx);
    double yOut = NORMY(droneY-sy);

    for(int i = 0; i< 4; i++){
        double angle = RANDOM*2*PI;
        double c = cos(angle);
        double s = sin(angle);
        
        for(int i = 0; i < NUM_POINT_INPUTS/2;i++){
            double a = networkInputs->values[2*i];
            double b = networkInputs->values[2*i+1];
            networkInputs->values[2*i] = c*a+s*b;
            networkInputs->values[2*i+1] = -s*a+c*b;
        }
        addExample(networkInputs,xOut*c+yOut*s,-xOut*s+yOut*c);

        angle = 2*PI-angle;
        c = cos(angle);
        s = sin(angle);
        for(int i = 0; i < NUM_POINT_INPUTS/2;i++){
            double a = networkInputs->values[2*i];
            double b = networkInputs->values[2*i+1];
            networkInputs->values[2*i] = c*a+s*b;
            networkInputs->values[2*i+1] = -s*a+c*b;
        }
    }
    addExample(networkInputs,xOut,yOut);
}




//fire struct

#define MAX_FIRES MAX_SMOKE_BILLOWS

typedef struct fire{
    int timer;
    int isActive = 0;
    double x;
    double y;
}fire;

fire allFires[MAX_FIRES];

void initFire(fire * thisFire){
    thisFire->timer = 0;
    thisFire->x = 0;
    thisFire->y = 0;
    thisFire->isActive = 0;
}

void newFire(double x, double y, int time){
    newSmokeBillow(x,y,time);
    newDebrisField(x,y,time);
    newImpact(x,y);
    for(int i = 0; i< MAX_FIRES; i++){
        if(!allFires[i].isActive){
            allFires[i].isActive = 1;
            allFires[i].x = x;
            allFires[i].y = y;
            allFires[i].timer = time;

            return;
        }
    }
}

void initFires(){
    for(int i = 0; i< MAX_FIRES; i++){
        initFire(&(allFires[i]));
    }
}

void stepFires(){
    for(int i = 0; i< MAX_FIRES; i++){
        if(allFires[i].isActive){
            allFires[i].timer -= 1;
            if(allFires[i].timer<=0)allFires[i].isActive = 0;
            if(allFires[i].timer%50==0){
                double x = allFires[i].x;
                double y = allFires[i].y;
                newExplosion(x,groundY+50,y);
                newSparkler(x,groundY+10,y);
            }

        }
    }
}

double _optimalityConstant(double x, double y);

int findOptimalTargetIndexVHeight(double myX, double myY, double myHeight);

int findOptimalTargetIndex(double myX, double myY);


int droneHasHitTarget(){
    if(droneTarget==0) return 0;
    double disA = droneX - droneTarget->x;
    double disB = droneY - droneTarget->y;
    if(disA*disA+disB*disB < droneTargetHitRangeSq){
        return 1;
    }
    return 0;
}

void doDroneImpactEvent( double xLoc, double yLoc){
    newExplosion(xLoc,groundY,yLoc);
    newExplosion(xLoc,groundY+baseDims[1],yLoc);
    newExplosion(xLoc+baseDims[0]/2,groundY+baseDims[1],yLoc+baseDims[2]/2);
    newExplosion(xLoc-baseDims[0]/2,groundY+baseDims[1],yLoc-baseDims[2]/2);
    newExplosion(xLoc-baseDims[0]/2,groundY+baseDims[1],yLoc+baseDims[2]/2);
    newExplosion(xLoc+baseDims[0]/2,groundY+baseDims[1],yLoc-baseDims[2]/2);

    newExplosion(xLoc+baseDims[0]/2,groundY+baseDims[1],yLoc);
    newExplosion(xLoc,groundY+baseDims[1],yLoc-baseDims[2]/2);
    newExplosion(xLoc-baseDims[0]/2,groundY+baseDims[1],yLoc);
    newExplosion(xLoc,groundY+baseDims[1],yLoc+baseDims[2]/2);

    /*newImpact(droneTarget->x,droneTarget->y);
    newDebrisField(droneTarget->x,droneTarget->y);
    newSmokeBillow(droneTarget->x,droneTarget->y);*/
}

double misslePower = 2000000;
double droneMissleHitRadius = 35;
double droneMissleHitRadiusSq = droneMissleHitRadius*droneMissleHitRadius;
int wasDroneWasHit(double x, double y, double z){
    if( y < curDroneHoverHeight+groundY)return 0;
    double disA = droneX - x;
    double disB = droneY - z;
    double disSq = (disA*disA+disB*disB);
    if(disSq < droneMissleHitRadiusSq){
        return 1;
    }
    return 0;
}


void newTarget(){
    for(int i = MAX_TANKS-1; i >=0; i--){
        if(allTanks[i].isActive){
            droneTarget = &(allTanks[i]);
            //for testing only
            droneTargetX = droneTarget->x;
            droneTargetY = droneTarget->y;
            return;
        }
    }
    droneTarget = 0;
}




void newMissle(double x, double y, double z, double targX, double targY, double targZ);



double lScalar = 7.0;
double lBaseDims [3] = {8*lScalar,2*lScalar,6*lScalar};
double lTrackDims [3] = {1.5*lScalar,1.5*lScalar,1*lScalar};
double lTrackBackDims [3] = {6*lScalar,1.5*lScalar,0.5*lScalar};
double lPivotDims [3] = {4*lScalar,1.5*lScalar,4*lScalar};
double lTurretDims [3] = {4*lScalar,1.5*lScalar,5*lScalar};
double lTurretBackDis = 1*lScalar;

#define LAUNCHER_SPEED (1)
#define LAUNCHER_TURN_SPEED (0.03)
#define LAUNCHER_HEAD_TURN_SPEED (0.07)
#define LAUNCHER_RECOIL_SPEED (0.3)

#define STEPS_BETWEEN_LAUNCHER_FIRE (600)
#define STEPS_NEEDED_FOR_LAUNCHER_TURN (STEPS_BETWEEN_LAUNCHER_FIRE/4)

#define LAUNCHER_MISSLE_SPEED (400)

#define LAUNCHER_TURRET_RECOIL_AMT (5)
#define LAUNCHER_BODY_RECOIL_AMT (2)
#define LAUNCHER_BODY_TURN_RECOIL_AMT (0.005)


void updateLauncher(missleLauncher * thisLauncher){
    struct object3D * centerCellA = &(thisLauncher->center);
    struct object3D * centerCellB = &(thisLauncher->centerB);
    struct object3D * centerCellC = &(thisLauncher->centerC);
    struct object3D * centerCellD = &(thisLauncher->centerD);
    struct object3D * centerCellE = &(thisLauncher->centerE);
    struct object3D * centerCellF = &(thisLauncher->centerF);
    struct object3D * turret = &(thisLauncher->turret);
    struct object3D * trackL = &(thisLauncher->trackL);
    struct object3D * trackL1 = &(thisLauncher->trackL1);
    struct object3D * trackL2 = &(thisLauncher->trackL2);
    struct object3D * trackL3 = &(thisLauncher->trackL3);
    struct object3D * trackR = &(thisLauncher->trackR);
    struct object3D * trackR1 = &(thisLauncher->trackR1);
    struct object3D * trackR2 = &(thisLauncher->trackR2);
    struct object3D * trackR3 = &(thisLauncher->trackR3);
    struct object3D * pivot = &(thisLauncher->pivot);
    double x = thisLauncher->x;
    double y = thisLauncher->y;

    double baseHeight = lBaseDims[1]+groundY;
    double tankFacing = thisLauncher->facingAngle;

    double aL = cos(tankFacing);
    double bL = sin(tankFacing);

    double a = bL*lBaseDims[2]/4;
    double b = aL*lBaseDims[2]/4;

    double cenX = aL*lBaseDims[0]*0.333333 - a;
    double cenY = bL*lBaseDims[0]*0.333333 + b;

    double cenX2 = aL*lBaseDims[0]*0.333333 + a;
    double cenY2 = bL*lBaseDims[0]*0.333333 - b;

    moveObjectToNewPositon(centerCellA,x-a,baseHeight,y+b);
    rotateObjectToNewPhi(centerCellA,tankFacing*(180/PI));

    moveObjectToNewPositon(centerCellB,x+cenX,baseHeight,y+cenY);
    rotateObjectToNewPhi(centerCellB,tankFacing*(180/PI));

    moveObjectToNewPositon(centerCellC,x-cenX,baseHeight,y-cenY);
    rotateObjectToNewPhi(centerCellC,tankFacing*(180/PI));

    moveObjectToNewPositon(centerCellD,x+a,baseHeight,y-b);
    rotateObjectToNewPhi(centerCellD,tankFacing*(180/PI));

    moveObjectToNewPositon(centerCellE,x+cenX2,baseHeight,y+cenY2);
    rotateObjectToNewPhi(centerCellE,tankFacing*(180/PI));

    moveObjectToNewPositon(centerCellF,x-cenX2,baseHeight,y-cenY2);
    rotateObjectToNewPhi(centerCellF,tankFacing*(180/PI));

    double trackDis = lBaseDims[2]/2+lTrackBackDims[2]/2+1;
    double trackX = bL*trackDis;
    double trackY = aL*trackDis;
    double trackHeight = lTrackBackDims[1]+groundY;

    moveObjectToNewPositon(trackL,x+trackX,trackHeight,y-trackY);
    moveObjectToNewPositon(trackR,x-trackX,trackHeight,y+trackY);
    rotateObjectToNewPhi(trackR,tankFacing*(180/PI));
    rotateObjectToNewPhi(trackL,tankFacing*(180/PI));

    trackDis = lBaseDims[2]/2+lTrackDims[2]/2+1;
    trackX = bL*trackDis;
    trackY = aL*trackDis;
    trackHeight = lTrackDims[1]+groundY;

    double adjX = aL*(1.5*lTrackDims[0]);
    double adjY = bL*(1.5*lTrackDims[0]);

    moveObjectToNewPositon(trackL1,x+trackX,trackHeight,y-trackY);
    moveObjectToNewPositon(trackR1,x-trackX,trackHeight,y+trackY);
    rotateObjectToNewPhi(trackR1,tankFacing*(180/PI));
    rotateObjectToNewPhi(trackL1,tankFacing*(180/PI));

    moveObjectToNewPositon(trackL2,x+trackX-adjX,trackHeight,y-trackY-adjY);
    moveObjectToNewPositon(trackR2,x-trackX-adjX,trackHeight,y+trackY-adjY);
    rotateObjectToNewPhi(trackR2,tankFacing*(180/PI));
    rotateObjectToNewPhi(trackL2,tankFacing*(180/PI));

    moveObjectToNewPositon(trackL3,x+trackX+adjX,trackHeight,y-trackY+adjY);
    moveObjectToNewPositon(trackR3,x-trackX+adjX,trackHeight,y+trackY+adjY);
    rotateObjectToNewPhi(trackR3,tankFacing*(180/PI));
    rotateObjectToNewPhi(trackL3,tankFacing*(180/PI));

    double pivotHeight = lPivotDims[1]+lBaseDims[1]+groundY;
    double turretX = x+aL*turretBackDis;
    double turretY = y+turretBackDis;
    moveObjectToNewPositon(pivot,turretX,pivotHeight,turretY);
    rotateObjectToNewPhi(pivot,tankFacing*(180/PI)+45);

    double turretHeight = lTurretDims[1]+pivotHeight;
    double turretAngle = thisLauncher->turretFacingAnglePhi;
    moveObjectToNewPositon(turret,turretX,turretHeight,turretY);
    rotateObjectToNewPhi(turret,turretAngle*(180/PI));
    double lAngle = thisLauncher->turretFacingAngleYaw;
    rotateObjectToNewTheta(turret,lAngle*(180/PI));


    //rotate to targets
    if((thisLauncher->targetFacingAngle > (thisLauncher->facingAngle + LAUNCHER_TURN_SPEED))){
        thisLauncher->facingAngle += LAUNCHER_TURN_SPEED;
    }else if((thisLauncher->targetFacingAngle < thisLauncher->facingAngle - LAUNCHER_TURN_SPEED)) thisLauncher->facingAngle -= LAUNCHER_TURN_SPEED;

    if((thisLauncher->targetTurretAngle > thisLauncher->turretFacingAnglePhi + LAUNCHER_HEAD_TURN_SPEED)){ 
        thisLauncher->turretFacingAnglePhi += LAUNCHER_HEAD_TURN_SPEED;
    }else if((thisLauncher->targetTurretAngle < thisLauncher->turretFacingAnglePhi - LAUNCHER_HEAD_TURN_SPEED)){
        thisLauncher->turretFacingAnglePhi -= LAUNCHER_HEAD_TURN_SPEED;
    }else if(thisLauncher->targetTurretAngle != thisLauncher->turretFacingAnglePhi ){
        thisLauncher->turretFacingAnglePhi = thisLauncher->targetTurretAngle;
    }


    if((thisLauncher->targetTurretAngleYaw > thisLauncher->turretFacingAngleYaw + LAUNCHER_HEAD_TURN_SPEED)){ 
        thisLauncher->turretFacingAngleYaw += LAUNCHER_HEAD_TURN_SPEED;
    }else if((thisLauncher->targetTurretAngleYaw < thisLauncher->turretFacingAngleYaw - LAUNCHER_HEAD_TURN_SPEED)){ 
        thisLauncher->turretFacingAngleYaw -= LAUNCHER_HEAD_TURN_SPEED;
    }else if(thisLauncher->targetTurretAngleYaw != thisLauncher->turretFacingAngleYaw ){
        thisLauncher->turretFacingAngleYaw = thisLauncher->targetTurretAngleYaw;
    }

    if( (abs(thisLauncher->targetX - thisLauncher->x) > LAUNCHER_SPEED) || (abs(thisLauncher->targetY - thisLauncher->y) > LAUNCHER_SPEED)){
        thisLauncher->x -= LAUNCHER_SPEED*cos(thisLauncher->facingAngle);
        thisLauncher->y -= LAUNCHER_SPEED*sin(thisLauncher->facingAngle);
        double angle = atan2((y-thisLauncher->targetY),(x-thisLauncher->targetX));
        thisLauncher->targetFacingAngle = angle;
    }

    thisLauncher->missleTimer ++;
    if(thisLauncher->missleTimer>STEPS_BETWEEN_LAUNCHER_FIRE - STEPS_NEEDED_FOR_LAUNCHER_TURN){
        int optIndex = findOptimalTargetIndex(x,y);
        double targX = predictedXs[optIndex];
        double targY = predictedZs[optIndex];
        double targXDis = targX - x;
        double targYDis = groundY+curDroneHoverHeight;
        double targZDis = targY - y;
        double targDis = sqrt(targXDis*targXDis+targYDis*targYDis+targZDis*targZDis);
        targXDis/=targDis;
        targYDis/=targDis;
        targZDis/=targDis;

        double rPrime = sqrt(targXDis*targXDis+targZDis*targZDis);

        thisLauncher->targetTurretAngle = atan2(targZDis,targXDis)-PI;
        thisLauncher->targetTurretAngleYaw = atan2(rPrime,targYDis);
        if(thisLauncher->targetTurretAngleYaw < -PI/2)thisLauncher->targetTurretAngleYaw += PI;
        if(thisLauncher->targetTurretAngleYaw > PI/2)thisLauncher->targetTurretAngleYaw -= PI;
    }if(thisLauncher->missleTimer == STEPS_NEEDED_FOR_LAUNCHER_TURN){
        thisLauncher->targetTurretAngle = thisLauncher->targetFacingAngle;
        thisLauncher->targetTurretAngleYaw = PI/2;
    }else if((thisLauncher->missleTimer > STEPS_BETWEEN_LAUNCHER_FIRE)&&(!droneIsDead)){
        int optIndex = findOptimalTargetIndex(x,y);
        double targX = predictedXs[optIndex];
        double targY = predictedZs[optIndex];
        thisLauncher->missleTimer = 0;
        double a1 = aL*lTurretDims[0]/2+bL*lTurretDims[1]/2;
        double b1 = bL*lTurretDims[0]/2-aL*lTurretDims[1]/2;
        double c1 = cos(lAngle)*lTurretDims[0]/2;
        double targH = curDroneHoverHeight;
        if(droneIsDead) targH = droneHoverHeight;
        newMissle(turretX-a1,turretHeight+c1,turretY-b1,targX,targH,targY);
        newExplosion(turretX-a1,turretHeight+c1,turretY-b1);
    }

}


void constructMissleLauncher(missleLauncher * thisLauncher){
    uint32_t colorBase = getColorCode(255,207, 205, 200);
    uint32_t colorTrack = getColorCode(255,30,30,25);
    uint32_t colorTrackBack = getColorCode(255,90,90,85);
    uint32_t colorTop = getColorCode(255,100,100,75);
    uint32_t colorPivot = getColorCode(255,153, 146, 130);

    

    //make boxes first
    struct object3D * centerCellA = &(thisLauncher->center);
    constructCubeObject(
        centerCellA,
        lBaseDims[0]/3,lBaseDims[1],lBaseDims[2]/2,
        0,0,0,
        colorBase
    );
    addObject(centerCellA,currentScene);

    struct object3D * centerCellB = &(thisLauncher->centerB);
    constructCubeObject(
        centerCellB,
        lBaseDims[0]/3,lBaseDims[1],lBaseDims[2]/2,
        0,0,0,
        colorBase
    );
    addObject(centerCellB,currentScene);

    struct object3D * centerCellC = &(thisLauncher->centerC);
    constructCubeObject(
        centerCellC,
        lBaseDims[0]/3,lBaseDims[1],lBaseDims[2]/2,
        0,0,0,
        colorBase
    );
    addObject(centerCellC,currentScene);

    struct object3D * centerCellD = &(thisLauncher->centerD);
    constructCubeObject(
        centerCellD,
        lBaseDims[0]/3,lBaseDims[1],lBaseDims[2]/2,
        0,0,0,
        colorBase
    );
    addObject(centerCellD,currentScene);

    struct object3D * centerCellE = &(thisLauncher->centerE);
    constructCubeObject(
        centerCellE,
        lBaseDims[0]/3,lBaseDims[1],lBaseDims[2]/2,
        0,0,0,
        colorBase
    );
    addObject(centerCellE,currentScene);

    struct object3D * centerCellF = &(thisLauncher->centerF);
    constructCubeObject(
        centerCellF,
        lBaseDims[0]/3,lBaseDims[1],lBaseDims[2]/2,
        0,0,0,
        colorBase
    );
    addObject(centerCellF,currentScene);

    //make boxes first
    struct object3D * turret = &(thisLauncher->turret);
    constructCubeObject(
        turret,
        lTurretDims[0],lTurretDims[1],lTurretDims[2],
        0,0,0,
        colorTop
    );
    addObject(turret,currentScene);

    struct object3D * trackL = &(thisLauncher->trackL);
    constructCubeObject(
        trackL,
        lTrackBackDims[0],lTrackBackDims[1],lTrackBackDims[2],
        0,0,0,
        colorTrackBack
    );
    addObject(trackL,currentScene);

    struct object3D * trackL1 = &(thisLauncher->trackL1);
    constructCubeObject(
        trackL1,
        lTrackDims[0],lTrackDims[1],lTrackDims[2],
        0,0,0,
        colorTrack
    );
    addObject(trackL1,currentScene);

    struct object3D * trackL2 = &(thisLauncher->trackL2);
    constructCubeObject(
        trackL2,
        lTrackDims[0],lTrackDims[1],lTrackDims[2],
        0,0,0,
        colorTrack
    );
    addObject(trackL2,currentScene);

    struct object3D * trackL3 = &(thisLauncher->trackL3);
    constructCubeObject(
        trackL3,
        lTrackDims[0],lTrackDims[1],lTrackDims[2],
        0,0,0,
        colorTrack
    );
    addObject(trackL3,currentScene);


    struct object3D * trackR = &(thisLauncher->trackR);
    constructCubeObject(
        trackR,
        lTrackBackDims[0],lTrackBackDims[1],lTrackBackDims[2],
        0,0,0,
        colorTrackBack
    );
    addObject(trackR,currentScene);

    struct object3D * trackR1 = &(thisLauncher->trackR1);
    constructCubeObject(
        trackR1,
        lTrackDims[0],lTrackDims[1],lTrackDims[2],
        0,0,0,
        colorTrack
    );
    addObject(trackR1,currentScene);

    struct object3D * trackR2 = &(thisLauncher->trackR2);
    constructCubeObject(
        trackR2,
        lTrackDims[0],lTrackDims[1],lTrackDims[2],
        0,0,0,
        colorTrack
    );
    addObject(trackR2,currentScene);

    struct object3D * trackR3 = &(thisLauncher->trackR3);
    constructCubeObject(
        trackR3,
        lTrackDims[0],lTrackDims[1],lTrackDims[2],
        0,0,0,
        colorTrack
    );
    addObject(trackR3,currentScene);

    struct object3D * pivot = &(thisLauncher->pivot);
    constructCubeObject(
        pivot,
        lPivotDims[0],lPivotDims[1],lPivotDims[2],
        0,0,0,
        colorPivot
    );
    rotateObjectToNewPhi(pivot,PI/2);
    addObject(pivot,currentScene);



    //translate to negative y to hide particles
    moveObjectToNewPositon(centerCellA,0,-groundY,0);
    moveObjectToNewPositon(centerCellB,0,-groundY,0);
    moveObjectToNewPositon(centerCellC,0,-groundY,0);
    moveObjectToNewPositon(turret,0,-groundY,0);
    moveObjectToNewPositon(trackL,0,-groundY,0);
    moveObjectToNewPositon(trackL1,0,-groundY,0);
    moveObjectToNewPositon(trackL2,0,-groundY,0);
    moveObjectToNewPositon(trackL3,0,-groundY,0);
    moveObjectToNewPositon(trackR,0,-groundY,0);
    moveObjectToNewPositon(trackR1,0,-groundY,0);
    moveObjectToNewPositon(trackR2,0,-groundY,0);
    moveObjectToNewPositon(trackR3,0,-groundY,0);
    moveObjectToNewPositon(pivot,0,-groundY,0);
}

void initAllLaunchers(){
    for(int i = 0; i < MAX_LAUNCHERS; i++){
        allLaunchers[i].x = 0;
        allLaunchers[i].y = 0;
        allLaunchers[i].facingAngle = -0.9*PI/2;
        allLaunchers[i].turretFacingAnglePhi = -0.4*PI/2;
        allLaunchers[i].turretFacingAngleYaw = 0.4*PI/2;
        allLaunchers[i].isActive = 0;
        allLaunchers[i].targetFacingAngle = allLaunchers[i].facingAngle;
        allLaunchers[i].targetTurretAngle = allLaunchers[i].turretFacingAnglePhi;
        allLaunchers[i].missleTimer = 0;
        allLaunchers[i].targetTurretAngleYaw = allLaunchers[i].turretFacingAngleYaw;
        constructMissleLauncher(&(allLaunchers[i]));
    }
}


#define MAX_MISSLES (6)
void stepLaunchers(){
    for(int i = 0; i < MAX_MISSLES; i++){
        if(allLaunchers[i].isActive) updateLauncher(&(allLaunchers[i]));
    }
}

int newMissleLauncher(double x, double y){
    for(int i = 0; i < MAX_MISSLES; i++){
        if(!allLaunchers[i].isActive){

            allLaunchers[i].x = x;
            allLaunchers[i].y = y;
            allLaunchers[i].isActive = 1;
            allLaunchers[i].targetX = allLaunchers[i].x;
            allLaunchers[i].targetY = allLaunchers[i].y;
            //allLaunchers[i].currentTurretBackX = 0;
            //allLaunchers[i].currentTurretBackZ = 0;

            return i;
        }
    }
    return -1;
}

void hideMissleLauncher(missleLauncher* thisLauncher){

    struct object3D * centerCellA = &(thisLauncher->center);
    struct object3D * centerCellB = &(thisLauncher->centerB);
    struct object3D * centerCellC = &(thisLauncher->centerC);
    struct object3D * centerCellD = &(thisLauncher->centerD);
    struct object3D * centerCellE = &(thisLauncher->centerE);
    struct object3D * centerCellF = &(thisLauncher->centerF);
    struct object3D * turret = &(thisLauncher->turret);
    struct object3D * pivot = &(thisLauncher->pivot);
    struct object3D * trackL = &(thisLauncher->trackL);
    struct object3D * trackL1 = &(thisLauncher->trackL1);
    struct object3D * trackL2 = &(thisLauncher->trackL2);
    struct object3D * trackL3 = &(thisLauncher->trackL3);
    struct object3D * trackR = &(thisLauncher->trackR);
    struct object3D * trackR1 = &(thisLauncher->trackR1);
    struct object3D * trackR2 = &(thisLauncher->trackR2);
    struct object3D * trackR3 = &(thisLauncher->trackR3);
    //translate to negative y to hide particles
    moveObjectToNewPositon(centerCellA,0,-groundY,0);
    moveObjectToNewPositon(centerCellB,0,-groundY,0);
    moveObjectToNewPositon(centerCellC,0,-groundY,0);
    moveObjectToNewPositon(centerCellD,0,-groundY,0);
    moveObjectToNewPositon(centerCellE,0,-groundY,0);
    moveObjectToNewPositon(centerCellF,0,-groundY,0);
    moveObjectToNewPositon(turret,0,-groundY,0);
    moveObjectToNewPositon(pivot,0,-groundY,0);
    moveObjectToNewPositon(trackL,0,-groundY,0);
    moveObjectToNewPositon(trackL1,0,-groundY,0);
    moveObjectToNewPositon(trackL2,0,-groundY,0);
    moveObjectToNewPositon(trackL3,0,-groundY,0);
    moveObjectToNewPositon(trackR,0,-groundY,0);
    moveObjectToNewPositon(trackR1,0,-groundY,0);
    moveObjectToNewPositon(trackR2,0,-groundY,0);
    moveObjectToNewPositon(trackR3,0,-groundY,0);
    thisLauncher->isActive = 0;
}


#define MISSLE_MAX_TIME (500)

typedef struct missle{

    object3D light;
    object3D top;
    object3D bottom;

    double x;
    double y;
    double z;

    double velX;
    double velY;
    double velZ;

    double targetX;
    double targetY;
    double targetZ;

    int isActive;

    int maxTimer;

} missle;


missle missles [MAX_MISSLES];

double missleBodySize = 10;
double missleLightSize = 6;

double missleAccel = 15;


double _optimalityConstant(double x, double y, double height){
    return sqrt((2/missleAccel)*sqrt(height*height+x*x+y*y));
}

int findOptimalTargetIndexVHeight(double myX, double myY, double myHeight);
int findOptimalTargetIndex(double myX, double myY);

int findOptimalTargetIndexVHeight(double myX, double myY, double myHeight){
    double minError =  100000;
    double minTime = 0;
    int minIndex = 0;
    for(int i = 0; i < NUM_PREDICTIONS; i++){
        double time = STEP_BETWEEN_LOG*animationDeltaTimeStep*(i+1);
        double xDis = myX - predictedXs[i];
        double yDis = myY - predictedZs[i];
        double t = abs(_optimalityConstant(xDis,yDis,myHeight) - time);
        if(t < minError){
            minTime = time;
            minIndex = i;
            minError = t;
        }
    }
    return minIndex;
}

int findOptimalTargetIndex(double myX, double myY){
    double myHeight = groundY+curDroneHoverHeight - (lTurretDims[0]/4 + lTurretDims[1]+lPivotDims[1]+lBaseDims[1]+groundY);
    double minError =  100000;
    double minTime = 0;
    int minIndex = 0;
    for(int i = 0; i < NUM_PREDICTIONS; i++){
        double time = STEP_BETWEEN_LOG*animationDeltaTimeStep*i;
        double xDis = myX - predictedXs[i];
        double yDis = myY - predictedZs[i];
        double t = abs(_optimalityConstant(xDis,yDis,myHeight) - time);
        if(t < minError){
            minTime = time;
            minIndex = i;
            minError = t;
        }
    }
    return minIndex;
}




void clearMissle(missle * thisMissle){
    thisMissle->isActive = 0;
    moveObjectToNewPositon(&(thisMissle->top),0,-groundY,0);
    moveObjectToNewPositon(&(thisMissle->bottom),0,-groundY,0);
    moveObjectToNewPositon(&(thisMissle->light),0,-groundY,0);
}

void initMissles(){

    uint32_t colorLight = getColorCode(255,255,90,10);
    uint32_t colorBody = getColorCode(255,180,180,180);
    uint32_t colorBodyB = getColorCode(255,120,120,120);

    for(int i = 0; i < MAX_MISSLES; i++){

        missles[i].velX = 0;
        missles[i].velY = 0;
        missles[i].velZ = 0;
        missles[i].x = 0;
        missles[i].y = 0;
        missles[i].z = 0;
        missles[i].targetX = 0;
        missles[i].targetY = groundY+curDroneHoverHeight;
        missles[i].targetZ = 0;
        missles[i].isActive = 0;
        missles[i].maxTimer = 0;


        object3D * light = &(missles[i].light);
        object3D * top = &(missles[i].top);
        object3D * bottom = &(missles[i].bottom);

        constructCubeObject(
            light,
            missleLightSize,missleLightSize,missleLightSize,
            0,0,0,
            colorLight
        );
        addObject(light,currentScene);

        constructCubeObject(
            top,
            missleBodySize,missleBodySize,missleBodySize,
            0,0,0,
            colorBodyB
        );
        addObject(top,currentScene);

        constructCubeObject(
            bottom,
            missleBodySize,missleBodySize,missleBodySize,
            0,0,0,
            colorBody
        );
        addObject(bottom,currentScene);

        clearMissle(&(missles[i]));
    }
}



double fireParticleSpeedMult = 2;
double ejectParticleChance = 0.3;

void updateMissle( missle * thisMissle,double timeStep){

    //updateMesh
    double disToEnd = missleBodySize;
    double disToLight = missleBodySize/2 + missleLightSize/2;

    double x = thisMissle->x;
    double y = thisMissle->y;
    double z = thisMissle->z;

    double xDis = thisMissle->velX;
    double yDis = thisMissle->velY;
    double zDis = thisMissle->velZ;
    double velMag = sqrt(xDis*xDis+yDis*yDis+zDis*zDis);
    if(velMag < 0.1){
        yDis = 0.1;
        velMag = 0.1;
    }
    xDis /= velMag;
    yDis /= velMag;
    zDis /= velMag;

    moveObjectToNewPositon(&(thisMissle->top),x-xDis*disToEnd,y-yDis*disToEnd,z-zDis*disToEnd);
    moveObjectToNewPositon(&(thisMissle->bottom),x,y,z);
    moveObjectToNewPositon(&(thisMissle->light),x+xDis*disToLight,y+yDis*disToLight,z+zDis*disToLight);

    //update kinematics
    thisMissle->x += thisMissle->velX * timeStep;
    thisMissle->y += thisMissle->velY * timeStep;
    thisMissle->z += thisMissle->velZ * timeStep;

    double targXDis = thisMissle->targetX - x;
    double targYDis = thisMissle->targetY - y;
    double targZDis = thisMissle->targetZ - z;
    double targDis = sqrt(targXDis*targXDis+targYDis*targYDis+targZDis*targZDis);
    
    targXDis/=targDis;
    targYDis/=targDis;
    targZDis/=targDis;

    double velXAdj = (2*targXDis-xDis);
    double velYAdj = (2*targYDis-yDis);
    double velZAdj = (2*targZDis-zDis);

    thisMissle->velX += missleAccel*velXAdj*timeStep;
    thisMissle->velY += missleAccel*velYAdj*timeStep;
    thisMissle->velZ += missleAccel*velZAdj*timeStep;

    if(RANDOM <= ejectParticleChance){
        newExplosionParticle(x,y,z,\
            -thisMissle->velX*(1+0.1*RANDOMSYM)*fireParticleSpeedMult,\
            -thisMissle->velY*(1+0.1*RANDOMSYM)*fireParticleSpeedMult,\
            -thisMissle->velZ*fireParticleSpeedMult);
    }

    thisMissle->maxTimer -= 1;

    if((thisMissle->maxTimer==0)||wasDroneWasHit(x,y,z)||droneIsDead){

        double effectivePower = 50;
        double disA = droneX-x;
        double disB = droneY-z;
        double radSq = disA*disA+disB*disB;
        double rad = sqrt(radSq);
        disA /= rad;
        disB /= rad;

        if((!droneIsDead)&&wasDroneWasHit(x,y,z)){
            droneWasHit = 1;
        }else{
            effectivePower = misslePower/radSq;
        }
        if(effectivePower > 50) effectivePower = 50;

        newExplosion(x,y,z);
        newExplosion(x+explosionParticleMedianSize,y,z);
        newExplosion(x-explosionParticleMedianSize,y,z);
        newExplosion(x,y,z+explosionParticleMedianSize);
        newExplosion(x,y,z-explosionParticleMedianSize);

        
        droneXVelocity += disA*effectivePower;
        droneYVelocity += disB*effectivePower;

        clearMissle(thisMissle);
    }else if(!droneIsDead){
        double dy = (groundY + curDroneHoverHeight) - thisMissle->y;
        int optIndex = findOptimalTargetIndexVHeight(x,z,dy);
        thisMissle->targetX = predictedXs[optIndex];
        thisMissle->targetZ = predictedZs[optIndex];
    }

    

}

void newMissle(double x, double y, double z, double targX, double targY, double targZ){
    for(int i = 0; i < MAX_MISSLES; i++){
        if(!missles[i].isActive){

            missles[i].x = x;
            missles[i].y = y;
            missles[i].z = z;

            missles[i].targetX = targX;
            missles[i].targetY = groundY+targY;
            missles[i].targetZ = targZ;


            missles[i].velX = 0;
            missles[i].velY = 0;
            missles[i].velZ = 0;

            missles[i].isActive = 1;
            missles[i].maxTimer = MISSLE_MAX_TIME;
            return;
        }
    }
}

void stepMissles(double timeStep){
    for(int i = 0; i < MAX_MISSLES; i++){
        if(missles[i].isActive){
            updateMissle(&(missles[i]),timeStep);
        }
    }
}

void * trainFunc(void * arg);

#include <semaphore.h>
sem_t trainingFlagSem;

void initTankPlacement(){
    newTank(100,100);
    newTank(-100,50);
    newTank(-10,-150);
    newTank(-150,-150);

    newMissleLauncher(100,-120);
    newTarget();
}

void reconstructGround(){
    int linearIndex = 0;
    for(int i = 0; i < _meshXLength; i++){
        for(int k = 0; k < _meshYLength; k++){
            double prob = RANDOM;
            uint32_t color  = getColorForProbability(prob);
            struct object3D * cellObj = (cells[linearIndex]);

            reconstructCubeObject(cellObj,cellSize,cellSize,cellSize,color);

            cells[linearIndex] = cellObj;
            linearIndex+=1;
        
        }
    }
}



void startGame(struct scene3D * scene, struct screen3D * screen){
    currentScene = scene;
    myWindow = screen;
    sunTheta = 0;
    intTimeStep = 0;


    setNewCameraPositionAndAngle(scene,0,0,0,0,0,40);
    double v[3] = {0,5,-5};
    double scalar = 80;
    relativelyMoveCameraPositionAndAngle(currentScene,scalar*v[0],scalar*v[1],scalar*v[2],0,0,0);

    initEnvironment(1,1,
            40,40,
            0.01,1);

    cells = new struct object3D * [_meshXLength*_meshYLength];

    initSmokeBillows();
    initExplosionParticles();
    initDebris();
    initAllTanks();
    initMissles();
    initAllLaunchers();
    initFires();

    startNetwork();
    


    //construct ground first
    int linearIndex = 0;
    for(int i = 0; i < _meshXLength; i++){
        for(int k = 0; k < _meshYLength; k++){
            double x = -_meshXLength/2*cellSize + cellSize/2+i*cellSize;
            double y = -_meshYLength/2*cellSize + cellSize/2+k*cellSize;
            double prob = RANDOM;
            uint32_t color  = getColorForProbability(prob);

            struct object3D * cellObj = new struct object3D;
            constructCubeObject(
                cellObj,
                cellSize,cellSize,cellSize,
                x,100,y,
                color
            );
            addObject(cellObj,currentScene);

            cells[linearIndex] = cellObj;
            linearIndex+=1;
        
        }
    }

    constructDrone();

    //newSmokeBillow(0,0);
    //newSmokeBillow(150,0);
    //newSmokeBillow(-150,-150);
    //newSmokeBillow(-100,50);

    //newImpact(0,0);
    //newImpact(150,0);
    //newImpact(-150,-150);
    //newImpact(-100,50);

    //newDebrisField(0,0);
    //newDebrisField(150,0);
    //newDebrisField(-150,-150);
    //newDebrisField(-100,50);

    initTargetMarker();

    initTankPlacement();

    //newFire(150,0);
    //newFire(-150,-150);
    

    /*newTank(100,100);
    newTank(-100,100);
    newTank(-100,-100);
    newTank(100,-100);*/

    sem_init(&trainingFlagSem, 0, 1);
    addPosition(droneY,droneX);
    pthread_create(&networkThread, NULL, trainFunc, NULL);


}


int newTrainingFlag = 0;
int waitCounter = 0;
int stop = 0;

#pragma clang optimize off
void * trainFunc(void * arg){
    while(!stop){
        if(gamePaused)continue;

        sem_wait(&trainingFlagSem);
        newTrainingFlag = 0;
        sem_post(&trainingFlagSem);

        if(intTimeStep>750){
            while(!stop){
                int n = 4;
                for(int j = 0; j < n; j++){
                    trainFor(NUM_EXAMPLES,(NUM_EXAMPLES/n)*j);
                    fillPredictions();
                }
                if((gameOver)||(gamePaused)){
                    break;
                }
            }
            
        }
    }
}
#pragma clang optimize on

void startTimeStep(){
    if(!gameHasStarted){

    }
    if(gamePaused)return;

    //flag trianing to start
    sem_wait(&trainingFlagSem);
    newTrainingFlag = 1;
    sem_post(&trainingFlagSem);

    
}

int adjLs [10] = {0,1,2,3,4,5,6,6,7,7};

double windAdj = 0;
double adjDir = 0.01;

void middleTimeStep(){
    if(gamePaused)return;

    /*rotateObjectToNewTheta(sunObject,sunTheta);
    sunTheta += 3.5;
    if(sunTheta>=360) sunTheta = 0;
    rotateObjectToNewPhi(sunObject,sunPhi);
    sunPhi += 3.5;
    if(sunPhi>=360) sunPhi = 0;
    double timeAngle = (worldTime/2400)*(2*PI);
    sunY = sunRadius*std::sin(timeAngle);
    sunZ = sunRadius*std::cos(timeAngle);
    moveObjectToNewPositon(sunObject,sunX,sunY,sunZ);
    worldTime += 1;
    if(worldTime>2400) worldTime = 0;*/

    int mulA = 1;
    if(intTimeStep%40 > 20)mulA = -1;
    int lsIndex = intTimeStep%10;
    if(intTimeStep%20>10) lsIndex = 10 - lsIndex;
    //relativelyMoveCameraPositionAndAngle(currentScene,0,0,0,mulA*0.0025*adjLs[lsIndex],0,0);
    //setDroneLocation(mulA*0.5*adjLs[lsIndex],mulA*0.25*adjLs[lsIndex]);
    updateDroneStep(animationDeltaTimeStep);
    stepParticles(animationDeltaTimeStep);
    stepMissles(animationDeltaTimeStep);
    stepLaunchers();
    stepAllSmoke();
    stepDebrisParticles();
    stepTanks();
    stepFires();
    stepTargetMarker();
    stepPathMarkers();
    stepButtons();

    windAdj += adjDir;
    if(windAdj > 30) adjDir *= -1;
    if(windAdj < -30) adjDir *= -1;
    windAngle = windAngle0 + windAdj;

    //allTanks[0].facingAngle+=0.01;
    //allLaunchers[0].facingAngle-=0.01;
    
}

void endTimeStep(){
    if(gamePaused)return;
    intTimeStep ++;
    curTimeStep += animationDeltaTimeStep;
    if(curTimeStep > maxTimeSteps){
        curTimeStep = 0;
    }
    if(intTimeStep==750){
        newMessage("","WARNING: Hostile AI Active\n",300);
    }

    if(intTimeStep%20==0){
        //newExplosion(droneX,200,droneY);
    }
}



void restartGame(){
    resetPoints();
    for(int i = 0; i < MAX_TANKS; i++){
        tank * thisTank = &(allTanks[i]);
        hideTank(thisTank);
        thisTank->isActive = 0;
    }

    for(int i = 0; i < MAX_MISSLES; i++){
        missle * thisMissle = &(missles[i]);
        clearMissle(thisMissle);
        thisMissle->isActive = 0;
    }

    for(int i = 0; i < MAX_LAUNCHERS; i++){
        missleLauncher * launcher = &(allLaunchers[i]);
        hideMissleLauncher(launcher);
        launcher->isActive = 0;
    }

    for(int i = 0; i < MAX_SMOKE_BILLOWS; i++){
        isActiveSmokeCloud[i] = 0;
        for(int j = 0; j < MAX_CUBES_PER_SMOKE; j++){ 
            moveObjectToNewPositon(&(smokeCubes[i*MAX_CUBES_PER_SMOKE+j]),0,-groundY,0);
        }
    }

    for(int i = 0; i < MAX_DEBRIS; i++){
        debrisTimer[i] = 0;
        double adj = 4*debrisMedianSize;
        moveObjectToNewPositon(&(debrisObj[i]),0,groundY-adj,0);
    }

    for(int i = 0; i < MAX_EXPLOSION_PARTICLES; i++){
        if(explosionParticleActive[i]){
            explosionParticleActive[i] = 0;
            moveObjectToNewPositon(&(explosionParticles[i]),0,-groundY,0);
        }
    }

    for(int i = 0; i < MAX_FIRES; i++){
        allFires[i].isActive = 0;
        allFires[i].timer = 0;
    }

    initTankPlacement();

    droneIsDead = 0;
    droneWasHit = 0;
    droneX = DRONE_START_X;
    droneY = DRONE_START_Y;
    droneHeightVelocity = 0;
    curDroneHoverHeight = droneHoverHeight;
    droneXVelocity = 0;
    droneYVelocity = 0;

    for(int i = 0 ; i < NUM_PREDICTIONS; i++){
        nextOutputs->values[2*i] = 0;
        nextOutputs->values[2*i+1] = 0;
    }

    reconstructGround();
    restartNetwork();

}

#endif