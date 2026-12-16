#define GL_SILENCE_DEPRECATION 1
// prima JUCE: porta i suoi tipi OpenGL e non vuole trovare quelli di Apple
#include "Screen.h"
#include <juce_gui_extra/juce_gui_extra.h>
#import <Cocoa/Cocoa.h>
#import <QuartzCore/QuartzCore.h>
#import <IOSurface/IOSurface.h>
#import <CoreVideo/CoreVideo.h>
#import <OpenGL/OpenGL.h>
#import <OpenGL/CGLIOSurface.h>

// nome legato alla versione: due MORSO diversi nella stessa DAW non devono scambiarsi la classe
@interface MorsoLayerView_b4 : NSView
@end
@implementation MorsoLayerView_b4
- (NSView*) hitTest: (NSPoint) p { juce::ignoreUnused (p); return nil; }
- (BOOL) isOpaque { return YES; }
@end

struct Screen::Impl : juce::Thread, juce::Timer
{
    Impl (juce::Component& c, Client& k) : juce::Thread ("MORSO video"), comp (c), client (k)
    {
        view = [[MorsoLayerView_b4 alloc] initWithFrame: NSMakeRect (0, 0, 100, 100)];
        layer = [[CALayer alloc] init]; layer.opaque = YES; layer.contentsGravity = kCAGravityResize; layer.magnificationFilter = kCAFilterLinear;
        CGColorRef dark = CGColorCreateGenericRGB (.043, .043, .043, 1); layer.backgroundColor = dark; CGColorRelease (dark);
        layer.actions = @{ @"contents": [NSNull null], @"bounds": [NSNull null], @"position": [NSNull null] };
        [view setLayer: layer]; [view setWantsLayer: YES];
        attachment = juce::NSViewComponent::attachViewToComponent (comp, view);
        CVDisplayLinkCreateWithActiveCGDisplays (&link);
        if (link != nullptr) { CVDisplayLinkSetOutputCallback (link, tick, this); CVDisplayLinkStart (link); }
        timerCallback(); startTimerHz (15); startThread (Priority::high);
    }
    ~Impl() override
    {
        stopTimer(); signalThreadShouldExit(); beat.signal(); stopThread (10000);
        if (link != nullptr) { CVDisplayLinkStop (link); CVDisplayLinkRelease (link); }
        attachment = nullptr; layer.contents = nil; [layer release]; [view release];
    }
    static CVReturn tick (CVDisplayLinkRef, const CVTimeStamp*, const CVTimeStamp*, CVOptionFlags, CVOptionFlags*, void* p) { static_cast<Impl*> (p)->beat.signal(); return kCVReturnSuccess; }

    // thread dei messaggi: solo misure, niente OpenGL
    void timerCallback() override
    {
        NSWindow* w = [view window]; const double s = w != nil ? [w backingScaleFactor] : 1;
        size = ((juce::int64) juce::jmax (16, juce::roundToInt (comp.getWidth() * s)) << 32) | juce::jmax (16, juce::roundToInt (comp.getHeight() * s));
        visible = w != nil && comp.isShowing() && ([w occlusionState] & NSWindowOcclusionStateVisible) != 0;
        if (w != nil && link != nullptr) if (NSNumber* n = [[w screen] deviceDescription][@"NSScreenNumber"]) { const auto d = (CGDirectDisplayID) [n unsignedIntValue]; if (d != display) { display = d; CVDisplayLinkSetCurrentCGDisplay (link, d); } }
    }

    bool open()
    {
        for (int tryFast = 1; tryFast >= 0 && ctx == nullptr; --tryFast)
        {
            const CGLPixelFormatAttribute a[] { kCGLPFAOpenGLProfile, (CGLPixelFormatAttribute) kCGLOGLPVersion_3_2_Core, kCGLPFAColorSize, (CGLPixelFormatAttribute) 24, kCGLPFAAlphaSize, (CGLPixelFormatAttribute) 8, kCGLPFAAllowOfflineRenderers,
                                                tryFast ? kCGLPFAAccelerated : (CGLPixelFormatAttribute) 0, (CGLPixelFormatAttribute) 0 };
            CGLPixelFormatObj f = nullptr; GLint n = 0; if (CGLChoosePixelFormat (a, &f, &n) == kCGLNoError && f != nullptr) { CGLCreateContext (f, nullptr, &ctx); CGLDestroyPixelFormat (f); }
        }
        if (ctx == nullptr) return false;
        CGLSetCurrentContext (ctx); juce::gl::loadFunctions(); juce::gl::glGenFramebuffers (1, &drawFb); juce::gl::glGenTextures (1, &drawTex); return true;
    }

    struct Frame { IOSurfaceRef surface = nullptr; unsigned int tex = 0, fb = 0; };
    void resizeFrames (int W, int H)
    {
        using namespace juce::gl;
        if (W == w && H == h) return;
        w = W; h = H; dropFrames();
        glBindTexture (GL_TEXTURE_2D, drawTex); glTexImage2D (GL_TEXTURE_2D, 0, GL_RGBA8, w, h, 0, GL_RGBA, GL_UNSIGNED_BYTE, nullptr); glTexParameteri (GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR);
        glBindFramebuffer (GL_FRAMEBUFFER, drawFb); glFramebufferTexture2D (GL_FRAMEBUFFER, GL_COLOR_ATTACHMENT0, GL_TEXTURE_2D, drawTex, 0);
        CGColorSpaceRef cs = CGColorSpaceCreateWithName (kCGColorSpaceSRGB); CFTypeRef tag = CGColorSpaceCopyPropertyList (cs);
        for (auto& f : frames)
        {
            NSDictionary* d = @{ (id) kIOSurfaceWidth: @(w), (id) kIOSurfaceHeight: @(h), (id) kIOSurfaceBytesPerElement: @4, (id) kIOSurfacePixelFormat: @((uint32_t) 'BGRA') };
            f.surface = IOSurfaceCreate ((CFDictionaryRef) d); if (f.surface == nullptr) continue;
            if (tag != nullptr) IOSurfaceSetValue (f.surface, CFSTR ("IOSurfaceColorSpace"), tag);
            glGenTextures (1, &f.tex); glBindTexture (GL_TEXTURE_RECTANGLE, f.tex);
            CGLTexImageIOSurface2D (ctx, GL_TEXTURE_RECTANGLE, GL_RGBA, w, h, GL_BGRA, GL_UNSIGNED_INT_8_8_8_8_REV, f.surface, 0);
            glGenFramebuffers (1, &f.fb); glBindFramebuffer (GL_FRAMEBUFFER, f.fb); glFramebufferTexture2D (GL_FRAMEBUFFER, GL_COLOR_ATTACHMENT0, GL_TEXTURE_RECTANGLE, f.tex, 0);
        }
        if (tag != nullptr) CFRelease (tag); CGColorSpaceRelease (cs); glBindTexture (GL_TEXTURE_RECTANGLE, 0); next = 0;
    }
    void dropFrames()
    {
        using namespace juce::gl;
        for (auto& f : frames) { if (f.fb != 0) glDeleteFramebuffers (1, &f.fb); if (f.tex != 0) glDeleteTextures (1, &f.tex); if (f.surface != nullptr) CFRelease (f.surface); f = {}; }
    }

    void run() override
    {
        using namespace juce::gl;
        @autoreleasepool { if (! open()) return; client.screenOpened(); }
        double last = 0;
        while (! threadShouldExit())
        {
            const bool must = client.screenMustRun();
            if (! must) beat.wait (50);
            if (threadShouldExit()) break;
            if (! must && ! visible) { sleep (30); continue; }
            const double now = juce::Time::getMillisecondCounterHiRes(); if (! must && now - last < client.screenInterval() - 2.5) continue;
            last = now;
            @autoreleasepool
            {
                const auto s = size.load(); resizeFrames ((int) (s >> 32), (int) (s & 0xffffffff));
                glBindFramebuffer (GL_FRAMEBUFFER, drawFb); glViewport (0, 0, w, h); client.screenDraw (drawFb, w, h);
                // si scrive su una superficie che il sistema non sta mostrando
                for (int i = 0; i < 4 && frames[next].surface != nullptr && IOSurfaceIsInUse (frames[next].surface); ++i) next = (next + 1) % 4;
                auto& f = frames[next]; next = (next + 1) % 4; if (f.surface == nullptr) continue;
                glDisable (GL_SCISSOR_TEST); glBindFramebuffer (GL_READ_FRAMEBUFFER, drawFb); glBindFramebuffer (GL_DRAW_FRAMEBUFFER, f.fb); glBlitFramebuffer (0, 0, w, h, 0, h, w, 0, GL_COLOR_BUFFER_BIT, GL_NEAREST); glFlush();
                [CATransaction begin]; [CATransaction setDisableActions: YES]; layer.contents = (id) f.surface; [CATransaction commit]; [CATransaction flush];
            }
        }
        @autoreleasepool { client.screenClosing(); dropFrames(); glDeleteTextures (1, &drawTex); glDeleteFramebuffers (1, &drawFb); CGLSetCurrentContext (nullptr); CGLDestroyContext (ctx); ctx = nullptr; }
    }

    juce::Component& comp; Client& client; MorsoLayerView_b4* view = nil; CALayer* layer = nil; juce::ReferenceCountedObjectPtr<juce::ReferenceCountedObject> attachment;
    CVDisplayLinkRef link = nullptr; CGDirectDisplayID display = 0; juce::WaitableEvent beat; std::atomic<juce::int64> size { 0 }; std::atomic<bool> visible { false };
    CGLContextObj ctx = nullptr; unsigned int drawFb = 0, drawTex = 0; std::array<Frame, 4> frames; int next = 0, w = 0, h = 0;
};
Screen::Screen (juce::Component& c, Client& k) : impl (std::make_unique<Impl> (c, k)) {}
Screen::~Screen() = default;
