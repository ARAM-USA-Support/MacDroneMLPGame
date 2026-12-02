#include "trackSymbolic_runner.h"
#include "trackSymbolic_symbolicNodeVector.h"
#include "trackSymbolic_functions.h"
#include "trackSymbolic_DifferentiableFunctions.h"
#include <stdlib.h>
#include "trackSymbolic_doubleVector.h"
#include "trackSymbolic_Node.h"
#include "trackSymbolic_ledger.h"


double baseBiasLR = 0.000001;
double baseWeightLR = 0.000025;


symbolicTree * newSymbolicTree(int numInputs, int numOutputs){
    symbolicTree * output = (symbolicTree *)malloc(sizeof(symbolicTree));
    output->numInputs = numInputs;
    output->numOutputs = numOutputs;
    output->inputNodes = (struct symbolicNode **)malloc(sizeof(struct symbolicNode *)*numInputs);
    output->outputNodes = (struct symbolicNode **)malloc(sizeof(struct symbolicNode *)*numOutputs);
    output->weightVector = newSymbolicNodeVector();
    output->biasVector = newSymbolicNodeVector();
    output->biasLearningRate = baseBiasLR;
    output->weightLearningRate = baseWeightLR;
    for(int i = 0; i < numInputs; i++){
        output->inputNodes[i] = 0;
    }
    for(int i = 0; i < numOutputs; i++){
        output->outputNodes[i] = 0;
    }

    output->myLedger = newNodeLedger();

    output->functionVec = newSymbolicNodeVector();
    output->functionDVecA = newDoubleVector();
    output->functionDVecB = newDoubleVector();

    return output;
}


void deleteSymbolicTree(struct symbolicTree * input){
    if(input->numInputs != 0) free(input->inputNodes);
    if(input->numOutputs != 0) free(input->outputNodes);
    deleteSymbolicNodeVector(input->weightVector);
    deleteSymbolicNodeVector(input->biasVector);
    deleteNodeLedger(input->myLedger);
    //deleteSymbolicNodeVector(input->allNodesStorageVector);
    deleteSymbolicNodeVector(input->functionVec);
    deleteDoubleVector(input->functionDVecA);
    deleteDoubleVector(input->functionDVecB);
    free(input);
}


//resolves tree output by direct recursion, doesn't optimize for speed
//      send in array of doubles for inputs, assumed to be length = num of inputs
double simpleResolveOutput(struct symbolicTree * tree, double * inputList, int outputIndex){
    if(outputIndex >= tree->numOutputs) return 0;
    for(int i = 0; i < tree->numInputs; i++){
        if(tree->inputNodes[i]->values->occupied==0){
            addElementDBL(tree->inputNodes[i]->values,inputList[i]);
        }else{
            tree->inputNodes[i]->values->values[0] = inputList[i];
        }
    }
    //resolve node here
    return simpleResolveNode(tree->outputNodes[outputIndex]);
}

//resolves tree output without additional computation
double shallowResolveOutput(struct symbolicTree * tree, int outputIndex){
    return tree->outputNodes[outputIndex]->lastStandardReturn;
}


void _addNewUniqueNodeToVector(symbolicNodeVector * vec, struct symbolicNode * thisNode, int targetLayer ){
    //if we're not at the target layer, progress one connection down
    if(targetLayer !=0){
        int numConnections = thisNode->nextNodes->occupied;
        symbolicNodeVector * connectionVec = thisNode->nextNodes;
        for(int i = 0; i < numConnections; i++){
            struct symbolicNode * connectionNode = elementAt(connectionVec,i);
            if(connectionNode->nextNodes->occupied > 0){
                struct symbolicNode * phaseNode = elementAt(connectionNode->nextNodes,0);
                if(phaseNode->nextNodes->occupied > 0){
                    struct symbolicNode * nueronNode = elementAt(phaseNode->nextNodes,0);
                    _addNewUniqueNodeToVector(vec,nueronNode,targetLayer - 1);
                }
            }
        }
        return;
    }

    //otherwise if we're at the end add this node if not already present
    if(isElementPresent(vec,thisNode)) return;

    addElement(vec,thisNode);
}

void _deletePhaseWeights(symbolicNode * phaseNode, symbolicTree * tree){

    int p = phaseNode->previousNodes->occupied;
    for(int r = p-1; r >= 0 ; r--){

        //first grab weight from phase
        symbolicNode * otherConnection = elementAt(phaseNode->previousNodes,r);
        printf("At previous connection %i ",p-r);
        printID(otherConnection);
        printf("\n");

        //next grab attached neuron -> delete this weight from the outputs
        int k = otherConnection->previousNodes->occupied;
        for(int j = k - 1; j >= 0; j--){
            symbolicNode * nueronNode = elementAt(otherConnection->previousNodes,j);
            deleteElement(nueronNode->nextNodes,otherConnection);
        }

        //now delete this weight from the inputs of phase
        deleteElement(phaseNode->previousNodes,otherConnection);

        //now delete this weight from the weights list of the tree
        deleteElement(tree->weightVector,otherConnection);

        printf("deleting old weight, now there's %i weights\n",tree->weightVector->occupied);

        //lastly delete the weight itself
        deleteSymbolicNode(otherConnection);

    }
}

void _deleteNueronPhase(symbolicNode * nueron, symbolicTree * tree){
    int p = nueron->previousNodes->occupied;
    for(int r = p-1; r >= 0 ; r--){

        //first grab phase from nueron
        symbolicNode * phaseNode = elementAt(nueron->previousNodes,r);
        printf("At previous phase %i ",p-r);
        printID(phaseNode);
        printf("\n");

        //next delete the weights attached to this phase
        _deletePhaseWeights(phaseNode,tree);
        

        //now delete this bias from the inputs of nueron
        deleteElement(nueron->previousNodes,phaseNode);

        //now delete this phase from the biases list of the tree
        deleteElement(tree->biasVector,phaseNode);

        //lastly delete the phase/bias itself
        deleteSymbolicNode(phaseNode);

    }
}

void _deleteOutputConnections(symbolicNode * thisNueron, symbolicTree * tree){
    int numConnections = thisNueron->nextNodes->occupied;
    symbolicNodeVector * connectionVec = thisNueron->nextNodes;
    for(int i = 0; i < numConnections; i++){
        printf("At connection %i ",i+1);
        symbolicNode * connectionNode = elementAt(connectionVec,i);
        printID(connectionNode);
        printf("\n");
        if(connectionNode->nextNodes->occupied > 0){
            printf("At connection phase ");
            symbolicNode * phaseNode = elementAt(connectionNode->nextNodes,0);
            printID(phaseNode);
            printf("\n");
            if(phaseNode->nextNodes->occupied > 0){
                printf("At next nueron ");
                symbolicNode * nueronNode = elementAt(phaseNode->nextNodes,0);
                printID(nueronNode);
                printf("\n");
                printf("At next nueron inputs size : %i \n",phaseNode->previousNodes->occupied);
                deleteElement(nueronNode->previousNodes,phaseNode);
                //deleteElement(phaseNode->nextNodes,nueronNode);
                printf("At next nueron new inputs size : %i \n",phaseNode->previousNodes->occupied);
            }

            int skip = 0;
            int p = phaseNode->previousNodes->occupied;
            for(int r = 0; r < p - skip; r++){
                symbolicNode * otherConnection = elementAt(phaseNode->previousNodes,skip);
                if(otherConnection == connectionNode){
                    skip += 1;
                    otherConnection = elementAt(phaseNode->previousNodes,skip);
                    if(skip + r >= p) break;
                }
                printf("At previous connection %i ",r + skip);
                printID(otherConnection);
                printf("\n");
                //deleteElementAt(phaseNode->previousNodes,skip);

                if(otherConnection->previousNodes->occupied>0){
                    //deleteElement(otherConnection->previousNodes->nodes[0]->nextNodes,otherConnection);
                }

                //deleteElement(tree->weightVector,otherConnection);
                //deleteSymbolicNode(otherConnection);
            }
            //deleteElement(phaseNode->previousNodes,connectionNode);
            deleteElement(tree->weightVector,connectionNode);
            deleteElement(tree->biasVector,phaseNode);
            //deleteElement(phaseNode->nextNodes,connectionNode);
            //deleteSymbolicNode(phaseNode);
        }

        deleteElement(connectionNode->previousNodes,thisNueron);
        deleteSymbolicNode(connectionNode);
    }


    for(int i = 0; i < numConnections; i++){
        deleteElementAt(connectionVec,0);
    }
    return;
}

void _fillVectorWithLayer(symbolicNodeVector * vec, symbolicTree * tree, int targetLayer){
    for(int i = 0; i < tree->numInputs;i++){
        _addNewUniqueNodeToVector(vec,tree->inputNodes[i],targetLayer);
    }
}

//generates new fully connected layer, at index position
//          ie: if network has 4 layers, (2 hidden, 2 input/output):
//              then index 0 places layer in between input and first hidden
//                   index 1 places layer in middle of existing hidden layers
//                   index 2 places layer after last existing hidden layer
void generateFullyConnectedLayer(symbolicTree * input,int index, int numNuerons){


    //prepare list of nodes in previous layer
    //first we count the number of unique nodes reachable in last layer
    symbolicNodeVector * previousLayerVector = newSymbolicNodeVector();
    _fillVectorWithLayer(previousLayerVector,input,index);
    //now we count the number of unique nodes reachable in next layer
    symbolicNodeVector * nextLayerVector = newSymbolicNodeVector();
    _fillVectorWithLayer(nextLayerVector,input,index+1);


    //cut existing connections
    /*for(int i = previousLayerVector->occupied - 1; i >= 0; i--){
        printf("Cutting connection of node %i - in layer %i\n",i+1,index);
        symbolicNode * nueron = previousLayerVector->nodes[i];
        _deleteOutputConnections(nueron,input);
        printf("Finished cutting connection of node %i - in layer %i\n",i+1,index);
    }*/
    for(int i = nextLayerVector->occupied - 1; i >= 0; i--){
        //printf("Cutting connection to node %i - in layer %i\n",i+2,index);
        symbolicNode * nueron = nextLayerVector->nodes[i];
        _deleteNueronPhase(nueron,input);
        //printf("Finished cutting connection to node %i - in layer %i\n",i+1,index);
    }



    //now generate the nodes neccisary for our nuerons
    symbolicNodeVector * newNuerons = newSymbolicNodeVector();

    //Nueron : N( [x1,x2,x3,...], [w1,w2,w3,...], b)
    // = N( [[x1,w1] , [x2,w2] , [x3,y3] , ... ], b)
    // N[ (last nueron * weight)+()+()+b) ]
    for(int i = 0; i < numNuerons; i++){

        //create nueron phase, add bias
        symbolicNode * nueronPhase = newSymbolicNode();
        addElementDBL(nueronPhase->values,INIT_FUNC(i));
        nueronPhase->nodeType = ADD;
        addElement(input->biasVector,nueronPhase);

        //create nueron itself
        symbolicNode * nueron = newSymbolicNode();
        nueron->nodeType = FUNCTION;
        nueron->derivativeStruct = &diffTanh;
        //add phase to nueron
        addInputNode(nueron,nueronPhase);
        

        //for each previous node we need to add a weight and connection
        for(int j = 0; j < previousLayerVector->occupied; j++){

            //grab last neuron
            symbolicNode * previousNueron = elementAt(previousLayerVector,j);

            //initialize nueron for connection/weight
            symbolicNode * connectionNode = newSymbolicNode();
            connectionNode->nodeType = MULTIPLY;
            addElement(input->weightVector,connectionNode);
            //printf("Input: adding new weight, now there's %i weights\n",input->weightVector->occupied);

            //initalize weight value
            addElementDBL(connectionNode->values,(( (double)i ) / numNuerons));

            //add previous layer node to connection
            addInputNode(connectionNode,previousNueron);

            //add connection to nueron phase
            addInputNode(nueronPhase,connectionNode);
        }

        //add nueron to new nueron's list
        addElement(newNuerons,nueron);
    }

    //link to next nodes
        //fist initialize phases
    for(int j = 0; j < nextLayerVector->occupied; j++){
        //create nueron phase, add bias
        symbolicNode * nueronPhase = newSymbolicNode();
        addElementDBL(nueronPhase->values,INIT_FUNC(j));
        nueronPhase->nodeType = ADD;
        addInputNode(nextLayerVector->nodes[j],nueronPhase);


        addElement(input->biasVector,nueronPhase);

        //add phase to nueron
        //addElement(nextLayerVector->nodes[j]->previousNodes,nueronPhase);

    }

        //now link
    for(int k = 0; k < newNuerons->occupied; k++){
        symbolicNode * newNueron = newNuerons->nodes[k];
            
        //for each previous node we need to add a weight and connection
        for(int j = 0; j < nextLayerVector->occupied; j++){

            symbolicNode * nueron = elementAt(nextLayerVector,j);
            symbolicNode * nueronPhase = elementAt(nueron->previousNodes,0);

            //initialize nueron for connection/weight
            symbolicNode * connectionNode = newSymbolicNode();
            connectionNode->nodeType = MULTIPLY;
            addElement(input->weightVector,connectionNode);
            //printf("Output: adding new weight, now there's %i weights\n",input->weightVector->occupied);

            //initalize weight value
            addElementDBL(connectionNode->values,WEIGHT_INIT);

            //add previous layer node to connection
            addInputNode(connectionNode,newNueron);

            //add connection to nueron phase
            addInputNode(nueronPhase,connectionNode);
        }
    }


    //free memory
    deleteSymbolicNodeVector(previousLayerVector);
    deleteSymbolicNodeVector(nextLayerVector);
    deleteSymbolicNodeVector(newNuerons);

    //printf("Freed memory\n");
}

//deletes nodes from symbolic tree
void deleteSymbolicTreeNodes(){

}


//generates input and output nuerons
void generateInputsAndOutputs(symbolicTree * tree){
    for(int i = 0; i < tree->numInputs; i++){
        tree->inputNodes[i] = newSymbolicNode();
        tree->inputNodes[i]->nodeType = ADD;
    }

    for(int i = 0; i < tree->numOutputs; i++){
        tree->outputNodes[i] = newSymbolicNode();
        tree->outputNodes[i]->nodeType = ADD;
    }

    //in order for connected layer to create new layer, we need only one fully connected node
    for(int i = 0; i < tree->numOutputs; i++){
        symbolicNode * tempA = newSymbolicNode();
        symbolicNode * tempPhase = newSymbolicNode();
        addInputNode(tempA,tree->inputNodes[0]);
        addInputNode(tempPhase,tempA);
        addInputNode(tree->outputNodes[i],tempPhase);
    }
}

//print tree
void printTree(symbolicTree * tree, int layers){
    for(int i = 0; i < layers; i++){
        printf("***(");
        symbolicNodeVector * vec = tree->functionVec;
        clearSymbolicNodeVector(vec);
        _fillVectorWithLayer(vec,tree,i);
        for(int j = 0; j < vec->occupied; j++){
            printID(vec->nodes[j]);
            printf(" : %f ",simpleResolveNode(vec->nodes[j]));
            printf(",");
        }
        printf("\n");
    }
}

//set layer's weights
void setLayerOutWeightsLs(symbolicTree * tree, doubleVector * inputWeights, int layerIndex){

    symbolicNodeVector * vec = tree->functionVec;
    clearSymbolicNodeVector(vec);

    _fillVectorWithLayer(vec,tree,layerIndex);

    int masterVectorIndex = 0;

    for(int j = 0; j < vec->occupied; j++){
        symbolicNode * thisNeuron = vec->nodes[j];
        for(int i = 0; i < thisNeuron->nextNodes->occupied; i++){
            symbolicNode * outterConnection  = thisNeuron->nextNodes->nodes[i];

            if(outterConnection->values->occupied == 0) addElementDBL(outterConnection->values,-0.999);

            double newWeightVal = WEIGHT_INIT;
            if(masterVectorIndex < inputWeights->occupied){
                newWeightVal = inputWeights->values[masterVectorIndex];
            }


            /*printf("layer %d | neuron %d -> conn %d (", layerIndex, j, i);
            printID(outterConnection);
            printf("): idx=%d/%d old=%g new=%g\n",
                masterVectorIndex, inputWeights->occupied,
                outterConnection->values->values[0], newWeightVal);*/
            
            outterConnection->values->values[0] = newWeightVal;

            masterVectorIndex ++;
        }
    }
}


//set layer's bias
void setLayerBiasLs(symbolicTree * tree, doubleVector * inputBias, int layerIndex){

    symbolicNodeVector * vec = tree->functionVec;
    clearSymbolicNodeVector(vec);

    _fillVectorWithLayer(vec,tree,layerIndex);

    int masterVectorIndex = 0;

    for(int j = 0; j < vec->occupied; j++){
        symbolicNode * thisNeuron = vec->nodes[j];
        if(thisNeuron->previousNodes->occupied==0)continue;
        symbolicNode * phase  = thisNeuron->previousNodes->nodes[0];

        double newBiasVal = BIAS_INIT;
        if(masterVectorIndex < inputBias->occupied){
            newBiasVal = inputBias->values[masterVectorIndex];
        }
        
        phase->values->values[0] = newBiasVal;
        masterVectorIndex ++;
    }
}

//train weights based on expected input, with single run
//      send in array of doubles for inputs, assumed to be length = num of inputs
//      send in array of doubles for expected, assumed to be length = num of outputs
void simpleTrainOnOutputParrellel(symbolicTree * tree, double * inputList, double * expectedOutputList){

    for(int i = 0; i < tree->numInputs; i++){
        if(tree->inputNodes[i]->values->occupied==0){
            addElementDBL(tree->inputNodes[i]->values,inputList[i]);
        }else{
            tree->inputNodes[i]->values->values[0] = inputList[i];
        }
    }

    #define EXPECTEDDIF(expected,actual) (expected - actual)
    double * actualOutputs = (double *)malloc(sizeof(double)*tree->numOutputs);
    for(int i = 0; i < tree->numOutputs; i++){
        actualOutputs[i] = EXPECTEDDIF(expectedOutputList[i],simpleResolveNode(tree->outputNodes[i]));
    }

    //double * biasDers = (double *)malloc(sizeof(double)*tree->biasVector->occupied);
    doubleVector * biasDers = tree->functionDVecA;
    clearDoubleVector(biasDers);
    for(int i = 0; i < tree->biasVector->occupied; i++){
        symbolicNode * biasNode = tree->biasVector->nodes[i];

        double change = 0;
        for(int k = 0; k < tree->numOutputs; k++){
            /*printf("getting bias derivative %i - %p\n",k,biasNode);
            printID(biasNode);
            printf("\n");*/
            double derivativeValue = simpleResolveNodeDerivative(tree->outputNodes[k],biasNode);
            double b = actualOutputs[k] * tree->biasLearningRate;
            change += derivativeValue*b;
        }
        
        addElementDBL(biasDers,change);
    }

    //double * weightDers = (double *)malloc(sizeof(double)*tree->weightVector->occupied);
    doubleVector * weightDers = tree->functionDVecB;
    clearDoubleVector(weightDers);
    for(int i = 0; i < tree->weightVector->occupied; i++){

        symbolicNode * weightNode = tree->weightVector->nodes[i];

        double change = 0;
        for(int k = 0; k < tree->numOutputs; k++){
            double derivativeValue = simpleResolveNodeDerivative(tree->outputNodes[k],weightNode);
            double b = actualOutputs[k] * tree->weightLearningRate;
            change += derivativeValue*b;
        }
        addElementDBL(weightDers,change);
    }
    
    //printf("Done with generating net outputs\n");

    for(int i = 0; i < tree->biasVector->occupied; i++){
        symbolicNode * biasNode = tree->biasVector->nodes[i];
        biasNode->values->values[0] += biasDers->values[i];
    }

    for(int i = 0; i < tree->weightVector->occupied; i++){
        symbolicNode * weightNode = tree->weightVector->nodes[i];
        weightNode->values->values[0] += weightDers->values[i];
    }

    free(actualOutputs);
}

//calculates error for example
//      send in array of doubles for inputs, assumed to be length = num of inputs
//      send in array of doubles for expected, assumed to be length = num of outputs
double simpleErrorCalculation(symbolicTree * tree, double * inputList, double * expectedOutputList){

    for(int i = 0; i < tree->numInputs; i++){
        if(tree->inputNodes[i]->values->occupied==0){
            addElementDBL(tree->inputNodes[i]->values,inputList[i]);
        }else{
            tree->inputNodes[i]->values->values[0] = inputList[i];
        }
    }

    #define EXPECTEDDIF(expected,actual) (expected - actual)
    double out = 0;
    for(int i = 0; i < tree->numOutputs; i++){
        double a = 0;
        a = EXPECTEDDIF(expectedOutputList[i],simpleResolveNode(tree->outputNodes[i]));
        a *= a;
        out += a;
    }
    return out;
}


//calculates error for example without recalculating
//      send in array of doubles for inputs, assumed to be length = num of inputs
//      send in array of doubles for expected, assumed to be length = num of outputs
double shallowErrorCalculation(symbolicTree * tree, double * inputList, double * expectedOutputList){

    for(int i = 0; i < tree->numInputs; i++){
        if(tree->inputNodes[i]->values->occupied==0){
            addElementDBL(tree->inputNodes[i]->values,inputList[i]);
        }else{
            tree->inputNodes[i]->values->values[0] = inputList[i];
        }
    }

    #define EXPECTEDDIF(expected,actual) (expected - actual)
    double out = 0;
    for(int i = 0; i < tree->numOutputs; i++){
        double a = 0;
        a = EXPECTEDDIF(expectedOutputList[i],shallowResolveNode(tree->outputNodes[i]));
        a *= a;
        out += a;
    }
    return out;
}


//train weights based on expected input, with single run, using ledger to reduce computations (memoization)
//      send in array of doubles for inputs, assumed to be length = num of inputs
//      send in array of doubles for expected, assumed to be length = num of outputs
void ledgerTrainOnOutputParrellel(symbolicTree * tree, double * inputList, double * expectedOutputList){

    nodeLedger * ledger = tree->myLedger;

    for(int i = 0; i < tree->numInputs; i++){
        if(tree->inputNodes[i]->values->occupied==0){
            addElementDBL(tree->inputNodes[i]->values,inputList[i]);
        }else{
            tree->inputNodes[i]->values->values[0] = inputList[i];
        }
        //fillLedger(ledger,tree->inputNodes[i]);
    }
    
    //reclaculate ledger based on inputs
    refillLedger(tree);
    //updateLedger(ledger,tree,inputList);

    #define EXPECTEDDIF(expected,actual) (expected - actual)
    double * actualOutputs = (double *)malloc(sizeof(double)*tree->numOutputs);
    for(int i = 0; i < tree->numOutputs; i++){
        double a = shallowResolveNode(tree->outputNodes[i]);
        actualOutputs[i] = EXPECTEDDIF(expectedOutputList[i],a);
        //actualOutputs[i]*=(0.5+abs(a)/2)*actualOutputs[i]*actualOutputs[i]*actualOutputs[i]*actualOutputs[i];
    }

    //double * biasDers = (double *)malloc(sizeof(double)*tree->biasVector->occupied);
    doubleVector * biasDers = tree->functionDVecA;
    clearDoubleVector(biasDers);
    
    for(int i = 0; i < tree->biasVector->occupied; i++){
        symbolicNode * biasNode = tree->biasVector->nodes[i];

        double change = 0;
        for(int k = 0; k < tree->numOutputs; k++){
            /*printf("getting bias derivative %i - %p\n",k,biasNode);
            printID(biasNode);
            printf("\n");*/
            double derivativeValue = shallowResolveNodeDerivative(tree->outputNodes[k],biasNode,ledger);
            double b = actualOutputs[k] * tree->biasLearningRate;
            change += derivativeValue*b;
        }
        addElementDBL(biasDers,change);

        //now reclalculate ledger
        //fillLedger(ledger,biasNode);
    }

    //double * weightDers = (double *)malloc(sizeof(double)*tree->weightVector->occupied);
    doubleVector * weightDers = tree->functionDVecB;
    clearDoubleVector(weightDers);
    for(int i = 0; i < tree->weightVector->occupied; i++){

        symbolicNode * weightNode = tree->weightVector->nodes[i];

        double change = 0;
        for(int k = 0; k < tree->numOutputs; k++){
            double derivativeValue = shallowResolveNodeDerivative(tree->outputNodes[k],weightNode,ledger);
            double b = actualOutputs[k] * tree->weightLearningRate;
            change += derivativeValue*b;
        }
        addElementDBL(weightDers,change);

        //now reclalculate ledger
        //fillLedger(ledger,weightNode);
    }
    
    //printf("Done with generating net outputs\n");

    for(int i = 0; i < tree->biasVector->occupied; i++){
        symbolicNode * biasNode = tree->biasVector->nodes[i];
        biasNode->values->values[0] += biasDers->values[i];
    }

    for(int i = 0; i < tree->weightVector->occupied; i++){
        symbolicNode * weightNode = tree->weightVector->nodes[i];
        weightNode->values->values[0] += weightDers->values[i];
    }

    free(actualOutputs);
}

























///##############################
#define MAX_TRACE_DEPTH 64

static const char * _nodeTypeStr(symbolicNode * node){
    if(node->nodeType == ADD) return "ADD";
    if(node->nodeType == MULTIPLY) return "MUL";
    if(node->nodeType == FUNCTION) return "FUNC";
    return "UNKNOWN";
}

static int _vecContainsNode(symbolicNodeVector * vec, symbolicNode * target){
    for(int i = 0; i < vec->occupied; i++){
        if(vec->nodes[i] == target) return 1;
    }
    return 0;
}

static int _findInNodeArray(symbolicNode ** arr, int count, symbolicNode * target){
    for(int i = 0; i < count; i++){
        if(arr[i] == target) return i;
    }
    return -1;
}

static void _printBranchPrefix(int depth, int isLast[]){
    for(int i = 1; i < depth; i++){
        printf("%s", isLast[i] ? "    " : "|   ");
    }
    if(depth > 0){
        printf("%s", isLast[depth] ? "`-- " : "|-- ");
    }
}

static void _printOriginTrace(
    symbolicTree * tree,
    symbolicNode * node,
    int depth,
    int isLast[],
    symbolicNodeVector * activePath
){
    _printBranchPrefix(depth, isLast);

    if(node == 0){
        printf("[NULL NODE]\n");
        return;
    }

    if(depth >= MAX_TRACE_DEPTH){
        printID(node);
        printf(" [MAX DEPTH REACHED]\n");
        return;
    }

    if(_vecContainsNode(activePath, node)){
        printID(node);
        printf(" [CYCLE DETECTED]\n");
        return;
    }

    printID(node);
    printf(" [%s] = %g\n", _nodeTypeStr(node), simpleResolveNode(node));

    int inIdx = _findInNodeArray(tree->inputNodes, tree->numInputs, node);
    int numPrev = node->previousNodes->occupied;
    int numVals = node->values->occupied;
    int totalChildren = numPrev + numVals;

    if(totalChildren == 0){
        isLast[depth + 1] = 1;
        _printBranchPrefix(depth + 1, isLast);
        printf("[Origin: Default/Empty]\n");
        return;
    }

    addElement(activePath, node);

    int childIdx = 0;

    // Trace upstream connected nodes
    for(int i = 0; i < numPrev; i++){
        isLast[depth + 1] = (childIdx == totalChildren - 1);
        _printOriginTrace(tree, node->previousNodes->nodes[i], depth + 1, isLast, activePath);
        childIdx++;
    }

    // Trace stored values (either external tree inputs or constants on this node)
    for(int i = 0; i < numVals; i++){
        isLast[depth + 1] = (childIdx == totalChildren - 1);
        _printBranchPrefix(depth + 1, isLast);
        double val = elementAtDBL(node->values, i);

        if(inIdx >= 0 && i == 0){
            printf("[Origin: Tree Input[%d]] = %g\n", inIdx, val);
        }else{
            printf("[Origin: Const on ");
            printID(node);
            printf("] = %g\n", val);
        }
        childIdx++;
    }

    // Pop current node from active ancestor path (allows shared DAG nodes without false cycle warnings)
    activePath->occupied--;
}

void printTreeConnections(symbolicTree * tree){
    if(tree == 0){
        printf("(null tree)\n");
        return;
    }

    printf("================ SYMBOLIC TREE CONNECTIONS ================\n");

    // 1. Summary of tree boundaries
    printf("Inputs : ");
    for(int i = 0; i < tree->numInputs; i++){
        printf("[%d]->", i);
        if(tree->inputNodes[i] != 0) printID(tree->inputNodes[i]);
        else printf("NULL");
        printf("  ");
    }
    printf("\nOutputs: ");
    for(int i = 0; i < tree->numOutputs; i++){
        printf("[%d]->", i);
        if(tree->outputNodes[i] != 0) printID(tree->outputNodes[i]);
        else printf("NULL");
        printf("  ");
    }
    printf("\n\n");

    // 2. Collect all reachable nodes via BFS from inputs and outputs
    symbolicNodeVector * allNodes = newSymbolicNodeVector();
    for(int i = 0; i < tree->numInputs; i++){
        if(tree->inputNodes[i] != 0 && !_vecContainsNode(allNodes, tree->inputNodes[i])){
            addElement(allNodes, tree->inputNodes[i]);
        }
    }
    for(int i = 0; i < tree->numOutputs; i++){
        if(tree->outputNodes[i] != 0 && !_vecContainsNode(allNodes, tree->outputNodes[i])){
            addElement(allNodes, tree->outputNodes[i]);
        }
    }

    for(int i = 0; i < allNodes->occupied; i++){
        symbolicNode * curr = allNodes->nodes[i];
        for(int j = 0; j < curr->nextNodes->occupied; j++){
            symbolicNode * next = curr->nextNodes->nodes[j];
            if(next != 0 && !_vecContainsNode(allNodes, next)){
                addElement(allNodes, next);
            }
        }
        for(int j = 0; j < curr->previousNodes->occupied; j++){
            symbolicNode * prev = curr->previousNodes->nodes[j];
            if(prev != 0 && !_vecContainsNode(allNodes, prev)){
                addElement(allNodes, prev);
            }
        }
    }

    // 3. Print flat connection list
    printf("--- All Nodes & Connections ---\n");
    for(int i = 0; i < allNodes->occupied; i++){
        symbolicNode * curr = allNodes->nodes[i];
        int inIdx = _findInNodeArray(tree->inputNodes, tree->numInputs, curr);
        int outIdx = _findInNodeArray(tree->outputNodes, tree->numOutputs, curr);

        printID(curr);
        printf(" [%s] (val: %g)", _nodeTypeStr(curr), simpleResolveNode(curr));
        if(inIdx >= 0) printf(" [Tree Input[%d]]", inIdx);
        if(outIdx >= 0) printf(" [Tree Output[%d]]", outIdx);
        printf("\n");

        // Incoming sources
        printf("   From: ");
        int printedFrom = 0;
        for(int j = 0; j < curr->previousNodes->occupied; j++){
            if(printedFrom++) printf(", ");
            printID(curr->previousNodes->nodes[j]);
            printf(" (%g)", simpleResolveNode(curr->previousNodes->nodes[j]));
        }
        for(int j = 0; j < curr->values->occupied; j++){
            if(printedFrom++) printf(", ");
            double val = elementAtDBL(curr->values, j);
            if(inIdx >= 0 && j == 0){
                printf("Tree Input[%d] (%g)", inIdx, val);
            }else{
                printf("Const@");
                printID(curr);
                printf(" (%g)", val);
            }
        }
        if(printedFrom == 0) printf("(none)");
        printf("\n");

        // Outgoing destinations
        printf("   To  : ");
        int printedTo = 0;
        for(int j = 0; j < curr->nextNodes->occupied; j++){
            if(printedTo++) printf(", ");
            printID(curr->nextNodes->nodes[j]);
        }
        if(outIdx >= 0){
            if(printedTo++) printf(", ");
            printf("Tree Output[%d]", outIdx);
        }
        if(printedTo == 0) printf("(none)");
        printf("\n\n");
    }

    // 4. Print hierarchical origin trace per output
    printf("--- Value Origin Trace (Per Output) ---\n");
    int isLast[MAX_TRACE_DEPTH + 1];
    for(int i = 0; i <= MAX_TRACE_DEPTH; i++) isLast[i] = 0;

    symbolicNodeVector * activePath = newSymbolicNodeVector();
    for(int i = 0; i < tree->numOutputs; i++){
        printf("Output[%d]: ", i);
        activePath->occupied = 0;
        _printOriginTrace(tree, tree->outputNodes[i], 0, isLast, activePath);
        if(i < tree->numOutputs - 1) printf("\n");
    }
    printf("===========================================================\n");

    deleteSymbolicNodeVector(activePath);
    deleteSymbolicNodeVector(allNodes);
}