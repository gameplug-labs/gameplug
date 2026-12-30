#include "common.h"
#include "config.h"
#include "framework_export.h"
#ifdef FALLOUT4
#include "fallout4_bridge_api.h"
#include "upscaler_manager.h"
#include <dxgi.h>
#endif

namespace GamePlug {
extern void InstallDXGIHooks();

#ifdef FALLOUT4
extern IDXGISwapChain* GetCurrentDXSwapChain();
extern bool IsOverlayVisible();
#endif

void InitDX() {
    OutputDebugStringA("[GamePlug] framework.dll: InitDX starting...");
    Logger::Get().Init("gameplug.log");
    Logger::info("DirectX Framework Initialized");
    Config::Get().Load();

    InstallDXGIHooks();
    OutputDebugStringA("[GamePlug] framework.dll: InitDX complete (hooks installed).");
}
} // namespace GamePlug

extern "C" FRAMEWORK_API void StartFramework() {
    GamePlug::InitDX();
}

#ifdef FALLOUT4
extern "C" FRAMEWORK_API void GamePlug_SetFallout4Data(const GamePlugFallout4Data* data) {
    GamePlug::DX12UpscalerManager::Get().SetFallout4Data(data);
}

extern "C" FRAMEWORK_API void GamePlug_GetFallout4ResolutionOverride(uint32_t outputW, uint32_t outputH, uint32_t* renderW, uint32_t* renderH) {
    if (!renderW || !renderH)
        return;

    auto& mgr = GamePlug::DX12UpscalerManager::Get();
    mgr.EarlyInit();
    mgr.SetFallout4Active(true);

    IDXGISwapChain* swapChain = GamePlug::GetCurrentDXSwapChain();
    if (swapChain) {
        DXGI_SWAP_CHAIN_DESC sd = {};
        if (SUCCEEDED(swapChain->GetDesc(&sd)) && sd.BufferDesc.Width > 0 && sd.BufferDesc.Height > 0) {
            outputW = sd.BufferDesc.Width;
            outputH = sd.BufferDesc.Height;
        }
    } else {
        uint32_t knownW = mgr.GetDisplayWidth();
        uint32_t knownH = mgr.GetDisplayHeight();
        if (knownW > 0 && knownH > 0) {
            outputW = knownW;
            outputH = knownH;
        }
    }

    mgr.UpdateDimensions(outputW, outputH);
    *renderW = mgr.GetRenderWidth();
    *renderH = mgr.GetRenderHeight();

    GamePlug::Logger::info("GamePlug_GetFallout4ResolutionOverride (D3D12): output=" + std::to_string(outputW) + "x" +
                           std::to_string(outputH) + " -> render=" + std::to_string(*renderW) + "x" + std::to_string(*renderH));
}

extern "C" FRAMEWORK_API bool GamePlug_IsFallout4OverlayVisible() {
    return GamePlug::IsOverlayVisible();
}
#endif
