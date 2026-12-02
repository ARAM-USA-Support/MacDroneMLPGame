#include "trackSymbolic_Node.h"
#include "trackSymbolic_symbolicNodeVector.h"
#include "trackSymbolic_doubleVector.h"
#include "trackSymbolic_DifferentiableFunctions.h"
#include "trackSymbolic_ledger.h"
#include "trackSymbolic_functions.h"


char symbolicNodeCurrentChar;
int symbolicNodeCurrentID;

void _assignUnqiueRepresentiveID(symbolicNode *  node){
    node->representedChar = symbolicNodeCurrentChar;
    node->representedId = symbolicNodeCurrentID;
    symbolicNodeCurrentChar ++;
    if(symbolicNodeCurrentChar>SYMBNODEMAXCHAR){
        symbolicNodeCurrentChar = SYMBNODEMINCHAR;
        symbolicNodeCurrentID += 1;
    }
}

void printID(symbolicNode * node){
    printf("%c%i",node->representedChar,node->representedId);
}


//initializes new symbolic node in memory
symbolicNode * newSymbolicNode(){
    symbolicNode * out = (symbolicNode *)malloc(sizeof(symbolicNode));
    out->values = newDoubleVector();
    out->nextNodes = newSymbolicNodeVector();
    out->previousNodes = newSymbolicNodeVector();
    out->derivativeStruct = 0;
    out->nodeType = ADD;
    _assignUnqiueRepresentiveID(out);
    out->lastDerivativeReturns = newDoubleVector();
    out->ledgerIndex = -1;

    out->functionDVecA = 0;
    out->functionDVecB = 0;
    out->functionDVecC = 0;
    out->functionDVecD = 0;

    out->divFlag = 0;

    return out;
}

//deletes symbolic node
void deleteSymbolicNode(symbolicNode * node){
    deleteSymbolicNodeVector(node->previousNodes);
    deleteSymbolicNodeVector(node->nextNodes);
    deleteDoubleVector(node->values);
    deleteDoubleVector(node->lastDerivativeReturns);
    if(node->functionDVecA!=0){
        deleteDoubleVector(node->functionDVecA);
        deleteDoubleVector(node->functionDVecB);
        deleteDoubleVector(node->functionDVecC);
        deleteDoubleVector(node->functionDVecD);
    }
    free(node);
}

//resolves Nth internal value
//      preferentially grabs nodes before stored values
double _simpleResolveNthInternalValue(symbolicNode * node, int valueIndex){
    int nodeOccupancy = node->previousNodes->occupied;
    if(nodeOccupancy > valueIndex){
        return simpleResolveNode(node->previousNodes->nodes[valueIndex]);
    }
    valueIndex -= nodeOccupancy;
    return elementAtDBL(node->values,valueIndex);
}

//resolves Nth internal derivative value
//      preferentially grabs nodes before stored values
double _simpleResolveNthInternalDerivative(symbolicNode * node, int valueIndex, symbolicNode * relNode, void * unused){
    int nodeOccupancy = node->previousNodes->occupied;
    if(nodeOccupancy > valueIndex){
        return simpleResolveNodeDerivative(node->previousNodes->nodes[valueIndex],relNode);
    }
    valueIndex -= nodeOccupancy;
    if( (valueIndex < node->values->occupied) && (node==relNode) ) return 1;
    return 0;
}


//prints node info
void printNode(symbolicNode * node){
    printf("Node: ");
    printID(node);
    printf("\n Inputs : ");
    int a = node->values->occupied;
    for(int i = 0; i < a; i++){
        printf("%f , ",node->values->values[i]);
    }
    int b = node->previousNodes->occupied;
    for(int i = 0; i < b; i++){
        printID(node->previousNodes->nodes[i]);
        if(i!=b)printf(" , ");
    }
    printf("\n Outputs : ");
    int c = node->nextNodes->occupied;
    for(int i = 0; i < c; i++){
        printID(node->nextNodes->nodes[i]);
        if(i!=c)printf(" , ");
    }

    
}


//resolves Nth internal value without recomputing
//      preferentially grabs nodes before stored values
double _shallowResolveNthInternalValue(symbolicNode * node, int valueIndex){
    int nodeOccupancy = node->previousNodes->occupied;
    if(nodeOccupancy > valueIndex){
        return shallowResolveNode(node->previousNodes->nodes[valueIndex]);
    }
    valueIndex -= nodeOccupancy;
    return elementAtDBL(node->values,valueIndex);
}



//resolves Nth internal derivative value without recomputing
//      preferentially grabs nodes before stored values
double _shallowResolveNthInternalDerivative(symbolicNode * node, int valueIndex, symbolicNode * relNode, void * ledgerPtr){
    struct nodeLedger * ledger = (struct nodeLedger *)ledgerPtr;
    int nodeOccupancy = node->previousNodes->occupied;
    if(nodeOccupancy > valueIndex){
        //printf("about to return derivative %p\n",ledger);
        return shallowResolveNodeDerivative(node->previousNodes->nodes[valueIndex],relNode,ledger);
    }
    valueIndex -= nodeOccupancy;
    //printf("about to return derivative value\n");
    if( (valueIndex < node->values->occupied) && (node==relNode) ) return 1;
    return 0;
}

//resolves node value without recomputing
double shallowResolveNode(symbolicNode * node){
    if(node->previousNodes->occupied==0) node->lastStandardReturn = simpleResolveNode(node);
    return node->lastStandardReturn;
}

//resolves node value without recomputing
double shallowResolveNodeDerivative(symbolicNode * node, symbolicNode * relNode, struct nodeLedger * ledger){ 
    double a = getNodeStoredDerivative(node,relNode,ledger);
    double b = 1;
    if((relNode->nodeType==MULTIPLY)&&(relNode->previousNodes->occupied != 0)) b = relNode->previousNodes->nodes[0]->lastStandardReturn;
    return a*b;
}


//resolves node to it's value by substitution with given function
double _simpleResolveNode(symbolicNode * node, double (*internalResolve) (symbolicNode *, int)){

    double out = 0;

    
    if(node->nodeType==FUNCTION){
        double a = internalResolve(node,0);
        double b = internalResolve(node,1);
        
        if(node->derivativeStruct==0)return 0;
        out = node->derivativeStruct->thisFunction(a,b);
    }

    else if(node->nodeType==ADD){

        for(int i = 0; i < node->previousNodes->occupied + node->values->occupied; i++){
            out += internalResolve(node,i);
        }
    }

    else if(node->nodeType==MULTIPLY){
        out = 1;

        for(int i = 0; i < node->previousNodes->occupied + node->values->occupied; i++){
            out *= internalResolve(node,i);
        }
    }
    
    node->lastStandardReturn = out;
    return out;
}

double _localNthInternalDerivative(symbolicNode * node, int valueIndex, symbolicNode * relNode, void * unused){
    if(valueIndex < node->previousNodes->occupied && node->previousNodes->nodes[valueIndex] == relNode) return 1;
    return 0;
}


//resolves node to it's derivative by substitution using the given functions
double _simpleResolveNodeDerivative(symbolicNode * node, symbolicNode * relNode, double (*internalResolve) (symbolicNode *, int), double (*internalDerivative) (symbolicNode *, int,symbolicNode *, void *) , struct nodeLedger * ledger){

    //if(node==relNode)return 1;

    double out = 0;

    if(node->nodeType==FUNCTION){
        double a = internalResolve(node,0);
        double b = internalResolve(node,1);
        if((node->derivativeStruct->derivativeFunctionX!=0)){
            out += node->derivativeStruct->derivativeFunctionX(a,b)*internalDerivative(node,0,relNode,ledger);
        }
        if((node->derivativeStruct->derivativeFunctionY!=0)){
            out += node->derivativeStruct->derivativeFunctionY(a,b)*internalDerivative(node,1,relNode,ledger);
        }
        
        //if(node->derivativeStruct==0)return 0;
        //return node->derivativeStruct->thisFunction(a,b);
    }

    else if(node->nodeType==ADD){

        for(int i = 0; i < node->previousNodes->occupied + node->values->occupied; i++){
            out += internalDerivative(node,i,relNode,ledger);
        }
    }

    else if(node->nodeType==MULTIPLY){
        //allocation node funciton vectors if not already
        if(node->functionDVecA==0){
            node->functionDVecA = newDoubleVector();
            node->functionDVecB = newDoubleVector();
            node->functionDVecC = newDoubleVector();
            node->functionDVecD = newDoubleVector();
        }

        doubleVector * outPure = node->functionDVecA;
        doubleVector * derPure = node->functionDVecB;
        clearDoubleVector(outPure);
        clearDoubleVector(derPure);

        int l = node->previousNodes->occupied + node->values->occupied;
        for(int i = 0; i < l; i++){
            if( i < node->previousNodes->occupied){
                addElementDBL(derPure,internalDerivative(node,i,relNode,ledger));
            }else{
                if(relNode==node){
                    addElementDBL(derPure,1);
                }else{
                    addElementDBL(derPure,0);
                }
            }
            //addElementDBL(derPure,1);
            addElementDBL(outPure,internalResolve(node,i));
        }

        doubleVector * mulTempA = node->functionDVecC;
        clearDoubleVector(mulTempA);
        addElementDBL(mulTempA,1);

        doubleVector * mulTempB = node->functionDVecD;
        clearDoubleVector(mulTempB);
        addElementDBL(mulTempB,1);

        l = outPure->occupied;
        for(int i = 1; i < l; i++){
            double lastVal = mulTempA->values[mulTempA->occupied-1];
            double a = lastVal * elementAtDBL(outPure,i-1);
            addElementDBL(mulTempA,a);
            //addElementDBL(mulTempA,1);

            double lastValB = mulTempB->values[mulTempB->occupied-1];
            double b = lastValB * elementAtDBL(outPure,l-i);
            addElementDBL(mulTempB,b);
            //addElementDBL(mulTempB,1);
        }


        addElementDBL(mulTempA,1);
        addElementDBL(mulTempB,1);


        int k = outPure->occupied;
        for(int i = 0; i < k; i++){
            double a = mulTempA->values[i];
            double b = mulTempB->values[k-1-i];
            double c = derPure->values[i];
            //c = 1;
            double t  = a*b*c;
            out += t;
        }


    }
    if(ledger !=0){
        setNodeStoredDerivativeValue(node,relNode,ledger,out);
    }
    return out;
}

//resolves node to it's derivative by simple substitution, doesn't optimize for speed
double simpleResolveNodeDerivative(symbolicNode * node, symbolicNode * relNode){
    return _simpleResolveNodeDerivative(node,relNode,_simpleResolveNthInternalValue,_simpleResolveNthInternalDerivative,0);
}

//resolves node to it's value by one deep traversal
double oneDeepResolveNode(symbolicNode * node){
    return _simpleResolveNode(node,_shallowResolveNthInternalValue);
}

//resolves node to it's derivative by one deep traversal
double oneDeepNodeDerivative(symbolicNode * node, symbolicNode * relNode, nodeLedger * ledger){
    return _simpleResolveNodeDerivative(node,relNode,_shallowResolveNthInternalValue,_shallowResolveNthInternalDerivative,ledger);
    //return _simpleResolveNodeDerivative(node,relNode,_shallowResolveNthInternalValue,_simpleResolveNthInternalDerivative,0);
}

//resolves node to it's value by simple substitution, doesn't optimize for speed
double simpleResolveNode(symbolicNode * node){
    return _simpleResolveNode(node,_simpleResolveNthInternalValue);
}

//resolves node to it's local derivative
double localResolveNodeDerivative(symbolicNode * node, symbolicNode * relNode){
    return _simpleResolveNodeDerivative(node,relNode,_shallowResolveNthInternalValue,_localNthInternalDerivative,0);
}



//add outputs symbolic node
void addOutputNode(symbolicNode * thisNode, symbolicNode * newNode){
    addElement(thisNode->nextNodes,newNode);
    addElement(newNode->previousNodes,thisNode);
}

//add inputs symbolic node
void addInputNode(symbolicNode * thisNode, symbolicNode * newNode){
    addElement(thisNode->previousNodes,newNode);
    addElement(newNode->nextNodes,thisNode);
}

//add input value
void addInputValue(symbolicNode * thisNode, double value){
    addElementDBL(thisNode->values,value);
}

