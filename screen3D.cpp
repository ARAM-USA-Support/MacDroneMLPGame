#include "screen3D.h"
#include <iostream>

struct object3D;
struct screen3D;
struct scene3D;


void initNewScreen(struct screen3D * screen, int height, int width){
    screen->screenWidth = width;
    screen->screenHeight = height;
    for(int i = 0; i < MAX_SCENES;i++){
        screen->allScenes[i] = 0;
    }
    screen->currentScene = 0;
    screen->projectionScale = 200;
}

void initNewScene(struct scene3D * scene){
    for(int i = 0; i < MAX_OBJECTS;i++){
        scene->sceneObjects[i] = 0;
    }
}

int addScene(struct scene3D * scene, struct screen3D * screen){
    for(int i = 0; i < MAX_SCENES;i++){
        if(screen->allScenes[i] == 0){
            screen->allScenes[i] = scene;
            return i;
        }
    }
    return -1;
}

void deleteScene(struct screen3D * screen, int sceneIndex){
    if((sceneIndex < MAX_SCENES)&&(sceneIndex>=0)){
        screen->allScenes[sceneIndex] = 0;
    }
}

int addObject(struct object3D * objIn, struct scene3D * scene){
    
    for(int i = 0; i < MAX_OBJECTS;i++){
        if(scene->sceneObjects[i] == 0){
            scene->sceneObjects[i] = objIn;
            scene->numOfObjects++;

            //refresh data structure
            //refreshPhysicsStructure(scene->sceneObjects, scene->numOfObjects);
            

            return i;
        }
    }



    return -1;
}

void deleteObject(struct scene3D * scene, int objectIndex){
    if((objectIndex < MAX_OBJECTS)&&(objectIndex>=0)){
        scene->sceneObjects[objectIndex] = 0;
        scene->numOfObjects--;

        
    }
    return;
}

void setNewCameraPositionAndAngle(struct scene3D * scene, double x, double y, double z, double theta, double phi, double psi){
    scene->cameraX = x;
    scene->cameraY = y;
    scene->cameraZ = z;
    scene->cameraTheta = theta;
    scene->cameraPhi = phi;
    scene->cameraPsi = psi;
    
}

void relativelyMoveCameraPositionAndAngle(struct scene3D * scene, double x, double y, double z, double theta, double phi, double psi){
    scene->cameraX += x;
    scene->cameraY += y;
    scene->cameraZ += z;
    scene->cameraTheta += theta;
    scene->cameraPhi += phi;
    scene->cameraPsi += psi;
    std::cout<<"Need to added bounds check to relative positoning"<<std::endl;
}