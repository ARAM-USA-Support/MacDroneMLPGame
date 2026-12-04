
#ifndef TRACK_SYM_H
#define TRACK_SYM_H
void startNetwork();
void deleteNetwork();
void restartNetwork();
struct doubleVector;
extern struct doubleVector * nextOutputs;
extern double lastError;
extern double points;
extern int tanksKilled;
extern int lives;
void addPoints();
void resetPoints();
void logDroneDeath();
//assumes double vector is correct size
void addExample(doubleVector * exampleIn, double xOut, double yOut);
void trainFor(int numTrained, int start);
void initExamplesVect();
void fillPredictions();
void printNetwork();


#define NUM_TANK_INPUTS (0)
#define NUM_POINT_INPUTS (14)
#define NUM_INPUTS (NUM_TANK_INPUTS+NUM_POINT_INPUTS)
#define NUM_PREDICTIONS (15)
#define NUM_EXAMPLES (200)

#endif