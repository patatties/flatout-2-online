// Versienummer klein rechtsonder, alleen buiten een race.
#pragma once
static bool InMenu() { return !*(void**)0x8E8424; } // wijst naar de lopende race, 0 in de menu's
static IDirect3DTexture9* g_vt; static int g_vw, g_vh;
static void VersionLost() { if (g_vt) { g_vt->Release(); g_vt = 0; } }
static void MakeVersion(IDirect3DDevice9* d, int h) {
    const char* t = "FlatOut 2 Online v" FO2_VERSION; HDC dc = CreateCompatibleDC(0); int px = max(12, h / 64);
    HFONT f = CreateFontA(-px, 0, 0, 0, FW_BOLD, 0, 0, 0, DEFAULT_CHARSET, 0, 0, ANTIALIASED_QUALITY, 0, "Arial"); HGDIOBJ of = SelectObject(dc, f); SIZE z; GetTextExtentPoint32A(dc, t, (int)strlen(t), &z); g_vw = z.cx + 4; g_vh = z.cy + 2;
    BITMAPINFO b = {}; b.bmiHeader.biSize = sizeof b.bmiHeader; b.bmiHeader.biWidth = g_vw; b.bmiHeader.biHeight = -g_vh; b.bmiHeader.biPlanes = 1; b.bmiHeader.biBitCount = 32; DWORD* q; HBITMAP m = CreateDIBSection(dc, &b, 0, (void**)&q, 0, 0); HGDIOBJ om = SelectObject(dc, m);
    SetBkMode(dc, TRANSPARENT); SetTextColor(dc, 0xFFFFFF); TextOutA(dc, 1, 1, t, (int)strlen(t)); GdiFlush(); D3DLOCKED_RECT r;
    if (SUCCEEDED(d->CreateTexture(g_vw, g_vh, 1, 0, D3DFMT_A8R8G8B8, D3DPOOL_MANAGED, &g_vt, 0)) && SUCCEEDED(g_vt->LockRect(0, &r, 0, 0))) { for (int y = 0; y < g_vh; y++) for (int x = 0; x < g_vw; x++) ((DWORD*)((BYTE*)r.pBits + y * r.Pitch))[x] = (q[y * g_vw + x] & 0xFF) << 24 | 0xFFFFFF; g_vt->UnlockRect(0); }
    SelectObject(dc, om); SelectObject(dc, of); DeleteObject(m); DeleteObject(f); DeleteDC(dc);
}
static void DrawVersion(IDirect3DDevice9* d) {
    static IDirect3DDevice9* dev; if (d != dev) { dev = d; g_vt = 0; } if (!InMenu()) return;
    IDirect3DSurface9 *bb = 0, *rt = 0, *ds = 0; if (FAILED(d->GetBackBuffer(0, 0, D3DBACKBUFFER_TYPE_MONO, &bb))) return; D3DSURFACE_DESC s; bb->GetDesc(&s); if (!g_vt) MakeVersion(d, s.Height);
    IDirect3DStateBlock9* st = 0; if (g_vt && SUCCEEDED(d->CreateStateBlock(D3DSBT_ALL, &st))) {
        d->GetRenderTarget(0, &rt); d->GetDepthStencilSurface(&ds); d->SetRenderTarget(0, bb); d->SetDepthStencilSurface(0); D3DVIEWPORT9 v = {0, 0, s.Width, s.Height, 0, 1}; d->SetViewport(&v);
        if (SUCCEEDED(d->BeginScene())) {
            d->SetVertexShader(0); d->SetPixelShader(0); d->SetFVF(D3DFVF_XYZRHW | D3DFVF_DIFFUSE | D3DFVF_TEX1); d->SetTexture(0, g_vt);
            const DWORD rs[][2] = {{D3DRS_ZENABLE,0},{D3DRS_CULLMODE,D3DCULL_NONE},{D3DRS_LIGHTING,0},{D3DRS_FOGENABLE,0},{D3DRS_STENCILENABLE,0},{D3DRS_SCISSORTESTENABLE,0},{D3DRS_ALPHATESTENABLE,0},{D3DRS_ALPHABLENDENABLE,1},{D3DRS_BLENDOP,D3DBLENDOP_ADD},{D3DRS_SRCBLEND,D3DBLEND_SRCALPHA},{D3DRS_DESTBLEND,D3DBLEND_INVSRCALPHA},{D3DRS_SEPARATEALPHABLENDENABLE,0},{D3DRS_COLORWRITEENABLE,7},{D3DRS_SRGBWRITEENABLE,0},{D3DRS_FILLMODE,D3DFILL_SOLID}}; for (auto& r : rs) d->SetRenderState((D3DRENDERSTATETYPE)r[0], r[1]);
            d->SetTextureStageState(0, D3DTSS_COLOROP, D3DTOP_MODULATE); d->SetTextureStageState(0, D3DTSS_COLORARG1, D3DTA_TEXTURE); d->SetTextureStageState(0, D3DTSS_COLORARG2, D3DTA_DIFFUSE); d->SetTextureStageState(0, D3DTSS_ALPHAOP, D3DTOP_MODULATE); d->SetTextureStageState(0, D3DTSS_ALPHAARG1, D3DTA_TEXTURE); d->SetTextureStageState(0, D3DTSS_ALPHAARG2, D3DTA_DIFFUSE); d->SetTextureStageState(0, D3DTSS_TEXCOORDINDEX, 0); d->SetTextureStageState(0, D3DTSS_TEXTURETRANSFORMFLAGS, 0); d->SetTextureStageState(1, D3DTSS_COLOROP, D3DTOP_DISABLE); d->SetTextureStageState(1, D3DTSS_ALPHAOP, D3DTOP_DISABLE);
            d->SetSamplerState(0, D3DSAMP_MINFILTER, D3DTEXF_POINT); d->SetSamplerState(0, D3DSAMP_MAGFILTER, D3DTEXF_POINT); d->SetSamplerState(0, D3DSAMP_MIPFILTER, D3DTEXF_NONE); d->SetSamplerState(0, D3DSAMP_SRGBTEXTURE, 0);
            struct P { float x, y, z, w; DWORD c; float u, v; }; float x = (float)(s.Width - g_vw - 8) - .5f, y = (float)(s.Height - g_vh - 6) - .5f, W = (float)g_vw, H = (float)g_vh;
            for (int k = 1; k >= 0; k--) { DWORD c = k ? 0xC0000000 : 0xD0FFFFFF; P p[4] = {{x+k,y+k,0,1,c,0,0},{x+k+W,y+k,0,1,c,1,0},{x+k,y+k+H,0,1,c,0,1},{x+k+W,y+k+H,0,1,c,1,1}}; d->DrawPrimitiveUP(D3DPT_TRIANGLESTRIP, 2, p, sizeof(P)); }
            d->EndScene(); }
        if (rt) d->SetRenderTarget(0, rt); d->SetDepthStencilSurface(ds); st->Apply(); st->Release(); if (rt) rt->Release(); if (ds) ds->Release(); }
    bb->Release();
}
