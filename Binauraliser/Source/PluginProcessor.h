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
        inline juce::String dist (int i) { return "dist" + juce::String (i + 1); }
        inline constexpr const char* rotation    = "rotation";
        inline constexpr const char* master      = "master";
        inline constexpr const char* floorGain   = "floorGain";
        inline constexpr const char* floorHeight = "floorHeight";
        inline constexpr const char* ceilGain    = "ceilGain";
        inline constexpr const char* ceilHeight  = "ceilHeight";
        inline constexpr const char* floorDamp   = "floorDamp";
        inline constexpr const char* ceilDamp    = "ceilDamp";
    }

    constexpr float referenceDistance = 3.0f;    // distance où le son direct a un gain de 0 dB
    constexpr float speedOfSound      = 343.0f;  // m/s
    constexpr float maxReflectionDelay = 0.25f;  // s

    // Position d'une source (direction + distance) et premières réflexions
    // (sol, plafond ; pas de murs). Gains linéaires (0 = réflexion coupée),
    // hauteurs en mètres : oreilles au-dessus du sol, plafond au-dessus des oreilles.
    struct Geometry
    {
        float az = 0.0f, el = 0.0f, dist = referenceDistance;
        float floorGain = 0.0f, floorHeight = 1.5f, ceilGain = 0.0f, ceilHeight = 1.5f;
        float floorDamp = 0.0f, ceilDamp = 0.0f;   // absorption des aigus, 0..100 %

        bool differsFrom (const Geometry& o) const noexcept
        {
            auto d = [] (float a, float b) { return std::abs (a - b) > 1.0e-3f; };
            return d (az, o.az) || d (el, o.el) || d (dist, o.dist) || d (floorGain, o.floorGain)
                || d (floorHeight, o.floorHeight) || d (ceilGain, o.ceilGain) || d (ceilHeight, o.ceilHeight)
                || d (floorDamp, o.floorDamp) || d (ceilDamp, o.ceilDamp);
        }
    };

    struct Path { float az, el, gain, delaySeconds, cutoffHz; };   // cutoffHz = 0 : pas de filtrage

    // Absorption des aigus (0..100 %) -> fréquence de coupure du passe-bas du 1er ordre
    // appliqué à la réflexion : 0 % = aucun filtrage, puis de 20 kHz à 1 kHz (échelle logarithmique).
    inline float dampingToCutoff (float percent)
    {
        return percent <= 0.0f ? 0.0f : 20000.0f * std::pow (0.05f, juce::jlimit (0.0f, 100.0f, percent) / 100.0f);
    }

    // Trajets d'une source : direct (gain referenceDistance / distance), puis
    // réflexions sur le sol et le plafond par la méthode des sources images.
    int computePaths (const Geometry&, Path* paths /* 3 */);

    //==========================================================================
    // Rendu d'une source omnidirectionnelle. Pour chaque trajet (direct, sol,
    // plafond) et chaque oreille : retard entier lu directement dans la ligne à
    // retard + filtre HRIR à phase minimale dans lequel sont intégrés le gain du
    // trajet et la partie fractionnaire du retard (sinus cardinal fenêtré à
    // 16 points). Tout changement de position ou de réflexion est fondu enchaîné
    // (5 ms) entre l'ancien et le nouvel ensemble de filtres.
    class SourceRenderer
    {
    public:
        static constexpr int fdTaps = 16, fdCentre = 7;   // retard fixe de 7 échantillons
        static constexpr int maxPaths = 3;
        static int lowpassTaps (double sampleRate) { return (int) std::ceil (64.0 * sampleRate / 48000.0); }

        void prepare (double sampleRate, int maxChunk);
        void reset();
        // in : n échantillons (n <= maxChunk). Ajoute le résultat dans outL/outR.
        void process (const HrtfSet&, const float* in, int n, const Geometry&, float gainTarget,
                      float* outL, float* outR);

        Geometry current;

    private:
        void computeFilters (const HrtfSet&, const Geometry&, int slot);
        void convolve (int slot, int path, int ear, int w0, int m, float* y) const;

        double sr = 48000.0;
        int maxLen = 0, chunk = 0, size = 0, mask = 0, write = 0, fadeLen = 1;
        std::vector<float> x;                                                      // ligne à retard doublée
        std::array<std::array<std::array<std::vector<float>, 2>, maxPaths>, 2> h;  // [slot][trajet][oreille]
        std::array<std::array<std::array<int, 2>, maxPaths>, 2> delay {};          // retards entiers
        std::array<std::array<int, maxPaths>, 2> len {};                          // longueur des filtres
        std::array<int, 2> numPaths {};
        std::vector<float> lp, conv;
        std::vector<float> tmpL, tmpR, yA, yB;
        int  cur = 0, fadePos = 0;
        bool fading = false, hasFilter = false;
        int  lastSetId = 0;
        Geometry target;
        float gainCur = 0.0f;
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
    double getTailLengthSeconds() const override { return 0.3; }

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
    std::array<std::atomic<float>*, bn::maxSources> pAz {}, pEl {}, pGain {}, pDist {};
    std::atomic<float>* pFloorGain = nullptr;
    std::atomic<float>* pFloorHeight = nullptr;
    std::atomic<float>* pCeilGain = nullptr;
    std::atomic<float>* pCeilHeight = nullptr;
    std::atomic<float>* pFloorDamp = nullptr;
    std::atomic<float>* pCeilDamp = nullptr;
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
