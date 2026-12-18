#include "WindowPlacement.h"

#if JUCE_MAC

#import <AppKit/AppKit.h>

#include <algorithm>
#include <cmath>

namespace mb
{
namespace
{

NSWindow* windowFor (juce::Component& editor)
{
    auto* peer = editor.getPeer();
    if (peer == nullptr)
        return nil;

    auto* view = static_cast<NSView*> (peer->getNativeHandle());
    if (view == nil)
        return nil;

    return [view window];
}

bool skipWindow (NSWindow* window)
{
    if (window == nil || [window isMiniaturized])
        return true;
    if (([window styleMask] & NSWindowStyleMaskFullScreen) != 0)
        return true;
    if ([window isZoomed])
        return true;
    return false;
}

} // namespace

NativeWindow queryNativeWindow (juce::Component& editor)
{
    NativeWindow result;
    auto* peer = editor.getPeer();
    if (peer == nullptr)
        return result;

    @autoreleasepool
    {
        NSWindow* window = windowFor (editor);
        if (skipWindow (window))
            return result;

        auto* view = static_cast<NSView*> (peer->getNativeHandle());
        const auto viewLogical = peer->getComponent().getScreenBounds();
        const auto editorLogical = editor.getScreenBounds();
        if (view == nil || viewLogical.isEmpty() || editorLogical.isEmpty())
            return result;

        // AppKit coordinates stay in this function. Thicknesses are flipped
        // into JUCE's top-left space by measuring each edge, not by converting
        // the origin, so a menu-bar display and a side display share one path.
        const NSRect viewInWindow = [view convertRect: [view bounds] toView: nil];
        const NSRect viewOnScreen = [window convertRectToScreen: viewInWindow];
        const NSRect frame = [window frame];
        if (viewOnScreen.size.width < 1.0 || viewOnScreen.size.height < 1.0)
            return result;

        const double sx = (double) viewLogical.getWidth() / (double) viewOnScreen.size.width;
        const double sy = (double) viewLogical.getHeight() / (double) viewOnScreen.size.height;
        if (! nativeScalePlausible (sx) || ! nativeScalePlausible (sy))
            return result;

        const int rawLeft = (int) std::lround (((double) viewOnScreen.origin.x - (double) frame.origin.x) * sx);
        const int rawRight = (int) std::lround (((double) NSMaxX (frame) - (double) NSMaxX (viewOnScreen)) * sx);
        const int rawBottom = (int) std::lround (((double) viewOnScreen.origin.y - (double) frame.origin.y) * sy);
        const int rawTop = (int) std::lround (((double) NSMaxY (frame) - (double) NSMaxY (viewOnScreen)) * sy);

        result.valid = true;
        result.sx = sx;
        result.sy = sy;
        result.content = editorLogical;

        // A large negative edge means the view and the window are not in the
        // same place we think they are. Resize the editor if needed, but do
        // not drag a window we could not measure.
        if (rawLeft < -8 || rawTop < -8 || rawRight < -8 || rawBottom < -8)
        {
            result.canMove = false;
            result.window = editorLogical;
            return result;
        }

        const int left = std::max (0, rawLeft);
        const int right = std::max (0, rawRight);
        const int bottom = std::max (0, rawBottom);
        const int top = std::max (0, rawTop);

        // The peer of a plugin editor is the view embedded in the host window.
        // setBounds on that peer only slides the view around inside the host.
        // The NSWindow is the floating wrapper (or the standalone window) and
        // is the thing a saved song actually restores.
        result.canMove = true;
        result.titleBar = top;
        result.window = { viewLogical.getX() - left,
                          viewLogical.getY() - top,
                          viewLogical.getWidth() + left + right,
                          viewLogical.getHeight() + top + bottom };
        return result;
    }
}

void applyNativeWindow (juce::Component& editor, int deltaX, int deltaY,
                        int contentW, int contentH, int windowW, int windowH,
                        double sx, double sy)
{
    juce::ignoreUnused (contentW, contentH);
    if (! nativeScalePlausible (sx) || ! nativeScalePlausible (sy))
        return;

    @autoreleasepool
    {
        NSWindow* window = windowFor (editor);
        if (skipWindow (window))
            return;

        const double nativeDx = (double) deltaX / sx;
        const double nativeDy = (double) deltaY / sy;
        const double nativeW = std::max (1.0, (double) windowW / sx);
        const double nativeH = std::max (1.0, (double) windowH / sy);

        const NSRect frame = [window frame];
        // JUCE y grows downward. AppKit's origin is the bottom-left, so a
        // positive deltaY lowers the top edge and the origin follows the new height.
        const double newTop = (double) frame.origin.y + (double) frame.size.height - nativeDy;
        NSRect next = NSMakeRect ((CGFloat) ((double) frame.origin.x + nativeDx),
                                   (CGFloat) (newTop - nativeH),
                                   (CGFloat) nativeW,
                                   (CGFloat) nativeH);
        if (std::abs ((double) next.origin.x - (double) frame.origin.x) < 0.5
            && std::abs ((double) next.origin.y - (double) frame.origin.y) < 0.5
            && std::abs ((double) next.size.width - (double) frame.size.width) < 0.5
            && std::abs ((double) next.size.height - (double) frame.size.height) < 0.5)
            return;

        [window setFrame: next display: YES animate: NO];
    }
}

} // namespace mb

#endif
