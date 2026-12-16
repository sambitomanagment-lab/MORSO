// Finta DAW: una finestra con dentro un riquadro che contiene il plugin, come fa FL Studio
#import <Cocoa/Cocoa.h>
static NSWindow* win; static NSView* box;
void* hostOpen (int w, int h)
{
    win = [[NSWindow alloc] initWithContentRect: NSMakeRect (0, 0, w + 220, h + 160) styleMask: NSWindowStyleMaskTitled backing: NSBackingStoreBuffered defer: NO];
    box = [[NSView alloc] initWithFrame: NSMakeRect (60, 60, w, h)]; [[win contentView] addSubview: box]; [win makeKeyAndOrderFront: nil]; return box;
}
void hostMove (int x, int y) { [box setFrameOrigin: NSMakePoint (x, y)]; }
