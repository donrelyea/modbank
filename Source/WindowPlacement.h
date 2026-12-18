#pragma once

#include "WindowFit.h"

#include <juce_gui_basics/juce_gui_basics.h>

#include <cmath>

namespace mb
{

// Measured top-level native window that hosts the editor, in JUCE logical
// screen coordinates. `canMove` is false when the platform could not see a
// window it is allowed to reposition (embedded editor, minimised, fullscreen).
struct NativeWindow
{
    bool valid = false;
    bool canMove = false;
    juce::Rectangle<int> window;
    juce::Rectangle<int> content;
    int titleBar = 0;
    double sx = 1.0;
    double sy = 1.0;
};

inline bool nativeScalePlausible (double scale) noexcept
{
    return std::isfinite (scale) && scale > 0.05 && scale < 20.0;
}

inline bool pluginFrameOwnsEditor (juce::Rectangle<int> window, juce::Rectangle<int> editor) noexcept
{
    const int left = editor.getX() - window.getX();
    const int top = editor.getY() - window.getY();
    const int right = window.getRight() - editor.getRight();
    const int bottom = window.getBottom() - editor.getBottom();
    if (! chromeBelongsToPluginWindow (left, top, right, bottom, editor.getWidth(), editor.getHeight()))
        return false;

    const auto inter = window.getIntersection (editor);
    const long long editorArea = (long long) editor.getWidth() * (long long) editor.getHeight();
    const long long hit = (long long) std::max (0, inter.getWidth()) * (long long) std::max (0, inter.getHeight());
    return editorArea > 0 && hit * 10 >= editorArea * 8;
}

// Remembered across the short checks that run after a window is shown.
// A resize that happens while the title bar is already reachable is left
// alone, so a later drag is not pulled back onto the fit from open.
struct WindowRecoveryMemory
{
    bool sawReachable = false;
    int width = 0;
    int height = 0;
};

// One attempt to pull a plugin or standalone window back onto a connected
// display. Safe to call before the native window exists.
WindowRecoveryMemory recoverEditorWindow (juce::Component& editor,
                                          int minContentW, int minContentH,
                                          int maxContentW, int maxContentH,
                                          int aspectW, int aspectH,
                                          WindowRecoveryMemory previous);

NativeWindow queryNativeWindow (juce::Component& editor);

// deltaX/deltaY are in logical screen pixels, y down. windowW/windowH is the
// desired outer frame; contentW/contentH is the desired editor size.
void applyNativeWindow (juce::Component& editor, int deltaX, int deltaY,
                        int contentW, int contentH, int windowW, int windowH,
                        double sx, double sy);

} // namespace mb
