#include "WindowPlacement.h"

#ifndef NOMINMAX
 #define NOMINMAX
#endif
#ifndef WIN32_LEAN_AND_MEAN
 #define WIN32_LEAN_AND_MEAN
#endif
#include <windows.h>

#include <algorithm>
#include <cmath>

namespace mb
{
namespace
{

struct ScopedWindowDpi
{
    using SetFn = void* (WINAPI*) (void*);
    using GetWinFn = void* (WINAPI*) (HWND);

    SetFn set = nullptr;
    void* previous = nullptr;

    explicit ScopedWindowDpi (HWND hwnd)
    {
        if (hwnd == nullptr)
            return;

        HMODULE user = GetModuleHandleW (L"user32.dll");
        if (user == nullptr)
            return;

        SetFn setFn = nullptr;
        GetWinFn getWin = nullptr;
#if defined(_MSC_VER)
 #pragma warning(push)
 #pragma warning(disable: 4191)
#endif
        setFn = reinterpret_cast<SetFn> (reinterpret_cast<void*> (GetProcAddress (user, "SetThreadDpiAwarenessContext")));
        getWin = reinterpret_cast<GetWinFn> (reinterpret_cast<void*> (GetProcAddress (user, "GetWindowDpiAwarenessContext")));
#if defined(_MSC_VER)
 #pragma warning(pop)
#endif
        if (setFn == nullptr || getWin == nullptr)
            return;

        set = setFn;
        previous = set (getWin (hwnd));
    }

    ~ScopedWindowDpi()
    {
        if (set != nullptr)
            set (previous);
    }
};

HWND pluginHwnd (juce::Component& editor)
{
    auto* peer = editor.getPeer();
    if (peer == nullptr || peer->getNativeHandle() == nullptr)
        return nullptr;
    return static_cast<HWND> (peer->getNativeHandle());
}

// GA_ROOT walks parents, not owners. A floating plugin window is an owned
// top-level HWND; GA_ROOTOWNER would climb into the DAW's main frame.
HWND rootWindow (HWND hwnd)
{
    if (hwnd == nullptr)
        return nullptr;
    HWND root = GetAncestor (hwnd, GA_ROOT);
    if (root == nullptr)
        root = hwnd;
    if (root == GetDesktopWindow())
        return nullptr;
    return root;
}

bool skipWindow (HWND root)
{
    if (root == nullptr || ! IsWindow (root) || IsIconic (root))
        return true;

    WINDOWPLACEMENT placement {};
    placement.length = sizeof (placement);
    if (GetWindowPlacement (root, &placement)
        && (placement.showCmd == SW_SHOWMAXIMIZED || placement.showCmd == SW_SHOWMINIMIZED))
        return true;
    return false;
}

} // namespace

NativeWindow queryNativeWindow (juce::Component& editor)
{
    NativeWindow result;
    HWND hwnd = pluginHwnd (editor);
    HWND root = rootWindow (hwnd);
    if (hwnd == nullptr || root == nullptr)
        return result;

    ScopedWindowDpi dpi (root);
    if (skipWindow (root))
        return result;

    auto* peer = editor.getPeer();
    const auto viewLogical = peer->getComponent().getScreenBounds();
    const auto editorLogical = editor.getScreenBounds();
    if (viewLogical.isEmpty() || editorLogical.isEmpty())
        return result;

    RECT frame {};
    RECT view {};
    if (! GetWindowRect (root, &frame) || ! GetWindowRect (hwnd, &view))
        return result;

    const int viewW = view.right - view.left;
    const int viewH = view.bottom - view.top;
    if (viewW < 1 || viewH < 1)
        return result;

    // GetWindowRect is physical pixels. The editor and the display work areas
    // are logical pixels, so the scale is taken from the view itself.
    const double sx = (double) viewLogical.getWidth() / (double) viewW;
    const double sy = (double) viewLogical.getHeight() / (double) viewH;
    if (! nativeScalePlausible (sx) || ! nativeScalePlausible (sy))
        return result;

    const int rawLeft = (int) std::lround ((double) (view.left - frame.left) * sx);
    const int rawRight = (int) std::lround ((double) (frame.right - view.right) * sx);
    const int rawTop = (int) std::lround ((double) (view.top - frame.top) * sy);
    const int rawBottom = (int) std::lround ((double) (frame.bottom - view.bottom) * sy);

    result.valid = true;
    result.sx = sx;
    result.sy = sy;
    result.content = editorLogical;

    // A large negative edge means the view and the window are not in the
    // same place we think they are. Resize the editor if needed, but do not
    // drag a window we could not measure.
    if (rawLeft < -8 || rawTop < -8 || rawRight < -8 || rawBottom < -8)
    {
        result.canMove = false;
        result.window = editorLogical;
        return result;
    }

    const int left = std::max (0, rawLeft);
    const int right = std::max (0, rawRight);
    const int top = std::max (0, rawTop);
    const int bottom = std::max (0, rawBottom);

    result.canMove = true;
    result.titleBar = top;
    result.window = { viewLogical.getX() - left,
                      viewLogical.getY() - top,
                      viewLogical.getWidth() + left + right,
                      viewLogical.getHeight() + top + bottom };
    return result;
}

void applyNativeWindow (juce::Component& editor, int deltaX, int deltaY,
                        int contentW, int contentH, int windowW, int windowH,
                        double sx, double sy)
{
    juce::ignoreUnused (contentW, contentH);
    if (! nativeScalePlausible (sx) || ! nativeScalePlausible (sy))
        return;

    HWND root = rootWindow (pluginHwnd (editor));
    if (root == nullptr)
        return;

    ScopedWindowDpi dpi (root);
    if (skipWindow (root))
        return;

    RECT frame {};
    if (! GetWindowRect (root, &frame))
        return;

    const int nativeDx = (int) std::lround ((double) deltaX / sx);
    const int nativeDy = (int) std::lround ((double) deltaY / sy);
    const int nativeW = std::max (1, (int) std::lround ((double) windowW / sx));
    const int nativeH = std::max (1, (int) std::lround ((double) windowH / sy));
    const int curW = frame.right - frame.left;
    const int curH = frame.bottom - frame.top;
    if (std::abs (nativeDx) <= 1 && std::abs (nativeDy) <= 1
        && std::abs (nativeW - curW) <= 1 && std::abs (nativeH - curH) <= 1)
        return;

    SetWindowPos (root, nullptr,
                  frame.left + nativeDx,
                  frame.top + nativeDy,
                  nativeW,
                  nativeH,
                  SWP_NOZORDER | SWP_NOACTIVATE | SWP_NOOWNERZORDER);
}

} // namespace mb
