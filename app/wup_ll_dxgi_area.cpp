/* wup_ll_dxgi_area.cpp = wup_ll_dxgi_recovery.cpp with an AREA scale (2026-12-04).
   The recovery file scales the desktop (1920x1080) to the pad (854x480) with a POINT sampler: each pad pixel copies
   one desktop pixel and drops the other ~4, so thin letters and small details break up or vanish. The area scale
   averages every desktop pixel that falls inside each pad pixel, weighted by how much of it falls inside (the same
   "area" filter as ffmpeg/swscale), on the GPU: up to 4x4 fetches per pad pixel, ~0.4 M pad pixels.
   WUPSTREAM_SCALE=point goes back to the old point scale (to compare); unset or "area" = area. Same API as the
   recovery file (wup_ll_dxgi_recovery.h): link this object instead of wup_ll_dxgi_recovery.o. */
#include <windows.h>
#include <d3d11.h>
#include <dxgi1_2.h>
#include <d3dcompiler.h>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <cstdint>
#include <cfloat>
#include <new>
#include "wupstream.h"
#include "wup_ll_dxgi_recovery.h"

template<class T> struct Com {
    T *p = nullptr;
    Com() = default;
    ~Com() { if (p) p->Release(); }
    Com(const Com&) = delete;
    Com& operator=(const Com&) = delete;
    T **out() { return &p; }
    T *operator->() const { return p; }
    explicit operator bool() const { return p != nullptr; }
    void reset() { if (p) p->Release(); p = nullptr; }
};
static bool ok(HRESULT hr, const char *where) {
    if (SUCCEEDED(hr)) return true;
    std::fprintf(stderr, "[LL-DXGI-ERROR] %s: 0x%08lX\n", where, (unsigned long)hr);
    return false;
}
#define CHECK(call) do { if (!ok((call), #call)) return false; } while (0)
/* PSArea: the pad pixel's footprint on the desktop is its centre (uv) +- half a pad pixel; ddx/ddy of uv give one pad
   pixel in uv, GetDimensions the desktop size. Each desktop texel inside [a, b) counts by its overlap (x and y), so the
   weights add up to the footprint's area; the sum is divided by them. The loops stop at 8 texels per axis (ratios up
   to ~7:1; 1920 -> 854 is 2.25:1 = 3-4 texels). Below 1:1 the footprint sits inside one texel = point. */
static const char *shader = R"(
Texture2D tex : register(t0);
SamplerState samp : register(s0);
struct VOut { float4 pos : SV_POSITION; float2 uv : TEXCOORD0; };
VOut VS(uint id : SV_VertexID) {
    VOut o;
    float2 uv = float2((id << 1) & 2, id & 2);
    o.pos = float4(uv.x * 2 - 1, 1 - uv.y * 2, 0, 1);
    o.uv = uv;
    return o;
}
float4 PS(VOut i) : SV_TARGET { return tex.Sample(samp, i.uv); }
float4 PSArea(VOut i) : SV_TARGET {
    uint w, h;
    tex.GetDimensions(w, h);
    float2 size = float2(w, h);
    float2 fp = float2(abs(ddx(i.uv.x)), abs(ddy(i.uv.y))) * size;
    float2 c = i.uv * size;
    float2 a = c - 0.5 * fp, b = c + 0.5 * fp;
    int2 lo = int2(floor(a));
    int2 hi = int2(ceil(b)) - 1;
    int2 top = int2(w, h) - 1;
    float4 sum = 0;
    float wsum = 0;
    [loop] for (int y = lo.y; y <= hi.y && y < lo.y + 8; ++y) {
        float wy = min(b.y, y + 1.0) - max(a.y, (float)y);
        [loop] for (int x = lo.x; x <= hi.x && x < lo.x + 8; ++x) {
            float wt = (min(b.x, x + 1.0) - max(a.x, (float)x)) * wy;
            sum += wt * tex.Load(int3(clamp(int2(x, y), int2(0, 0), top), 0));
            wsum += wt;
        }
    }
    return sum / max(wsum, 1e-6);
}
)";
static bool compile(const char *entry, const char *profile, Com<ID3DBlob> &blob) {
    Com<ID3DBlob> err;
    HRESULT hr = D3DCompile(shader, std::strlen(shader), nullptr, nullptr,
                           nullptr, entry, profile, 0, 0, blob.out(), err.out());
    if (FAILED(hr) && err)
        std::fprintf(stderr, "[LL-DXGI-SHADER] %s\n", (const char*)err->GetBufferPointer());
    return ok(hr, entry);
}
struct Canvas {
    HDC screen = nullptr, dc = nullptr;
    HBITMAP bitmap = nullptr;
    HGDIOBJ old = nullptr;
    unsigned char *pixels = nullptr;
    ~Canvas() {
        if (old && dc) SelectObject(dc, old);
        if (bitmap) DeleteObject(bitmap);
        if (dc) DeleteDC(dc);
        if (screen) ReleaseDC(nullptr, screen);
    }
    bool init() {
        screen = GetDC(nullptr);
        if (!screen) return false;
        dc = CreateCompatibleDC(screen);
        if (!dc) return false;
        BITMAPINFO bi = {};
        bi.bmiHeader.biSize = sizeof(BITMAPINFOHEADER);
        bi.bmiHeader.biWidth = WUPSTREAM_W;
        bi.bmiHeader.biHeight = -WUPSTREAM_H;
        bi.bmiHeader.biPlanes = 1;
        bi.bmiHeader.biBitCount = 32;
        bi.bmiHeader.biCompression = BI_RGB;
        void *data = nullptr;
        bitmap = CreateDIBSection(screen, &bi, DIB_RGB_COLORS, &data, nullptr, 0);
        if (!bitmap || !data) return false;
        old = SelectObject(dc, bitmap);
        if (!old || old == HGDI_ERROR) { old = nullptr; return false; }
        pixels = static_cast<unsigned char*>(data);
        return true;
    }
};
struct Session {
    Com<IDXGIAdapter1> adapter;
    Com<IDXGIOutput1> output;
    Com<ID3D11Device> dev;
    Com<ID3D11DeviceContext> ctx;
    Com<IDXGIOutputDuplication> dup;
    Com<ID3D11VertexShader> vs;
    Com<ID3D11PixelShader> ps;
    Com<ID3D11Texture2D> source, target, staging;
    Com<ID3D11ShaderResourceView> srv;
    Com<ID3D11RenderTargetView> rtv;
    Com<ID3D11SamplerState> sampler;
    DXGI_OUTPUT_DESC desc = {};
    Canvas canvas;
    LARGE_INTEGER freq = {};
    int sw = 0, sh = 0, ox = 0, oy = 0, ow = 0, oh = 0;
    bool area = true;
    const char *area_why = "default";
    bool init(int x, int y, int width, int height) {
        const char *env = std::getenv("WUPSTREAM_SCALE");
        if (env && *env) {
            if (!_stricmp(env, "point")) { area = false; area_why = "WUPSTREAM_SCALE=point"; }
            else if (!_stricmp(env, "area")) area_why = "WUPSTREAM_SCALE=area";
            else {
                std::fprintf(stderr, "[LL-DXGI] WUPSTREAM_SCALE=%s not understood (area or point): area\n", env);
                area_why = "default; WUPSTREAM_SCALE not understood";
            }
        }
        POINT pt = { x, y };
        HMONITOR monitor = MonitorFromPoint(pt, MONITOR_DEFAULTTONULL);
        if (!monitor) { std::fprintf(stderr, "[LL-DXGI-ERROR] Monitor not found\n"); return false; }
        Com<IDXGIFactory1> factory;
        CHECK(CreateDXGIFactory1(IID_IDXGIFactory1, (void**)factory.out()));
        for (UINT i = 0; !output; ++i) {
            Com<IDXGIAdapter1> a;
            HRESULT hr = factory->EnumAdapters1(i, a.out());
            if (hr == DXGI_ERROR_NOT_FOUND) break;
            if (!ok(hr, "EnumAdapters1")) return false;
            for (UINT j = 0; ; ++j) {
                Com<IDXGIOutput> o;
                hr = a->EnumOutputs(j, o.out());
                if (hr == DXGI_ERROR_NOT_FOUND) break;
                if (!ok(hr, "EnumOutputs")) return false;
                DXGI_OUTPUT_DESC d = {};
                if (FAILED(o->GetDesc(&d)) || !d.AttachedToDesktop || d.Monitor != monitor) continue;
                CHECK(o->QueryInterface(IID_IDXGIOutput1, (void**)output.out()));
                adapter.p = a.p; a.p = nullptr;
                desc = d;
                break;
            }
        }
        if (!output) { std::fprintf(stderr, "[LL-DXGI-ERROR] Primary output not exposed by DXGI\n"); return false; }
        sw = desc.DesktopCoordinates.right - desc.DesktopCoordinates.left;
        sh = desc.DesktopCoordinates.bottom - desc.DesktopCoordinates.top;
        if (sw != width || sh != height || sw <= 0 || sh <= 0 || desc.Rotation != DXGI_MODE_ROTATION_IDENTITY) {
            std::fprintf(stderr, "[LL-DXGI-ERROR] Output geometry/rotation unsupported: %dx%d\n", sw, sh);
            return false;
        }
        DXGI_ADAPTER_DESC1 ad = {};
        if (SUCCEEDED(adapter->GetDesc1(&ad)))
            std::fprintf(stderr, "[LL-DXGI] Adapter=%ls Output=%ls %dx%d at (%d,%d)\n",
                         ad.Description, desc.DeviceName, sw, sh, x, y);
        CHECK(D3D11CreateDevice(adapter.p, D3D_DRIVER_TYPE_UNKNOWN, nullptr,
              D3D11_CREATE_DEVICE_BGRA_SUPPORT, nullptr, 0, D3D11_SDK_VERSION,
              dev.out(), nullptr, ctx.out()));
        CHECK(output->DuplicateOutput(dev.p, dup.out()));
        Com<ID3DBlob> vb, pb;
        if (!compile("VS", "vs_4_0", vb) || !compile(area ? "PSArea" : "PS", "ps_4_0", pb)) return false;
        CHECK(dev->CreateVertexShader(vb->GetBufferPointer(), vb->GetBufferSize(), nullptr, vs.out()));
        CHECK(dev->CreatePixelShader(pb->GetBufferPointer(), pb->GetBufferSize(), nullptr, ps.out()));
        D3D11_TEXTURE2D_DESC td = {};
        td.Width = WUPSTREAM_W; td.Height = WUPSTREAM_H;
        td.MipLevels = 1; td.ArraySize = 1; td.Format = DXGI_FORMAT_B8G8R8A8_UNORM;
        td.SampleDesc.Count = 1; td.Usage = D3D11_USAGE_DEFAULT;
        td.BindFlags = D3D11_BIND_RENDER_TARGET;
        CHECK(dev->CreateTexture2D(&td, nullptr, target.out()));
        CHECK(dev->CreateRenderTargetView(target.p, nullptr, rtv.out()));
        td.Usage = D3D11_USAGE_STAGING; td.BindFlags = 0; td.CPUAccessFlags = D3D11_CPU_ACCESS_READ;
        CHECK(dev->CreateTexture2D(&td, nullptr, staging.out()));
        D3D11_SAMPLER_DESC sd = {};
        sd.Filter = D3D11_FILTER_MIN_MAG_MIP_POINT;
        sd.AddressU = sd.AddressV = sd.AddressW = D3D11_TEXTURE_ADDRESS_CLAMP;
        sd.ComparisonFunc = D3D11_COMPARISON_NEVER; sd.MaxLOD = FLT_MAX;
        CHECK(dev->CreateSamplerState(&sd, sampler.out()));
        ow = WUPSTREAM_W; oh = WUPSTREAM_H;
        if ((int64_t)sw * WUPSTREAM_H > (int64_t)sh * WUPSTREAM_W)
            oh = (int)((int64_t)sh * WUPSTREAM_W / sw);
        else ow = (int)((int64_t)sw * WUPSTREAM_H / sh);
        if (ow < 1) ow = 1;
        if (oh < 1) oh = 1;
        ox = (WUPSTREAM_W - ow) / 2; oy = (WUPSTREAM_H - oh) / 2;
        D3D11_VIEWPORT vp = {};
        vp.TopLeftX = (float)ox; vp.TopLeftY = (float)oy;
        vp.Width = (float)ow; vp.Height = (float)oh; vp.MaxDepth = 1;
        ctx->IASetPrimitiveTopology(D3D11_PRIMITIVE_TOPOLOGY_TRIANGLELIST);
        ctx->VSSetShader(vs.p, nullptr, 0); ctx->PSSetShader(ps.p, nullptr, 0);
        ctx->PSSetSamplers(0, 1, &sampler.p);
        ctx->OMSetRenderTargets(1, &rtv.p, nullptr); ctx->RSSetViewports(1, &vp);
        if (!canvas.init() || !QueryPerformanceFrequency(&freq)) return false;
        std::fprintf(stderr, "[LL-DXGI] %s scale %dx%d at (%d,%d) (%s)%s; capture thread ready\n",
                     area ? "Area" : "Point", ow, oh, ox, oy, area_why,
                     area ? ": averages every desktop pixel inside each pad pixel; WUPSTREAM_SCALE=point = old way"
                          : ": one desktop pixel per pad pixel");
        return true;
    }
    double ms(LARGE_INTEGER a, LARGE_INTEGER b) const {
        return (double)(b.QuadPart - a.QuadPart) * 1000.0 / freq.QuadPart;
    }
    void cursor(const DXGI_OUTDUPL_FRAME_INFO &info) {
        // As in the GDI baseline, draw the Windows cursor when it is separate.
        // DXGI may already contain the cursor; its metadata marks separate visibility.
        if (!pointer_known || !pointer_visible) return;
        CURSORINFO ci = {}; ci.cbSize = sizeof(ci);
        if (!GetCursorInfo(&ci) || !(ci.flags & CURSOR_SHOWING)) return;
        int sx = ci.ptScreenPos.x - desc.DesktopCoordinates.left;
        int sy = ci.ptScreenPos.y - desc.DesktopCoordinates.top;
        if (sx < 0 || sy < 0 || sx >= sw || sy >= sh) return;
        int cx = ox + (int)((int64_t)sx * ow / sw);
        int cy = oy + (int)((int64_t)sy * oh / sh);
        int cw = GetSystemMetrics(SM_CXCURSOR) * ow / sw;
        int ch = GetSystemMetrics(SM_CYCURSOR) * oh / sh;
        if (cw < 8) cw = 8;
        if (ch < 8) ch = 8;
        DrawIconEx(canvas.dc, cx, cy, ci.hCursor, cw, ch, 0, nullptr, DI_NORMAL);
        (void)info;
    }
    bool pointer_known = false, pointer_visible = false;
    int grab(const unsigned char **pixels, double *wait_ms, double *active_ms) {
        LARGE_INTEGER a, b, end;
        QueryPerformanceCounter(&a);
        DXGI_OUTDUPL_FRAME_INFO info = {};
        Com<IDXGIResource> resource;
        HRESULT hr = dup->AcquireNextFrame(8, &info, resource.out());
        QueryPerformanceCounter(&b);
        *wait_ms = ms(a, b); *active_ms = 0; *pixels = nullptr;
        if (hr == DXGI_ERROR_WAIT_TIMEOUT) return 0;
        if (hr == DXGI_ERROR_ACCESS_LOST) return -2;
        if (!ok(hr, "AcquireNextFrame")) return -1;
        if (info.LastMouseUpdateTime.QuadPart || !pointer_known) {
            pointer_known = true; pointer_visible = info.PointerPosition.Visible != FALSE;
        }
        bool success = copy_frame(resource.p);
        HRESULT released = dup->ReleaseFrame();
        if (released == DXGI_ERROR_ACCESS_LOST) return -2;
        if (!success || !ok(released, "ReleaseFrame")) return -1;
        cursor(info); GdiFlush();
        QueryPerformanceCounter(&end);
        *active_ms = ms(b, end); *pixels = canvas.pixels;
        return 1;
    }
    bool copy_frame(IDXGIResource *resource) {
        Com<ID3D11Texture2D> desktop;
        CHECK(resource->QueryInterface(IID_ID3D11Texture2D, (void**)desktop.out()));
        D3D11_TEXTURE2D_DESC td = {};
        desktop->GetDesc(&td);
        if (td.Format != DXGI_FORMAT_B8G8R8A8_UNORM || td.Width != (UINT)sw || td.Height != (UINT)sh) {
            std::fprintf(stderr, "[LL-DXGI-ERROR] Desktop texture changed or unsupported\n"); return false;
        }
        if (!source) {
            td.Usage = D3D11_USAGE_DEFAULT; td.BindFlags = D3D11_BIND_SHADER_RESOURCE;
            td.CPUAccessFlags = 0; td.MiscFlags = 0;
            CHECK(dev->CreateTexture2D(&td, nullptr, source.out()));
            CHECK(dev->CreateShaderResourceView(source.p, nullptr, srv.out()));
        }
        ctx->CopyResource(source.p, desktop.p);
        const float black[4] = {0, 0, 0, 1};
        ctx->ClearRenderTargetView(rtv.p, black);
        ctx->PSSetShaderResources(0, 1, &srv.p);
        ctx->Draw(3, 0);
        ID3D11ShaderResourceView *none = nullptr;
        ctx->PSSetShaderResources(0, 1, &none);
        ctx->CopyResource(staging.p, target.p);
        D3D11_MAPPED_SUBRESOURCE mapped = {};
        CHECK(ctx->Map(staging.p, 0, D3D11_MAP_READ, 0, &mapped));
        for (int y = 0; y < WUPSTREAM_H; ++y)
            std::memcpy(canvas.pixels + y * WUPSTREAM_W * 4,
                        (const unsigned char*)mapped.pData + y * mapped.RowPitch,
                        WUPSTREAM_W * 4);
        ctx->Unmap(staging.p, 0);
        return true;
    }
};
extern "C" void *wup_ll_dxgi_open(int x, int y, int width, int height) {
    Session *s = new(std::nothrow) Session;
    if (!s || !s->init(x, y, width, height)) { delete s; return nullptr; }
    return s;
}
extern "C" int wup_ll_dxgi_grab(void *p, const unsigned char **pixels, double *wait_ms, double *active_ms) {
    return static_cast<Session*>(p)->grab(pixels, wait_ms, active_ms);
}
extern "C" void wup_ll_dxgi_close(void *p) { delete static_cast<Session*>(p); }
