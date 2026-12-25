#include "BrightFix/structs.h"
#include <al_save.h>
#include <alg_kinder_bl.h>
#include <d3dx9.h>
#include <ninja_functions.h>
#include <ChaoMain.h>
#include <rendertarget.h>
#include <windows.h>
#include <format>

static IDirect3DSurface9* BackupTarget, *BackupDepthStencil;
static DWORD BackupColorWriteEnable;

void RENDER_TARGET_WORK::Begin() {
    cwe_device->GetRenderState(D3DRS_COLORWRITEENABLE, &BackupColorWriteEnable);
    cwe_device->SetRenderState(D3DRS_COLORWRITEENABLE, D3DCOLORWRITEENABLE_RED | D3DCOLORWRITEENABLE_GREEN | D3DCOLORWRITEENABLE_BLUE | D3DCOLORWRITEENABLE_ALPHA);

    cwe_device->GetRenderTarget(0, &BackupTarget);
    cwe_device->GetDepthStencilSurface(&BackupDepthStencil);

    IDirect3DSurface9* surf;
    RenderTarget->GetSurfaceLevel(0, &surf);
    cwe_device->SetRenderTarget(0, surf);
    cwe_device->SetDepthStencilSurface(DepthStencil);
    cwe_device->Clear(0L, NULL, D3DCLEAR_TARGET | D3DCLEAR_ZBUFFER | D3DCLEAR_STENCIL,
        0x00000000, 1.0f, 0L);
}

void RENDER_TARGET_WORK::End() {
    cwe_device->SetRenderState(D3DRS_COLORWRITEENABLE, BackupColorWriteEnable);

    cwe_device->SetRenderTarget(0, BackupTarget);
    cwe_device->SetDepthStencilSurface(BackupDepthStencil);
}

static void RenderTargetError(const std::wstring& func, HRESULT res) {
    const std::wstring errorMsg = std::format(
        L"The render target texture for speech bubble failed to be created ({}, {:X}). " \
        L"The program will exit now",
        func,
        res
    );

    MessageBoxW(
        NULL, 
        errorMsg.c_str(), 
        L"Chao World Extended: Fatal Error", 
        MB_ICONERROR
    );

    exit(1);
}

void RENDER_TARGET_WORK::Init() {
    UINT hres = UINT(512.f * DisplayResolutionX / DisplayResolutionY);
    HRESULT res = cwe_device->CreateTexture(hres, 512,
        1, D3DUSAGE_RENDERTARGET,
        D3DFMT_A8R8G8B8,
        D3DPOOL_DEFAULT,
        &RenderTarget,
        NULL
    );

    if (FAILED(res)) {
        RenderTargetError(L"CreateTexture", res);
    }

    res = cwe_device->CreateDepthStencilSurface(
        hres,
        512,
        D3DFMT_D24S8,
        D3DMULTISAMPLE_NONE,
        0,
        TRUE,
        &DepthStencil,
        NULL
    );

    if (FAILED(res)) {
        RenderTargetError(L"CreateDepthStencilSurface", res);
    }
}

void RENDER_TARGET_WORK::Free() {
    RenderTarget->Release();
    DepthStencil->Release();
}

void RENDER_TARGET_WORK::SetTexSurface() {
    // the 2D rendering function I use for the speechbox sets the rendering texture inside of it
    // so this is a hacky way to set the necessary parameter to a dummy struct
    // the TextureData is a MagicSDK texture, the only thing read by the rendering function is the directx texture pointer

    static NJS2_TEXSURFACE texsurface = { 0 };
	static TextureData texData = { 0 };

	texData.D3DTexture = RenderTarget;
	texsurface.Type = 0x0;
	texsurface.pSurface = (Uint32*)&texData;

	_nj_curr_ctx_->texsurface = &texsurface;
}