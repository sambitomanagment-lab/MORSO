#pragma once
#include "Analyzer.h"

class MorsoProcessor : public juce::AudioProcessor, private juce::Timer
{
public:
    MorsoProcessor();
    ~MorsoProcessor() override;

    void prepareToPlay (double, int) override;
    void releaseResources() override {}
    bool isBusesLayoutSupported (const BusesLayout&) const override;
    void processBlock (juce::AudioBuffer<float>&, juce::MidiBuffer&) override;
    juce::AudioProcessorEditor* createEditor() override;
    bool hasEditor() const override { return true; }
    const juce::String getName() const override { return "MORSO"; }
    bool acceptsMidi() const override { return false; }
    bool producesMidi() const override { return false; }
    double getTailLengthSeconds() const override { return 0; }
    int getNumPrograms() override { return 1; }
    int getCurrentProgram() override { return 0; }
    void setCurrentProgram (int) override {}
    const juce::String getProgramName (int) override { return {}; }
    void changeProgramName (int, const juce::String&) override {}
    void getStateInformation (juce::MemoryBlock&) override;
    void setStateInformation (const void*, int) override;

    void applyScene (const Scene&);            // scrive solo i parametri che cambiano
    Scene scene() const;                       // legge i parametri correnti, da qualsiasi thread
    void latest (float* dest) const;           // ultimi Analyzer::N campioni mono
    double analysisRate() const { return rate.load(); }
    void applyPreset (int);
    void set (const juce::String& id, float realValue);
    int choice (const juce::String& id) const { return juce::roundToInt (apvts.getRawParameterValue (id)->load()); }

    // Registrazione: cattura l'audio e i movimenti dei comandi, il video si crea dopo.
    enum class Rec { idle, armed, running, stopping, ready };
    struct Snap { juce::int64 pos; Scene s; };
    std::atomic<Rec> rec { Rec::idle };
    std::atomic<juce::int64> recSamples { 0 };
    // tempo della DAW, per la striscia del brano: -1 se non lo comunica
    std::atomic<double> hostTime { -1 }; std::atomic<bool> hostPlaying { false };
    // Rivedi: riascolta la ripresa con i suoi movimenti. Solo qui il suono in uscita viene sostituito, su richiesta.
    void startReview(); void stopReview() { reviewing = false; }
    std::atomic<bool> reviewing { false }; std::atomic<juce::int64> reviewPos { 0 };
    Scene shown() const;                       // la scena da mostrare: quella viva o quella della ripresa
    void startRec();
    void stopRec();
    void clearRec();
    double recRate = 48000;
    juce::File recFile;
    std::vector<Snap> snaps;

    juce::AudioProcessorValueTreeState apvts;

private:
    static juce::AudioProcessorValueTreeState::ParameterLayout layout();
    void timerCallback() override;
    struct Raw { std::atomic<float>* v[8]; } raw[4];
    std::atomic<float>*rawLayout, *rawBg, *rawMir, *rawDrift, *rawG[5];

    static constexpr int ringSize = 16384;
    std::array<std::atomic<float>, ringSize> ring;
    std::atomic<juce::uint32> ringPos { 0 };
    std::atomic<double> rate { 48000 };
    int decim = 1, dk = 0; float dacc = 0;

    juce::TimeSliceThread ioThread { "Morso rec" };
    std::unique_ptr<juce::AudioFormatWriter::ThreadedWriter> writer;
    juce::SpinLock writerLock, reviewLock; juce::AudioBuffer<float> reviewBuf;
    bool armedNeedsPlay = false;
};
