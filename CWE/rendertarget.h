#pragma once
#include <d3d9.h>

struct RENDER_TARGET_WORK {
    IDirect3DTexture9* RenderTarget;
    IDirect3DSurface9* DepthStencil;

    void Init();
    void Free();

    void Begin();
    void End();

    void SetTexSurface();
};