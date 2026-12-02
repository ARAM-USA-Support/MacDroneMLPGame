#define MAX_OBJECTS (3000)
#define MAX_VISIBLE_OBJECTS (5000)
#define MAX_SCENES (10)
#define MAX_VISIBLE_EDGES (MAX_VISIBLE_OBJECTS*12)

struct object3D;

struct screen3D{
    int screenHeight;
    int screenWidth;  
    struct scene3D * allScenes [MAX_SCENES];
    int currentScene;
    double projectionScale = 1;
    double fovDegrees = 65;
};

struct scene3D{
    struct object3D *  sceneObjects [MAX_OBJECTS];
    int numOfObjects = 0;
    double cameraX = 0;
    double cameraY = 0;
    double cameraZ = 0;
    double cameraTheta = 0;
    double cameraPhi = 0;
    double cameraPsi = 0;
};


void initNewScreen(struct screen3D * screen, int height, int width);

void initNewScene(struct scene3D * scene);

int addScene(struct scene3D * scene, struct screen3D * screen);

void deleteScene(struct screen3D * screen, int sceneIndex);

int addObject(struct object3D * objIn, struct scene3D * scene);

void deleteObject(struct scene3D * scene, int objectIndex);

void setNewCameraPositionAndAngle(struct scene3D * scene, double x, double y, double z, double theta, double phi, double psi);

void relativelyMoveCameraPositionAndAngle(struct scene3D * scene, double x, double y, double z, double theta, double phi, double psi);