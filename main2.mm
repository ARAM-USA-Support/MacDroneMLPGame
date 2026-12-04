#include <iostream>
#include <vector>
#import <Cocoa/Cocoa.h>
#import <Metal/Metal.h>
#import <QuartzCore/CAMetalLayer.h>
#import <QuartzCore/QuartzCore.h>
#include <fstream>
#include <sstream>
#include <iomanip>
#include <string>
#include "object3D.h"
#include "screen3D.h"
#include "game.h"
#include "simplifiedSurfaceSort.h"

#define PI (3.1415)


#define ISNAN(a) (((a+1)*a - a)!=a*a)

//#import "game.h"

#define SCREEN_HEIGHT (600)
#define SCREEN_WIDTH (800)

#ifndef MAIN_C
#define MAIN_C



void constructVisibleEdge(void * ptr, int x1, int y1, int x2, int y2, int x3, int y3, uint32_t colorCode){
    struct visibleEdge * out = (struct visibleEdge *)ptr;
    out->x1 = x1;
    out->y1 = y1;
    out->x2 = x2;
    out->y2 = y2;
    out->x3 = x3;
    out->y3 = y3;
    out->colorCode = colorCode;
}

struct  visibleEdge * * visibleEdges = new struct visibleEdge * [MAX_VISIBLE_EDGES];
struct  visibleEdge * * renderingVisibleEdges;
uint8_t visibleEdgesBitmap [MAX_VISIBLE_EDGES];
int nextFreeVisibleEdge = -1;
bool gameStarted = false;

int addVisibleEdge(struct  visibleEdge * edge){
    //find next available visible edge
    if(nextFreeVisibleEdge == -1){
        nextFreeVisibleEdge = -1;
        for(int i = 0; i < MAX_VISIBLE_EDGES;i++){
            if(!visibleEdgesBitmap[i]){
                nextFreeVisibleEdge = i;
                break;
            }
        }
    }

    if(nextFreeVisibleEdge==-1) return -1;

    //add edge
    visibleEdgesBitmap[nextFreeVisibleEdge] = (uint8_t)1;
    visibleEdges[nextFreeVisibleEdge] = edge;
    int out = nextFreeVisibleEdge;

    //do search for next open slot
    for(int i = nextFreeVisibleEdge; i < MAX_VISIBLE_EDGES; i++){
        if(!visibleEdgesBitmap[i]){
            nextFreeVisibleEdge = i;
            break;
        }
    }
    return out;
}

void initVisibleEdgeList(){
    for(int i = 0; i < MAX_VISIBLE_EDGES; i++){
        visibleEdgesBitmap[i] = (uint8_t)0;
        visibleEdges[i] = NULL;
    }

}

void removeVisibleEdge(int index){

    if(index == -1) return;

    //remove edge
    visibleEdgesBitmap[index] = (uint8_t)0;
    
    //check if this now the new next free slot
    if(index < nextFreeVisibleEdge) nextFreeVisibleEdge = index;
}

void deleteAllVisibleEdges(){
    for(int i = 0; i< MAX_VISIBLE_EDGES; i++){
        if(visibleEdgesBitmap[i]){
            delete visibleEdges[i];
            visibleEdgesBitmap[i] = 0;
        }
    }
    nextFreeVisibleEdge = 0;
}

void adjustVisibleEdge(int index, int x1, int y1, int x2, int y2, int x3, int y3){
    //grab relevant edge
    struct visibleEdge * edge = visibleEdges[index];
    
    //adjust points
    edge->x1 = x1;
    edge->y1 = y1;
    edge->x2 = x2;
    edge->y2 = y2;
    edge->x3 = x3;
    edge->y3 = y3;
}


int isBelowEdge(int x, int y, int centerX, int centerY, int x1, int y1, int x2, int y2);

bool isInsideTraingle(int px, int py, int x1, int y1, int x2, int y2, int x3, int y3){
    int avX = (x1+x2+x3)/3;
    int avY = (y1+y2+y3)/3;

    int relX = px - avX;
    int relY = py - avY;

    int test = 0;
    int ls[3];
    ls[0] = isBelowEdge( px, py, avX, avY, x1, y1, x2, y2);
    ls[1] = isBelowEdge( px, py, avX, avY, x2, y2, x3, y3);
    ls[2] = isBelowEdge( px, py, avX, avY, x3, y3, x1, y1);
    bool isInsideBounds = false;
    for(int i = 0; i < 3; i++){
        if(ls[i]!=0) isInsideBounds = true;
        test += ls[i];
    }
    if((test==0)&&isInsideBounds) return true;

    return false;
}


//returns 1 for below edge, -1 for below edge, and 0 for outside of x bounds
int isBelowEdge(int x, int y, int centerX, int centerY, int x1, int y1, int x2, int y2){
    
    if(x2 < x1){
        int t1 = y1;
        int t2 = x1;
        y1 = y2;
        y2 = t1;
        x1 = x2;
        x2 = t2;
    }

    int lowestY = y1;
    int highestY = y2;
    if(y1>y2){
        lowestY = y2;
        highestY = y1;
    }

    int lowestX = x1;
    int highestX = x2;
    if(x1>x2){
        lowestX = x2;
        highestX = x1;
    }


    //if(y > highestY) return -1;
    if(x > highestX || x < lowestX) return 0;


    if(x1==x2){
        if(x==x1) return 1;
        return -1;
    }

    int dividingY = y1 + (y2-y1)*(x-x1)/(x2-x1);

    if(y >= dividingY) return -1;
    
    return 1;
}

std::string readFile(const char* filename) {
    std::ifstream in(filename);
    if (!in) {
        std::cerr << "Error: Could not open " << filename << std::endl;
        return "";
    }
    std::stringstream buffer;
    buffer << in.rdbuf();
    return buffer.str();
}





    extern double droneTargetX;
    extern double droneTargetY;
    extern double droneTargetAngle;
    extern double lastError;
    extern double points;
    extern int tanksKilled;
    extern int screenState;
    extern int screenMessageTimer;
    extern std::string screenMessage;
    extern std::string screenSubtitleMessage;
    extern int lives;
    extern void changeButtonStates(int stateIndex, int stateAdj);
    extern void spaceBarPressed();
    extern void adjustAccelRate(int isUp);
    extern void togglePathMarkers();
    extern void togglePredictionMarkers();


    int windowX = 100;
    int windowY = 100;


class GraphicsEngine{
    private:
        //using void to hide Obj-c types from C++ header
        // actually these ate id<MTLDevice> , id<MTLCommandQueue> , and CAMetalLayer *

        void * m_commandQueue = 0;
        void * m_layer = 0;
        void * m_renderPipelineState = 0;
        void * m_computePipelineState = 0;

        //CPU back buffer
        int m_height = SCREEN_HEIGHT;
        int m_width = SCREEN_WIDTH;
        std::vector<uint32_t> m_cpuBuffer;

        gpuMatrix4x4 perspectiveMatrix;

        struct  visibleEdge * edge1R;

        enum renderType{
            STUPID_CPU,
            STUPID_GPU,
            COMPUTE_PROJECTION_GPU
        };

        void* m_edgeHeap = nullptr;




        int renderingAlgorythm = COMPUTE_PROJECTION_GPU;

        double virtualizationCode = 0;
        id<MTLDevice> device;
        //id<MTLBuffer> debugBuffer;

        std::vector<id<MTLBuffer>> m_edgeBuffers; // Keeps the objects alive
        std::vector<uint64_t> m_gpuAddresses;     // Replaces your raw 'bufferPointers' array
        

        //

        public:
            double cameraTheta = 0;
            double cameraPhi = 0;
            double cameraPsi = 0;
            double cameraX = 0;
            double cameraY = 0;
            double cameraZ = 0;
            bool isCPURenderType = true;
            int lastNumberOfEdges = 0;

            double timeStep = 0.1;

            struct screen3D mainScreen;



            bool debugGPU = false;

            uint64 * bufferPointers = 0;

            // Inside class GraphicsEngine -> public:
            bool keysDown[256] = {false};

            double speed = 10;


            void onKeyDown(unsigned short keyCode) {
                if (keyCode < 256) keysDown[keyCode] = true;
                std::cout << "Key Down: " << keyCode << std::endl;
                if((keyCode == 13))changeButtonStates(0,1);//droneTargetY+=speed;
                if((keyCode == 1))changeButtonStates(1,1); //droneTargetY-=speed;
                if((keyCode == 0)){ 
                    changeButtonStates(2,1);//droneTargetAngle-=speed;
                }
                if((keyCode == 2)){ 
                    changeButtonStates(3,1);
                    //droneTargetAngle+=speed;
                }
                if((keyCode == 126)){ 
                    changeButtonStates(4,1);
                    //droneTargetAngle+=speed;
                }
                if((keyCode == 125)){ 
                    changeButtonStates(5,1);
                    //droneTargetAngle+=speed;
                }
                if(keyCode == 12)togglePathMarkers();
                if(keyCode == 14)togglePredictionMarkers();
                if(keyCode == 49)spaceBarPressed();
            }

            void onKeyUp(unsigned short keyCode) {
                if (keyCode < 256) keysDown[keyCode] = false;
                std::cout << "Key Up: " << keyCode << std::endl;
                if((keyCode == 13))changeButtonStates(0,0);//droneTargetY+=speed;
                if((keyCode == 1))changeButtonStates(1,0); //droneTargetY-=speed;
                if((keyCode == 0)){ 
                    changeButtonStates(2,0);//droneTargetAngle-=speed;
                }
                if((keyCode == 2)){ 
                    changeButtonStates(3,0);
                    //droneTargetAngle+=speed;
                }
                if((keyCode == 126)){ 
                    changeButtonStates(4,0);
                    //droneTargetAngle+=speed;
                }
                if((keyCode == 125)){ 
                    changeButtonStates(5,0);
                    //droneTargetAngle+=speed;
                }
            }

            void onShiftChanged(bool shiftHeld) {
                std::cout << "Shift: " << shiftHeld << std::endl;
            }


            void copyVisibleEdgesToBuffer(){
                if (renderingAlgorythm == COMPUTE_PROJECTION_GPU) return;

                //std::cout << "copying visible edges to buffer" <<std::endl;
                
    

                int numEdges = 0;
                lastNumberOfEdges = 0;
                for(int i = 0; i < MAX_VISIBLE_EDGES;i++){
                    if(visibleEdgesBitmap[i]) numEdges ++;
                }

                //std::cout <<"Found "<<numEdges<<" visible edges"<<std::endl;

                if(bufferPointers!=0) delete [] bufferPointers;

                NSUInteger totalSize  = sizeof(struct visibleEdge)*(numEdges+1);

                // Create one buffer for all geometry this frame
                id<MTLBuffer> heap = [device newBufferWithLength:totalSize 
                                                        options:MTLResourceStorageModeShared];
                
                // STORE REFERENCE so it doesn't get released immediately!
                if (m_edgeHeap) CFRelease(m_edgeHeap);
                m_edgeHeap = (__bridge_retained void*)heap;

                // 4. Copy Data and Calculate Pointers
                // Get pointer to the start of the CPU memory
                uint8_t* heapContents = (uint8_t*)heap.contents;
                uint64_t heapBaseAddress = heap.gpuAddress;


                //std::cout << "deleted buffer pointer array" <<std::endl;

                bufferPointers = new uint64 [numEdges+1];

                int curIndex = -1;

                for(int i = 0; i < MAX_VISIBLE_EDGES;i++){
                    //std::cout <<"At "<<i+1<<std::endl;
                    if(!visibleEdgesBitmap[i]) continue;
                    //std::cout <<"This is a valid edge "<<std::endl;

                    struct visibleEdge * thisEdge = visibleEdges[i];

                    curIndex ++;


                    // A. Copy data into the big buffer (Flattening)
                    // Destination: heap start + (index * size)
                    NSUInteger offset = curIndex * sizeof(struct visibleEdge);
                    //std::cout <<"about to contents to memory location"<<offset<<std::endl;
                    memcpy(heapContents + offset, thisEdge, sizeof(struct visibleEdge));
                    //std::cout <<"copied contents "<<std::endl;

                    // B. Calculate the GPU Pointer
                    // The address is simply: Base Address + Offset
                    bufferPointers[curIndex] = heapBaseAddress + offset;
        
                }

                //std::cout << "Copied data vectors" <<std::endl;
                //null out last item
                bufferPointers[curIndex+1] = 0;
                //m_gpuAddresses.push_back(0);


                //std::cout << "added last null to vectors" <<std::endl;

                lastNumberOfEdges = numEdges;
            }

            void stupidRender(struct screen3D * screen){

                struct scene3D * scene = screen->allScenes[screen->currentScene];
                //std::cout << "Starting Stupid Render" <<std::endl;

                virtualizationCode = getNewVirtualizationCode(virtualizationCode);



                for(int i = 0; i < MAX_OBJECTS; i++){
                    //std::cout << "At Object "<<i+1<<std::endl;
                    //std::cout << "object pointer "<<scene->sceneObjects[i]<<std::endl;
                    if(scene->sceneObjects[i]==0){
                        //std::cout << "Object "<<i+1<<" was skipped"<<std::endl;
                        continue;
                    }
                    //std::cout << "At Object - Starting Surface "<<i+1<<std::endl;

                    //rotate object first
                    setObjVirtualTranslatationAndAngle(scene->sceneObjects[i],-cameraX,-cameraY,-cameraZ,cameraTheta,cameraPhi, cameraPsi,virtualizationCode);
                    
                    for(int k = 0; k < scene->sceneObjects[i]->numberOfTriangularSurface3Ds; k++){
                        struct triangularSurface3D * realSurf = scene->sceneObjects[i]->surfaces[k];
                        struct visibleEdge * newEdge = new struct visibleEdge;
                        get2DProjection(newEdge,realSurf,mainScreen.screenHeight,mainScreen.screenWidth,mainScreen.projectionScale);
                        addVisibleEdge(newEdge);
                        
                    }

                    
                }
                //now sort list by surface center to correctly render items
                struct visibleEdge * sortedEdges [MAX_VISIBLE_EDGES];
                int index = -1;
                bool isBiggest = false; 

                int total = 0;
                for(int i = 0; i < MAX_VISIBLE_EDGES;i++){
                    if(visibleEdgesBitmap[i]!=0) total ++;
                }
                
                while(index != total-1){
                    for(int i = 0; i < MAX_VISIBLE_EDGES;i++){
                        if(visibleEdgesBitmap[i]==0) continue;
                        if(visibleEdges[i]==0) continue;
                        isBiggest = true;
                        for(int k = 0; k < MAX_VISIBLE_EDGES;k++){
                            if(visibleEdgesBitmap[k]==0) continue;
                            if(visibleEdges[k]==0) continue;
                            if(visibleEdges[i]->extraField<visibleEdges[k]->extraField){
                                isBiggest = false;
                                break;
                            }

                            if(visibleEdges[k]->extraField<0){ //behind viewer, delete this
                                visibleEdgesBitmap[k]=0;
                                delete visibleEdges[k];
                            }
                        }
                    

                        
                        if(isBiggest){
                            index ++;
                            sortedEdges[index] = visibleEdges[i];
                            visibleEdges[i] = 0;
                            visibleEdgesBitmap[i] = (uint8_t)0;
                        }
                    }
                }
                
                for(int i = 0; i < MAX_VISIBLE_EDGES;i++){
                    if(i <= index){
                        visibleEdges[i] = sortedEdges[i];
                        visibleEdgesBitmap[i] = (uint8_t)1;
                    }
                    else visibleEdgesBitmap[i] = (uint8_t)0;
                }
                
                
            }




            void projectionComputeShader(struct screen3D * screen){

                auto p0 = std::chrono::steady_clock::now();
                
                struct scene3D * scene = screen->allScenes[screen->currentScene];
                //std::cout << "Starting Compute Shader" <<std::endl;

                virtualizationCode = getNewVirtualizationCode(virtualizationCode);

                struct simplifiedTriangularSurface3D simplified3DEdges [MAX_VISIBLE_EDGES];
                int num3DEdgesUsed = 0;

                //first translate and rotate the object
                //then store the points in the buffer
                //std::cout << "First translating points and copying the buffer" <<std::endl;
                for(int i = 0; i < MAX_OBJECTS; i++){
                    if(scene->sceneObjects[i]==0){
                        continue;
                    }

                    //translate and rotate object 
                    setObjVirtualTranslatationAndAngle(scene->sceneObjects[i],-cameraX,-cameraY,-cameraZ,cameraTheta,cameraPhi, cameraPsi,virtualizationCode);
                    
                    for(int s = 0; s < scene->sceneObjects[i]->numberOfTriangularSurface3Ds; s++){
                        //copy over virtual positions into array as simplified surface
                        struct triangularSurface3D * surface = scene->sceneObjects[i]->surfaces[s];
                        struct point3D * pA = &surface->pointA;
                        struct point3D * pB = &surface->pointB;
                        struct point3D * pC = &surface->pointC;
                        
                        if((pA->virtualZ<MIN_DISTANCE)||(pB->virtualZ<MIN_DISTANCE)||(pC->virtualZ<MIN_DISTANCE)){
                            /*struct simplifiedTriangularSurface3D * tempSurf = &(simplified3DEdges[num3DEdgesUsed]);
                            tempSurf->x1 = 0;
                            tempSurf->y1 = 0;
                            tempSurf->z1 = 0;
                            tempSurf->x2 = 0;
                            tempSurf->y2 = 0;
                            tempSurf->z2 = 0;
                            tempSurf->x3 = 0;
                            tempSurf->y3 = 0;
                            tempSurf->z3 = 0;
                            tempSurf->colorCode = surface->colorCode;*/
                            //num3DEdgesUsed ++;
                            continue;
                        }
                        /*
                        constructTriangularSurfaceNormal(surface);
                        if( DOTVECTORWITHPOINT( surface->normalVector , surface->centerPoint ) < 0){
                            
                            continue;
                        }

                        std::cout << "Position Vector: " <<std::endl;
                        std::cout << "x,y,z : "<<surface->centerPoint.x<<" , "<<surface->centerPoint.y<<" , "<<surface->centerPoint.z<<" , "<<std::endl;
                        std::cout << "dot product result : "<<DOTVECTORWITHPOINT( surface->normalVector , surface->centerPoint )<<std::endl;
                        */

                        struct simplifiedTriangularSurface3D * tempSurf = &(simplified3DEdges[num3DEdgesUsed]);
                        tempSurf->x1 = pA->virtualX;
                        tempSurf->y1 = pA->virtualY;
                        tempSurf->z1 = pA->virtualZ;
                        tempSurf->x2 = pB->virtualX;
                        tempSurf->y2 = pB->virtualY;
                        tempSurf->z2 = pB->virtualZ;
                        tempSurf->x3 = pC->virtualX;
                        tempSurf->y3 = pC->virtualY;
                        tempSurf->z3 = pC->virtualZ;
                        tempSurf->colorCode = surface->colorCode;
                        num3DEdgesUsed ++;
                    }
                }


                //std::cout << "Next ill use heap sort to sort the buffer" <<std::endl;
                //Sort Array from closest average distance to farthest
                //std::cout<<"about to sort"<<std::endl;
                auto p1 = std::chrono::steady_clock::now();
                struct scene3D * sceneT = this->mainScreen.allScenes[this->mainScreen.currentScene];
                heapSortSimplifiedSurfaceArray(simplified3DEdges, num3DEdgesUsed, sceneT);
                auto p2 = std::chrono::steady_clock::now();
                //std::cout<<"finished sort"<<std::endl;

                //std::cout << "Now I'm about to prepare gpu bufferes for the projection" <<std::endl;
                //Copy simplified3DEdges array to buffer
                if (num3DEdgesUsed <= 0) {
                    lastNumberOfEdges = 0;
                    return;
                }

                id<MTLBuffer> m_simplified3DEdges = [device newBufferWithBytes:simplified3DEdges
                    length:num3DEdgesUsed * sizeof(struct simplifiedTriangularSurface3D)
                    options:MTLResourceStorageModeShared];

                id<MTLBuffer> m_visibleEdges = [device newBufferWithLength:num3DEdgesUsed * sizeof(struct visibleEdge)
                                            options:MTLResourceStorageModeShared];

                id<MTLCommandQueue> queue = (__bridge id<MTLCommandQueue>)m_commandQueue;
                id<MTLCommandBuffer> commandBuffer = [queue commandBuffer];
                id<MTLComputeCommandEncoder> computeEncoder = [commandBuffer computeCommandEncoder];
                [computeEncoder setComputePipelineState:(__bridge id<MTLComputePipelineState>)m_computePipelineState];
                [computeEncoder setBuffer:m_simplified3DEdges offset:0 atIndex:0];
                [computeEncoder setBuffer:m_visibleEdges offset:0 atIndex:1];
                [computeEncoder setBytes:&perspectiveMatrix length:sizeof(gpuMatrix4x4) atIndex:2];

                float viewportSize[2] = { (float)mainScreen.screenWidth, (float)mainScreen.screenHeight };
                windowX = mainScreen.screenWidth;
                windowY = mainScreen.screenHeight;

                [computeEncoder setBytes:viewportSize length:2 * sizeof(float) atIndex:3];
                MTLSize gridSize = MTLSizeMake(num3DEdgesUsed, 1, 1);
                MTLSize threadGroupSize = MTLSizeMake(32, 1, 1);
                [computeEncoder dispatchThreads:gridSize threadsPerThreadgroup:threadGroupSize];
                [computeEncoder endEncoding];
                [commandBuffer commit];

                // Hand ownership of m_visibleEdges directly to m_edgeHeap (do NOT [m_visibleEdges release])
                if (m_edgeHeap) CFRelease(m_edgeHeap);
                m_edgeHeap = (__bridge_retained void*)m_visibleEdges;

                // commandBuffer retained m_simplified3DEdges internally, so we can release our reference now
                [m_simplified3DEdges release];

                lastNumberOfEdges = num3DEdgesUsed;

                //std::cout << "Done projecting "<<num3DEdgesUsed<<" 3D surfaces" <<std::endl;   
                
                auto p3 = std::chrono::steady_clock::now();     

                static int pCounter = 0;
                if (++pCounter % 60 == 0) {
                    auto us = [](auto a, auto b) {
                        return std::chrono::duration_cast<std::chrono::microseconds>(b - a).count();
                    };
                    std::cout << "transform=" << us(p0, p1) << "us"
                            << " | sort=" << us(p1, p2) << "us"
                            << " | gpu+wait=" << us(p2, p3) << "us\n";
                }
            }

            void renderScreen(){
                if(renderingAlgorythm == STUPID_CPU||renderingAlgorythm==STUPID_GPU){
                    stupidRender(&mainScreen);
                    return;
                }
                else if(renderingAlgorythm==COMPUTE_PROJECTION_GPU){
                    //std::cout << "Waiting on projection by gpu " <<std::endl;
                    projectionComputeShader(&mainScreen);
                }
                //std::cout << "Finished All Projections "<<std::endl;
            }

            GraphicsEngine(void * osViewLayer){


                if(renderingAlgorythm==STUPID_CPU) isCPURenderType = true;
                else if(renderingAlgorythm==STUPID_GPU || renderingAlgorythm==COMPUTE_PROJECTION_GPU)
                    isCPURenderType = false;

                initVisibleEdgeList();

                initNewScreen(&mainScreen,m_height,m_width);
                //init scene
                struct scene3D * mainScene = new struct scene3D;
                initNewScene(mainScene);
                addScene(mainScene,&mainScreen);


                makeGpuMatrix(&perspectiveMatrix,mainScreen.fovDegrees,
                        ((double)mainScreen.screenWidth)/mainScreen.screenHeight,MIN_DISTANCE,MAX_DISTANCE);
                

                //init visible edges list
                memset(visibleEdges,(int)NULL,sizeof(void *)*MAX_VISIBLE_EDGES);
                
                edge1R = new struct visibleEdge;
                struct visibleEdge * edge1 = edge1R;
                constructVisibleEdge(edge1,400,100,200,500,600,500,0xFF0000FF);
                addVisibleEdge(edge1);

                //hook into layer
                CAMetalLayer * metalLayer = (__bridge CAMetalLayer*) osViewLayer;
                m_layer = (__bridge_retained void*) metalLayer;

                //talk to hardware
                
                /*id<MTLDevice>*/ device = MTLCreateSystemDefaultDevice();
                metalLayer.device = device;

                //Setting for swap chain
                metalLayer.pixelFormat = MTLPixelFormatBGRA8Unorm; //BlueGreenRedAlpha

                if(isCPURenderType) metalLayer.framebufferOnly = NO;
                else metalLayer.framebufferOnly = YES;

                //store gpu connection
                m_commandQueue = (__bridge_retained void *) [device newCommandQueue];

                if(!isCPURenderType){
                    // Look for "Shaders.metallib" in the current directory
                    NSError* error = nil;
                    // 1. Read the separate file into a string
                    std::string shaderSource = readFile("Shaders.metal");
                    if (shaderSource.empty()) return;

                    NSString* librarySrc = [NSString stringWithUTF8String:shaderSource.c_str()];
                    id<MTLLibrary> library = [device newLibraryWithSource:librarySrc options:nil error:&error];
                    
                    if (!library) {
                        std::cout << "Error Loading Shader Library: " << [error.localizedDescription UTF8String] << std::endl;
                        std::cout << "Did you run the compilation commands?" << std::endl;
                        return;
                    }

                    //initialize pipeline
                    MTLRenderPipelineDescriptor* pipelineDesc = [[MTLRenderPipelineDescriptor alloc] init];
                    id<MTLFunction> vertFunc = [library newFunctionWithName:@"vertex_main"];
                    id<MTLFunction> fragFunc = [library newFunctionWithName:@"fragment_main"];
                    pipelineDesc.vertexFunction = vertFunc;
                    pipelineDesc.fragmentFunction = fragFunc;
                    pipelineDesc.colorAttachments[0].pixelFormat = metalLayer.pixelFormat;
                    

                    id<MTLRenderPipelineState> renderPipeLineState = [device newRenderPipelineStateWithDescriptor:pipelineDesc error:&error];
                    if (!renderPipeLineState) std::cout << "Pipeline Error: " << [error.localizedDescription UTF8String] << std::endl;

                    // 2. Setup Compute Pipeline (for projections
                    id<MTLFunction> kernelFunc = [library newFunctionWithName:@"project_edges"];
                    id<MTLComputePipelineState> computePipelineState = [device newComputePipelineStateWithFunction:kernelFunc error:&error];
                    
                    m_renderPipelineState = (__bridge_retained void*)renderPipeLineState;

                    m_computePipelineState = (__bridge_retained void*)computePipelineState;

                    [vertFunc release];
                    [fragFunc release];
                    [pipelineDesc release];
                    [kernelFunc release];
                    [library release];
                }
                
                if(isCPURenderType){
                    //initialize cpu memory to back background
                    m_cpuBuffer.resize(m_width * m_height, 0xFF000000 );
                }



                std::cout << "C++ Engine intialized with " <<[device.name UTF8String] <<std::endl;
            }

            void renderFrame(){


                //std::cout << "Starting Render Frame" <<std::endl;

                //clear bakground to black
                //0xFF000000 -> Alpha 0xFF, Red 0x00, Green 0x00 Blue 0x00
                if(isCPURenderType){
                    std::fill(m_cpuBuffer.begin(), m_cpuBuffer.end(), 0xFF000000);

                    //define triangle vertices

                    for(int i = 0; i < MAX_VISIBLE_EDGES; i++){
                        if(!visibleEdgesBitmap[i]) break;
                        //std::cout<<"rendering visible edge "<<i+1<<std::endl;

                        int x1 = visibleEdges[i]->x1;
                        int y1 = visibleEdges[i]->y1;
                        int x2 = visibleEdges[i]->x2;
                        int y2 = visibleEdges[i]->y2;
                        int x3 = visibleEdges[i]->x3;
                        int y3 = visibleEdges[i]->y3;
                        uint32_t colorCode =  visibleEdges[i]->colorCode;


                        for(int y = 0; y < m_height; ++y){
                            for(int x = 0; x < m_width; ++x){
                                if(isInsideTraingle(x,y,(int)x1,(int)y1,(int)x2,(int)y2,(int)x3,(int)y3)){
                                    int index = y * m_width + x;
                                    m_cpuBuffer[index] = colorCode;

                                    /*std::cout<<"found inside edge "<<i+1<<std::endl;

                                    std::cout << "at "<<x<<" , "<<y<<std::endl;
                                    std::cout << "color "<<colorCode<<std::endl;
                                    std::cout << "black color "<<0xFF000000<<std::endl;*/
                                }
                            }
                        }
                    }

                }


                CAMetalLayer * layer = (__bridge CAMetalLayer*) m_layer;
                id<MTLCommandQueue> queue = (__bridge id<MTLCommandQueue>) m_commandQueue;

                id<MTLRenderPipelineState> renderPipeLineState;
                if(!isCPURenderType){
                    renderPipeLineState = (__bridge id<MTLRenderPipelineState>)m_renderPipelineState;
                    if (!renderPipeLineState) return; // Guard against failed shader load

                }


                //Get Back Buffer
                id<CAMetalDrawable> drawable = [layer nextDrawable];
                if(!drawable) return;


                id<MTLCommandBuffer> buffer = [queue commandBuffer];
                if(isCPURenderType){
                    //Get the region we want to update, (full screen)
                    MTLRegion region = MTLRegionMake2D(0,0, m_width, m_height);

                    //copy bytes from vector into texture
                    [drawable.texture replaceRegion:region
                    mipmapLevel:0
                    withBytes:m_cpuBuffer.data()
                    bytesPerRow:m_width*4
                    ];

                    [buffer presentDrawable:drawable];
                    //Commit to CPU
                    [buffer commit];

                }else{


                    //encoding
                    MTLRenderPassDescriptor* pass = [MTLRenderPassDescriptor renderPassDescriptor];
                    pass.colorAttachments[0].texture = drawable.texture;
                    pass.colorAttachments[0].loadAction = MTLLoadActionClear;
                    pass.colorAttachments[0].clearColor = MTLClearColorMake(0.1, 0.1, 0.1, 1.0);

                    int vertexCnt = lastNumberOfEdges*3;
                    NSUInteger debugDataSize = 2*vertexCnt * sizeof(float) * 4;
                    float viewportSize[2] = { (float)mainScreen.screenWidth, (float)mainScreen.screenHeight};
                    //id<MTLDevice> device = layer.device; // Retrieve device from layer
                    id<MTLBuffer> debugBuffer = [device newBufferWithLength:debugDataSize options:MTLResourceStorageModeShared];

                    id<MTLRenderCommandEncoder> encoder = [buffer renderCommandEncoderWithDescriptor:pass];

                    id<MTLBuffer> heap = (__bridge id<MTLBuffer>)m_edgeHeap;

                    if (encoder) {
                        [encoder setRenderPipelineState:renderPipeLineState];

                        //[encoder setCullMode:MTLCullModeNone]; 

                        // 1. USE RESOURCES (Modern Metal Requirement)
                        // You must tell the GPU which buffers you are accessing via pointers
                        
                        //[encoder useResource:heap usage:MTLResourceUsageRead];

                        /*[encoder setVertexBytes:bufferPointers 
                            length:(lastNumberOfEdges * sizeof(uint64_t)) 
                            atIndex:0];*/
                        /*NSUInteger ptrBytes = lastNumberOfEdges * sizeof(uint64_t);
                        if (ptrBytes > 0) {
                            id<MTLBuffer> ptrBuffer = [device newBufferWithBytes:bufferPointers
                                                                        length:ptrBytes
                                                                        options:MTLResourceStorageModeShared];
                            [encoder setVertexBuffer:ptrBuffer offset:0 atIndex:0];
                        }*/
                        if (vertexCnt > 0 && heap) {
                            [encoder setVertexBuffer:heap offset:0 atIndex:0];
                            [encoder setVertexBytes:viewportSize length:sizeof(viewportSize) atIndex:1];
                            [encoder setVertexBuffer:debugBuffer offset:0 atIndex:2];
                            [encoder drawPrimitives:MTLPrimitiveTypeTriangle vertexStart:0 vertexCount:vertexCnt];
                        }
                        

                        // Buffer 1: Screen Size
                        /*[encoder setVertexBytes:viewportSize length:sizeof(viewportSize) atIndex:1];
                        
                        // Buffer 2: Debug Output
                        [encoder setVertexBuffer:debugBuffer offset:0 atIndex:2];

                        // Draw
                        if (vertexCnt > 0) {
                            [encoder drawPrimitives:MTLPrimitiveTypeTriangle vertexStart:0 vertexCount:vertexCnt];
                        }*/

                        // CRITICAL: Must be called before 'encoder' goes out of scope
                        [encoder endEncoding];
                    }

                    [buffer presentDrawable:drawable];
                    //Commit to GPU
                    [buffer commit];

                    int vertexCount = lastNumberOfEdges*3;


                    if(debugGPU){
                        //std::cout << "--- Waiting For GPU ---" << std::endl;
                        [buffer waitUntilCompleted];
                    
                        float* rawPointer = (float*)debugBuffer.contents;

                        std::cout << "--- GPU FRAME CAPTURE ---" << std::endl;
                        for (int i = 0; i < vertexCount; i++) {
                            // float4 has 4 components: x, y, z, w
                            float x = rawPointer[2*i*4 + 0];
                            float y = rawPointer[2*i*4 + 1];
                            float z = rawPointer[2*i*4 + 2];
                            float w = rawPointer[2*i*4 + 3];
                            float red = rawPointer[2*i*4 + 4];
                            float green = rawPointer[2*i*4 + 5];
                            float blue = rawPointer[2*i*4 + 6];
                            float alpha = rawPointer[2*i*4 + 7];
                            
                            std::cout << "Vertex "<<i<<std::endl;
                            std::cout << "Positon : [" 
                                    << x << ", " << y << ", " << z << ", " << w 
                                    << "]" << std::endl;
                            std::cout << "RGB-Alpha: " << ": [" 
                                    << red << ", " << green << ", " << blue << ", " << alpha 
                                    << "]" << std::endl;
                        }
                    }
                    [debugBuffer release];
                    

                }


                //std::cout << "Rendered Frame" <<std::endl;

            }

            ~GraphicsEngine(){
                CFRelease(m_commandQueue);
                CFRelease(m_layer);
                CFRelease(m_computePipelineState);
                delete [] bufferPointers;
                [device release];
                if(!isCPURenderType){
                    if(m_renderPipelineState) CFRelease(m_renderPipelineState);
                }

            }
};

CATextLayer *textLayer;
void updateText(std::string newText){
    [CATransaction begin];
    [CATransaction setDisableActions:YES];
    textLayer.string = [NSString stringWithUTF8String:newText.c_str()];
    [CATransaction commit];
}

CATextLayer *scoreLayer;
void updateScoreText(std::string newText){
    [CATransaction begin];
    [CATransaction setDisableActions:YES];
    scoreLayer.string = [NSString stringWithUTF8String:newText.c_str()];
    [CATransaction commit];
}

CATextLayer *mainTextLayer;
void updateMainText(std::string newText){
    [CATransaction begin];
    [CATransaction setDisableActions:YES];
    mainTextLayer.string = [NSString stringWithUTF8String:newText.c_str()];
    [CATransaction commit];
    CGPoint newPoint = CGPointMake(windowX/2,windowY/2);
    mainTextLayer.position = newPoint;
}
CATextLayer *secondaryTextLayer;
void updateSecondaryText(std::string newText){
    [CATransaction begin];
    [CATransaction setDisableActions:YES];
    secondaryTextLayer.string = [NSString stringWithUTF8String:newText.c_str()];
    [CATransaction commit];
    CGPoint newPoint = CGPointMake(windowX/2,13*windowY/32);
    secondaryTextLayer.position = newPoint;
}
CATextLayer *tertiaryTextLayer;
void updateTertiaryText(std::string newText){
    [CATransaction begin];
    [CATransaction setDisableActions:YES];
    tertiaryTextLayer.string = [NSString stringWithUTF8String:newText.c_str()];
    [CATransaction commit];
    CGPoint newPoint = CGPointMake(windowX/2,windowY/6);
    tertiaryTextLayer.position = newPoint;
}

double fpsMovingAvg = 0;

auto lastTime = std::chrono::steady_clock::now();

@interface AppDelegator : NSObject <NSApplicationDelegate>
@property (assign) GraphicsEngine * engine;
@end;

@interface GameNSView : NSView
@property (nonatomic, assign) GraphicsEngine* cppApp;
@end

@implementation GameNSView




// Crucial: without this, Cocoa won't send keyboard events to your view
- (BOOL)acceptsFirstResponder {
    return YES;
}

- (void)keyDown:(NSEvent*)event {
    if (!event.isARepeat) {
        _cppApp->onKeyDown(event.keyCode);
    }
    // Don't call [super keyDown:event] for handled keys, or macOS will beep
}

- (void)keyUp:(NSEvent*)event {
    _cppApp->onKeyUp(event.keyCode);
    printf("Pressed %i",event.keyCode);
}

// Modifier keys (Shift, Ctrl, Option, Cmd) fire flagsChanged instead of keyDown/keyUp
- (void)flagsChanged:(NSEvent*)event {
    bool shiftHeld = (event.modifierFlags & NSEventModifierFlagShift) != 0;
    _cppApp->onShiftChanged(shiftHeld);
}

@end

@implementation AppDelegator
- (void)applicationDidFinishLaunching:
    (NSNotification * ) notification {
        //os window setup
        NSRect frame = NSMakeRect(0,0,800,600);
        NSWindow* window = [[NSWindow alloc] initWithContentRect:frame 
        styleMask:NSWindowStyleMaskTitled | NSWindowStyleMaskClosable
        backing:NSBackingStoreBuffered
        defer:NO
        ];
        [window setTitle:@"C++ Render Window"];

        //create view and layer
        GameNSView* view = [[GameNSView alloc] initWithFrame: frame];
        view.wantsLayer = YES; //enable gpu composition
        view.layer = [CAMetalLayer layer];
        //create swap chain container
        window.contentView = view;
        

        //init C++ engine
        self.engine = new GraphicsEngine( (__bridge void*)view.layer);
        [window makeKeyAndOrderFront:nil];
        view.cppApp = self.engine;

        //Create loop timer
        [NSTimer scheduledTimerWithTimeInterval:1.0/120.0
        target:self
        selector:@selector(loop)
        userInfo:nil
        repeats:YES];

        //add text
        textLayer = [CATextLayer layer];
        textLayer.frame = CGRectMake(16, 556, 400, 28);
        textLayer.fontSize = 14;
        textLayer.foregroundColor = [NSColor whiteColor].CGColor;
        textLayer.contentsScale = window.backingScaleFactor; // Crucial for sharp Retina text
        textLayer.string = @"Hello Metal";
        [view.layer addSublayer:textLayer];
        [window makeFirstResponder:view];

        //add score
        scoreLayer = [CATextLayer layer];
        scoreLayer.frame = CGRectMake(16, 25, 400, 28);
        scoreLayer.fontSize = 14;
        scoreLayer.foregroundColor = [NSColor whiteColor].CGColor;
        scoreLayer.contentsScale = window.backingScaleFactor; // Crucial for sharp Retina text
        scoreLayer.string = @"Hello Metal";
        [view.layer addSublayer:scoreLayer];
        [window makeFirstResponder:view];

        //add Main Text layer
        mainTextLayer = [CATextLayer layer];
        mainTextLayer.frame = CGRectMake(windowX/2, windowY/2, 1000, 80);
        NSFont *boldFont = [NSFont fontWithName:@"Copperplate-Bold" size:45.0];
        if (!boldFont) {
            boldFont = [NSFont systemFontOfSize:45.0 weight:NSFontWeightBold];
        }
        mainTextLayer.fontSize = 45.0;
        
        mainTextLayer.font = (__bridge CFTypeRef)boldFont;
        //mainTextLayer.anchorPoint = CGPointMake(0.5, 0);
        mainTextLayer.alignmentMode = kCAAlignmentCenter;
        mainTextLayer.foregroundColor = [NSColor whiteColor].CGColor;
        mainTextLayer.contentsScale = window.backingScaleFactor; // Crucial for sharp Retina text
        mainTextLayer.string = @"Hello Metal";
        [view.layer addSublayer:mainTextLayer];
        [window makeFirstResponder:view];

        //add secondary Text layer
        secondaryTextLayer = [CATextLayer layer];
        secondaryTextLayer.frame = CGRectMake(windowX/2, windowY/2, 1000, 80);
        NSFont *boldFontSmall =  [NSFont fontWithName:@"Copperplate-Bold" size:30.0];
        if (!boldFontSmall) {
            boldFontSmall = [NSFont systemFontOfSize:30.0 weight:NSFontWeightBold];
        }
        secondaryTextLayer.font = (__bridge CFTypeRef)boldFontSmall;
        secondaryTextLayer.fontSize = 30.0;
        //mainTextLayer.anchorPoint = CGPointMake(0.5, 0);
        secondaryTextLayer.alignmentMode = kCAAlignmentCenter;
        secondaryTextLayer.foregroundColor = [NSColor whiteColor].CGColor;
        secondaryTextLayer.contentsScale = window.backingScaleFactor; // Crucial for sharp Retina text
        secondaryTextLayer.string = @"Hello Metal";
        [view.layer addSublayer:secondaryTextLayer];
        [window makeFirstResponder:view];

        
        tertiaryTextLayer = [CATextLayer layer];
        tertiaryTextLayer.frame = CGRectMake(windowX/2, windowY/2, 1000, 80);
        NSFont *boldFontSmallTertiary = [NSFont fontWithName:@"Menlo-Bold" size:18.0];
        if (!boldFontSmallTertiary) {
            boldFontSmallTertiary = [NSFont systemFontOfSize:18.0 weight:NSFontWeightBold];
        }
        tertiaryTextLayer.font = (__bridge CFTypeRef)boldFontSmallTertiary;
        tertiaryTextLayer.fontSize = 18.0;
        //mainTextLayer.anchorPoint = CGPointMake(0.5, 0);
        tertiaryTextLayer.alignmentMode = kCAAlignmentCenter;
        tertiaryTextLayer.foregroundColor = [NSColor whiteColor].CGColor;
        tertiaryTextLayer.contentsScale = window.backingScaleFactor; // Crucial for sharp Retina text
        tertiaryTextLayer.string = @"Hello Metal";
        [view.layer addSublayer:tertiaryTextLayer];
        [window makeFirstResponder:view];
        
    }
    
    - (void) loop {
        
        @autoreleasepool{

            struct scene3D * scene =  self.engine->mainScreen.allScenes[ self.engine->mainScreen.currentScene];
            if(!gameStarted){
                startGame(scene,&self.engine->mainScreen);
                gameStarted = true;
                lastTime = std::chrono::steady_clock::now();
            }
            //Call C+++ render logic
            
            if(self.engine){


                auto t0 = std::chrono::steady_clock::now();
                startTimeStep();
                auto t1 = std::chrono::steady_clock::now();

                deleteAllVisibleEdges();
                self.engine->renderScreen();
                auto t2 = std::chrono::steady_clock::now();

                if(!self.engine->isCPURenderType) self.engine->copyVisibleEdgesToBuffer();
                middleTimeStep();
                auto t3 = std::chrono::steady_clock::now();

                self.engine->renderFrame();
                auto t4 = std::chrono::steady_clock::now();

                endTimeStep();
                auto t5 = std::chrono::steady_clock::now();

                static int frameCounter = 0;
                if (++frameCounter % 60 == 0) {
                    auto us = [](auto a, auto b) {
                        return std::chrono::duration_cast<std::chrono::microseconds>(b - a).count();
                    };
                    std::cout << "edges=" << self.engine->lastNumberOfEdges
                            << " | start=" << us(t0, t1) << "us"
                            << " | renderScreen=" << us(t1, t2) << "us"
                            << " | copy+mid=" << us(t2, t3) << "us"
                            << " | renderFrame=" << us(t3, t4) << "us"
                            << " | end=" << us(t4, t5) << "us\n";
                }

                self.engine->cameraX = scene->cameraX;
                self.engine->cameraY = scene->cameraY;
                self.engine->cameraZ = scene->cameraZ;
                self.engine->cameraPhi = scene->cameraPhi;
                self.engine->cameraPsi = scene->cameraPsi;
                self.engine->cameraTheta = scene->cameraTheta;

                //runPhysicsTimeStep(scene->sceneObjects,scene->numOfObjects,0.1);
                
                /*self.engine->cameraPhi += 0.5;

                self.engine->cameraZ += 0.03;
                if(self.engine->cameraTheta > 360) self.engine->cameraTheta = 0;
                if(self.engine->cameraPhi > 360) self.engine->cameraPhi = 0;*/


                //std::cout << "Doing End TimeStep" <<std::endl;
                endTimeStep();

                auto end = std::chrono::steady_clock::now();
                // Calculate duration in milliseconds
                auto duration = std::chrono::duration_cast<std::chrono::milliseconds>(end - lastTime);
                lastTime = end;

                if(screenState == 0){
                    double fps = 1000.0/duration.count();
                    fpsMovingAvg = fpsMovingAvg*0.99+fps*0.01;
                    std::ostringstream oss;
                    oss <<std::setprecision(3)<< "FPS: " << fps << ", Average: " << fpsMovingAvg << ", Network Error: " << lastError;
                    std::string newString = oss.str();
                    updateText(newString);

                    std::ostringstream oss2;
                    oss2 <<std::setprecision(3)<< "Points: " << points << ", Tanks Destroyed: " << tanksKilled << ", Lives Remaining: " << lives;
                    std::string newString2 = oss2.str();
                    updateScoreText(newString2);

                    if(screenMessageTimer <= 0){
                        updateMainText("");
                        updateSecondaryText("");
                    }else{
                        updateMainText(screenMessage);
                        updateSecondaryText(screenSubtitleMessage);
                        screenMessageTimer --;
                    }
                    updateTertiaryText("");
                }else{
                    updateText("");
                    updateScoreText("");
                    if(screenState==1){
                        updateMainText("VOXEL BATTLEFRONT:\n");
                        updateSecondaryText("Hunter-Killer Strike\n");
                        updateTertiaryText("press space to start\n");
                    }else if(screenState==2){
                        std::ostringstream oss;
                        oss <<std::setprecision(3)<< "Points: " << points << "    Tanks Destroyed: " << tanksKilled;
                        std::string newString = oss.str();
                        updateMainText(newString);
                        updateSecondaryText("GAME OVER\n");
                        updateTertiaryText("press space to restart\n");
                    }
                    else if(screenState==3){
                        std::ostringstream oss;
                        oss <<std::setprecision(3)<< "Points: " << points << "    Lives Remaining: " << lives;
                        std::string newString = oss.str();
                        updateMainText(newString);
                        updateSecondaryText("GAME PAUSED\n");
                        updateTertiaryText("press space to continue\n");
                    }
                }
            }
        }
    }
@end;
int main(int argc, const char * argv[]){
    //Create application obj
    NSApplication * app = [NSApplication sharedApplication];
    AppDelegator * delegate = [[AppDelegator alloc] init ];

    [app setActivationPolicy:NSApplicationActivationPolicyRegular];
    app.delegate = delegate;

    //start event loop
    [app run];
    return 0;
}





            

#endif