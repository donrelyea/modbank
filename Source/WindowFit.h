#pragma once

#include <algorithm>
#include <numeric>

namespace mb
{

// Screen rectangles in one logical desktop space: origin top-left, y grows
// downward, the same space JUCE uses for Component::getScreenBounds and
// Displays::Display::userBounds. `work` is the visible area of a display
// (menu bar, dock, and taskbar already removed). `full` is the whole panel.
struct ScreenRect
{
    int x = 0;
    int y = 0;
    int w = 0;
    int h = 0;

    int right() const { return x + w; }
    int bottom() const { return y + h; }
    bool empty() const { return w <= 0 || h <= 0; }
};

struct DisplayArea
{
    ScreenRect full;
    ScreenRect work;
    bool primary = false;
};

struct WindowFitRequest
{
    ScreenRect window;
    ScreenRect content;
    int titleBar = 0;
    int minContentW = 1;
    int minContentH = 1;
    int maxContentW = 1000000;
    int maxContentH = 1000000;
    int aspectW = 2;
    int aspectH = 1;
    int margin = 8;
    // A title strip narrower or thinner than this is not a comfortable grab.
    int minGrabW = 120;
    int minGrabH = 8;
};

struct WindowFitResult
{
    bool changed = false;
    ScreenRect window;
    ScreenRect content;
};

// True when the gap between the editor and the outer window frame looks like
// a plugin or standalone window (title bar and a little host chrome), rather
// than a whole DAW window that happens to contain the editor.
inline bool chromeBelongsToPluginWindow (int left, int top, int right, int bottom,
                                          int contentW, int contentH) noexcept
{
    if (contentW <= 0 || contentH <= 0)
        return false;
    if (left < -8 || top < -8 || right < -8 || bottom < -8)
        return false;
    if (left + right > 400 || top + bottom > 480)
        return false;

    const int windowW = contentW + std::max (0, left) + std::max (0, right);
    const int windowH = contentH + std::max (0, top) + std::max (0, bottom);
    if (windowW <= 0 || windowH <= 0)
        return false;

    const long long windowArea = (long long) windowW * (long long) windowH;
    const long long contentArea = (long long) contentW * (long long) contentH;
    return contentArea * 2 >= windowArea;
}

inline ScreenRect intersection (ScreenRect a, ScreenRect b) noexcept
{
    const int x0 = std::max (a.x, b.x);
    const int y0 = std::max (a.y, b.y);
    const int x1 = std::min (a.right(), b.right());
    const int y1 = std::min (a.bottom(), b.bottom());
    ScreenRect r;
    r.x = x0;
    r.y = y0;
    r.w = std::max (0, x1 - x0);
    r.h = std::max (0, y1 - y0);
    return r;
}

inline bool titleBarReachable (ScreenRect window, ScreenRect work, int titleBar,
                               int minGrabW, int minGrabH) noexcept
{
    if (window.empty() || work.empty())
        return false;

    int stripH = titleBar > 4 ? titleBar : std::min (22, window.h);
    stripH = std::min (stripH, window.h);
    if (stripH <= 0)
        return false;

    const ScreenRect strip { window.x, window.y, window.w, stripH };
    const ScreenRect hit = intersection (strip, work);
    const int needW = std::min (strip.w, std::max (1, minGrabW));
    const int needH = std::min (strip.h, std::max (minGrabH, strip.h * 2 / 3));
    return hit.w >= needW && hit.h >= needH;
}

namespace detail
{

inline int ceilDiv (int a, int b) noexcept
{
    if (a <= 0 || b <= 0)
        return 0;
    return (a + b - 1) / b;
}

inline long long area (ScreenRect r) noexcept
{
    if (r.empty())
        return 0;
    return (long long) r.w * (long long) r.h;
}

inline long long dist2 (int px, int py, ScreenRect r) noexcept
{
    long long dx = 0;
    if (px < r.x)
        dx = (long long) r.x - px;
    else if (px > r.right())
        dx = (long long) px - r.right();

    long long dy = 0;
    if (py < r.y)
        dy = (long long) r.y - py;
    else if (py > r.bottom())
        dy = (long long) py - r.bottom();

    return dx * dx + dy * dy;
}

inline ScreenRect insetRect (ScreenRect r, int margin) noexcept
{
    if (margin <= 0 || r.w <= margin * 2 + 80 || r.h <= margin * 2 + 80)
        return r;
    return { r.x + margin, r.y + margin, r.w - margin * 2, r.h - margin * 2 };
}

inline int targetDisplay (ScreenRect window, const DisplayArea* displays, int count) noexcept
{
    int best = 0;
    long long bestArea = -1;
    for (int i = 0; i < count; ++i)
    {
        const long long overlap = area (intersection (window, displays[i].full));
        if (overlap > bestArea || (overlap == bestArea && overlap > 0 && displays[i].primary && ! displays[best].primary))
        {
            bestArea = overlap;
            best = i;
        }
    }

    if (bestArea > 0)
        return best;

    long long bestDist = 0;
    best = 0;
    for (int i = 0; i < count; ++i)
    {
        const int cx = window.x + window.w / 2;
        const int cy = window.y + window.h / 2;
        const long long d = dist2 (cx, cy, displays[i].full.empty() ? displays[i].work : displays[i].full);
        if (i == 0 || d < bestDist || (d == bestDist && displays[i].primary && ! displays[best].primary))
        {
            bestDist = d;
            best = i;
        }
    }
    return best;
}

struct ContentSize
{
    int w = 0;
    int h = 0;
};

inline ContentSize chooseContentSize (int curW, int curH, int boxW, int boxH,
                                       int minW, int minH, int maxW, int maxH,
                                       int aspectW, int aspectH) noexcept
{
    if (curW <= boxW && curH <= boxH && curW <= maxW && curH <= maxH && curW >= minW && curH >= minH)
        return { curW, curH };

    const int g = std::max (1, std::gcd (std::max (1, aspectW), std::max (1, aspectH)));
    const int uw = std::max (1, aspectW / g);
    const int uh = std::max (1, aspectH / g);

    const int kLo = std::max (1, std::max (ceilDiv (minW, uw), ceilDiv (minH, uh)));
    int kHi = std::min (std::min (boxW / uw, boxH / uh), std::min (maxW / uw, maxH / uh));
    if (kHi < 1)
        kHi = kLo;

    const int kCur = std::max (1, std::min (curW / uw, curH / uh));
    const int k = (kHi < kLo) ? kLo : std::clamp (kCur, kLo, kHi);
    return { k * uw, k * uh };
}

inline ScreenRect placeWindow (ScreenRect window, ScreenRect work, bool center) noexcept
{
    if (work.empty())
        return window;

    if (center)
    {
        if (window.w >= work.w)
            window.x = work.x;
        else
            window.x = work.x + (work.w - window.w) / 2;

        if (window.h >= work.h)
            window.y = work.y;
        else
            window.y = work.y + (work.h - window.h) / 2;
        return window;
    }

    if (window.w <= work.w)
    {
        if (window.x < work.x)
            window.x = work.x;
        else if (window.right() > work.right())
            window.x = work.right() - window.w;
    }
    else
        window.x = work.x;

    if (window.h <= work.h)
    {
        if (window.y < work.y)
            window.y = work.y;
        else if (window.bottom() > work.bottom())
            window.y = work.bottom() - window.h;
    }
    else
        window.y = work.y;

    return window;
}

inline int iabs (int v) noexcept
{
    return v < 0 ? -v : v;
}

} // namespace detail

// Decide whether a top-level window should be moved and/or shrunk so its
// title bar is reachable and its content fits the work area of a connected
// display. A window that already sits comfortably on a secondary display is
// left where it is. The content is only ever shrunk, and only down to the
// caller's resize limits, keeping the requested aspect ratio.
inline WindowFitResult fitWindowToDisplays (const WindowFitRequest& request,
                                             const DisplayArea* displays,
                                             int numDisplays) noexcept
{
    WindowFitResult same;
    same.window = request.window;
    same.content = request.content;

    if (displays == nullptr || numDisplays <= 0 || request.window.empty() || request.content.empty())
        return same;

    const int chromeL = request.content.x - request.window.x;
    const int chromeT = request.content.y - request.window.y;
    const int chromeR = request.window.right() - request.content.right();
    const int chromeB = request.window.bottom() - request.content.bottom();
    if (chromeL < 0 || chromeT < 0 || chromeR < 0 || chromeB < 0)
        return same;

    bool reachable = false;
    bool overlapsAny = false;
    for (int i = 0; i < numDisplays; ++i)
    {
        if (titleBarReachable (request.window, displays[i].work, request.titleBar,
                               request.minGrabW, request.minGrabH))
            reachable = true;
        if (detail::area (intersection (request.window, displays[i].full)) > 0)
            overlapsAny = true;
    }

    const int index = detail::targetDisplay (request.window, displays, numDisplays);
    const ScreenRect work = detail::insetRect (displays[index].work, request.margin);
    if (work.empty())
        return same;

    const int boxW = std::max (1, work.w - chromeL - chromeR);
    const int boxH = std::max (1, work.h - chromeT - chromeB);
    const detail::ContentSize fitted = detail::chooseContentSize (request.content.w, request.content.h,
                                                                   boxW, boxH,
                                                                   std::max (1, request.minContentW),
                                                                   std::max (1, request.minContentH),
                                                                   std::max (1, request.maxContentW),
                                                                   std::max (1, request.maxContentH),
                                                                   request.aspectW, request.aspectH);
    const bool resized = fitted.w != request.content.w || fitted.h != request.content.h;
    if (reachable && ! resized)
        return same;

    ScreenRect sized = request.window;
    sized.w = fitted.w + chromeL + chromeR;
    sized.h = fitted.h + chromeT + chromeB;
    const bool center = ! reachable && ! overlapsAny;
    const ScreenRect placed = detail::placeWindow (sized, work, center);

    WindowFitResult result;
    result.window = placed;
    result.content = { placed.x + chromeL, placed.y + chromeT, fitted.w, fitted.h };
    result.changed = detail::iabs (result.window.x - request.window.x) > 1
                  || detail::iabs (result.window.y - request.window.y) > 1
                  || detail::iabs (result.window.w - request.window.w) > 1
                  || detail::iabs (result.window.h - request.window.h) > 1
                  || detail::iabs (result.content.w - request.content.w) > 1
                  || detail::iabs (result.content.h - request.content.h) > 1;
    if (! result.changed)
    {
        result.window = request.window;
        result.content = request.content;
    }
    return result;
}

} // namespace mb
