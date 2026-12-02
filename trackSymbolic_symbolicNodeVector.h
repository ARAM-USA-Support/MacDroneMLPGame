
#ifndef SYMB_NODE_VEC_HA
#define SYMB_NODE_VEC_HA


#endif




#ifndef SYMB_NODE_VEC_H
#define SYMB_NODE_VEC_H

#include <stdlib.h>
#include <stdio.h>

#define SYMBOLIC_NODE_VECTOR_DEFAULT_MEM_SIZE (4)

typedef struct symbolicNodeVector{
    int memorySize;
    int occupied;
    struct symbolicNode * * nodes;
} symbolicNodeVector;

//initializes new symbolic node vector
struct symbolicNodeVector * newSymbolicNodeVector();

//deletes symbolic node vector
void deleteSymbolicNodeVector(struct symbolicNodeVector * nodeVector);

//adds element to vector
int addElement(struct symbolicNodeVector * nodeVector, struct symbolicNode * node);

//returns symbolicNode element at positon, null if not possible
struct symbolicNode * elementAt(struct symbolicNodeVector * nodeVector, int index);

//returns whether or not an element already exists
int isElementPresent(struct symbolicNodeVector * nodeVector, struct symbolicNode * node);

//delete element from vector
void deleteElementAt(struct symbolicNodeVector * nodeVector, int index);

//delete element from vector by object ref
void deleteElement(struct symbolicNodeVector * nodeVector, struct symbolicNode * node);

//gets index of element if present, returns -1 otherwise
int indexOfElement(struct symbolicNodeVector * nodeVector, struct symbolicNode * node);

//clears data without deleting memory
void clearSymbolicNodeVector(struct symbolicNodeVector * nodeVector);

#endif