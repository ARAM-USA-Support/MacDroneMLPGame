

#ifndef TRACK_SYM_C
#define TRACK_SYM_C

#define IS_SHALLOW

#include "trackSymbolic.h"

#include <stdio.h>
#include <stdlib.h>
#include <math.h>

#include "trackSymbolic_DifferentiableFunctions.h"
#include "trackSymbolic_Node.h"
#include "trackSymbolic_functions.h"
#include "trackSymbolic_runner.h"
#include "trackSymbolic_doubleVector.h"
#include "trackSymbolic_symbolicNodeVector.h"
#include "trackSymbolic_ledger.h"


int numInputs = NUM_INPUTS;
int numOutputs = 2;

double lastError = 1000;
double lastPoints = 1;
double points = 0;
int tanksKilled = 0;
int lives = 3;
void addPoints(){
    tanksKilled ++;
    points += lastPoints;
    lastPoints *= 1.25;
}
void logDroneDeath(){
    lives -= 1;
}

//for generating synthetic data
#define RANDOMDBL (((double)rand())/RAND_MAX)

double xPattern(double xIn, double yIn, double zIn){
    if(xIn > 2*(yIn + zIn)) return zIn + yIn;
    if(xIn < yIn + zIn) return xIn - yIn;
    return 0;
}
double yPattern(double xIn, double yIn, double zIn){
    if(2*xIn + yIn*yIn > (yIn + zIn)) return zIn + yIn*yIn;
    if(yIn > xIn + zIn) return xIn*xIn - yIn;
    return 0;
}
double zPattern(double xIn, double yIn, double zIn){
    if(xIn > 2*(yIn + zIn)) return (zIn + yIn)*(xIn - yIn);
    return yIn + zIn + xIn;
}


int curUsedIndex;
int curReplaceIndex;

doubleVector * inputsVec;
doubleVector * outputsVec;
doubleVector * nextOutputs;
void initExamplesVect(){
    inputsVec = newDoubleVector();
    outputsVec = newDoubleVector();
    nextOutputs = newDoubleVector();
    curUsedIndex = 0;
    curReplaceIndex = 0;
    for(int i = 0; i < NUM_EXAMPLES*NUM_INPUTS; i++){
        addElementDBL(inputsVec,0);
    }
    for(int i = 0; i < NUM_EXAMPLES*2; i++){
        addElementDBL(outputsVec,0);
    }
    for(int i = 0; i < 2*NUM_PREDICTIONS; i++){
        addElementDBL(nextOutputs,0);
    }
}

//assumes double vector is correct size
void addExample(doubleVector * exampleIn, double xOut, double yOut){
    if(exampleIn->occupied < NUM_INPUTS)return;
    
    int iA = NUM_INPUTS*curReplaceIndex;
    int iB = 2*curReplaceIndex;
    for(int i = 0; i < NUM_INPUTS; i++){
        inputsVec->values[iA + i] = exampleIn->values[i];
    }

    outputsVec->values[iB] = xOut;
    outputsVec->values[iB+1] = yOut;

    /*for(int i = 0; i < NUM_INPUTS/2; i++){
        printf("[In %i: %f Y: %f",i,inputsVec->values[iA + 2*i],inputsVec->values[iA + 2*i+1]);
        if(i!=NUM_INPUTS/2-1)printf("] , ");
        else printf("]");
    }
    printf("\n");
    printf("Added Example Xout: %f Yout: %f\n",outputsVec->values[iB],outputsVec->values[iB+1]);*/

    if(curUsedIndex < NUM_EXAMPLES) curUsedIndex++;
    curReplaceIndex ++;
    if(curReplaceIndex >= NUM_EXAMPLES) curReplaceIndex = 0;
}

symbolicTree * mainTree;
doubleVector * weightsVec = 0;

double Xavier(int in, int out){
    return sqrt(6.0/(in+out));
}

#define BIAS_START (0.0000005)

void startNetwork(){
    initializeStaticDifferientiableFunctions();
    mainTree = newSymbolicTree(numInputs,numOutputs);
    symbolicNodeCurrentChar = SYMBNODEMINCHAR;
    symbolicNodeCurrentID = 0;
    int layerSizes [3] = {12,14,2};
    generateInputsAndOutputs(mainTree); 
    //printTreeConnections(mainTree);
    generateFullyConnectedLayer(mainTree,0,layerSizes[0]);
    generateFullyConnectedLayer(mainTree,0,layerSizes[1]);
    //printTreeConnections(mainTree);
    //generateFullyConnectedLayer(mainTree,0,layerSizes[2]);
    
    //printTreeConnections(mainTree);
    if(weightsVec==0)weightsVec = newDoubleVector();
    for(int i = 0; i < 900; i++){
        addElementDBL(weightsVec,0.15*(-1 + 2*RANDOMDBL));
    }
    //start ledger
    startLedger(mainTree);

    for(int i = 0; i < 900; i++){
        addElementDBL(weightsVec,0.15*(-1 + 2*RANDOMDBL));
    }
    setLayerOutWeightsLs(mainTree,weightsVec,4);
    clearDoubleVector(weightsVec);
    for(int i = 0; i < 900; i++){
        addElementDBL(weightsVec,Xavier(layerSizes[2],2)*(-1 + 2*RANDOMDBL));
    }
    setLayerOutWeightsLs(mainTree,weightsVec,3);
    clearDoubleVector(weightsVec);
    for(int i = 0; i < 900; i++){
        addElementDBL(weightsVec,Xavier(layerSizes[1],layerSizes[2])*(-1 + 2*RANDOMDBL));
    }
    setLayerOutWeightsLs(mainTree,weightsVec,2);
    clearDoubleVector(weightsVec);
    for(int i = 0; i < 900; i++){
        addElementDBL(weightsVec,Xavier(layerSizes[0],layerSizes[1])*(-1 + 2*RANDOMDBL));
    }
    setLayerOutWeightsLs(mainTree,weightsVec,1);
    clearDoubleVector(weightsVec);
    for(int i = 0; i < 900; i++){
        addElementDBL(weightsVec,Xavier(NUM_POINT_INPUTS,layerSizes[0])*(-1 + 2*RANDOMDBL));
    }
    setLayerOutWeightsLs(mainTree,weightsVec,0);
    clearDoubleVector(weightsVec);
    for(int i = 0; i < 900; i++){
        addElementDBL(weightsVec,BIAS_START*(-1 + 2*RANDOMDBL));
    }
    setLayerBiasLs(mainTree, weightsVec, 0);
    clearDoubleVector(weightsVec);
    for(int i = 0; i < 900; i++){
        addElementDBL(weightsVec,BIAS_START*(-1 + 2*RANDOMDBL));
    }
    setLayerBiasLs(mainTree, weightsVec, 1);
    clearDoubleVector(weightsVec);
    for(int i = 0; i < 900; i++){
        addElementDBL(weightsVec,BIAS_START*(-1 + 2*RANDOMDBL));
    }
    setLayerBiasLs(mainTree, weightsVec, 2);
    clearDoubleVector(weightsVec);
    for(int i = 0; i < 900; i++){
        addElementDBL(weightsVec,BIAS_START*(-1 + 2*RANDOMDBL));
    }
    setLayerBiasLs(mainTree, weightsVec, 3);
    clearDoubleVector(weightsVec);
    for(int i = 0; i < 900; i++){
        addElementDBL(weightsVec,BIAS_START*(-1 + 2*RANDOMDBL));
    }
    setLayerBiasLs(mainTree, weightsVec, 4);
    clearDoubleVector(weightsVec);
    for(int i = 0; i < 900; i++){
        addElementDBL(weightsVec,BIAS_START*(-1 + 2*RANDOMDBL));
    }
    setLayerBiasLs(mainTree, weightsVec, 5);
    clearDoubleVector(weightsVec);
    initExamplesVect();
    deleteDoubleVector(weightsVec);
    weightsVec=0;
}

void fillPredictions(){
    NUM_PREDICTIONS;
    double inputList [NUM_INPUTS];
    int curIndex = curReplaceIndex - 1;
    if(curIndex < 0){
        curIndex = NUM_EXAMPLES-1;
    }
    for(int j = 0; j < NUM_INPUTS; j++){
        inputList[j] = inputsVec->values[NUM_INPUTS*curIndex+j];
        //printf("Input %f\n",inputList[j]);

    }
    double netOutputList [2];
    for(int i = 0; i< NUM_PREDICTIONS;i++){
        #ifdef IS_SHALLOW
        //updateLedger(mainTree->myLedger, mainTree, inputList);
        for(int j = 0; j < NUM_INPUTS; j++){
            mainTree->inputNodes[j]->values->values[0] = inputList[j];
        }
        refillLedger(mainTree);
        netOutputList[0] = shallowResolveOutput(mainTree,0);
        netOutputList[1] = shallowResolveOutput(mainTree,1);
        double x1 = inputList[0];
        double y1 = inputList[1];
        inputList[0] = 0;
        inputList[1] = 0;
        for(int i = NUM_INPUTS/2 -1; i > 0; i--){
            inputList[2*i] = inputList[2*i-2] - netOutputList[0];
            inputList[2*i+1] = inputList[2*i-1] - netOutputList[1];
        }
        inputList[0] = x1+netOutputList[0];
        inputList[1] = y1+netOutputList[1];
        nextOutputs->values[2*i] =  netOutputList[0];
        nextOutputs->values[2*i+1] =  netOutputList[1];
        /*for(int i = 0; i < NUM_INPUTS/2; i++){
            printf("[In %i: %f Y: %f",i,inputList[2*i],inputList[2*i+1]);
            if(i!=NUM_INPUTS/2-1)printf("] , ");
            else printf("]");
        }
        printf("\n");
        printf("Predicted X: %f Y: %f\n",netOutputList[0],netOutputList[1]);*/
        #endif
    }

}

void trainFor(int numTrained, int start){
    
    
    double inputList [NUM_INPUTS];
    double outputList [2];

    //#define PRINT_EX

    int totalTrainingNum = mainTree->biasVector->occupied + mainTree->weightVector->occupied;

    double avgError = 0;
    int curIndex = curReplaceIndex;
    double lastErrorM = 100;
    int numInARow = 0;
    int lastMovement = 1;
    int lastMovementB = 1;
    for(int i = 0; i < numTrained; i++){
        curIndex --;
        start --;
        if(curIndex < 0){
            curIndex = curUsedIndex-1;
        }
        if(start>0)continue;
        
        for(int j = 0; j < NUM_INPUTS; j++){
            inputList[j] = inputsVec->values[NUM_INPUTS*curIndex+j];
        }
        for(int j = 0; j < 2; j++){
            outputList[j] = outputsVec->values[2*curIndex+j];
        }
        double error = 0;
        double netOutputList [2];

        #ifndef IS_SHALLOW
        #ifdef PRINT_EX
        netOutputList[0] = simpleResolveOutput(mainTree,inputList,0);
        netOutputList[1] = simpleResolveOutput(mainTree,inputList,1);
        netOutputList[2] = simpleResolveOutput(mainTree,inputList,2);
        error = simpleErrorCalculation(mainTree,inputList,outputList);
        #endif
        #endif

        #ifdef IS_SHALLOW
        #ifdef PRINT_EX
        updateLedger(mainTree->myLedger,mainTree,inputList);
        netOutputList[0] = shallowResolveOutput(mainTree,0);
        netOutputList[1] = shallowResolveOutput(mainTree,1);
        netOutputList[2] = shallowResolveOutput(mainTree,2);
        error = shallowErrorCalculation(mainTree,inputList,outputList);
        #endif
        #endif

        #ifdef PRINT_EX
        printf("A [%f, %f, %f] -> [%f, %f, %f] : [%f, %f, %f] Error %f\n",
            inputList[0],inputList[1],inputList[2],
            netOutputList[0],netOutputList[1],netOutputList[2],
            outputList[0],outputList[1],outputList[2],error
        );
        #endif

        
        #ifndef IS_SHALLOW
        simpleTrainOnOutputParrellel(mainTree,inputList,outputList);

        netOutputList[0] = simpleResolveOutput(mainTree,inputList,0);
        netOutputList[1] = simpleResolveOutput(mainTree,inputList,1);
        netOutputList[2] = simpleResolveOutput(mainTree,inputList,2);
        error = simpleErrorCalculation(mainTree,inputList,outputList);
        #endif

        /*for(int i = 0; i < NUM_INPUTS/2; i++){
            printf("[In %i: %f Y: %f",i,inputList[2*i],inputList[2*i+1]);
            if(i!=NUM_INPUTS/2-1)printf("] , ");
            else printf("]");
        }*/

        #ifdef IS_SHALLOW
        ledgerTrainOnOutputParrellel(mainTree,inputList,outputList);
        //updateLedger(mainTree->myLedger,mainTree,inputList);
        netOutputList[0] = shallowResolveOutput(mainTree,0);
        netOutputList[1] = shallowResolveOutput(mainTree,1);
        error = shallowErrorCalculation(mainTree,inputList,outputList);
        //printf("\n");
        //printf("Trained [Predicted X: %f Y: %f] [Expected X: %f Y: %f]\n",netOutputList[0],netOutputList[1],outputList[0],outputList[1]);
        #endif

        /*if(lastErrorM<=error){
            numInARow /= 2;
        }else{
            numInARow += 1;
            if(numInARow == 3){
                lastMovement  = -1;
            }
            if(numInARow == 6){
                lastMovementB = -1;
            }
            if(numInARow == 9){
                lastMovement  = 1;
            }
            if(numInARow == 12){
                numInARow = 0;
                lastMovementB = 1;
            }
            if(lastMovement<0){
                mainTree->weightLearningRate *= 0.999;
            }else{
                mainTree->weightLearningRate *= 1.001;
            }
            if(lastMovementB<0){
                mainTree->biasLearningRate *= 0.999;
            }else{
                mainTree->biasLearningRate *= 1.001;
            }
        }
        if(mainTree->biasLearningRate > baseBiasLR)mainTree->biasLearningRate = baseBiasLR;
        if(mainTree->biasLearningRate < baseBiasLR*0.000001)mainTree->biasLearningRate = baseBiasLR*0.000001;
        if(mainTree->weightLearningRate > baseWeightLR)mainTree->weightLearningRate = baseWeightLR;
        if(mainTree->weightLearningRate < baseWeightLR*0.000001)mainTree->biasLearningRate = baseWeightLR*0.000001;*/


        lastErrorM = error;
        avgError += error;
        #ifdef PRINT_EX
        printf("B [%f, %f, %f] -> [%f, %f, %f] : [%f, %f, %f] Error %f\n",
            inputList[0],inputList[1],inputList[2],
            netOutputList[0],netOutputList[1],netOutputList[2],
            outputList[0],outputList[1],outputList[2],error
        );
        #endif
        

    }
    avgError /= numTrained;
    printf("[Trained ( %i params) X (%i examples) X (3 outputs)] : Error: %f\n",totalTrainingNum,numTrained,avgError);
    lastError = avgError;
}

void printNetwork(){
    printTree(mainTree,5);
}


void deleteNetwork(){
    deleteSymbolicTree(mainTree);
    mainTree = 0;
}
#endif