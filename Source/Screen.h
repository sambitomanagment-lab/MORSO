#pragma once
#include <juce_audio_utils/juce_audio_utils.h>
#include <juce_opengl/juce_opengl.h>

// Porta sullo schermo cio' che il Client disegna con OpenGL, su un thread suo.
// Mac: si disegna fuori schermo e il fotogramma finito diventa il contenuto di un livello. Spostare la finestra
// non tocca OpenGL, quindi l'interfaccia della DAW non aspetta mai il video. Altrove basta il contesto di JUCE.
class Screen
{
public:
    struct Client
    {
        virtual ~Client() = default;
        virtual void screenOpened() = 0;
        virtual void screenDraw (unsigned int target, int w, int h) = 0;
        virtual void screenClosing() = 0;
        virtual bool screenMustRun() const = 0;        // vero durante l'esportazione: avanti anche se la finestra e' coperta
        virtual double screenInterval() const = 0;     // millisecondi minimi tra due fotogrammi
    };
    Screen (juce::Component&, Client&);
    ~Screen();
private:
    struct Impl; std::unique_ptr<Impl> impl;
};
