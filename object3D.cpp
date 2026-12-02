#include<iostream>
#include<cmath>

#include "object3D.h"


uint32_t getColorCode(uint8_t alpha, uint8_t red, uint8_t green, uint8_t blue){
    uint32_t out = 0;
    out += alpha << 24;
    out += blue <<16;
    out += green << 8;
    out += red;
    return out;
}


//absolute accessors

double getPointAbsX(struct point3D * point){
    if(point->tiePoint!=0){
        
        return point->x+getPointAbsX(point->tiePoint);
    }
    
    return point->x;
}

double getPointAbsY(struct point3D * point){

    //std::cout << "Actual Y "<< point->y <<std::endl;
    //std::cout << "Virtual Y "<< point->virtualY <<std::endl;
    if(point->tiePoint!=0){
        return point->y+getPointAbsY(point->tiePoint);
    }
    return point->y;
}

double getPointAbsZ(struct point3D * point){

    //std::cout << "Actual Z "<< point->z <<std::endl;
    //std::cout << "Virtual Z "<< point->virtualZ <<std::endl;
    if(point->tiePoint!=0){
        return point->z+getPointAbsZ(point->tiePoint);
    }
    return point->z;
}

//virtual accessors

double getPointVirtualX(struct point3D * point){
    return point->virtualX;
}

double getPointVirtualY(struct point3D * point){
    return point->virtualY;
}

double getPointVirtualZ(struct point3D * point){
    return point->virtualZ;
}

double getNewVirtualizationCode(double lastCode){
    double code = lastCode;
    while(code == 0 || code == (double)NULL || code == lastCode){
        code += 1;
    }
    return code;
}


void _updatePointVirtualTranslatation_A( struct point3D * pt){

    //translate point
    double curX = getPointAbsX(pt);
    double curY = getPointAbsY(pt);
    double curZ = getPointAbsZ(pt);

    pt->virtualX = curX;
    pt->virtualY = curY;
    pt->virtualZ = curZ;


}

void _updatePointVirtualTranslatation_B( struct point3D * pt,double xPos, double yPos, double zPos){

    //grab point
    double curX = pt->virtualX;
    double curY = pt->virtualY;
    double curZ = pt->virtualZ;

    //std::cout<<"Point virtual x : "<<curX<<" - Point virtual y : "<<curY<<" - Point virtual z : "<<curZ<<std::endl;

    curX = curX+xPos;
    curY = curY+yPos;
    curZ = curZ+zPos;

    pt->virtualX = curX;
    pt->virtualY = curY;
    pt->virtualZ = curZ;


    //std::cout<<"end Point virtual z : "<<curZ<<std::endl;


}

void _updatePointVirtualRotation_A( struct point3D * pt, double thetaDegrees, double phiDegrees, double psiDegrees){

    //grab point
    double curX = pt->virtualX;
    double curY = pt->virtualY;
    double curZ = pt->virtualZ;

    //rotate in theta direction
    double radians = thetaDegrees*PI/180;

    double tempX = curX*std::cos(radians)+curY*std::sin(radians);
    curY = -curX*std::sin(radians)+curY*std::cos(radians);
    curX = tempX;

    //rotate in phi direction
    radians = phiDegrees*PI/180;

    pt->virtualX = curX*std::cos(radians) - curZ*std::sin(radians);
    pt->virtualY = curY;
    pt->virtualZ = curX*std::sin(radians) + curZ*std::cos(radians);

   //rotate in psi direction
    radians = psiDegrees*PI/180;

    pt->virtualX = curX;
    pt->virtualY = curY*std::cos(radians) + curZ*std::sin(radians);
    pt->virtualZ = -curY*std::sin(radians) + curZ*std::cos(radians);


}

void setPointVirtualTranslatationAndAngle( struct point3D * pt, double xPos, double yPos, double zPos, double thetaDegrees, double phiDegrees, double psiDegrees, double virtualizationCode){

    double radians;


    //translate point
    double curX = getPointAbsX(pt);
    double curY = getPointAbsY(pt);
    double curZ = getPointAbsZ(pt);


    curX = curX+xPos;
    curY = curY+yPos;
    curZ = curZ+zPos;

    //rotate in theta direction
    radians = thetaDegrees*PI/180;

    double tempX = curX*std::cos(radians)+curY*std::sin(radians);
    curY = -curX*std::sin(radians)+curY*std::cos(radians);
    curX = tempX;

    //rotate in phi direction
    radians = phiDegrees*PI/180;

    pt->virtualX = curX*std::cos(radians) - curZ*std::sin(radians);
    pt->virtualY = curY;
    pt->virtualZ = curX*std::sin(radians) + curZ*std::cos(radians);

    //set virtualization ccode
    pt->virtualizationCode = virtualizationCode;

}


void rotateAroundVirtualCenter(struct object3D * obj, double theta, double phi, double psi){
    if(theta!=0){

        double radians = theta*(PI)/180;
        for(int i = 0; i < obj->numberOfTriangularSurface3Ds; i++){
            struct triangularSurface3D * surface = obj->surfaces[i];
            //struct point3D * points [] = {&surface->pointA,&surface->pointB,&surface->pointC};
            for(int p = 0; p < 3; p++){
                struct point3D * point = &(surface->pointA)+p;

                double difX = point->virtualX - obj->centerPoint.virtualX;
                double difY = point->virtualY - obj->centerPoint.virtualY;
                double t1 = obj->centerPoint.virtualX - difX*std::sin(radians) + difY*std::cos(radians);
                double t2 = obj->centerPoint.virtualY + difX*std::cos(radians) + difY*std::sin(radians);
                point->virtualX = t1;
                point->virtualY = t2;
            }
        }

    }
    if(phi != 0){

        double radians = phi*(PI)/180;
        for(int i = 0; i < obj->numberOfTriangularSurface3Ds; i++){
            struct triangularSurface3D * surface = obj->surfaces[i];
            for(int p = 0; p < 3; p++){
                struct point3D * point = &(surface->pointA)+p;
                double difX = point->virtualX - obj->centerPoint.virtualX;
                double difZ = point->virtualZ - obj->centerPoint.virtualZ;

                double t1 = obj->centerPoint.virtualX + difX*std::cos(radians) - difZ*std::sin(radians);
                double t2 = obj->centerPoint.virtualZ + difX*std::sin(radians) + difZ*std::cos(radians);
                point->virtualX = t1;
                point->virtualZ = t2;
            }
        }

    }

    if(psi != 0){

        double radians = psi*(PI)/180;
        for(int i = 0; i < obj->numberOfTriangularSurface3Ds; i++){
            struct triangularSurface3D * surface = obj->surfaces[i];
            for(int p = 0; p < 3; p++){
                struct point3D * point = &(surface->pointA)+p;
                double difY = point->virtualY - obj->centerPoint.virtualY;
                double difZ = point->virtualZ - obj->centerPoint.virtualZ;

                double t1 = obj->centerPoint.virtualY + difY*std::cos(radians) - difZ*std::sin(radians);
                double t2 = obj->centerPoint.virtualZ + difY*std::sin(radians) + difZ*std::cos(radians);
                point->virtualY = t1;
                point->virtualZ = t2;
            }
        }

    }

}


void setObjVirtualTranslatationAndAngle( struct object3D * obj, double xPos, double yPos, double zPos, double thetaDegrees, double phiDegrees, double psiDegrees, double virtualizationCode){
    
    _updatePointVirtualTranslatation_A(&obj->centerPoint);
    for(int i = 0; i < obj->numberOfTriangularSurface3Ds; i++){

        _updatePointVirtualTranslatation_A(&obj->surfaces[i]->pointA);
        _updatePointVirtualTranslatation_A(&obj->surfaces[i]->pointB);
        _updatePointVirtualTranslatation_A(&obj->surfaces[i]->pointC);
        _updatePointVirtualTranslatation_A(&obj->surfaces[i]->centerPoint);

    }
    rotateAroundVirtualCenter(obj,obj->absoluteThetaDegrees,obj->absolutePhiDegrees,obj->absolutePsiDegrees);

    _updatePointVirtualTranslatation_B(&obj->centerPoint,xPos,yPos,zPos);
    for(int i = 0; i < obj->numberOfTriangularSurface3Ds; i++){

        _updatePointVirtualTranslatation_B(&obj->surfaces[i]->pointA,xPos,yPos,zPos);
        _updatePointVirtualTranslatation_B(&obj->surfaces[i]->pointB,xPos,yPos,zPos);
        _updatePointVirtualTranslatation_B(&obj->surfaces[i]->pointC,xPos,yPos,zPos);
        _updatePointVirtualTranslatation_B(&obj->surfaces[i]->centerPoint,xPos,yPos,zPos);
        //std::cout<<"at surface: "<<i+1<<std::endl;

    }

    _updatePointVirtualRotation_A(&obj->centerPoint,thetaDegrees,phiDegrees,psiDegrees);
    for(int i = 0; i < obj->numberOfTriangularSurface3Ds; i++){

        _updatePointVirtualRotation_A(&obj->surfaces[i]->pointA,thetaDegrees,phiDegrees,psiDegrees);
        _updatePointVirtualRotation_A(&obj->surfaces[i]->pointB,thetaDegrees,phiDegrees,psiDegrees);
        _updatePointVirtualRotation_A(&obj->surfaces[i]->pointC,thetaDegrees,phiDegrees,psiDegrees);
        _updatePointVirtualRotation_A(&obj->surfaces[i]->centerPoint,thetaDegrees,phiDegrees,psiDegrees);
        //std::cout<<"at surface: "<<i+1<<std::endl;

    }

    //std::cout<<"done virtualizing"<<std::endl;

    /*setPointVirtualTranslatationAndAngle(&obj->centerPoint,xPos,yPos,zPos,thetaDegrees,phiDegrees,virtualizationCode);
    for(int i = 0; i < obj->numberOfTriangularSurface3Ds; i++){

        setPointVirtualTranslatationAndAngle(&obj->surfaces[i]->pointA,xPos,yPos,zPos,thetaDegrees,phiDegrees,virtualizationCode);
        setPointVirtualTranslatationAndAngle(&obj->surfaces[i]->pointB,xPos,yPos,zPos,thetaDegrees,phiDegrees,virtualizationCode);
        setPointVirtualTranslatationAndAngle(&obj->surfaces[i]->pointC,xPos,yPos,zPos,thetaDegrees,phiDegrees,virtualizationCode);
        setPointVirtualTranslatationAndAngle(&obj->surfaces[i]->centerPoint,xPos,yPos,zPos,thetaDegrees,phiDegrees,virtualizationCode);

    }*/
}

void normalizeUnitVector( struct unitVector3D * vectorIn){
    double a = vectorIn->x;
    double b = vectorIn->y;
    double c = vectorIn->z;
    double norm = (double)(a*a+b*b+c*c);
    vectorIn->x = a/norm;
    vectorIn->y = b/norm;
    vectorIn->z = c/norm;
}

void unitCrossProduct(struct unitVector3D * out, struct unitVector3D * vectorA, struct unitVector3D * vectorB){
    out->x = (vectorA->y*vectorB->z) - (vectorA->z*vectorB->y);
    out->y = (vectorA->z*vectorB->x) - (vectorA->x*vectorB->z);
    out->z = (vectorA->x*vectorB->y) - (vectorA->y*vectorB->x);
    normalizeUnitVector(out);
}

double dotProduct( struct unitVector3D * vectorA, struct unitVector3D * vectorB){
    return vectorA->x*vectorB->x+vectorA->y*vectorB->y+vectorA->z*vectorB->z;
}


void constructTriangularSurfaceNormal(struct triangularSurface3D * surfaceIn){


    double x1 = surfaceIn->pointA.virtualX;
    double y1 = surfaceIn->pointA.virtualY;
    double z1 = surfaceIn->pointA.virtualZ;

    double x2 = surfaceIn->pointB.virtualX;
    double y2 = surfaceIn->pointB.virtualY;
    double z2 = surfaceIn->pointB.virtualZ;

    double x3 = surfaceIn->pointC.virtualX;
    double y3 = surfaceIn->pointC.virtualY;
    double z3 = surfaceIn->pointC.virtualZ;

    std::cout << "Surface P1: " <<std::endl;
    std::cout << "x,y,z : "<<x1<<" , "<<y1<<" , "<<z1<<" , "<<std::endl;
    std::cout << "Surface P2: " <<std::endl;
    std::cout << "x,y,z : "<<x2<<" , "<<y2<<" , "<<z2<<" , "<<std::endl;
    std::cout << "Surface P3: " <<std::endl;
    std::cout << "x,y,z : "<<x3<<" , "<<y3<<" , "<<z3<<" , "<<std::endl;

    double vectorAx = (x1-x2);
    double vectorAy = (y1-y2);
    double vectorAz = (z1-z2);

    double vectorBx = (x1-x3);
    double vectorBy = (y1-y3);
    double vectorBz = (z1-z3);

    std::cout << "Vector P1 to P2: " <<std::endl;
    std::cout << "x,y,z : "<<vectorAx<<" , "<<vectorAy<<" , "<<vectorAz<<" , "<<std::endl;

    std::cout << "Vector P1 to P3: " <<std::endl;
    std::cout << "x,y,z : "<<vectorBx<<" , "<<vectorBy<<" , "<<vectorBz<<" , "<<std::endl;

    struct unitVector3D * out = &(surfaceIn->normalVector);

    out->x = (vectorAy*vectorBz) - (vectorAz*vectorBy);
    out->y = (vectorAz*vectorBx) - (vectorAx*vectorBz);
    out->z = (vectorAx*vectorBy) - (vectorAy*vectorBx);

    std::cout << "Surface Normal: " <<std::endl;
    std::cout << "x,y,z : "<<out->x<<" , "<<out->y<<" , "<<out->z<<" , "<<std::endl;
    //normalizeUnitVector(out);

}

void constructTriangularSurface3D(struct triangularSurface3D * surfaceIn, double x1, double y1, double z1, double x2, double y2, double z2, double x3, double y3, double z3, uint32_t colorCode, bool isRightHanded){
    
    surfaceIn->centerPoint.x=(x1+x2+x3)/3;
    surfaceIn->centerPoint.y=(y1+y2+y3)/3;
    surfaceIn->centerPoint.z=(z1+z2+z3)/3;
    surfaceIn->centerPoint.tiePoint = NULL;
    
    surfaceIn->pointA.x = x1 - surfaceIn->centerPoint.x;
    surfaceIn->pointA.y = y1 - surfaceIn->centerPoint.y;
    surfaceIn->pointA.z = z1 - surfaceIn->centerPoint.z;
    surfaceIn->pointA.tiePoint = &surfaceIn->centerPoint;

    surfaceIn->pointB.x = x2 - surfaceIn->centerPoint.x;
    surfaceIn->pointB.y = y2 - surfaceIn->centerPoint.y;
    surfaceIn->pointB.z = z2 - surfaceIn->centerPoint.z;
    surfaceIn->pointB.tiePoint = &surfaceIn->centerPoint;

    surfaceIn->pointC.x = x3 - surfaceIn->centerPoint.x;
    surfaceIn->pointC.y = y3 - surfaceIn->centerPoint.y;
    surfaceIn->pointC.z = z3 - surfaceIn->centerPoint.z;
    surfaceIn->pointC.tiePoint = &surfaceIn->centerPoint;

    struct unitVector3D vectA;
    vectA.x = (x1-x2);
    vectA.y = (y1-y2);
    vectA.z = (z1-z2);

    struct unitVector3D vectB;
    vectB.x = (x1-x3);
    vectB.y = (y1-y3);
    vectB.z = (z1-z3);

    if(isRightHanded) unitCrossProduct(&(surfaceIn->normalVector),&vectA,&vectB);
    else unitCrossProduct(&(surfaceIn->normalVector),&vectB,&vectA);

    surfaceIn->colorCode = colorCode;
}

void reconstructCubeObject(struct object3D * objPtr, double width, double length, double height, uint32_t colorCode){
    

    struct triangularSurface3D  ** triangularSurfacesLs = objPtr->surfaces;

    for(int i = 0; i < 12; i++){
        triangularSurfacesLs[i]->colorCode = colorCode;
    }




    double largestDimension = width;
    if(height > largestDimension) largestDimension = height;
    if(length > largestDimension) largestDimension = length;
    
    
    objPtr->centerPoint.tiePoint = NULL;

    double chosenX[4];
    double chosenY[4];
    double chosenZ[4];

    bool reverseFirstCoordOrder = false;
    bool reverseSecondCoordOrder = false;

    for(int i = 0; i < 6;i++){
        struct triangularSurface3D * surface = triangularSurfacesLs[2*i];
        struct triangularSurface3D * surface2 = triangularSurfacesLs[2*i+1];

        reverseFirstCoordOrder = false;
        reverseSecondCoordOrder = true;


        //logic to construct surface here

        //i==0 is the back surface, i==1 is the front
        if( (i==0) || (i==1) ){
            for(int k = 0; k < 4; k++){
                if(k%2==0) chosenX[k] =  width/2;
                else chosenX[k] = - width/2;
                
                if(k < 2) chosenY[k] =  length/2;
                else chosenY[k] =  - length/2;

                if(i==0){
                    chosenZ[k] =  height/2;
                    reverseFirstCoordOrder = true;
                    reverseSecondCoordOrder = false;
                }
                else{
                    chosenZ[k] = - height/2;
                }
            }
        }

        //i==2 is left, i==3 is right
        if((i==2)||(i==3)){
            for(int k = 0; k < 4; k++){
                if(k%2==0) chosenZ[k] =  height/2;
                else chosenZ[k] = - height/2;
                
                if(k < 2) chosenY[k] =  length/2;
                else chosenY[k] = - length/2;

                if(i==2){
                    chosenX[k] =  width/2;
                    
                }
                else{
                    chosenX[k] = - width/2;

                    reverseFirstCoordOrder = false;
                    reverseSecondCoordOrder = true;
                }
            }
        }

        //i==4 is bottom, i==5 is top

        if((i==4)||(i==5)){
            for(int k = 0; k < 4; k++){
                if(k%2==0) chosenX[k] = width/2;
                else chosenX[k] = - width/2;

                if(k < 2) chosenZ[k] =  height/2;
                else chosenZ[k] = - height/2;

                if(i==4){
                    chosenY[k] =  length/2;
                }
                else{
                    chosenY[k] = - length/2;

                    reverseFirstCoordOrder = true;
                    reverseSecondCoordOrder = false;
                }
            }
        }


        double x1 = chosenX[0];
        double y1 = chosenY[0];
        double z1 = chosenZ[0];

        double x2 = chosenX[1];
        double y2 = chosenY[1];
        double z2 = chosenZ[1];

        double x3 = chosenX[2];
        double y3 = chosenY[2];
        double z3 = chosenZ[2];

        /*
        std::cout<<"Making Surface 1"<<std::endl;
        std::cout << "Point 1: X "<<x1<<" : Y "<<y1<<" : Z "<<z1<<std::endl;
        std::cout << "Point 2: X "<<x2<<" : Y "<<y2<<" : Z "<<z2<<std::endl;
        std::cout << "Point 3: X "<<x3<<" : Y "<<y3<<" : Z "<<z3<<std::endl;
        */

        /*
        if(i!=3){
            constructTriangularSurface3D(surface,x1,y1,z1,x1,y1,z1,x1,y1,z1,colorCode,false);
            constructTriangularSurface3D(surface2,x1,y1,z1,x1,y1,z1,x1,y1,z1,colorCode,false);
            continue;
        }
        */

        if(!reverseFirstCoordOrder)constructTriangularSurface3D(surface,x1,y1,z1,x2,y2,z2,x3,y3,z3,colorCode,false);
        else constructTriangularSurface3D(surface,x2,y2,z2,x1,y1,z1,x3,y3,z3,colorCode,false);

        x1 = chosenX[3];
        y1 = chosenY[3];
        z1 = chosenZ[3];



        /*std::cout<<"Making Surface 2"<<std::endl;

        std::cout << "Point 1: X "<<x1<<" : Y "<<y1<<" : Z "<<z1<<std::endl;
        std::cout << "Point 2: X "<<x2<<" : Y "<<y2<<" : Z "<<z2<<std::endl;
        std::cout << "Point 3: X "<<x3<<" : Y "<<y3<<" : Z "<<z3<<std::endl;*/

        if(!reverseSecondCoordOrder)constructTriangularSurface3D(surface2,x1,y1,z1,x2,y2,z2,x3,y3,z3,colorCode,false);
        else constructTriangularSurface3D(surface2,x1,y1,z1,x3,y3,z3,x2,y2,z2,colorCode,false);

        surface->centerPoint.tiePoint = &objPtr->centerPoint;
        surface2->centerPoint.tiePoint = &objPtr->centerPoint;

        /*std::cout<<"Surface 1"<<std::endl;

        std::cout << "Point 1: X "<<surface->pointA.x<<" : Y "<<surface->pointA.y<<" : Z "<<surface->pointA.z<<std::endl;
        std::cout << "Point 2: X "<<surface->pointB.x<<" : Y "<<surface->pointB.y<<" : Z "<<surface->pointB.z<<std::endl;
        std::cout << "Point 3: X "<<surface->pointC.x<<" : Y "<<surface->pointC.y<<" : Z "<<surface->pointC.z<<std::endl;

        std::cout<<"Surface 2"<<std::endl;
        
        std::cout << "Point 1: X "<<surface2->pointA.x<<" : Y "<<surface2->pointA.y<<" : Z "<<surface2->pointA.z<<std::endl;
        std::cout << "Point 2: X "<<surface2->pointB.x<<" : Y "<<surface2->pointB.y<<" : Z "<<surface2->pointB.z<<std::endl;
        std::cout << "Point 3: X "<<surface2->pointC.x<<" : Y "<<surface2->pointC.y<<" : Z "<<surface2->pointC.z<<std::endl;
        */

        //colorCode += 40;

    }
    

}




void constructCubeObject(struct object3D * objPtr, double width, double length, double height, double centerX, double centerY, double centerZ, uint32_t colorCode){
    
    struct triangularSurface3D  ** triangularSurfacesLs;

    objPtr->numberOfTriangularSurface3Ds = 12;

    triangularSurfacesLs = new struct triangularSurface3D  * [12];

    objPtr->surfaces = triangularSurfacesLs;

    for(int i = 0; i < 12; i++){
        triangularSurfacesLs[i] = new struct triangularSurface3D;
    }
    objPtr->surfaces = triangularSurfacesLs;


    objPtr->centerPoint.x = centerX;
    objPtr->centerPoint.y = centerY;
    objPtr->centerPoint.z = centerZ;

    reconstructCubeObject(objPtr,width,length,height,colorCode);

}




void get2DProjection(struct visibleEdge * visEdge, struct triangularSurface3D * surfacePtr, double screenHeight, double screenWidth,double screenScale){

    
    struct point3D * points [] = {&(surfacePtr->pointA),&surfacePtr->pointB,&surfacePtr->pointC};
    int16_t * storeLocX [] = {&(visEdge->x1),&(visEdge->x2),&(visEdge->x3)};
    int16_t * storeLocY [] = {&(visEdge->y1),&(visEdge->y2),&(visEdge->y3)};

    double avgRadius = 0;

    for(int i = 0; i < 3; i++){
        double vX = getPointVirtualX(points[i]);
        double vY = getPointVirtualY(points[i]);
        double vZ = getPointVirtualZ(points[i]);

        double radius = sqrt( (vX)*(vX)+(vY)*(vY)+(vZ+LENS_DISTANCE)*(vZ+LENS_DISTANCE) );
        avgRadius+= radius;
        if(vZ > 0 )
        
        //std::cout << "Getting Projection of Point "<<i+1<<" Radius is "<<radius<<std::endl;
        //std::cout << "Virtual Coords "<< vX <<" , "<<vY<<" , "<<vZ<<std::endl;
        if(vZ > MIN_DISTANCE ){
            *storeLocX[i] = (int16_t)(screenWidth/2 + (int)((screenScale*vX/vZ)));
            *storeLocY[i] = (int16_t)(screenHeight/2 + (int)((screenScale*vY/vZ)));
        }else{
            //delete triangle behind viewer
            for(int k = 0; k < 3; k++){
                *storeLocX[k] = 0;
                *storeLocY[k] = 0;
            }
            avgRadius = -1;
            break;
        }
    }
    avgRadius /= 3;

    visEdge->colorCode = surfacePtr->colorCode;
    visEdge->extraField = avgRadius;
}

//Fov Field of view in degrees
// Aspect: Screen Width / Screen Height
// Near/Far: Clipping planes
void makeGpuMatrix(struct gpuMatrix4x4* matrix, float fovyDegrees, float aspect, float nearZ, float farZ){
    float fovRad = fovyDegrees * (PI / 180.0f);
    float yScale = 1.0f / tan(fovRad * 0.5f);
    float xScale = yScale / aspect;
    float zRange = farZ - nearZ;
    float zScale = -(farZ) / zRange; // Metal Standard (0 to 1 Z-Clip)
    float wzScale = -(farZ * nearZ) / zRange;

    // Initialize to zero
    memset(matrix,0,16*sizeof(float));

    matrix->m[MATRIXPOS(0,0)] = xScale;  //1
    matrix->m[MATRIXPOS(1,1)] = yScale; //5
    matrix->m[MATRIXPOS(2,2)] = zScale;   //10
    matrix->m[MATRIXPOS(2,3)] = -1.0f; // This -1.0 puts Z into W, triggering the hardware divide //11
    matrix->m[MATRIXPOS(3,2)] = wzScale; //14

    return;
}

void moveObjectToNewPositon(struct object3D * obj, double x, double y, double z){
    obj->centerPoint.x = x;
    obj->centerPoint.y = y;
    obj->centerPoint.z = z;
}

void rotateObjectToNewTheta(struct object3D * obj, double thetaRadians){
    obj->absoluteThetaDegrees = thetaRadians;
}

void rotateObjectToNewPhi(struct object3D * obj, double phiRadians){
    obj->absolutePhiDegrees = phiRadians;
}

void rotateObjectToNewPsi(struct object3D * obj, double psiRadians){
    obj->absolutePsiDegrees = psiRadians;
}