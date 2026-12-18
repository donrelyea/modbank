#include "WindowPlacement.h"

#include <cmath>

namespace mb
{

NativeWindow queryNativeWindow (juce::Component& editor)
{
    NativeWindow result;
    auto* peer = editor.getPeer();
    auto* top = editor.getTopLevelComponent();
    if (peer == nullptr || top == nullptr)
        return result;

    const auto editorLogical = editor.getScreenBounds();
    const auto client = top->getScreenBounds();
    if (editorLogical.isEmpty() || client.isEmpty())
        return result;

    juce::BorderSize<int> frame;
    if (const auto present = peer->getFrameSizeIfPresent())
        frame = *present;
    result.valid = true;
    result.content = editorLogical;
    result.titleBar = frame.getTop();
    result.sx = 1.0;
    result.sy = 1.0;
    result.window = { client.getX() - frame.getLeft(),
                      client.getY() - frame.getTop(),
                      client.getWidth() + frame.getLeft() + frame.getRight(),
                      client.getHeight() + frame.getTop() + frame.getBottom() };

    // The shared plugin target is compiled once for every format, so this
    // cannot depend on JucePlugin_Build_Standalone. A standalone window is a
    // ResizableWindow whose peer bounds are already in screen space. A plugin
    // peer is a child of the host, and setBounds would only slide that child.
    const auto peerBounds = peer->getBounds();
    const bool screenSpace = std::abs (peerBounds.getX() - client.getX()) <= 4
                          && std::abs (peerBounds.getY() - client.getY()) <= 4
                          && peerBounds.getWidth() > 0;
    result.canMove = screenSpace && dynamic_cast<juce::ResizableWindow*> (top) != nullptr;
    return result;
}

void applyNativeWindow (juce::Component& editor, int deltaX, int deltaY,
                        int contentW, int contentH, int windowW, int windowH,
                        double sx, double sy)
{
    juce::ignoreUnused (windowW, windowH, sx, sy);
    auto* top = editor.getTopLevelComponent();
    if (top == nullptr)
        return;
    auto* peer = top->getPeer();
    if (peer == nullptr || contentW < 1 || contentH < 1)
        return;

    const auto bounds = peer->getBounds();
    // The top-level client can be taller than the editor (standalone notification
    // strip). Keep that extra and only change the editor's share of the size.
    const int extraW = std::max (0, bounds.getWidth() - editor.getWidth());
    const int extraH = std::max (0, bounds.getHeight() - editor.getHeight());
    peer->setBounds ({ bounds.getX() + deltaX,
                       bounds.getY() + deltaY,
                       contentW + extraW,
                       contentH + extraH },
                     false);
}

} // namespace mb
