
#include "trackSymbolic_symbolicNodeVector.h"
#include "trackSymbolic_Node.h"

//initializes new symbolic node vector
struct symbolicNodeVector * newSymbolicNodeVector(){
    symbolicNodeVector * nodeVector = (symbolicNodeVector * )malloc(sizeof(symbolicNodeVector));
    nodeVector->memorySize = SYMBOLIC_NODE_VECTOR_DEFAULT_MEM_SIZE;
    nodeVector->occupied = 0;
    nodeVector->nodes = (struct symbolicNode **)malloc(sizeof(struct symbolicNode*)*nodeVector->memorySize);
    //printf("Made new memory for nodes\n");
    return nodeVector;
}

//deletes symbolic node vector
void deleteSymbolicNodeVector(struct symbolicNodeVector * nodeVector){
    if(nodeVector->memorySize!=0) free(nodeVector->nodes);
    free(nodeVector);
}

//adds element to vector
int addElement(struct symbolicNodeVector * nodeVector, struct symbolicNode * node){

    //if memory size > occupied + 1, we can simply add this element at the end
        //printf("adding element\n");
    if(nodeVector->memorySize > nodeVector->occupied + 1){
        //printf("Storing Node at index %i\n", nodeVector->occupied);
        nodeVector->nodes[nodeVector->occupied] = node;
        nodeVector->occupied += 1;
        //printf("Stored Node at index %i\n", nodeVector->occupied-1);
        return nodeVector->occupied - 1;
    }
    //return 0;


    //otherwise resize
    struct symbolicNode ** newList = (struct symbolicNode **)malloc(sizeof(struct symbolicNode*)*nodeVector->memorySize*2);

    //copy over old list ot new
    for(int i = 0; i < nodeVector->occupied; i++){
        newList[i] = nodeVector->nodes[i];
    }

    //add new element to end
    newList[nodeVector->occupied] = node;

    //replace exisitng list with new
    free(nodeVector->nodes);
    nodeVector->nodes = newList;

    nodeVector->occupied += 1;
    nodeVector->memorySize *= 2;
    return nodeVector->occupied - 1;
}


//returns symbolicNode element at positon, null if not possible
struct symbolicNode * elementAt(struct symbolicNodeVector * nodeVector, int index){
    if(index < nodeVector->occupied){
        return nodeVector->nodes[index];
    }
    return 0;
}

//returns whether or not an element already exists
int isElementPresent(struct symbolicNodeVector * nodeVector, struct symbolicNode * node){
    for(int i = 0; i < nodeVector->occupied; i++){
        if(nodeVector->nodes[i] == node) return 1;
    }
    return 0;
}

//delete element from vector
void deleteElementAt(struct symbolicNodeVector * nodeVector, int index){
    for(int i = index; i < nodeVector->occupied - 1; i++){
        nodeVector->nodes[i] = nodeVector->nodes[i + 1];
    }
    nodeVector->occupied -= 1;
    nodeVector->nodes[nodeVector->occupied]=0;
}

//gets index of element if present, returns -1 otherwise
int indexOfElement(struct symbolicNodeVector * nodeVector, struct symbolicNode * node){
    int index = -1;

    for(int i = 0; i < nodeVector->occupied; i++){
        if(nodeVector->nodes[i] != node) continue;
        index = i;
        break;
    }
    return index;
}

//delete element from vector by object ref
void deleteElement(struct symbolicNodeVector * nodeVector, struct symbolicNode * node){
    int index = indexOfElement(nodeVector, node);
    if(index == -1)return;
    deleteElementAt(nodeVector,index);
}

//clears data without deleting memory
void clearSymbolicNodeVector(struct symbolicNodeVector * nodeVector){
    nodeVector->occupied = 0;
}