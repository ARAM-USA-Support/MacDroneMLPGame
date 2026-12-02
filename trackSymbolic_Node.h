
#ifndef SYMB_NODE_HA
#define SYMB_NODE_HA

struct doubleVector;
struct symbolicNodeVector;
struct differentiableFunction;


//stores types for nodes, ie:
//      what does my node do? add, subtract, multiply, etc ..
typedef enum{
    ADD,
    MULTIPLY,
    FUNCTION
}NODE_TYPE;


//the node itself
typedef struct symbolicNode{
    //values if this node stores a value
    struct doubleVector * values;
    //next nodes if this node has a chain
    struct symbolicNodeVector * nextNodes;
    //previous nodes in chain
    struct symbolicNodeVector * previousNodes;
    //
    struct differentiableFunction * derivativeStruct;
    
    //node type, detmerines what data is used and how 
    NODE_TYPE nodeType;
    //represents node when printed
    char representedChar;
    //represents node when printed
    int representedId;

    //stores standard return value
    double lastStandardReturn;
    //stores derivative value
    struct doubleVector * lastDerivativeReturns;
    //index in ledger
    int ledgerIndex;

    //four double vectors used in functions, avoids reallocation by storing it here
    struct doubleVector * functionDVecA;
    struct doubleVector * functionDVecB;
    struct doubleVector * functionDVecC;
    struct doubleVector * functionDVecD;

    //flag for needing to calc derivatives
    int divFlag;
}symbolicNode;

#endif



#ifndef SYMB_NODE_H
#define SYMB_NODE_H


#include <stdlib.h>

#define SYMBNODEMINCHAR 'a'

#define SYMBNODEMAXCHAR 'z'

extern char symbolicNodeCurrentChar;
extern int symbolicNodeCurrentID;

//initializes new symbolic node in memory
struct symbolicNode * newSymbolicNode();

//deletes symbolic node
void deleteSymbolicNode(struct symbolicNode * node);

//resolves node to it's value by simple substitution, doesn't optimize for speed
double simpleResolveNode(struct symbolicNode * node);

//add outputs symbolic node
void addOutputNode(struct symbolicNode * thisNode, struct symbolicNode * newNode);

//add inputs symbolic node
void addInputNode(struct symbolicNode * thisNode, struct symbolicNode * newNode);

//add input value
void addInputValue(struct symbolicNode * thisNode, double value);

//prints node id
void printID(struct symbolicNode * node);

//prints node info
void printNode(struct symbolicNode * node);

//resolves node to it's derivative by simple substitution, doesn't optimize for speed
double simpleResolveNodeDerivative(struct symbolicNode * node, struct symbolicNode * relNode);

//resolves node value without recomputing
double shallowResolveNode(struct symbolicNode * node);

//resolves node value without recomputing
double shallowResolveNodeDerivative(struct symbolicNode * node,struct symbolicNode * relNode, struct nodeLedger * ledger);

double shallowResolveNode(struct symbolicNode * node);

//resolves node to it's value by one deep traversal
double oneDeepResolveNode(struct symbolicNode * node);

//resolves node to it's derivative by one deep traversal
double oneDeepNodeDerivative(struct symbolicNode * node, struct symbolicNode * relNode, struct nodeLedger * ledger);

//resolves node to it's local derivative
double localResolveNodeDerivative(struct symbolicNode * node, struct symbolicNode * relNode);
#endif