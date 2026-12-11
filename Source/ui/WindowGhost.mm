#include "WindowGhost.h"
#import <Cocoa/Cocoa.h>

#if __has_feature(objc_arc)
 #define JGTR_RETAIN(w)  ((void*) CFBridgingRetain (w))
 #define JGTR_WIN(p)     ((__bridge NSWindow*) (p))
 #define JGTR_RELEASE(p) CFBridgingRelease (p)
#else
 #define JGTR_RETAIN(w)  ((void*) [(w) retain])
 #define JGTR_WIN(p)     ((NSWindow*) (p))
 #define JGTR_RELEASE(p) [(NSWindow*) (p) release]
#endif

void WindowGhost::enter (juce::Component& editor)
{
    if (window != nullptr) return;
    auto* peer = editor.getPeer();
    if (peer == nullptr) return;

    NSView* view = (__bridge NSView*) peer->getNativeHandle();
    NSWindow* win = view != nil ? [view window] : nil;
    if (win == nil) return;

    window = JGTR_RETAIN (win);
    wasOpaque = [win isOpaque];
    hadShadow = [win hasShadow];
    titleWasHidden = [win titleVisibility] == NSWindowTitleHidden;
    titlebarWasTransparent = [win titlebarAppearsTransparent];

    NSColor* bg = [[win backgroundColor] colorUsingColorSpace: [NSColorSpace sRGBColorSpace]];
    if (bg != nil)
    {
        CGFloat r = 0, g = 0, b = 0, a = 1;
        [bg getRed: &r green: &g blue: &b alpha: &a];
        bgR = (float) r; bgG = (float) g; bgB = (float) b; bgA = (float) a;
    }

    [win setOpaque: NO];
    [win setBackgroundColor: [NSColor clearColor]];
    [win setHasShadow: NO];
    [win setTitleVisibility: NSWindowTitleHidden];
    [win setTitlebarAppearsTransparent: YES];
    [[win standardWindowButtonForButton: NSWindowCloseButton] setHidden: YES];
    [[win standardWindowButtonForButton: NSWindowMiniaturizeButton] setHidden: YES];
    [[win standardWindowButtonForButton: NSWindowZoomButton] setHidden: YES];
    [win invalidateShadow];
}

void WindowGhost::leave()
{
    if (window == nullptr) return;
    NSWindow* win = JGTR_WIN (window);

    [win setOpaque: wasOpaque];
    [win setBackgroundColor: [NSColor colorWithSRGBRed: bgR green: bgG blue: bgB alpha: bgA]];
    [win setHasShadow: hadShadow];
    [win setTitleVisibility: titleWasHidden ? NSWindowTitleHidden : NSWindowTitleVisible];
    [win setTitlebarAppearsTransparent: titlebarWasTransparent];
    [[win standardWindowButtonForButton: NSWindowCloseButton] setHidden: NO];
    [[win standardWindowButtonForButton: NSWindowMiniaturizeButton] setHidden: NO];
    [[win standardWindowButtonForButton: NSWindowZoomButton] setHidden: NO];
    [win invalidateShadow];
    [win display];

    JGTR_RELEASE (window);
    window = nullptr;
}
