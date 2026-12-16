#include "Screen.h"
#if ! JUCE_MAC
struct Screen::Impl : juce::OpenGLRenderer
{
    Impl (juce::Component& c, Client& k) : comp (c), client (k)
    {
        gl.setOpenGLVersionRequired (juce::OpenGLContext::openGL3_2); gl.setRenderer (this); gl.setComponentPaintingEnabled (false); gl.setContinuousRepainting (true); gl.setSwapInterval (1); gl.attachTo (c);
    }
    ~Impl() override { gl.detach(); }
    void newOpenGLContextCreated() override { client.screenOpened(); }
    void openGLContextClosing() override { client.screenClosing(); }
    void renderOpenGL() override
    {
        // sui monitor veloci non si disegna a ogni aggiornamento: la scheda video serve anche alla DAW
        const double now = juce::Time::getMillisecondCounterHiRes(), wait = client.screenInterval() - 2.5 - (now - last);
        if (wait > 1 && ! client.screenMustRun()) juce::Thread::sleep ((int) wait);
        last = juce::Time::getMillisecondCounterHiRes();
        const double s = gl.getRenderingScale(); client.screenDraw (gl.getFrameBufferID(), juce::jmax (16, juce::roundToInt (comp.getWidth() * s)), juce::jmax (16, juce::roundToInt (comp.getHeight() * s)));
    }
    juce::Component& comp; Client& client; juce::OpenGLContext gl; double last = 0;
};
Screen::Screen (juce::Component& c, Client& k) : impl (std::make_unique<Impl> (c, k)) {}
Screen::~Screen() = default;
#endif
