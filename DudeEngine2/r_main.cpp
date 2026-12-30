/**********************************************************************************\

    ******    **    **  ******    ********
    **    **  **    **  **    **  **
    **    **  **    **  **    **  **
    **    **  **    **  **    **  ********
    **    **  **    **  **    **  **
    **    **  **    **  **    **  **
    ******     ******   ******    ********

    Filename: r_main.cpp
    Created:  by DimaSkup
\**********************************************************************************/
#include "r_main.h"
#include "log.h"
#include "consts.h"
#include "math_helpers.h"
#include <assert.h>


//---------------------------------------------------------
// global instance
//---------------------------------------------------------
CRender g_Render;

//---------------------------------------------------------
// constructor / destructor
//---------------------------------------------------------
CRender::CRender() :
    pWindow_(nullptr),
    pRenderer_(nullptr),
    pCurrRenderTarget_(nullptr),
    pViewportRenderTarget_(nullptr),
    scale_(1),
    bFullscreen_(false)
{
}

//---------------------------------------------------------

CRender::~CRender()
{
    Shutdown();
    pWindow_ = nullptr;
    pRenderer_ = nullptr;
}



//---------------------------------------------------------
// Desc:  initialize the renderer
//---------------------------------------------------------
bool CRender::Init()
{
    if (SDL_Init(SDL_INIT_VIDEO) != 0)
    {
        LogErr(LOG, "can't init SDL");
        return false;
    }

    SDL_DisplayMode dm;

    if (SDL_GetCurrentDisplayMode(0, &dm) != 0)
    {
        LogErr(LOG, "SDL_GetCurrentDisplayMode error: %s", SDL_GetError());
        SDL_Quit();
        return false;
    }

    // for using RenderDoc on Windows (because fucking SDL2 enforces OpenGL 2.1 and RenderDoc fucks up)
    SDL_SetHint(SDL_HINT_RENDER_DRIVER, "direct3d11");

    pWindow_ = SDL_CreateWindow(
        "DudeEngine2",
        SDL_WINDOWPOS_CENTERED,
        SDL_WINDOWPOS_CENTERED,
        dm.w,
        dm.h,
        SDL_WINDOW_SHOWN);
    if (!pWindow_)
    {
        LogErr(LOG, "can't create a window");
        Shutdown();
        return false;
    }

    pRenderer_ = SDL_CreateRenderer(pWindow_, -1, SDL_RENDERER_ACCELERATED);
    if (!pRenderer_)
    {
        LogErr(LOG, "can't create a renderer");
        Shutdown();
        return false;
    }

    // create a render target to render scene into (used as a viewport in the editor)
    const Vec2i wndSize = GetWndSize();
    if (!g_Render.CreateViewportRenderTarget(wndSize.w, wndSize.h))
    {
        LogErr(LOG, "can't create a render target for game/editor viewport");
        Shutdown();
        return false;
    }

    // by default we're in the fullscreen
    SetFullscreen(true);

    return true;
}

//---------------------------------------------------------
// create a render target which is used to render scene into
//---------------------------------------------------------
bool CRender::CreateViewportRenderTarget(const uint w, const uint h)
{
    assert(pViewportRenderTarget_ == nullptr);

    pViewportRenderTarget_ = CreateRenderTarget(w, h);
    if (!pViewportRenderTarget_)
    {
        LogErr(LOG, "can't create a render target for the editor's VIEWPORT");
        Shutdown();
        return false;
    }

    return true;
}

//---------------------------------------------------------
// create a new texture which will serve as a RENDER TARGET
//---------------------------------------------------------
Texture* CRender::CreateRenderTarget(const uint w, const uint h)
{
    assert(w > 0 && h > 0);

    Texture* pTex = CreateTextureRenderTarget(w, h);
    if (!pTex)
        LogErr(LOG, "can't create a render target");
        
    return pTex;
}

//---------------------------------------------------------
// shutdown the renderer
//---------------------------------------------------------
void CRender::Shutdown()
{
    UnbindRenderTargets();

    // shutdown SDL stuff
    if (pViewportRenderTarget_)
        DestroyTexture(pViewportRenderTarget_);

    SDL_DestroyRenderer(pRenderer_);
    SDL_DestroyWindow(pWindow_);
    SDL_Quit();
}

//---------------------------------------------------------
// get dimensions of the current screen/monitor
//---------------------------------------------------------
Vec2i CRender::GetFullscreenSize() const
{
    SDL_DisplayMode dm;
    if (SDL_GetDesktopDisplayMode(0, &dm) != 0)
    {
        LogErr(LOG, "can't get fullscreen size because: %s", SDL_GetError());
        return Vec2i{ 0,0 };
    }

    return Vec2i{ dm.w, dm.h };
}

//---------------------------------------------------------
// get dimensions of the current window
//---------------------------------------------------------
Vec2i CRender::GetWndSize() const
{
    assert(pWindow_ != nullptr);

    Vec2i size;
    SDL_GetWindowSize(pWindow_, &size.w, &size.h);
    return size;
}

//---------------------------------------------------------
// get a rectangle of the main window (x0,y0 -- top-left; x1,y1 -- bottom right)
//---------------------------------------------------------
Recti CRender::GetWndRecti() const
{
    assert(pWindow_ != nullptr);

    Vec2i size;
    SDL_GetWindowSize(pWindow_, &size.w, &size.h);
    return Recti{ 0, size.w, 0, size.h };
}

//---------------------------------------------------------
// attach a render target to render scene into
//---------------------------------------------------------
void CRender::BindRenderTarget(const Texture* pRenderTarget)
{
    // reset to default render target
    if (pRenderTarget == NULL)
    {
        UnbindRenderTargets();
        return;
    }

    assert(pRenderTarget->pTex);
    pCurrRenderTarget_ = pRenderTarget;
    SDL_SetRenderTarget(pRenderer_, pRenderTarget->pTex);
}

//---------------------------------------------------------
// detach render targets, reset to default
//---------------------------------------------------------
void CRender::UnbindRenderTargets()
{
    // reset to default render target
    pCurrRenderTarget_ = nullptr;
    SDL_SetRenderTarget(pRenderer_, NULL);
}

//---------------------------------------------------------
// switch btw windowed and fullscreen modes
//---------------------------------------------------------
void CRender::SetFullscreen(bool bFullscreen)
{
    assert(pWindow_);

    // switch to fullscreen (used in the game mode)
    if (bFullscreen)
    {
        SDL_DisplayMode dm;
        SDL_SetWindowBordered(pWindow_, SDL_FALSE);

        if (SDL_GetCurrentDisplayMode(0, &dm) != 0)
        {
            LogErr(LOG, "SDL_GetCurrentDisplayMode error: %s", SDL_GetError());
            Shutdown();
            SDL_Quit();
            return;
        }

        SDL_SetWindowPosition(pWindow_, 0, 0);
        SDL_SetWindowSize(pWindow_, dm.w, dm.h);
    }

    // switch to windowed (used in the editor mode)
    else
    {
        SDL_SetWindowBordered(pWindow_, SDL_TRUE);

        SDL_Rect rect;
        if (SDL_GetDisplayUsableBounds(0, &rect) != 0)
        {
            LogErr(LOG, "can't SDL_GetDisplayUsableBounds");
            return;
        }

        int top, left, bottom, right;
        if (SDL_GetWindowBordersSize(pWindow_, &top, &left, &bottom, &right) != 0)
        {
            LogErr(LOG, "can't SDL_GetWindowBordersSize");
            return;
        }
       
        SDL_SetWindowPosition(pWindow_, 0, top);
        SDL_SetWindowSize(pWindow_, rect.w, rect.h-50);
    }
}

//---------------------------------------------------------
// handle beginning of a new frame
//---------------------------------------------------------
void CRender::BeginFrame()
{
    SDL_RenderClear(pRenderer_);
}

//---------------------------------------------------------
// present stuff onto the screen
//---------------------------------------------------------
void CRender::RenderPresent()
{
    SDL_RenderPresent(pRenderer_);
}

//---------------------------------------------------------
// set the blend mode used for drawing operations (Fill and Line).
//---------------------------------------------------------
void CRender::SetRenderDrawBlendMode(const eBlendMode mode)
{
    SDL_BlendMode modeToSet = SDL_BLENDMODE_INVALID;

    switch (mode)
    {
        case BLENDMODE_NONE:   modeToSet = SDL_BLENDMODE_NONE;  break;
        case BLENDMODE_BLEND:  modeToSet = SDL_BLENDMODE_BLEND; break;
        case BLENDMODE_ADD:    modeToSet = SDL_BLENDMODE_ADD;   break;
        case BLENDMODE_MOD:    modeToSet = SDL_BLENDMODE_MOD;   break;
        case BLENDMODE_MUL:    modeToSet = SDL_BLENDMODE_MUL;   break;
        default:
            LogErr(LOG, "unknown blend mode: %d", mode);
    }

    if (modeToSet != SDL_BLENDMODE_INVALID)
        SDL_SetRenderDrawBlendMode(pRenderer_, modeToSet);
}

//---------------------------------------------------------
// setup a color for drawing SDL primitives
//---------------------------------------------------------
void CRender::SetDrawColor(const Color c)
{
    SDL_SetRenderDrawColor(pRenderer_, c.r, c.g, c.b, c.a);
}

void CRender::SetDrawColor(const uint8 r, const uint8 g, const uint8 b, const uint8 a)
{
    SDL_SetRenderDrawColor(pRenderer_, r, g, b, a);
}

//---------------------------------------------------------
// setup a visual scale of the rendering
//---------------------------------------------------------
void CRender::SetDrawScale(const uint8 s)
{
    assert(s > 0);
    scale_ = s;
}

//---------------------------------------------------------
// render filled rectangle onto the screen;
// setup its color using SetDrawColor()
//---------------------------------------------------------
void CRender::DrawFillRect(const Recti& r)
{
    const SDL_Rect rect = { r.x0, r.y0, r.x1-r.x0, r.y1-r.y0 };
    SDL_RenderFillRect(pRenderer_, &rect);
}

//---------------------------------------------------------

void CRender::DrawFillRect(int x0, int y0, int x1, int y1)
{
    const SDL_Rect rect = { x0, y0, x1-x0, y1-y0 };
    SDL_RenderFillRect(pRenderer_, &rect);
}

//---------------------------------------------------------
// draw a single pixel at (x,y);
// setup its color using SetDrawColor()
//---------------------------------------------------------
void CRender::DrawPixel(int x, int y)
{
    SDL_RenderDrawPoint(pRenderer_, x, y);
}

//---------------------------------------------------------
// draw multiple points on the current rendering target
//---------------------------------------------------------
void CRender::DrawPixels(Vec2i* pixels, int count)
{
    SDL_RenderDrawPoints(pRenderer_, (SDL_Point*)pixels, count);
}

//---------------------------------------------------------
// draw a circle with center at (cx,cy) and radius r;
// setup its color using SetDrawColor()
//---------------------------------------------------------
void CRender::DrawCircle(int cx, int cy, int r)
{
    int d = 3 - (2 * r);
    int x = 0;
    int y = r;

    Vec2i points[8];

    // draw all 8 pixels present at symmetric position
    DrawPixel(cx + x, cy + y);
    DrawPixel(cx + y, cy + x);
    DrawPixel(cx + y, cy - x);
    DrawPixel(cx + x, cy - y);

    DrawPixel(cx - x, cy - y);
    DrawPixel(cx - y, cy - x);
    DrawPixel(cx - y, cy + x);
    DrawPixel(cx - x, cy + y);

    while (y >= x)
    {
        if (d > 0)
        {
            y--;
            d = d + 4*(x - y) + 10;
        }
        else
            d = d + (4 * x) + 6;

        x++;

        // draw all 8 pixels present at symmetric position
        points[0] = {cx + x, cy + y};
        points[1] = {cx + y, cy + x};
        points[2] = {cx + y, cy - x};
        points[3] = {cx + x, cy - y};
        points[4] = {cx - x, cy - y};
        points[5] = {cx - y, cy - x};
        points[6] = {cx - y, cy + x};
        points[7] = {cx - x, cy + y};

        DrawPixels(points, 8);
    }
}

//---------------------------------------------------------
// draw solid filled circle centered at <cx, cy> with radius r
//---------------------------------------------------------
void CRender::DrawCircleFill(int cx, int cy, int r)
{
    for (int h = 0; h < r; ++h)
    {
        const int dy = r - h;
        int w = 0;

        // find start X
        for (w = 0; w < r; ++w)
        {
            // if happened to be inside the circle....
            if ((SQR(r - w) + SQR(dy)) <= SQR(r))
                break;
        }

        const int x0 = cx - (r - w);
        const int x1 = cx + (r - w);
        const int t  = cy - (r - h);
        const int b  = cy + (r - h);

        // since circle is symmetric we can put 2 horizontal lines at once
        SDL_RenderDrawLine(pRenderer_, x0, t, x1, t);
        SDL_RenderDrawLine(pRenderer_, x0, b, x1, b);
    }
   
    // draw a single horizontal line in the middle
    SDL_RenderDrawLine(pRenderer_, cx-r, cy, cx+r, cy);
}

//---------------------------------------------------------
// draw a 2d ellipse centered at <cx, cy> 
// with semi-major axis a along the X-axis
// and  semi-minor axis b along the Y-axis
// defined by the standard equation:
//                x^2   y^2
//                --- + --- = 1
//                a^2   b^2
// 
// in parametric form, for t in [0, 2*PI]:
//         x(t) = a*cos(t),   y(t) = b*sin(t)
//---------------------------------------------------------
void CRender::DrawElipse(int cx, int cy, int a, int b)
{
    Vec2i points[4];

    for (float t = 0; t < PIDIV2; t += 0.01f)
    {
        const float x = a * cosf(t);
        const float y = b * sinf(t);

        // draw all 4 pixels present at symmetric position
        points[0] = {(int)(cx - x), (int)(cy - y)};
        points[1] = {(int)(cx + x), (int)(cy - y)};
        points[2] = {(int)(cx - x), (int)(cy + y)};
        points[3] = {(int)(cx + x), (int)(cy + y)};

        DrawPixels(points, 4);
    }
}

//---------------------------------------------------------
// draw a line from (x1,y1) to (x2,y2);
// setup its color using SetDrawColor()
//---------------------------------------------------------
void CRender::DrawLine(int x1, int y1, int x2, int y2)
{
    SDL_RenderDrawLine(pRenderer_, x1, y1, x2, y2);
}

//---------------------------------------------------------
// draw a rectangle with min point (x0,y0) and max point (x1,y1);
// to setup its color you should manually call CRender::SetDrawColor();
//---------------------------------------------------------
void CRender::DrawRect(int x0, int y0, int x1, int y1)
{
    const SDL_Rect rect = { x0, y0, x1-x0, y1-y0 };
    SDL_RenderDrawRect(pRenderer_, &rect);
}

//---------------------------------------------------------
// Desc:  draw textured rectangle onto the screen
// Args:  src - params of the original texture (pos + size)
//        dst - params where to render this texture (pos + size)
//        center  - rotation center (can be NULL)
//        angle   - rotation angle
//---------------------------------------------------------
void CRender::DrawRectTex(Texture* pTex,
                          const Recti& srcRect,
                          const Recti& dstRect,
                          const Color color,
                          const uint32 flip,
                          const Vec2i* center,
                          const float angle)
{
    assert(pTex);
    assert(flip >= 0 && flip < NUM_RENDER_FLIP_MODES);

    // setup color mode (tint/alpha)
    SetTextureColorMod(pTex, color.r, color.g, color.b);
    SetTextureAlphaMod(pTex, color.a);

    const SDL_Rect src = { srcRect.x0, srcRect.y0, srcRect.x1 - srcRect.x0, srcRect.y1 - srcRect.y0 };
    SDL_Rect       dst = { dstRect.x0, dstRect.y0, dstRect.x1 - dstRect.x0, dstRect.y1 - dstRect.y0 };

    switch (scale_)
    {
        // render the scene 2 times smaller
        case 2:
            dst.x >>= 1;
            dst.y >>= 1;
            dst.w >>= 1;
            dst.h >>= 1;
            break;
        // render the scene 4 times smaller
        case 4:
            dst.x >>= 2;
            dst.y >>= 2;
            dst.w >>= 2;
            dst.h >>= 2;
            break;

        // render the scene 8 times smaller
        case 8:
            dst.x >>= 3;
            dst.y >>= 3;
            dst.w >>= 3;
            dst.h >>= 3;
            break;
    }

    SDL_Point rotCenter;
    
    if (center)
        rotCenter = { center->x, center->y };
    else
        rotCenter = { dst.w >> 1, dst.h >> 1 };


    SDL_RenderCopyEx(pRenderer_,
                     pTex->pTex, 
                     &src, &dst, 
                     angle, 
                     &rotCenter, 
                     SDL_RendererFlip(flip));
}

//---------------------------------------------------------
// show/hide the system mouse cursor
//---------------------------------------------------------
void CRender::ShowSysCursor(const bool showHide)
{
    SDL_ShowCursor(showHide);
}

//---------------------------------------------------------
// sample a single texel from input texture by coords <tx, ty>
// and return its color
//---------------------------------------------------------
Color CRender::SampleTexel(const Texture* pTex, const uint tx, const uint ty)
{
    assert(pTex);
    assert(pTex->pTex && "SDL_Texture isn't initialized!");
    
    int w = 0;
    int h = 0;

    if (SDL_QueryTexture(pTex->pTex, NULL, NULL, &w, &h) != 0)
    {
        LogErr(LOG, "can't get texture size: %s", SDL_GetError());
        return Color{};
    }

    if ((int)tx > w || (int)ty > h)
    {
        LogErr(LOG, "texel coords (%d, %d) is out of texture (size: %d, %d)", tx, ty, w, h);
        return Color{};
    }


    // create a temporary 1x1 render target
    SDL_Texture* pTarget = SDL_CreateTexture(pRenderer_,
                                             SDL_PIXELFORMAT_RGBA32,
                                             SDL_TEXTUREACCESS_TARGET,
                                             1, 1);
    if (!pTarget)
    {
        LogErr(LOG, "can't create a temp 1x1 render target: %s", SDL_GetError());
        return Color{};
    }

    // save current render target
    SDL_Texture* pOldTarget = SDL_GetRenderTarget(pRenderer_);

    // set temp target
    SDL_SetRenderTarget(pRenderer_, pTarget);

    // copy the desired texel into the 1x1 target
    SDL_Rect src = { (int)tx, (int)ty, 1, 1 };
    SDL_Rect dst = { 0, 0, 1, 1 };

    SDL_RenderCopy(pRenderer_, pTex->pTex, &src, &dst);

    // read pixel from the render target
    uint8 pixel[4];

    if (SDL_RenderReadPixels(pRenderer_, nullptr, SDL_PIXELFORMAT_RGBA32, pixel, sizeof(pixel)) != 0)
    {
        LogErr(LOG, "can't read a pixel from the render target: %s", SDL_GetError());
        return Color{};
    }

    // restore the previous target
    SDL_SetRenderTarget(pRenderer_, pOldTarget);
    SDL_DestroyTexture(pTarget);

    Color c;
    c.r = pixel[0];
    c.g = pixel[1];
    c.b = pixel[2];
    c.a = pixel[3];

    return c;
}


//---------------------------------------------------------
// render all the input items onto the screen
//---------------------------------------------------------
void CRender::DrawRenderItems(const cvector<RenderItem>& items)
{
    for (const RenderItem& it : items)
    {
        g_Render.DrawRectTex(it.pTex,
                             it.srcRect,
                             it.dstRect,
                             it.color,
                             it.flipMode,
                             NO_ROTATION_CENTER,
                             NO_ROTATION);
    }
}
