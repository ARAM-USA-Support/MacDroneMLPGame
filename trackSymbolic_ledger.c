#include "trackSymbolic_ledger.h"

#include "trackSymbolic_doubleVector.h"
#include "trackSymbolic_symbolicNodeVector.h"



//initializes new node ledger
nodeLedger * newNodeLedger(){
    nodeLedger * out = (nodeLedger * )malloc(sizeof(nodeLedger));
    out->allNodes = newSymbolicNodeVector();
    out->lastInputs = newDoubleVector();
    out->previousInputs = newDoubleVector();

    out->nextLayer = newSymbolicNodeVector();
    out->thisLayer = newSymbolicNodeVector();
    return out;
}

//deletes node ledger struct
void deleteNodeLedger(nodeLedger * ledger){
    deleteSymbolicNodeVector(ledger->allNodes);
    deleteDoubleVector(ledger->lastInputs);
    deleteDoubleVector(ledger->previousInputs);

    deleteSymbolicNodeVector(ledger->thisLayer);
    deleteSymbolicNodeVector(ledger->nextLayer);


    free(ledger);
}



void _recDiscoverNextNodes(struct symbolicNode * node,nodeLedger * ledger){
    if(!(isElementPresent(ledger->allNodes,node))){
        int index = addElement(ledger->allNodes,node);
        node->ledgerIndex = index;
        for(int i = 0; i < node->nextNodes->occupied; i++){
            _recDiscoverNextNodes(node->nextNodes->nodes[i],ledger);
        }
    }
}

//discovers all unique nodes in tree, fills ledger, assigns node id in BFS order
void startLedger(struct symbolicTree * tree){
    /*for(int i = 0; i < tree->numInputs; i++){
        _recDiscoverNextNodes(tree->inputNodes[i],ledger);
    }*/

    nodeLedger * ledger = tree->myLedger;
    symbolicNodeVector * thisLayer = ledger->thisLayer;
    clearSymbolicNodeVector(thisLayer);
    //fill with inputs
    for(int i = 0; i < tree->numInputs; i++){
        addElement(thisLayer,tree->inputNodes[i]);
        int index = addElement(ledger->allNodes,tree->inputNodes[i]);
        tree->inputNodes[i]->ledgerIndex = index;
    }
    symbolicNodeVector * nextLayer = ledger->nextLayer;
    clearSymbolicNodeVector(nextLayer);

    int stopSearch = 0;
    //for each node in each progressive layer
    while(!stopSearch){
        //move to next layer
       int nextLayerStartInd = -1;
        for(int i = 0; i < thisLayer->occupied; i++){

            symbolicNode * thisLayersNode = thisLayer->nodes[i];
            for(int j = 0; j < thisLayersNode->nextNodes->occupied; j++){
                symbolicNode * nextLayerNode = thisLayersNode->nextNodes->nodes[j];
                if(!isElementPresent(ledger->allNodes,nextLayerNode)){
                    int index = addElement(ledger->allNodes,nextLayerNode);
                    addElement(nextLayer,nextLayerNode);
                    nextLayerNode->ledgerIndex = index;
                    if(nextLayerStartInd==-1)nextLayerStartInd = index;
                }

            }


            //grab any backwards connected nodes
            thisLayersNode = thisLayer->nodes[i];
            for(int j = 0; j < thisLayersNode->previousNodes->occupied; j++){
                symbolicNode * prevNode = thisLayersNode->previousNodes->nodes[j];
                if(!isElementPresent(ledger->allNodes,prevNode)){
                    int index = addElement(ledger->allNodes,prevNode);
                    addElement(nextLayer,prevNode);
                    prevNode->ledgerIndex = index;
                    //now swap with node is this layer (keeping topological ordering)
                    if(nextLayerStartInd!=-1){
                        symbolicNode * tempA = ledger->allNodes->nodes[nextLayerStartInd];
                        prevNode->ledgerIndex = nextLayerStartInd;
                        tempA->ledgerIndex = index;
                        ledger->allNodes->nodes[index] = tempA;
                        ledger->allNodes->nodes[nextLayerStartInd] = prevNode;
                        nextLayerStartInd++;
                    }
                }

            }
        }
        clearSymbolicNodeVector(thisLayer);
        symbolicNodeVector * temp = thisLayer;
        thisLayer = nextLayer;
        nextLayer = temp;
        if(thisLayer->occupied==0) stopSearch = 1;
    }

}

//gets derivative of node relative to other node from stored list
double getNodeStoredDerivative(struct symbolicNode * node, struct symbolicNode * relNode, nodeLedger * ledger){
    //first determine index of node is nodes list
    //int indexOfRelNode = indexOfElement(ledger->allNodes,relNode);
    int indexOfRelNode = relNode->ledgerIndex;

    if(indexOfRelNode == -1) return 0;
    if(node->lastDerivativeReturns->occupied <= indexOfRelNode) return 0;

    return node->lastDerivativeReturns->values[indexOfRelNode];

}

//sets value of node relative to other node from stored list
void setNodeStoredDerivativeValue(struct symbolicNode * node, struct symbolicNode * relNode, nodeLedger * ledger, double value){
    //first determine index of node is nodes list
    //int indexOfRelNode = indexOfElement(ledger->allNodes,relNode);
    int indexOfRelNode = relNode->ledgerIndex;

    if(indexOfRelNode == -1) return;
    while(node->lastDerivativeReturns->occupied <= indexOfRelNode){
        addElementDBL(node->lastDerivativeReturns,0);
    }

    node->lastDerivativeReturns->values[indexOfRelNode] = value;

}


void _recBackwardsLedgerPass(struct symbolicTree * tree, struct symbolicNode * node, struct symbolicNode * outputNode){
    nodeLedger * ledger = tree->myLedger;

    //if this has already been calulated return
    if(node->divFlag==1)return;
    node->divFlag = 1;

    //if this node is relative to itself, store 1 (ie outputs return 1)
    if(node==outputNode){
        setNodeStoredDerivativeValue(outputNode,node,ledger,1);
        return;
    }

    double sum = 0;
    //call recurseviely next nodes
    for(int i = 0; i < node->nextNodes->occupied; i++){

        //call on forward nodes first
        symbolicNode * tNode = node->nextNodes->nodes[i];
        _recBackwardsLedgerPass(tree,tNode,outputNode);

        // d_Out/d_ThisNode = sum over partials {:   (dOut/d_nextNode)*(d_nextNode/d_thisNode)
        //we can grab the next derivative, becuase we recurseivly called _recBackwards
        double dOut_dNext = getNodeStoredDerivative(outputNode,tNode,ledger);
        //we grab (d_nextNode/d_thisNode) using localResolveDerivative
        double dNext_dThisNode = localResolveNodeDerivative(tNode,node);
        sum += dOut_dNext*dNext_dThisNode;
    }
    setNodeStoredDerivativeValue(outputNode,node,ledger,sum);
    return;
}

void _clearLedgerDivFlag(nodeLedger * ledger){
    for(int i = 0; i < ledger->allNodes->occupied; i++){
        //now for each resolve the value and store it in the table then generate a derivative
        symbolicNode * thisLayersNode = ledger->allNodes->nodes[i];
        //set div flag to 0
        thisLayersNode->divFlag = 0;
    }
}

//fills ledger bottom up from tree inputs
void refillLedger(struct symbolicTree * tree){
    nodeLedger * ledger = tree->myLedger;
    symbolicNodeVector * thisLayer = ledger->thisLayer;
    clearSymbolicNodeVector(thisLayer);
    //fill with inputs
    for(int i = 0; i < tree->numInputs; i++){
        addElement(thisLayer,tree->inputNodes[i]);
    }
    symbolicNodeVector * nextLayer = ledger->nextLayer;
    clearSymbolicNodeVector(nextLayer);

    //first forwards pass
    for(int i = 0; i < ledger->allNodes->occupied; i++){

        //now for each resolve the value and store it in the table then generate a derivative
        symbolicNode * thisLayersNode = ledger->allNodes->nodes[i];
        //grab the direct value
        thisLayersNode->lastStandardReturn = oneDeepResolveNode(thisLayersNode);

        //set div flag to 0
        thisLayersNode->divFlag = 0;
    }

    //now backwards pass
    for(int j = 0; j < tree->numOutputs; j++){

        //for this output we'll reset div flags and stored derivatives
        symbolicNode * outputNode = tree->outputNodes[j];
        _clearLedgerDivFlag(ledger);
        clearDoubleVector(outputNode->lastDerivativeReturns);


        //call backprop as memoized forwards-mode
        for(int i = 0; i < ledger->allNodes->occupied; i++){
            _recBackwardsLedgerPass(tree, ledger->allNodes->nodes[i], outputNode);
        }
    }
}




///fill ledger (backprop)
//          forwards pass (run through all nodes, compute oneDeepResolveNode)
//          backwards pass -> -recBackwardsLedgerPass
//          
//  _recBackwardsLedgerPass
//          nagivate to previous nodes -> call myself if not already filled
//          get local derivative
//          multiply local with sum of previous, store in correct location of derivates list of node
//


//fills ledger bottom up given changed node
void fillLedger(struct symbolicTree * tree, struct symbolicNode * changedNode){
    nodeLedger * ledger = tree->myLedger;
    symbolicNodeVector * thisLayer = ledger->thisLayer;
    clearSymbolicNodeVector(thisLayer);
    //fill with changed node
    addElement(thisLayer,changedNode);
    symbolicNodeVector * nextLayer = ledger->nextLayer;
    clearSymbolicNodeVector(nextLayer);


    int stopSearch = 0;
    //for each node in each progressive layer
    while(!stopSearch){
        //move to next layer
        for(int i = 0; i < thisLayer->occupied; i++){
            symbolicNode * thisLayersNode = thisLayer->nodes[i];
            for(int j = 0; j < thisLayersNode->nextNodes->occupied; j++){
                symbolicNode * nextLayerNode = thisLayersNode->nextNodes->nodes[j];
                if(!isElementPresent(nextLayer,nextLayerNode)){
                    addElement(nextLayer,nextLayerNode);
                }

            }
        }
        clearSymbolicNodeVector(thisLayer);
        symbolicNodeVector * temp = thisLayer;
        thisLayer = nextLayer;
        nextLayer = temp;
        if(thisLayer->occupied==0) stopSearch = 1;

         //now for each resolve the value and store it in the table then generate a derivative
        for(int i = 0; i < thisLayer->occupied; i++){
            symbolicNode * thisLayersNode = thisLayer->nodes[i];
            //grab the direct value
            thisLayersNode->lastStandardReturn = oneDeepResolveNode(thisLayersNode);
            for(int j = 0; j < ledger->allNodes->occupied; j++){
                symbolicNode * otherNode = ledger->allNodes->nodes[j];
                double val = 0; //grab the derivative value
                val = oneDeepNodeDerivative(thisLayersNode,otherNode,ledger);
                setNodeStoredDerivativeValue(thisLayersNode,otherNode,ledger,val);
            }

        }
    }


}

//fills ledger bottom up from tree inputs
void refillLedgerForwards(struct symbolicTree * tree){
    nodeLedger * ledger = tree->myLedger;
    symbolicNodeVector * thisLayer = ledger->thisLayer;
    clearSymbolicNodeVector(thisLayer);
    //fill with inputs
    for(int i = 0; i < tree->numInputs; i++){
        addElement(thisLayer,tree->inputNodes[i]);
    }
    symbolicNodeVector * nextLayer = ledger->nextLayer;
    clearSymbolicNodeVector(nextLayer);

    for(int i = 0; i < ledger->allNodes->occupied; i++){
        //now for each resolve the value and store it in the table then generate a derivative
        
        symbolicNode * thisLayersNode = ledger->allNodes->nodes[i];
        //grab the direct value
        thisLayersNode->lastStandardReturn = oneDeepResolveNode(thisLayersNode);
        for(int j = 0; j < ledger->allNodes->occupied; j++){
            symbolicNode * otherNode = ledger->allNodes->nodes[j];
            double val = 0; //grab the derivative value
            val = oneDeepNodeDerivative(thisLayersNode,otherNode,ledger);
            setNodeStoredDerivativeValue(thisLayersNode,otherNode,ledger,val);
        }
    }


    /*int stopSearch = 0;
    //for each node in each progressive layer
    while(!stopSearch){
        //move to next layer
        for(int i = 0; i < thisLayer->occupied; i++){
            symbolicNode * thisLayersNode = thisLayer->nodes[i];
            for(int j = 0; j < thisLayersNode->nextNodes->occupied; j++){
                symbolicNode * nextLayerNode = thisLayersNode->nextNodes->nodes[j];
                if(!isElementPresent(nextLayer,nextLayerNode)){
                    addElement(nextLayer,nextLayerNode);
                }

            }
        }
        clearSymbolicNodeVector(thisLayer);
        symbolicNodeVector * temp = thisLayer;
        thisLayer = nextLayer;
        nextLayer = temp;
        if(thisLayer->occupied==0) stopSearch = 1;

        //now for each resolve the value and store it in the table then generate a derivative
        for(int i = 0; i < thisLayer->occupied; i++){
            symbolicNode * thisLayersNode = thisLayer->nodes[i];
            //grab the direct value
            thisLayersNode->lastStandardReturn = oneDeepResolveNode(thisLayersNode);
            for(int j = 0; j < ledger->allNodes->occupied; j++){
                symbolicNode * otherNode = ledger->allNodes->nodes[j];
                double val = 0; //grab the derivative value
                val = oneDeepNodeDerivative(thisLayersNode,otherNode,ledger);
                setNodeStoredDerivativeValue(thisLayersNode,otherNode,ledger,val);
            }
        }
    }*/

}

//returns 1 if input changed
int _isSameInput(nodeLedger * ledger, int index){
    if(ledger->lastInputs->occupied != ledger->previousInputs->occupied) return 0;
    if(ledger->lastInputs->occupied < index) return 0;
    if(ledger->previousInputs->occupied < index) return 0;
    if(ledger->lastInputs->values[index] == ledger->previousInputs->values[index]) return 1;
    return 0;
}


//updates ledger for new input
void updateLedger(nodeLedger * ledger, struct symbolicTree * tree, double * inputList){
    for(int i = 0; i < tree->numInputs; i++){

        //first we set the value at the input node
        symbolicNode * inputNode = tree->inputNodes[i];
        if(inputNode->values->occupied < 1) addElementDBL(inputNode->values,0);
        inputNode->values->values[0] = inputList[i];

        //if the input changed we update the tree
        if(!_isSameInput(ledger,i)){
            fillLedger(tree,tree->inputNodes[i]);
        }

        if(ledger->lastInputs->occupied <= i) addElementDBL(ledger->lastInputs,0);
        ledger->lastInputs->values[i] = inputList[i];
    }

    //now duplicate last inputs to previous;
    for(int i = 0; i < tree->numInputs; i++){
        if(ledger->previousInputs->occupied <= i) addElementDBL(ledger->previousInputs,0);
        ledger->previousInputs->values[i] = ledger->lastInputs->values[i];
    }
}