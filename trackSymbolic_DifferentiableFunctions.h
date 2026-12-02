
#ifndef SYMB_DIFF_FUN_H
#define SYMB_DIFF_FUN_H
#include <math.h>



//represents a function which can be differentiated, these are static objects in memory
//          ie: one sturct per function
//          assumes function takes two arguments, in event otherwise, function is wrapped to ingore second arg
typedef struct differentiableFunction{


    //this is a function pointer which returns a double and requires a node pointer as input
    //      resolves this struct to a function
    double (*thisFunction) (double,double);
    double (*derivativeFunctionX) (double,double);
    double (*derivativeFunctionY) (double,double);

    struct differentiableFunction * derivativeStruct;
    
}differentiableFunction;

//F(x,y) = tanh(x*y)
extern differentiableFunction diffTanh;

//F(x,y) = (|x|)^y (prevents imaginary values)
extern differentiableFunction diffSignAbsPow;

void initializeStaticDifferientiableFunctions();

#endif