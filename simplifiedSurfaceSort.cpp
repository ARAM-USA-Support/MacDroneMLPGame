#include "simplifiedSurfaceSort.h"
#include "object3D.h"
#include "screen3D.h"
#include <cstring>
#include <iostream>

#define TOTALX(a) ( ((a)->x1 + (a)->x2 + (a)->x3) )
#define TOTALY(a) ( ((a)->y1 + (a)->y2 + (a)->y3) )
#define TOTALZ(a) ( ((a)->z1 + (a)->z2 + (a)->z3) )
#define MEASURE(a) ( ( TOTALZ(a)*TOTALZ(a) + TOTALY(a)*TOTALY(a) + TOTALX(a)*TOTALX(a) ) )

#define INVINDEX(a) (a)//(length - a - 1)

double minZ(struct simplifiedTriangularSurface3D * surface){
    double ret = surface->z1;
    if(abs(surface->z2) < ret) ret = surface->z2;
    if(abs(surface->z3) < ret) ret = surface->z3;
    return ret;
}

double maxZ(struct simplifiedTriangularSurface3D * surface){
    double ret = surface->z1;
    if(abs(surface->z2) > ret) ret = surface->z2;
    if(abs(surface->z3) > ret) ret = surface->z3;
    return ret;
}


void swapElement(struct simplifiedTriangularSurface3D * surfaceArray, int indexA, int indexB ){

    struct simplifiedTriangularSurface3D * e1 = &surfaceArray[indexA];
    struct simplifiedTriangularSurface3D * e2 = &surfaceArray[indexB];

    float pointls [20];
    //copy first element to temporary buffer
    memcpy(pointls,e1,sizeof(struct simplifiedTriangularSurface3D));

    //copy second element to first
    memcpy(e1,e2,sizeof(struct simplifiedTriangularSurface3D));

    //copy buffer to second element
    memcpy(e2,pointls,sizeof(struct simplifiedTriangularSurface3D));
}


void heapify(struct simplifiedTriangularSurface3D * arr, int n, int i, struct scene3D * scene) {
    int largest = i;       // Initialize largest as root
    int left = 2 * i + 1;  // left = 2*i + 1
    int right = 2 * i + 2; // right = 2*i + 2

    // If left child is larger than root
    if (left < n && MEASURE(&(arr[left])) > MEASURE(&(arr[largest])))
        largest = left;

    // If right child is larger than largest so far
    if (right < n && MEASURE(&(arr[right])) > MEASURE(&(arr[largest])))
        largest = right;

    // If largest is not root
    if (largest != i) {
        swapElement(arr, i, largest);

        // Recursively heapify the affected sub-tree
        heapify(arr, n, largest,scene);
    }
}

void heapSortSimplifiedSurfaceArray(struct simplifiedTriangularSurface3D * surfaceArray, int length, struct scene3D * scene){
    // 1. Build Heap (rearrange array)
    // Start from the last non-leaf node and move up to 0
    for (int i = length / 2 - 1; i >= 0; i--)
        heapify(surfaceArray, length, i,scene);

    // 2. One by one extract an element from heap
    for (int i = length - 1; i > 0; i--) {
        // Move current root (Maximum Z) to end
        swapElement(surfaceArray, 0, i);

        // call max heapify on the reduced heap
        // TswapElement(surfaceArray, 0, i);his puts the next largest element at index 0 for the next pass
        heapify(surfaceArray, i, 0,scene);
    }

    for(int i = 0; i < length/2; i++){
        swapElement(surfaceArray, length -1 -i, i);
    }
    
    // Result: The array is now sorted [Smallest TotalZ ... Largest TotalZ]
}