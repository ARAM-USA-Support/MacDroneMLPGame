#ifndef SYMBOLIC_DOUBLE_VEC_H
#define SYMBOLIC_DOUBLE_VEC_H


#include <stdlib.h>


#define DBL_VECTOR_DEFAULT_MEM_SIZE (4)

typedef struct doubleVector{
    int memorySize;
    int occupied;
    double * values;
} doubleVector;

//initializes new symbolic node vector
doubleVector * newDoubleVector();

//deletes symbolic node vector
void deleteDoubleVector(doubleVector * dblVector);

//adds element to vector
int addElementDBL(doubleVector * dblVector, double value);

//returns symbolicNode element at positon, null if not possible
double elementAtDBL(doubleVector * dblVector, int index);

//returns whether or not an element already exists
int isElementPresentDBL(doubleVector * dblVector, double value);

//clears vector without freeing memory
void clearDoubleVector(doubleVector * dblVector);

#endif