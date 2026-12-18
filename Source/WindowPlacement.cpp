#include "WindowPlacement.h"

#include <cmath>
#include <cstdlib>

namespace mb
{
namespace
{

ScreenRect rectOf (juce::Rectangle<int> r)
{
    return { r.getX(), r.getY(), r.getWidth(), r.getHeight() };
}

ScreenRect containedWork (juce::Rectangle<float> r)
{
    const int x = (int) std::ceil ((double) r.getX());
    const int y = (int) std::ceil ((double) r.getY());
    const int right = (int) std::floor ((double) r.getRight());
    const int bottom = (int) std::floor ((double) r.getBottom());
    return { x, y, std::max (0, right - x), std::max (0, bottom - y) };
}

ScreenRect nearestFull (juce::Rectangle<float> r)
{
    const auto i = r.toNearestInt();
    return { i.getX(), i.getY(), std::max (0, i.getWidth()), std::max (0, i.getHeight()) };
}

int collectDisplays (DisplayArea* out, int capacity)
{
    auto& displays = juce::Desktop::getInstance().getDisplays();
    int count = 0;
    for (int pass = 0; pass < 2; ++pass)
    {
        for (auto& display : displays.displays)
        {
            if ((pass == 0) != display.isMain)
                continue;
            if (count >= capacity)
                return count;

            DisplayArea area;
            area.full = nearestFull (display.logicalBounds);
            area.work = containedWork (display.userBounds);
            area.primary = display.isMain;
            if (area.work.empty())
                continue;
            out[count++] = area;
        }
    }
    return count;
}

} // namespace

WindowRecoveryMemory recoverEditorWindow (juce::Component& editor,
                                          int minContentW, int minContentH,
                                          int maxContentW, int maxContentH,
                                          int aspectW, int aspectH,
                                          WindowRecoveryMemory previous)
{
    const NativeWindow native = queryNativeWindow (editor);
    if (! native.valid || native.window.isEmpty() || native.content.isEmpty())
        return previous;
    if (! nativeScalePlausible (native.sx) || ! nativeScalePlausible (native.sy))
        return previous;

    DisplayArea areas[16];
    const int numAreas = collectDisplays (areas, 16);
    if (numAreas <= 0)
        return previous;

    const bool dedicated = native.canMove && pluginFrameOwnsEditor (native.window, native.content);

    WindowFitRequest request;
    request.window = rectOf (native.window);
    request.content = rectOf (native.content);
    request.titleBar = std::max (0, native.titleBar);
    request.minContentW = minContentW;
    request.minContentH = minContentH;
    request.maxContentW = maxContentW;
    request.maxContentH = maxContentH;
    request.aspectW = aspectW;
    request.aspectH = aspectH;

    bool reachable = false;
    for (int i = 0; i < numAreas; ++i)
        if (titleBarReachable (request.window, areas[i].work, request.titleBar,
                               request.minGrabW, request.minGrabH))
            reachable = true;

    WindowRecoveryMemory next = previous;
    const auto finish = [&](bool treatAsReachable) -> WindowRecoveryMemory
    {
        next.sawReachable = next.sawReachable || treatAsReachable;
        next.width = editor.getWidth();
        next.height = editor.getHeight();
        return next;
    };

    // The title was already on a display, and the size has since changed.
    // That is a resize (the user, or a host test), not a saved off-screen frame.
    if (reachable && previous.sawReachable
        && (editor.getWidth() != previous.width || editor.getHeight() != previous.height))
        return finish (true);

    // An editor embedded in the DAW's main window is resized to the display
    // it sits on. The DAW window itself is not moved.
    if (! dedicated)
    {
        request.window = request.content;
        request.titleBar = 0;
    }

    const WindowFitResult fitted = fitWindowToDisplays (request, areas, numAreas);
    if (! fitted.changed || fitted.content.w < 1 || fitted.content.h < 1)
        return finish (reachable);

    const bool sizeChanged = std::abs (fitted.content.w - editor.getWidth()) > 1
                          || std::abs (fitted.content.h - editor.getHeight()) > 1;
    if (! dedicated)
    {
        if (sizeChanged)
            editor.setSize (fitted.content.w, fitted.content.h);
        return finish (reachable || sizeChanged);
    }

    const int chromeL = native.content.getX() - native.window.getX();
    const int chromeT = native.content.getY() - native.window.getY();
    const int chromeR = native.window.getRight() - native.content.getRight();
    const int chromeB = native.window.getBottom() - native.content.getBottom();

    // Resize the editor before reading its screen position again. Hosts that
    // apply the new size synchronously keep the same top-left; the delta below
    // still uses the scale captured before that resize, because the view and
    // the component can be one frame out of step.
    if (sizeChanged)
        editor.setSize (fitted.content.w, fitted.content.h);

    const auto contentNow = editor.getScreenBounds();
    if (contentNow.isEmpty())
        return finish (reachable);

    const juce::Rectangle<int> windowNow (contentNow.getX() - chromeL,
                                           contentNow.getY() - chromeT,
                                           contentNow.getWidth() + chromeL + chromeR,
                                           contentNow.getHeight() + chromeT + chromeB);
    const int dx = fitted.window.x - windowNow.getX();
    const int dy = fitted.window.y - windowNow.getY();
    const int dw = fitted.window.w - windowNow.getWidth();
    const int dh = fitted.window.h - windowNow.getHeight();
    if (std::abs (dx) <= 1 && std::abs (dy) <= 1 && std::abs (dw) <= 1 && std::abs (dh) <= 1)
        return finish (reachable);

    applyNativeWindow (editor, dx, dy, fitted.content.w, fitted.content.h,
                       fitted.window.w, fitted.window.h, native.sx, native.sy);
    return finish (true);
}

} // namespace mb
