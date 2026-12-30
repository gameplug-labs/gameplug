#include "hooks_common.h"
#include "upscaler_manager.h"

namespace GamePlug {

extern std::recursive_mutex g_HooksMtx;
extern std::map<ID3D12GraphicsCommandList*, std::pair<uint32_t, uint32_t>> g_CommandListRTSize;

void SetCommandListRTSize(ID3D12GraphicsCommandList* pList, uint32_t w, uint32_t h) {
    std::lock_guard<std::recursive_mutex> lock(g_HooksMtx);
    g_CommandListRTSize[pList] = {w, h};
}

std::pair<uint32_t, uint32_t> GetCommandListRTSize(ID3D12GraphicsCommandList* pList) {
    std::lock_guard<std::recursive_mutex> lock(g_HooksMtx);
    auto it = g_CommandListRTSize.find(pList);
    if (it != g_CommandListRTSize.end())
        return it->second;
    return {0, 0};
}

void STDMETHODCALLTYPE HookedCopyTextureRegion(ID3D12GraphicsCommandList* pList,
    const D3D12_TEXTURE_COPY_LOCATION* pDst, UINT DstX, UINT DstY, UINT DstZ,
    const D3D12_TEXTURE_COPY_LOCATION* pSrc, const D3D12_BOX* pSrcBox) {
    if (g_InHook) {
        g_OriginalCopyTextureRegion(pList, pDst, DstX, DstY, DstZ, pSrc, pSrcBox);
        return;
    }
    ScopedRecursionGuard guard;

    DX12UpscalerManager::Get().OnCopyTextureRegion(pList, pDst, DstX, DstY, DstZ, pSrc, pSrcBox);
    g_OriginalCopyTextureRegion(pList, pDst, DstX, DstY, DstZ, pSrc, pSrcBox);
}

void STDMETHODCALLTYPE HookedCopyResource(
    ID3D12GraphicsCommandList* pList, ID3D12Resource* pDstResource, ID3D12Resource* pSrcResource) {
    if (g_InHook) {
        g_OriginalCopyResource(pList, pDstResource, pSrcResource);
        return;
    }
    ScopedRecursionGuard guard;

    DX12UpscalerManager::Get().OnCopyResource(pList, pDstResource, pSrcResource);
    g_OriginalCopyResource(pList, pDstResource, pSrcResource);
}

void STDMETHODCALLTYPE HookedResolveSubresource(ID3D12GraphicsCommandList* pList,
    ID3D12Resource* pDstResource, UINT DstSubresource, ID3D12Resource* pSrcResource, UINT SrcSubresource, DXGI_FORMAT Format) {
    if (g_InHook) {
        g_OriginalResolveSubresource(pList, pDstResource, DstSubresource, pSrcResource, SrcSubresource, Format);
        return;
    }
    ScopedRecursionGuard guard;

    DX12UpscalerManager::Get().OnResolveSubresource(pList, pDstResource, DstSubresource, pSrcResource, SrcSubresource, Format);
    g_OriginalResolveSubresource(pList, pDstResource, DstSubresource, pSrcResource, SrcSubresource, Format);
}

void STDMETHODCALLTYPE HookedClearDepthStencilView(ID3D12GraphicsCommandList* pList,
    D3D12_CPU_DESCRIPTOR_HANDLE DepthStencilView, D3D12_CLEAR_FLAGS ClearFlags, FLOAT Depth, UINT8 Stencil,
    UINT NumRects, const D3D12_RECT* pRects) {
    if (g_InHook) {
        g_OriginalClearDepthStencilView(pList, DepthStencilView, ClearFlags, Depth, Stencil, NumRects, pRects);
        return;
    }
    ScopedRecursionGuard guard;

    ID3D12Resource* dsvRes = nullptr;
    {
        std::lock_guard<std::mutex> lock(g_TrackingMtx);
        auto it = g_DSVToResource.find(DepthStencilView.ptr);
        if (it != g_DSVToResource.end())
            dsvRes = it->second;
    }
    DX12UpscalerManager::Get().OnClearDepthStencilView(pList, dsvRes);
    g_OriginalClearDepthStencilView(pList, DepthStencilView, ClearFlags, Depth, Stencil, NumRects, pRects);
}

void STDMETHODCALLTYPE HookedRSSetViewports(ID3D12GraphicsCommandList* pList, UINT Count, const D3D12_VIEWPORT* pViewports) {
    if (g_InHook || !pViewports || Count == 0) {
        g_OriginalRSSetViewports(pList, Count, pViewports);
        return;
    }
    ScopedRecursionGuard guard;

    D3D12_VIEWPORT scaled[D3D12_VIEWPORT_AND_SCISSORRECT_OBJECT_COUNT_PER_PIPELINE];
    UINT outCount = 0;
    if (DX12UpscalerManager::Get().OnRSSetViewports(pList, Count, pViewports, scaled, outCount)) {
        g_OriginalRSSetViewports(pList, outCount, scaled);
        return;
    }
    g_OriginalRSSetViewports(pList, Count, pViewports);
}

void STDMETHODCALLTYPE HookedRSSetScissorRects(ID3D12GraphicsCommandList* pList, UINT Count, const D3D12_RECT* pRects) {
    if (g_InHook || !pRects || Count == 0) {
        g_OriginalRSSetScissorRects(pList, Count, pRects);
        return;
    }
    ScopedRecursionGuard guard;

    D3D12_RECT scaled[D3D12_VIEWPORT_AND_SCISSORRECT_OBJECT_COUNT_PER_PIPELINE];
    UINT outCount = 0;
    if (DX12UpscalerManager::Get().OnRSSetScissorRects(pList, Count, pRects, scaled, outCount)) {
        g_OriginalRSSetScissorRects(pList, outCount, scaled);
        return;
    }
    g_OriginalRSSetScissorRects(pList, Count, pRects);
}

void STDMETHODCALLTYPE HookedOMSetRenderTargets(ID3D12GraphicsCommandList* pList, UINT NumRTs, const D3D12_CPU_DESCRIPTOR_HANDLE* pRTVs,
    BOOL singleHandle, const D3D12_CPU_DESCRIPTOR_HANDLE* pDSV) {
    static uint32_t s_logCount = 0;
    if (s_logCount < 20) {
        std::string targetInfo = "None";
        if (NumRTs > 0 && pRTVs) {
            std::lock_guard<std::mutex> lock(g_TrackingMtx);
            if (g_RTVToResource.count(pRTVs[0].ptr)) {
                targetInfo = std::to_string((uintptr_t)g_RTVToResource[pRTVs[0].ptr]);
            }
        }
        Logger::info("DX12: HookedOMSetRenderTargets triggered (NumRTs=" + std::to_string(NumRTs) + " Target=" + targetInfo + ")");
        s_logCount++;
    }

    if (g_InHook) {
        g_OriginalOMSetRenderTargets(pList, NumRTs, pRTVs, singleHandle, pDSV);
        return;
    }
    ScopedRecursionGuard guard;

    ID3D12Resource* rtvRes0 = nullptr;
    ID3D12Resource* dsvRes = nullptr;
    {
        std::lock_guard<std::mutex> lock(g_TrackingMtx);
        if (NumRTs > 0 && pRTVs) {
            auto it = g_RTVToResource.find(pRTVs[0].ptr);
            if (it != g_RTVToResource.end()) {
                rtvRes0 = it->second;
                g_CommandListTargets[pList] = rtvRes0;
            } else {
                g_CommandListTargets.erase(pList);
            }
        } else {
            g_CommandListTargets.erase(pList);
        }
        if (pDSV) {
            auto it = g_DSVToResource.find(pDSV->ptr);
            if (it != g_DSVToResource.end()) {
                dsvRes = it->second;
            }
        }
    }

    D3D12_CPU_DESCRIPTOR_HANDLE localRTVs[D3D12_SIMULTANEOUS_RENDER_TARGET_COUNT] = {};
    UINT localCount = 0;
    if (DX12UpscalerManager::Get().OnOMSetRenderTargets(
            pList, NumRTs, pRTVs, singleHandle, rtvRes0, dsvRes, localRTVs, localCount)) {
        g_OriginalOMSetRenderTargets(pList, localCount, localRTVs, FALSE, pDSV);
        return;
    }

    g_OriginalOMSetRenderTargets(pList, NumRTs, pRTVs, singleHandle, pDSV);
}

void STDMETHODCALLTYPE HookedCreateRenderTargetView(ID3D12Device* pDevice, ID3D12Resource* pResource,
    const D3D12_RENDER_TARGET_VIEW_DESC* pDesc, D3D12_CPU_DESCRIPTOR_HANDLE DestDescriptor) {
    static uint32_t s_logCount = 0;
    if (s_logCount < 20) {
        Logger::info("DX12: HookedCreateRenderTargetView triggered [Res=" + std::to_string((uintptr_t)pResource) + "]");
        s_logCount++;
    }

    if (g_InHook) {
        g_OriginalCreateRenderTargetView(pDevice, pResource, pDesc, DestDescriptor);
        return;
    }
    ScopedRecursionGuard guard;

    if (pResource) {
        std::lock_guard<std::mutex> lock(g_TrackingMtx);
        g_RTVToResource[DestDescriptor.ptr] = pResource;
    }

    g_OriginalCreateRenderTargetView(pDevice, pResource, pDesc, DestDescriptor);
}

void STDMETHODCALLTYPE HookedCreateDepthStencilView(ID3D12Device* pDevice, ID3D12Resource* pResource,
    const D3D12_DEPTH_STENCIL_VIEW_DESC* pDesc, D3D12_CPU_DESCRIPTOR_HANDLE DestDescriptor) {
    if (g_InHook) {
        g_OriginalCreateDepthStencilView(pDevice, pResource, pDesc, DestDescriptor);
        return;
    }
    ScopedRecursionGuard guard;

    if (pResource) {
        std::lock_guard<std::mutex> lock(g_TrackingMtx);
        g_DSVToResource[DestDescriptor.ptr] = pResource;
    }

    g_OriginalCreateDepthStencilView(pDevice, pResource, pDesc, DestDescriptor);
}

void STDMETHODCALLTYPE HookedExecuteCommandLists(
    ID3D12CommandQueue* pQueue, UINT NumCommandLists, ID3D12CommandList* const* ppCommandLists) {
    // Discovery & Synchronization (Always run this, even if re-entrant, to ensure we find the queue)
    SetDX12CommandQueue(pQueue);

    if (g_InHook) {
        g_OriginalExecuteCommandLists(pQueue, NumCommandLists, ppCommandLists);
        return;
    }
    ScopedRecursionGuard guard;

    // Call original first to let the engine finish its work
    g_OriginalExecuteCommandLists(pQueue, NumCommandLists, ppCommandLists);

    // Now signal that FSR is ready to run in the Present pass
}

void HookCommandQueue(ID3D12CommandQueue* pQueue) {
    if (!pQueue)
        return;
    std::lock_guard<std::mutex> lock(g_HookMtx);

    // Safety check: is this instance already tracked, or is the GLOBAL VTable already patched?
    static bool s_QueueVTablePatched = false;
    if (g_HookedVTables.count(pQueue) || s_QueueVTablePatched) {
        g_HookedVTables.insert(pQueue); // Track instance anyway
        return;
    }

    void** pVTable = *(void***)pQueue;

    // Index 10 is ExecuteCommandLists
    if (!g_OriginalExecuteCommandLists)
        g_OriginalExecuteCommandLists = (PFN_ExecuteCommandLists)pVTable[10];
    if (!g_OriginalSignal)
        g_OriginalSignal = (PFN_Signal)pVTable[14];

    DWORD old;
    if (VirtualProtect(pVTable, 16 * sizeof(void*), PAGE_READWRITE, &old)) {
        pVTable[10] = (void*)HookedExecuteCommandLists;
        VirtualProtect(pVTable, 16 * sizeof(void*), old, &old);

        s_QueueVTablePatched = true;
        g_HookedVTables.insert(pQueue);
        Logger::warn("ExecuteCommandLists HOOK INSTALLED on Queue ID: " + std::to_string((uintptr_t)pQueue));
    }
}

void SyncAllDX12Queues() {
    if (g_pd3dCommandQueue) {
        // Phase 17: Minimize to only the active SwapChain queue
        ID3D12Fence* fence = nullptr;
        if (SUCCEEDED(g_pd3d12Device->CreateFence(0, D3D12_FENCE_FLAG_NONE, IID_PPV_ARGS(&fence)))) {
            HANDLE event = CreateEvent(NULL, FALSE, FALSE, NULL);
            g_pd3dCommandQueue->Signal(fence, 1);
            fence->SetEventOnCompletion(1, event);
            WaitForSingleObject(event, INFINITE);
            CloseHandle(event);
            fence->Release();
        }
    }
    Logger::info(" - Engine Main Queue Synchronized");
}

void ClearActiveQueues() {
    // Phase 17: Global tracking deactivated
}

void STDMETHODCALLTYPE HookedResourceBarrier(ID3D12GraphicsCommandList* pList, UINT NumBarriers, const D3D12_RESOURCE_BARRIER* pBarriers) {
    if (g_InHook) {
        g_OriginalResourceBarrier(pList, NumBarriers, pBarriers);
        return;
    }
    ScopedRecursionGuard guard;

    for (UINT i = 0; i < NumBarriers; i++) {
        if (pBarriers[i].Type == D3D12_RESOURCE_BARRIER_TYPE_TRANSITION) {
            auto& t = pBarriers[i].Transition;
            ID3D12Resource* pRes = t.pResource;
            if (!pRes)
                continue;

            // Track resource states (skip plane-1-only stencil transitions on depth buffers)
            if (t.Subresource == D3D12_RESOURCE_BARRIER_ALL_SUBRESOURCES || t.Subresource == 0) {
                SetTrackedResourceState(pRes, t.StateAfter);
            }
        }
    }
    g_OriginalResourceBarrier(pList, NumBarriers, pBarriers);
}

bool ShouldOverrideD3D12(const D3D12_RESOURCE_DESC& desc) {
    if (!Config::Get().GetBool("ReGame", false))
        return false;

    uint32_t dw = desc.Width;
    uint32_t dh = desc.Height;

    // Core Check: Does it match the target display resolution exactly?
    if (desc.Width != dw || desc.Height != dh)
        return false;

    // Check if it's a primary render resource
    bool isRenderTarget = (desc.Flags & D3D12_RESOURCE_FLAG_ALLOW_RENDER_TARGET);
    bool isUAV = (desc.Flags & D3D12_RESOURCE_FLAG_ALLOW_UNORDERED_ACCESS);
    bool isDepth = (desc.Flags & D3D12_RESOURCE_FLAG_ALLOW_DEPTH_STENCIL);

    // Some engines use simple textures and blit to them.
    // If it's 1080p and has ANY of these flags, it's a candidate for downsampling.
    if (isRenderTarget || isUAV || isDepth) {
        return true;
    }

    return false;
}

HRESULT STDMETHODCALLTYPE HookedCreateCommandQueue(
    ID3D12Device* pDevice, const D3D12_COMMAND_QUEUE_DESC* pDesc, REFIID riid, void** ppCommandQueue) {
    if (g_InHook)
        return g_OriginalCreateCommandQueue(pDevice, pDesc, riid, ppCommandQueue);
    ScopedRecursionGuard guard;

    HRESULT hr = g_OriginalCreateCommandQueue(pDevice, pDesc, riid, ppCommandQueue);
    if (SUCCEEDED(hr) && ppCommandQueue && *ppCommandQueue) {
        if (pDesc && pDesc->Type == D3D12_COMMAND_LIST_TYPE_DIRECT) {
            ID3D12CommandQueue* pQueue = (ID3D12CommandQueue*)*ppCommandQueue;
            {
                std::lock_guard<std::mutex> lock(g_TrackingMtx);
                g_AllTrackedQueues.insert(pQueue);
            }
            Logger::info("DX Hooks: Tracked new D3D12CommandQueue at " + std::to_string((uintptr_t)pQueue));

            // Force registration immediately (bypass GetDesc ABI issues)
            extern ID3D12CommandQueue* g_pd3dCommandQueue;
            extern std::mutex g_QueueMtx;
            extern bool IsDX12OverlayInitialized();
            extern void HookCommandQueue(ID3D12CommandQueue * pQueue);

            {
                std::lock_guard<std::mutex> lock2(g_QueueMtx);
                if (!IsDX12OverlayInitialized() && g_pd3dCommandQueue != pQueue) {
                    Logger::info("DX12: Primary Graphics Queue identified directly at creation: " + std::to_string((uintptr_t)pQueue));
                    g_pd3dCommandQueue = pQueue;
                    HookCommandQueue(pQueue);
                }
            }
        }
    }
    return hr;
}

HRESULT STDMETHODCALLTYPE HookedCreateCommittedResource(ID3D12Device* pDevice, const D3D12_HEAP_PROPERTIES* pHeapProperties,
    D3D12_HEAP_FLAGS HeapFlags, const D3D12_RESOURCE_DESC* pDesc, D3D12_RESOURCE_STATES InitialResourceState,
    const D3D12_CLEAR_VALUE* pOptimizedClearValue, REFIID riidResource, void** ppvResource) {
    if (g_InHook || !pDesc)
        return g_OriginalCreateCommittedResource(
            pDevice, pHeapProperties, HeapFlags, pDesc, InitialResourceState, pOptimizedClearValue, riidResource, ppvResource);
    ScopedRecursionGuard guard;

    D3D12_RESOURCE_DESC desc = *pDesc;
    bool overridden = false;

    if (ShouldOverrideD3D12(desc)) {
        uint32_t renderW = desc.Width;
        uint32_t renderH = desc.Height;

        if (renderW > 0 && renderH > 0) {
            Logger::info("FSR1: Override DX12 RT " + std::to_string(desc.Width) + "x" + std::to_string(desc.Height) + " -> " +
                         std::to_string(renderW) + "x" + std::to_string(renderH));
            desc.Width = renderW;
            desc.Height = renderH;
            overridden = true;
        }
    }

    ID3D12Resource* pRes = nullptr;
    HRESULT hr = g_OriginalCreateCommittedResource(
        pDevice, pHeapProperties, HeapFlags, &desc, InitialResourceState, pOptimizedClearValue, riidResource, (void**)&pRes);

    if (SUCCEEDED(hr) && pRes) {
        if (overridden) {
            std::lock_guard<std::mutex> lock(g_TrackingMtx);
            g_OverriddenResources.insert(pRes);
        }
        if (ppvResource)
            *ppvResource = pRes;
    }
    return hr;
}

HRESULT STDMETHODCALLTYPE HookedCreatePlacedResource(ID3D12Device* pDevice, ID3D12Heap* pHeap, UINT64 HeapOffset,
    const D3D12_RESOURCE_DESC* pDesc, D3D12_RESOURCE_STATES InitialResourceState, const D3D12_CLEAR_VALUE* pOptimizedClearValue,
    REFIID riidResource, void** ppvResource) {
    if (g_InHook || !pDesc)
        return g_OriginalCreatePlacedResource(
            pDevice, pHeap, HeapOffset, pDesc, InitialResourceState, pOptimizedClearValue, riidResource, ppvResource);
    ScopedRecursionGuard guard;
    Logger::info("HookedCreatePlacedResource: CreatePlacedResource");
    D3D12_RESOURCE_DESC desc = *pDesc;
    bool overridden = false;

    if (ShouldOverrideD3D12(desc)) {
        uint32_t renderW = desc.Width;
        uint32_t renderH = desc.Height;

        if (renderW > 128 && renderH > 128) { // Extra safety for tiny textures
            Logger::info("FSR1: Override DX12 Placed RT " + std::to_string(desc.Width) + "x" + std::to_string(desc.Height) + " -> " +
                         std::to_string(renderW) + "x" + std::to_string(renderH));
            desc.Width = renderW;
            desc.Height = renderH;
            overridden = true;
        }
    }

    ID3D12Resource* pRes = nullptr;
    HRESULT hr = g_OriginalCreatePlacedResource(
        pDevice, pHeap, HeapOffset, &desc, InitialResourceState, pOptimizedClearValue, riidResource, (void**)&pRes);

    if (SUCCEEDED(hr) && pRes) {
        if (overridden) {
            std::lock_guard<std::mutex> lock(g_TrackingMtx);
            g_OverriddenResources.insert(pRes);
        }
        if (ppvResource)
            *ppvResource = pRes;
    }
    return hr;
}

} // namespace GamePlug
