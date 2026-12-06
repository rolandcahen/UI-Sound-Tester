#pragma once

#include <juce_audio_processors/juce_audio_processors.h>
#include "Hrtf.h"
#include <array>
#include <atomic>

namespace bn
{
    constexpr int maxSources = 16;

    enum class Layout
    {
        circleFrontPair = 0,   // cercle, 1-2 de part et d'autre de l'avant, sens horaire (octophonie)
        circleFrontCentre,     // cercle, 1 devant, sens horaire
        pairs,                 // paires gauche/droite d'avant en arrière (1 G, 2 D, 3 G, 4 D…)
        busFormat              // angles standard du format de la piste (5.1, 7.1…), sinon cercle
    };

    juce::StringArray layoutNames();

    namespace ParamID
    {
        inline juce::String az (int i)   { return "az"   + juce::String (i + 1); }
        inline juce::String el (int i)   { return "el"   + juce::String (i + 1); }
        inline juce::String gain (int i) { return "gain" + juce::String (i + 1); }
        inline constexpr const char* rotation = "rotation";
        inline constexpr const char* master   = "master";
    }

    //==========================================================================
    // Rendu d'une source omnidirectionnelle : pour chaque oreille, retard entier
    // (lu directement dans la ligne à retard) + filtre HRIR à phase minimale dans
    // lequel est intégrée la partie fractionnaire du retard (sinus cardinal
    // fenêtré à 16 points). Les changements de direction sont fondus enchaînés
    // (5 ms) entre l'ancien et le nouveau couple retard/filtre.
    class SourceRenderer
    {
    public:
        static constexpr int fdTaps = 16, fdCentre = 7;   // retard fixe de 7 échantillons

        void prepare (double sampleRate, int maxChunk);
        void reset();
        // in : n échantillons (n <= maxChunk). Ajoute le résultat dans outL/outR.
        void process (const HrtfSet&, const float* in, int n, float az, float el, float gainTarget,
                      float* outL, float* outR);

        float currentAz = 0.0f, currentEl = 0.0f;

    private:
        void computeFilter (const HrtfSet&, float az, float el, int slot);
        void convolve (int slot, int ear, int w0, int m, float* y) const;

        int maxLen = 0, chunk = 0, size = 0, mask = 0, write = 0, fadeLen = 1;
        std::vector<float> x;                                  // ligne à retard doublée (2 * size)
        std::array<std::array<std::vector<float>, 2>, 2> h;    // [slot][oreille]
        std::array<std::array<int, 2>, 2> delay {};            // retards entiers [slot][oreille]
        std::array<int, 2> len {};                             // longueur des filtres par slot
        std::vector<float> tmpL, tmpR, yA, yB;
        int  cur = 0, fadePos = 0;
        bool fading = false, hasFilter = false;
        int  lastSetId = 0;
        float targetAz = 0.0f, targetEl = 0.0f, gainCur = 0.0f;
    };
}

//==============================================================================
class BinauraliserProcessor : public juce::AudioProcessor,
                              private juce::AsyncUpdater
{
public:
    BinauraliserProcessor();
    ~BinauraliserProcessor() override;

    void prepareToPlay (double sampleRate, int samplesPerBlock) override;
    void releaseResources() override {}
    bool isBusesLayoutSupported (const BusesLayout&) const override;
    void processBlock (juce::AudioBuffer<float>&, juce::MidiBuffer&) override;
    using AudioProcessor::processBlock;
    void numChannelsChanged() override;

    juce::AudioProcessorEditor* createEditor() override;
    bool hasEditor() const override { return true; }

    const juce::String getName() const override { return JucePlugin_Name; }
    bool acceptsMidi() const override  { return false; }
    bool producesMidi() const override { return false; }
    bool isMidiEffect() const override { return false; }
    double getTailLengthSeconds() const override { return 0.01; }

    int getNumPrograms() override { return 1; }
    int getCurrentProgram() override { return 0; }
    void setCurrentProgram (int) override {}
    const juce::String getProgramName (int) override { return {}; }
    void changeProgramName (int, const juce::String&) override {}

    void getStateInformation (juce::MemoryBlock&) override;
    void setStateInformation (const void*, int) override;

    //==========================================================================
    juce::AudioProcessorValueTreeState apvts;

    int  getNumSources() const noexcept { return numSources.load(); }
    juce::String channelName (int index) const;

    // Disposition par défaut des sources autour de l'auditeur
    bn::Layout getLayout() const noexcept { return (bn::Layout) layoutMode.load(); }
    void applyLayout (bn::Layout, int numChannels);
    static void layoutAngles (bn::Layout, const juce::AudioChannelSet&, int n, float* az, float* el);

    void setSourcePosition (int index, float az, float el);   // depuis l'interface (gestes)

    // HRTF
    bool loadSofa (const juce::File&, juce::String& error);   // thread message
    void useBuiltInHrtf();
    juce::String getHrtfName() const;
    juce::File   getSofaFile() const;

    float popInputPeak (int ch) noexcept  { return inPeak[(size_t) ch].exchange (0.0f); }
    float popOutputPeak (int ch) noexcept { return outPeak[(size_t) ch].exchange (0.0f); }

    std::atomic<int> uiStamp { 0 };

private:
    static juce::AudioProcessorValueTreeState::ParameterLayout createLayout();
    void setHrtfSource (std::shared_ptr<bn::HrtfSource>, const juce::File&);
    void rebuildHrtf (double sampleRate);
    void handleAsyncUpdate() override;
    void ensureDefaultLayout();

    std::array<bn::SourceRenderer, bn::maxSources> renderers;
    std::array<std::atomic<float>*, bn::maxSources> pAz {}, pEl {}, pGain {};
    std::atomic<float>* pRotation = nullptr;
    std::atomic<float>* pMaster = nullptr;
    juce::SmoothedValue<float> masterGain;

    std::shared_ptr<bn::HrtfSource> hrtfSource;           // thread message
    std::shared_ptr<const bn::HrtfSet> hrtf;              // protégé par hrtfLock
    std::vector<std::shared_ptr<const bn::HrtfSet>> retired;
    juce::SpinLock hrtfLock;
    juce::File sofaFile;
    juce::String hrtfError;
    mutable juce::CriticalSection infoLock;

    juce::AudioBuffer<float> work;
    double sr = 0.0;
    int maxChunk = 256;

    std::atomic<int> numSources { 2 };
    std::atomic<int> layoutMode { (int) bn::Layout::circleFrontPair };
    int layoutChannels = 0;          // nombre de canaux pour lequel la disposition a été appliquée
    std::atomic<int> pendingLayoutFor { 0 };

    std::array<std::atomic<float>, bn::maxSources> inPeak;
    std::array<std::atomic<float>, 2> outPeak;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (BinauraliserProcessor)
};
