
#ifndef SYMB_TREE_STRUCT_H
#define SYMB_TREE_STRUCT_H

struct nodeLedger;
struct symbolicNodeVector;
struct doubleVector;


typedef struct symbolicTree{

    int numInputs;
    int numOutputs;
    struct symbolicNode * * inputNodes;
    struct symbolicNode * * outputNodes;

    //holds all weights
    struct symbolicNodeVector * weightVector;
    //holds all biases
    struct symbolicNodeVector * biasVector;
    //
    double biasLearningRate;
    //
    double weightLearningRate;
    //holds ledger for tree
    struct nodeLedger * myLedger;
    //holds temporary symbolic node vector to be used within fucnitons, avoids repeated allocation
    struct symbolicNodeVector * functionVec;
    struct doubleVector * functionDVecA;
    struct doubleVector * functionDVecB;

}symbolicTree;

extern double baseBiasLR;
extern double baseWeightLR;

#define WEIGHT_INIT (1)

#define INIT_FUNC(n) (1/pow(3,n+1))
#define BIAS_INIT INIT_FUNC(j)




symbolicTree * newSymbolicTree(int numInputs, int numOutputs);

void deleteSymbolicTree(symbolicTree *);

//resolves tree output by direct recursion, doesn't optimize for speed
//      send in array of doubles for inputs, assumed to be length = num of inputs
double simpleResolveOutput( struct symbolicTree * tree, double * inputList, int outputIndex);

void generateFullyConnectedLayer(struct symbolicTree * input,int index, int numNodes);

//generates input and output nuerons
void generateInputsAndOutputs(struct symbolicTree * tree);

//print tree
void printTree(struct symbolicTree * tree, int layers);

//set layer's weights
void setLayerOutWeightsLs(struct symbolicTree * tree, struct doubleVector * inputWeights, int layerIndex);

//set layer's bias
void setLayerBiasLs(struct symbolicTree * tree, struct doubleVector * inputBias, int layerIndex);

void printTreeConnections(struct symbolicTree * tree);

//train weights based on expected input, with single run
//      send in array of doubles for inputs, assumed to be length = num of inputs
//      send in array of doubles for expected, assumed to be length = num of outputs
void simpleTrainOnOutputParrellel(struct symbolicTree * tree, double * inputList, double * expectedOutputList);

//calculates error for example
//      send in array of doubles for inputs, assumed to be length = num of inputs
//      send in array of doubles for expected, assumed to be length = num of outputs
double simpleErrorCalculation(struct symbolicTree * tree, double * inputList, double * expectedOutputList);

//calculates error for example without recalculating
//      send in array of doubles for inputs, assumed to be length = num of inputs
//      send in array of doubles for expected, assumed to be length = num of outputs
double shallowErrorCalculation(struct symbolicTree * tree, double * inputList, double * expectedOutputList);


//train weights based on expected input, with single run, using ledger to reduce computations (memoization)
//      send in array of doubles for inputs, assumed to be length = num of inputs
//      send in array of doubles for expected, assumed to be length = num of outputs
void ledgerTrainOnOutputParrellel(struct symbolicTree * tree, double * inputList, double * expectedOutputList);

//resolves tree output without additional computation
double shallowResolveOutput(struct symbolicTree * tree, int outputIndex);

#endif