#include "trackSymbolic_doubleVector.h"


//initializes new symbolic node vector
doubleVector * newDoubleVector(){
    doubleVector * vector = (doubleVector * )malloc(sizeof(doubleVector));
    vector->memorySize = DBL_VECTOR_DEFAULT_MEM_SIZE;
    vector->occupied = 0;
    vector->values = (double *)malloc(sizeof(double)*vector->memorySize);
    return vector;
}

//deletes symbolic node vector
void deleteDoubleVector(doubleVector * dblVector){
    if(dblVector->memorySize!=0) free(dblVector->values);
    free(dblVector);
}

//adds element to vector
int addElementDBL(doubleVector * dblVector, double value){
    //if memory size > occupied + 1, we can simply add this element at the end
    if(dblVector->memorySize > dblVector->occupied + 1){
        dblVector->values[dblVector->occupied] = value;
        dblVector->occupied += 1;
        return dblVector->occupied - 1;
    }

    //otherwise resize
    double* newList = (double*)malloc(sizeof(double)*dblVector->memorySize*2);

    //copy over old list ot new
    for(int i = 0; i < dblVector->occupied; i++){
        newList[i] = dblVector->values[i];
    }

    //add new element to end
    newList[dblVector->occupied] = value;

    //replace exisitng list with new
    free(dblVector->values);
    dblVector->values = newList;

    dblVector->occupied += 1;
    dblVector->memorySize *= 2;
    return dblVector->occupied - 1;
}


//returns symbolicNode element at positon, null if not possible
double elementAtDBL(doubleVector * dblVector, int index){
    if(index < dblVector->occupied){
        return dblVector->values[index];
    }
    return 0;
}

//returns whether or not an element already exists
int isElementPresentDBL(doubleVector * dblVector, double value){
    for(int i = 0; i < dblVector->occupied; i++){
        if(dblVector->values[i] == value) return 1;
    }
    return 0;
}


//clears vector without freeing memory
void clearDoubleVector(doubleVector * dblVector){
    dblVector->occupied = 0;
}