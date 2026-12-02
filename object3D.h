#include <stdint.h>
#define PI (3.1415)

#define FOV_DEGREES (100)
#define LENS_DISTANCE (1)
#define MIN_DISTANCE (1)
#define MAX_DISTANCE (100)
#define MATRIXPOS(row, column) (4*column+row)
#define DOTVECTORWITHPOINT(v,p) (v.x * p.virtualX + v.y * p.virtualY + v.z * p.virtualZ)


struct point3D{
    double x, y, z;
    double virtualX, virtualY, virtualZ;
    double virtualizationCode;
    struct point3D * tiePoint = 0;
};

struct unitVector3D{
    double x, y, z;
    double virtualizationCode;
};

struct visibleEdge{
    int16_t x1, y1; //ints
    int16_t x2, y2;
    int16_t x3, y3;
    int16_t extraField; //double
    int32_t colorCode; //unint 32
};

struct hitbox{
    double x_thickness;
    double y_thickness;
    double z_thickness;

    struct point3D centerPoint;
};

struct triangularSurface3D{
    struct point3D pointA;
    struct point3D pointB;
    struct point3D pointC;
    struct point3D centerPoint;
    uint32_t colorCode;
    struct unitVector3D normalVector;
};

struct simplifiedTriangularSurface3D{
    float x1, y1, z1, pad1;
    float x2, y2, z2, pad2;
    float x3, y3, z3, pad3;
    uint32_t colorCode, a , b , c;
};

struct object3D{
    struct hitbox ** hitboxes;
    int numberOfHitboxes;
    struct triangularSurface3D ** surfaces;
    int numberOfTriangularSurface3Ds;
    struct point3D centerPoint;
    double absoluteThetaDegrees = 0;
    double  absolutePhiDegrees = 0;
    double absolutePsiDegrees = 0;
};

struct gpuMatrix4x4 {
    float m[16];
};

uint32_t getColorCode(uint8_t alpha, uint8_t red, uint8_t green, uint8_t blue);


//absolute accessors

double getPointAbsX(struct point3D * point);

double getPointAbsY(struct point3D * point);

double getPointAbsZ(struct point3D * point);
//virtual accessors

double getPointVirtualX(struct point3D * point);

double getPointVirtualY(struct point3D * point);

double getPointVirtualZ(struct point3D * point);

double getNewVirtualizationCode(double lastCode);

void normalizeUnitVector( struct unitVector3D * vectorIn);

void unitCrossProduct(struct unitVector3D * out, struct unitVector3D * vectorA, struct unitVector3D * vectorB);

double dotProduct( struct unitVector3D * vectorA, struct unitVector3D * vectorB);

void constructTriangularSurface3D(struct triangularSurface3D * surfaceIn, double x1, double y1, double z1, double x2, double y2, double z2, double x3, double y3, double z3, uint32_t colorCode, bool isRightHanded);

void constructCubeObject(struct object3D * objPtr, double width, double length, double height, double centerX, double centerY, double centerZ, uint32_t colorCode);

void get2DProjection(struct visibleEdge * visEdge, struct triangularSurface3D * surfacePtr, double screenHeight, double screenWidth,double screenScale);

void setObjVirtualTranslatationAndAngle( struct object3D * obj, double xPos, double Ypox, double zPos, double thetaDegrees, double phiDegrees, double psiDegrees, double virtualizationCode);

void rotateUnitVectorPhi(struct unitVector3D * vector, double radians, double virtualizationCode);

void makeGpuMatrix(struct gpuMatrix4x4* matrix, float fovyDegrees, float aspect, float nearZ, float farZ);

void constructTriangularSurfaceNormal(struct triangularSurface3D * surfaceIn);

void moveObjectToNewPositon(struct object3D * obj, double x, double y, double z);

void rotateObjectToNewTheta(struct object3D * obj, double thetaRadians);

void rotateObjectToNewPhi(struct object3D * obj, double phiRadians);

void rotateAroundVirtualCenter(struct object3D * obj, double theta, double phi);

void rotateObjectToNewPsi(struct object3D * obj, double phiRadians);

void reconstructCubeObject(struct object3D * objPtr, double width, double length, double height, uint32_t colorCode);