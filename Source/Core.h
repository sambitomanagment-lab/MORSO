#pragma once
#include <juce_audio_utils/juce_audio_utils.h>
#include <array>
#include "BinaryData.h"

#define MORSO_VERSION "0.9.0 beta 5"

// Tutto cio' che il plugin e l'anteprima web hanno in comune arriva da core.json e shaders/.
struct PanelParams { int mod = 0, src = 0, pal = 0, mat = 0; float intensity = .8f, flu = .35f, vel = .5f, zoom = .5f; };

struct Scene
{
    int layout = 0, bg = 0, mir = 0, drift = 0;   // drift: i riquadri oscillano, altrimenti restano fermi
    std::array<PanelParams, 4> p;
    float gain = .5f, move = .5f, glow = .4f, light = .5f, lens = .2f;
};

struct Core
{
    static juce::String text (const juce::String& file)
    {
        int n = 0;
        if (auto* d = data (file, n)) return juce::String::fromUTF8 (d, n);
        jassertfalse; return {};
    }
    static const char* data (const juce::String& file, int& size)
    {
        for (int i = 0; i < BinaryData::namedResourceListSize; ++i)
            if (file == BinaryData::originalFilenames[i])
                return BinaryData::getNamedResource (BinaryData::namedResourceList[i], size);
        return nullptr;
    }
    static const juce::var& json() { static const juce::var v = juce::JSON::parse (text ("core.json")); return v; }

    // elenco di nomi: accetta sia ["a","b"] sia [["id","Nome"],...]
    static juce::StringArray names (const char* key, int column = 0)
    {
        juce::StringArray s;
        for (auto& e : *json()[key].getArray()) s.add (e.isArray() ? e[column].toString() : e.toString());
        return s;
    }
    static juce::Colour colour (int palette, int i)
    {
        return juce::Colour::fromString ("ff" + json()["palettes"][palette][i + 1].toString().substring (1));
    }
};
