
#ifndef SYM_LEDGER_A
#define SYM_LEDGER_A
struct doubleVector;
struct symbolicNodeVector;
typedef struct nodeLedger{
    struct symbolicNodeVector * allNodes;
    doubleVector * lastInputs;
    doubleVector * previousInputs;

    //stored here to avoid constant reallocation -> used in refill and fill
    symbolicNodeVector * thisLayer;
    symbolicNodeVector * nextLayer;
    
} nodeLedger;
#endif



#ifndef SYMB_LEDGER
#define SYMB_LEDGER

struct symbolicNode;
struct symbolicTree;
struct doubleVector;

#include "trackSymbolic_runner.h"
#include <stdlib.h>

//initializes new node ledger
nodeLedger * newNodeLedger();

//deletes node ledger struct
void deleteNodeLedger(nodeLedger * ledger);

//discovers all unique nodes in tree, fills ledger
void startLedger(struct symbolicTree * tree);

//gets derivative of node relative to other node from stored list
double getNodeStoredDerivative(struct symbolicNode * node, struct symbolicNode * relNode, nodeLedger * ledger);

//sets value of node relative to other node from stored list
void setNodeStoredDerivativeValue(struct symbolicNode * node, struct symbolicNode * relNode, nodeLedger * ledger, double value);

//fills ledger bottom up given changed node
void fillLedger(struct symbolicTree * tree, struct symbolicNode * changedNode);

//updates ledger for new input
void updateLedger(nodeLedger * ledger, struct symbolicTree * tree, double * inputList);

//fills ledger bottom up from tree inputs
void refillLedger( struct symbolicTree * tree);


#include "trackSymbolic_Node.h"

#endif