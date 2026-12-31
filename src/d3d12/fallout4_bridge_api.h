#pragma once
#include "framework_export.h"
#include <d3d11.h>
#include <stdint.h>

extern "C" {

struct GamePlugFallout4Matrix {
    float m[4][4];
};

// Binary-compatible mirror of src/d3d11/fallout4_bridge_api.h so the existing
// GamePlugFallout4 F4SE plugin works unchanged when Fallout 4 runs under dxex (D3D11 -> D3D12).
// Under dxex, ID3D11Texture2D* pointers expose their backing ID3D12Resource* via QueryInterface.
struct GamePlugFallout4Data {
    uint64_t frameCount;

    ID3D11Texture2D* depthBuffer;
    ID3D11Texture2D* motionVectorBuffer;
    ID3D11Texture2D* sourceBuffer;

    GamePlugFallout4Matrix projectionMatrix;
    GamePlugFallout4Matrix prevProjectionMatrix;
    GamePlugFallout4Matrix viewMatrix;
    GamePlugFallout4Matrix prevViewMatrix;

    float jitterX;
    float jitterY;

    float cameraNear;
    float cameraFar;
    float cameraFov;
    float viewSpaceToMetersFactor;

    // Appended world-space camera origin and basis vectors (ViewData +0x20/+0x30/+0x40/+0x210).
    // All field offsets above remain unchanged for binary compatibility.
    float cameraPos[3];
    float prevCameraPos[3];
    float cameraUp[3];
    float cameraRight[3];
    float cameraFwd[3];
    uint32_t hasWorldCameraData;
};

FRAMEWORK_API void GamePlug_SetFallout4Data(const GamePlugFallout4Data* data);
FRAMEWORK_API void GamePlug_GetFallout4ResolutionOverride(uint32_t outputW, uint32_t outputH, uint32_t* renderW, uint32_t* renderH);
FRAMEWORK_API bool GamePlug_IsFallout4OverlayVisible();
}
