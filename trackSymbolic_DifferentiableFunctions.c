
#include "trackSymbolic_DifferentiableFunctions.h"

differentiableFunction diffTanh;

//F(x,y) = (|x|)^y (prevents imaginary values)
differentiableFunction diffSignAbsPow;


double _twoArgTanh(double x, double y){
    double a = tanh(x);
    if(isnan(a)) a = 0.000001;
    return a;
}

double _twoArgSecSq(double x, double y){
    double a = 1/cosh(x);
    if(isnan(a)) a = 0.000001;
    return a*a;
}

double _twoArgSignAbsPow(double x, double y){
    int mul = 1;
    if(x < 0){
        mul = -1;
        x = fabs(x);
    }
    double b = pow(x,y);
    if(isnan(b)) b = 0.000001;
    return mul*b;
}

double _twoArgSignAbsPowDerivativeX(double x, double y){
    int mul = 1;
    if(x < 0){
        mul = -1;
        x = fabs(x);
    }
    double b = pow(x,y-1);
    if(isnan(b)) b = 0.000001;
    if(isnan(y)) y = 0.000001;
    return mul*(y)*b;
}

double _twoArgSignAbsPowDerivativeY(double x, double y){
    int mul = 1;
    if(x < 0){
        mul = -1;
        x = fabs(x);
    }
    double b = pow(x,y);
    double c = log(x);
    if(isnan(b)) b = 0.000001;
    if(isnan(c)) c = 0.000001;
    return mul*b*c;
}



//this function must be claled to initalize the functions in memory
void initializeStaticDifferientiableFunctions(){
    diffTanh.thisFunction = _twoArgTanh;
    diffTanh.derivativeFunctionX = _twoArgSecSq;
    diffTanh.derivativeFunctionY = 0;

    diffSignAbsPow.thisFunction = _twoArgSignAbsPow;
    diffSignAbsPow.derivativeFunctionX = _twoArgSignAbsPowDerivativeX;
    diffSignAbsPow.derivativeFunctionY = _twoArgSignAbsPowDerivativeY;
}

