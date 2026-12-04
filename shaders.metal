#include <metal_stdlib>
using namespace metal;

struct RasterizerData {
    float4 position [[position]];
    float4 color;
};

struct visibleEdge{
    short2 p1;      //ints
    short2 p2;
    short2 p3;
    ushort extraField; //double
    uint colorCode; //unint 32
};

struct edge3D{
    float4 p1;
    float4 p2;
    float4 p3;
    uint colorCode;
};




// Vertex Shader
// 1. Receive array of GPU Addresses (64-bit integers)
vertex RasterizerData vertex_main(uint vertexID [[vertex_id]], 
    device const visibleEdge *edges [[buffer(0)]],
    constant float2 *viewportSize [[buffer(1)]],
    // NEW: Writable Debug Buffer at Index 2
    device float4 *debugOutput [[buffer(2)]])  
{
    RasterizerData out;
    
    uint objectIndex = vertexID/3;
    uint vertexIndex = vertexID%3;

    //ulong objectAddress = ptrList[objectIndex];

    // 4. CAST TO POINTER ("Unflattening")
    // We explicitly tell Metal: "Trust me, this number is a pointer to Vertex data"
    device const visibleEdge* shapeData = &(edges[objectIndex]);//(device visibleEdge*)objectAddress;

    // 5. Access the data normally
    float2 pixelPos;
    if(vertexIndex == 0) pixelPos = float2(shapeData->p1);
    else if(vertexIndex == 1) pixelPos = float2(shapeData->p2);
    else pixelPos = float2(shapeData->p3);

    float2 ndc;
    ndc.x = (pixelPos.x/viewportSize->x)*2.0 - 1.0;
    ndc.y = (pixelPos.y/viewportSize->y)*2.0 - 1.0;
    
    
    out.position = float4(ndc.x, ndc.y, 0.0, 1.0);
    // Convert the packed 32-bit integer color (0xAABBGGRR) to a normalized float4  
    out.color = unpack_unorm4x8_to_float(shapeData->colorCode);


    debugOutput[2*vertexID] = out.position;
    debugOutput[2*vertexID+1] = out.color;

    return out;
}

// Fragment Shader
fragment float4 fragment_main(RasterizerData in [[stage_in]]) {
    return in.color;
}


//compute

// Helper: Simple Projection Matrix (90 deg FOV, Aspect 1.0, Near 0.1, Far 1000)
// This assumes camera is at 0,0,0 looking down -Z.
float4x4 make_projection() {
    // Standard Perspective Matrix
    // Scale = 1 / tan(45deg) = 1.0
    float4x4 m = float4x4(0.0);
    m[0][0] = 1.0; // xScale
    m[1][1] = 1.0; // yScale
    m[2][2] = -1.0; // zScale (simplified)
    m[2][3] = -1.0; // Perspective Term (Puts -Z into W)
    m[3][2] = -0.1; // Near plane offset
    return m;
}


kernel void project_edges(uint id [[thread_position_in_grid]],
                          constant edge3D *inputBuffer [[buffer(0)]],
                          device visibleEdge *outputBuffer [[buffer(1)]],
                          constant float4x4 &projMatrix [[buffer(2)]],
                          constant float2 &viewportSize [[buffer(3)]])
{
    // 1. Read Input
    edge3D in = inputBuffer[id];

    
    // Define the 3 points
    float4 pos[3];
    pos[0] = float4(in.p1.x, in.p1.y, -in.p1.z, 1.0);
    pos[1] = float4(in.p2.x, in.p2.y, -in.p2.z, 1.0);
    pos[2] = float4(in.p3.x, in.p3.y, -in.p3.z, 1.0);
    
    float2 finalPoints[3];

    //float4x4 tMatrix = make_projection();
    
    for(int i=0; i<3; i++) {
        // A. Apply Matrix
        float4 clip = projMatrix * pos[i];
        //float4 clip = tMatrix * pos[i];
        
        // B. MANUAL PERSPECTIVE DIVIDE
        // In a vertex shader, the hardware does this. 
        // In a compute shader, we must do it ourselves.
        float2 temp;
        if (clip.w != 0) {
            temp = clip.xy / clip.w;
        } else {
            temp = float2(0,0);
        }
        //scale according to viewportSize
        float2 pixels;
        pixels.x = (temp.x + 1.0) * 0.5 * viewportSize.x;
        pixels.y = (temp.y + 1.0) * 0.5 * viewportSize.y;

        finalPoints[i] = pixels;

    }
    
    // 2. Write Output
    visibleEdge out;
    out.p1 = short2(finalPoints[0]);
    out.p2 = short2(finalPoints[1]);
    out.p3 = short2(finalPoints[2]);
    out.extraField = 0;
    out.colorCode = in.colorCode;
    
    
    outputBuffer[id] = out;
}