#include "PluginProcessor.h"
#include "PluginEditor.h"

using namespace bn;

//==============================================================================
juce::StringArray bn::layoutNames()
{
    return { juce::String::fromUTF8 ("Cercle, paire avant (1 avant-gauche, sens horaire)"),
             juce::String::fromUTF8 ("Cercle, 1 devant (sens horaire)"),
             juce::String::fromUTF8 ("Paires gauche / droite (1 G, 2 D, 3 G\xe2\x80\xa6)"),
             juce::String::fromUTF8 ("Format de la piste (st\xc3\xa9r\xc3\xa9o, 5.1, 7.1\xe2\x80\xa6)") };
}

static float wrapAngle (float a)
{
    a = std::fmod (a + 180.0f, 360.0f);
    if (a < 0.0f) a += 360.0f;
    return a - 180.0f;
}

//==============================================================================
// SourceRenderer
//==============================================================================
void SourceRenderer::prepare (double sampleRate, int maxChunk)
{
    maxLen = maxTapsFor (sampleRate) + fdTaps - 1;
    chunk  = maxChunk;
    size   = juce::nextPowerOfTwo (maxDelayFor (sampleRate) + maxLen + maxChunk + 8);
    mask   = size - 1;
    x.assign ((size_t) (2 * size), 0.0f);
    for (auto& slot : h) for (auto& v : slot) v.assign ((size_t) maxLen, 0.0f);
    tmpL.assign ((size_t) maxTapsFor (sampleRate), 0.0f);
    tmpR.assign ((size_t) maxTapsFor (sampleRate), 0.0f);
    yA.assign ((size_t) chunk, 0.0f);
    yB.assign ((size_t) chunk, 0.0f);
    fadeLen = juce::jmax (16, (int) (sampleRate * 0.005));
    reset();
}

void SourceRenderer::reset()
{
    std::fill (x.begin(), x.end(), 0.0f);
    write = 0;
    fading = false;
    hasFilter = false;
    gainCur = -1.0f;   // pas de rampe au premier bloc
}

void SourceRenderer::computeFilter (const HrtfSet& set, float az, float el, int slot)
{
    const int L = juce::jmin (set.length, (int) tmpL.size());
    float d[2];
    set.interpolate (az, el, tmpL.data(), tmpR.data(), d[0], d[1]);
    len[(size_t) slot] = L + fdTaps - 1;

    for (int e = 0; e < 2; ++e)
    {
        const float dl = juce::jlimit (0.0f, (float) (size - maxLen - chunk - 4), d[e]);
        const int di = (int) std::floor (dl);
        const float frac = dl - (float) di;
        delay[(size_t) slot][(size_t) e] = di;

        // Retard fractionnaire : sinus cardinal fenêtré (Blackman), gain DC unitaire
        float fd[fdTaps], sum = 0.0f;
        for (int j = 0; j < fdTaps; ++j)
        {
            const float t = (float) j - (float) fdCentre - frac;
            const float a = juce::MathConstants<float>::pi * t;
            const float sinc = std::abs (t) < 1.0e-6f ? 1.0f : std::sin (a) / a;
            const float u = juce::jlimit (-1.0f, 1.0f, t / (float) (fdTaps / 2));
            const float w = 0.42f + 0.5f * std::cos (juce::MathConstants<float>::pi * u)
                                  + 0.08f * std::cos (2.0f * juce::MathConstants<float>::pi * u);
            fd[j] = sinc * w;
            sum += fd[j];
        }
        for (auto& v : fd) v /= sum;

        const float* src = e == 0 ? tmpL.data() : tmpR.data();
        float* dst = h[(size_t) slot][(size_t) e].data();
        std::fill (dst, dst + maxLen, 0.0f);
        for (int k = 0; k < L; ++k)
            juce::FloatVectorOperations::addWithMultiply (dst + k, fd, src[k], fdTaps);
    }
}

void SourceRenderer::convolve (int slot, int ear, int w0, int m, float* y) const
{
    // y[i] = somme_k h[k] * x[w0 + i - D - k]  (lecture contiguë grâce à la ligne doublée)
    const float* hk = h[(size_t) slot][(size_t) ear].data();
    const int L = len[(size_t) slot];
    const int D = delay[(size_t) slot][(size_t) ear];
    juce::FloatVectorOperations::clear (y, m);
    for (int k = 0; k < L; ++k)
        juce::FloatVectorOperations::addWithMultiply (y, x.data() + ((w0 - D - k) & mask), hk[k], m);
}

void SourceRenderer::process (const HrtfSet& set, const float* in, int n, float az, float el, float gainTarget,
                              float* outL, float* outR)
{
    if (set.id != lastSetId)
    {
        lastSetId = set.id;
        hasFilter = false;
        fading = false;
    }
    if (gainCur < 0.0f)
        gainCur = gainTarget;

    const float gainStep = 1.0f / (float) fadeLen;   // rampe de gain : pleine échelle en 5 ms max
    int pos = 0;

    while (pos < n)
    {
        if (! fading)
        {
            if (! hasFilter)
            {
                computeFilter (set, az, el, cur);
                hasFilter = true;
                currentAz = az;
                currentEl = el;
            }
            else if (std::abs (az - currentAz) > 1.0e-3f || std::abs (el - currentEl) > 1.0e-3f)
            {
                computeFilter (set, az, el, 1 - cur);
                fading = true;
                fadePos = 0;
                targetAz = az;
                targetEl = el;
            }
        }

        const int m = fading ? juce::jmin (n - pos, fadeLen - fadePos) : (n - pos);
        const int nxt = 1 - cur;
        const int w0 = write;

        // 1. Ligne à retard (entrée pondérée par le gain de la source), écrite deux fois
        for (int i = 0; i < m; ++i)
        {
            if (gainCur < gainTarget)      gainCur = juce::jmin (gainTarget, gainCur + gainStep);
            else if (gainCur > gainTarget) gainCur = juce::jmax (gainTarget, gainCur - gainStep);
            const float v = in[pos + i] * gainCur;
            const int k = (w0 + i) & mask;
            x[(size_t) k] = v;
            x[(size_t) (k + size)] = v;
        }

        // 2. Convolution par oreille, avec fondu si le filtre change
        for (int e = 0; e < 2; ++e)
        {
            float* out = (e == 0 ? outL : outR) + pos;
            convolve (cur, e, w0, m, yA.data());
            if (fading)
            {
                convolve (nxt, e, w0, m, yB.data());
                for (int i = 0; i < m; ++i)
                {
                    const float w = (float) (fadePos + i + 1) / (float) fadeLen;
                    out[i] += yA[(size_t) i] + (yB[(size_t) i] - yA[(size_t) i]) * w;
                }
            }
            else
            {
                juce::FloatVectorOperations::add (out, yA.data(), m);
            }
        }

        write = (w0 + m) & mask;

        if (fading)
        {
            fadePos += m;
            if (fadePos >= fadeLen)
            {
                fading = false;
                cur = nxt;
                currentAz = targetAz;
                currentEl = targetEl;
            }
        }
        pos += m;
    }
}

//==============================================================================
// Processor
//==============================================================================
BinauraliserProcessor::BinauraliserProcessor()
    : AudioProcessor (BusesProperties()
                        .withInput  ("Input",  juce::AudioChannelSet::stereo(), true)
                        .withOutput ("Output", juce::AudioChannelSet::stereo(), true)),
      apvts (*this, nullptr, "PARAMS", createLayout())
{
    for (int i = 0; i < maxSources; ++i)
    {
        pAz[(size_t) i]   = apvts.getRawParameterValue (ParamID::az (i));
        pEl[(size_t) i]   = apvts.getRawParameterValue (ParamID::el (i));
        pGain[(size_t) i] = apvts.getRawParameterValue (ParamID::gain (i));
    }
    pRotation = apvts.getRawParameterValue (ParamID::rotation);
    pMaster   = apvts.getRawParameterValue (ParamID::master);

    for (auto& p : inPeak)  p.store (0.0f);
    for (auto& p : outPeak) p.store (0.0f);

    hrtfSource = HrtfSource::builtInKU100();
}

BinauraliserProcessor::~BinauraliserProcessor()
{
    cancelPendingUpdate();
}

juce::AudioProcessorValueTreeState::ParameterLayout BinauraliserProcessor::createLayout()
{
    using namespace juce;
    AudioProcessorValueTreeState::ParameterLayout layout;

    auto deg = [] (float v, int) { return String (v, 1) + juce::String::fromUTF8 ("\xc2\xb0"); };
    auto db  = [] (float v, int) { return v <= -60.0f ? String ("-inf") : String (v, 1) + " dB"; };

    // Positions initiales : cercle paire avant pour 16 canaux (remplacées par la disposition par défaut)
    float az[maxSources], el[maxSources];
    BinauraliserProcessor::layoutAngles (Layout::circleFrontPair, AudioChannelSet::discreteChannels (2), 2, az, el);

    for (int i = 0; i < maxSources; ++i)
    {
        const String n (i + 1);
        const float defAz = i < 2 ? az[i] : 0.0f;
        auto group = std::make_unique<AudioProcessorParameterGroup> ("src" + n, "Source " + n, " | ");
        group->addChild (std::make_unique<AudioParameterFloat> (ParameterID { ParamID::az (i), 1 }, "Azimut " + n,
                                                                NormalisableRange<float> (-180.0f, 180.0f, 0.1f), defAz,
                                                                AudioParameterFloatAttributes().withStringFromValueFunction (deg)));
        group->addChild (std::make_unique<AudioParameterFloat> (ParameterID { ParamID::el (i), 1 }, juce::String::fromUTF8 ("\xc3\x89l\xc3\xa9vation ") + n,
                                                                NormalisableRange<float> (-90.0f, 90.0f, 0.1f), 0.0f,
                                                                AudioParameterFloatAttributes().withStringFromValueFunction (deg)));
        group->addChild (std::make_unique<AudioParameterFloat> (ParameterID { ParamID::gain (i), 1 }, "Gain " + n,
                                                                NormalisableRange<float> (-60.0f, 12.0f, 0.1f), 0.0f,
                                                                AudioParameterFloatAttributes().withStringFromValueFunction (db)));
        layout.add (std::move (group));
    }

    layout.add (std::make_unique<AudioParameterFloat> (ParameterID { ParamID::rotation, 1 }, juce::String::fromUTF8 ("Rotation sc\xc3\xa8ne"),
                                                       NormalisableRange<float> (-180.0f, 180.0f, 0.1f), 0.0f,
                                                       AudioParameterFloatAttributes().withStringFromValueFunction (deg)));
    layout.add (std::make_unique<AudioParameterFloat> (ParameterID { ParamID::master, 1 }, "Master",
                                                       NormalisableRange<float> (-60.0f, 12.0f, 0.1f), 0.0f,
                                                       AudioParameterFloatAttributes().withStringFromValueFunction (db)));
    return layout;
}

//==============================================================================
bool BinauraliserProcessor::isBusesLayoutSupported (const BusesLayout& layouts) const
{
    const auto in  = layouts.getMainInputChannelSet();
    const auto out = layouts.getMainOutputChannelSet();
    if (in.isDisabled() || out.isDisabled())
        return false;
    if (in.size() < 1 || in.size() > maxSources)
        return false;
    // Sortie stéréo (cas normal), ou même largeur que l'entrée pour les hôtes
    // qui l'imposent : le binaural est alors sur les canaux 1-2, les autres sont muets.
    return out.size() == 2 || out.size() == in.size();
}

void BinauraliserProcessor::numChannelsChanged()
{
    numSources = juce::jlimit (1, maxSources, getTotalNumInputChannels());
    ensureDefaultLayout();
}

void BinauraliserProcessor::ensureDefaultLayout()
{
    const int n = juce::jlimit (1, maxSources, getTotalNumInputChannels());
    if (n == layoutChannels)
        return;

    if (juce::MessageManager::existsAndIsCurrentThread())
    {
        applyLayout (getLayout(), n);
    }
    else
    {
        pendingLayoutFor = n;
        triggerAsyncUpdate();
    }
}

void BinauraliserProcessor::handleAsyncUpdate()
{
    const int n = pendingLayoutFor.exchange (0);
    if (n > 0 && n != layoutChannels)
        applyLayout (getLayout(), n);
}

void BinauraliserProcessor::prepareToPlay (double sampleRate, int)
{
    sr = sampleRate;
    numSources = juce::jlimit (1, maxSources, getTotalNumInputChannels());

    if (hrtfSource == nullptr)
        hrtfSource = HrtfSource::builtInKU100();

    bool needBuild;
    {
        const juce::SpinLock::ScopedLockType sl (hrtfLock);
        needBuild = (hrtf == nullptr || ! juce::exactlyEqual (hrtf->sampleRate, sampleRate));
    }
    if (needBuild)
        rebuildHrtf (sampleRate);

    for (auto& r : renderers)
        r.prepare (sampleRate, maxChunk);

    work.setSize (maxSources + 2, maxChunk, false, true, false);
    masterGain.reset (sampleRate, 0.02);
    masterGain.setCurrentAndTargetValue (juce::Decibels::decibelsToGain (pMaster->load(), -60.0f));

    // Le retard fractionnaire intégré aux filtres impose un retard fixe de quelques échantillons
    setLatencySamples (SourceRenderer::fdCentre);
    ensureDefaultLayout();
}

void BinauraliserProcessor::processBlock (juce::AudioBuffer<float>& buffer, juce::MidiBuffer&)
{
    juce::ScopedNoDenormals noDenormals;

    const int n    = buffer.getNumSamples();
    const int nIn  = juce::jmin (maxSources, getTotalNumInputChannels(), buffer.getNumChannels());
    const int nOut = juce::jmin (getTotalNumOutputChannels(), buffer.getNumChannels());
    numSources = juce::jmax (1, nIn);

    const HrtfSet* set = nullptr;
    {
        const juce::SpinLock::ScopedTryLockType tl (hrtfLock);
        if (tl.isLocked() && hrtf != nullptr && juce::exactlyEqual (hrtf->sampleRate, sr))
            set = hrtf.get();
    }

    if (set == nullptr || n == 0 || work.getNumSamples() < maxChunk)
    {
        if (set == nullptr)
            for (int c = 0; c < buffer.getNumChannels(); ++c)
                buffer.clear (c, 0, n);
        return;
    }

    for (int i = 0; i < nIn; ++i)
    {
        const float pk = buffer.getMagnitude (i, 0, n);
        auto& p = inPeak[(size_t) i];
        if (pk > p.load (std::memory_order_relaxed)) p.store (pk, std::memory_order_relaxed);
    }

    const float rot = pRotation->load();
    masterGain.setTargetValue (juce::Decibels::decibelsToGain (pMaster->load(), -60.0f));

    float* accL = work.getWritePointer (maxSources);
    float* accR = work.getWritePointer (maxSources + 1);

    for (int off = 0; off < n; off += maxChunk)
    {
        const int m = juce::jmin (maxChunk, n - off);

        for (int i = 0; i < nIn; ++i)
            work.copyFrom (i, 0, buffer, i, off, m);

        juce::FloatVectorOperations::clear (accL, m);
        juce::FloatVectorOperations::clear (accR, m);

        for (int i = 0; i < nIn; ++i)
        {
            const float gDb = pGain[(size_t) i]->load();
            const float g = gDb <= -60.0f ? 0.0f : juce::Decibels::decibelsToGain (gDb);
            renderers[(size_t) i].process (*set, work.getReadPointer (i), m,
                                           wrapAngle (pAz[(size_t) i]->load() + rot), pEl[(size_t) i]->load(), g,
                                           accL, accR);
        }

        for (int i = 0; i < m; ++i)
        {
            const float g = masterGain.getNextValue();
            accL[i] *= g;
            accR[i] *= g;
        }

        if (nOut >= 2)
        {
            buffer.copyFrom (0, off, accL, m);
            buffer.copyFrom (1, off, accR, m);
        }
        else if (nOut == 1)
        {
            buffer.copyFrom (0, off, accL, m, 0.5f);
            buffer.addFrom  (0, off, accR, m, 0.5f);
        }
    }

    for (int c = 2; c < buffer.getNumChannels(); ++c)
        buffer.clear (c, 0, n);

    for (int c = 0; c < juce::jmin (2, nOut); ++c)
    {
        const float pk = buffer.getMagnitude (c, 0, n);
        auto& p = outPeak[(size_t) c];
        if (pk > p.load (std::memory_order_relaxed)) p.store (pk, std::memory_order_relaxed);
    }
}

//==============================================================================
juce::String BinauraliserProcessor::channelName (int index) const
{
    juce::String s (index + 1);
    if (auto* bus = getBus (true, 0))
    {
        const auto layout = bus->getCurrentLayout();
        if (! layout.isDiscreteLayout() && index < layout.size())
        {
            const auto abbr = juce::AudioChannelSet::getAbbreviatedChannelTypeName (layout.getTypeOfChannel (index));
            if (abbr.isNotEmpty())
                s << " " << abbr;
        }
    }
    return s;
}

void BinauraliserProcessor::layoutAngles (Layout mode, const juce::AudioChannelSet& set, int n, float* az, float* el)
{
    for (int i = 0; i < n; ++i) { az[i] = 0.0f; el[i] = 0.0f; }
    if (n <= 1)
        return;

    if (n == 2 && mode != Layout::busFormat)
    {
        az[0] = 30.0f; az[1] = -30.0f;
        return;
    }

    const float step = 360.0f / (float) n;
    auto circlePair = [&] { for (int i = 0; i < n; ++i) az[i] = wrapAngle (step * 0.5f - step * (float) i); };

    switch (mode)
    {
        case Layout::circleFrontPair:
            circlePair();
            break;

        case Layout::circleFrontCentre:
            for (int i = 0; i < n; ++i) az[i] = wrapAngle (-step * (float) i);
            break;

        case Layout::pairs:
        {
            const int pairsCount = n / 2;
            const float pstep = 180.0f / ((float) pairsCount + ((n % 2) ? 0.5f : 0.0f));
            for (int i = 0; i < n; ++i)
            {
                const int p = i / 2;
                if (p >= pairsCount) { az[i] = 180.0f; continue; }
                const float a = pstep * 0.5f + pstep * (float) p;
                az[i] = (i % 2 == 0) ? a : -a;
            }
            break;
        }

        case Layout::busFormat:
        {
            circlePair();
            if (set.isDiscreteLayout() || set.size() != n)
            {
                if (n == 2) { az[0] = 30.0f; az[1] = -30.0f; }
                break;
            }
            using CT = juce::AudioChannelSet::ChannelType;
            JUCE_BEGIN_IGNORE_WARNINGS_GCC_LIKE ("-Wswitch-enum")
            for (int i = 0; i < n; ++i)
            {
                float a = az[i], e = 0.0f;
                switch (set.getTypeOfChannel (i))
                {
                    case CT::left:               a = 30.0f;   break;
                    case CT::right:              a = -30.0f;  break;
                    case CT::centre:             a = 0.0f;    break;
                    case CT::LFE: case CT::LFE2: a = 0.0f;    e = -30.0f; break;
                    case CT::leftSurround:       a = 110.0f;  break;
                    case CT::rightSurround:      a = -110.0f; break;
                    case CT::leftCentre:         a = 15.0f;   break;
                    case CT::rightCentre:        a = -15.0f;  break;
                    case CT::centreSurround:     a = 180.0f;  break;
                    case CT::leftSurroundSide:   a = 90.0f;   break;
                    case CT::rightSurroundSide:  a = -90.0f;  break;
                    case CT::leftSurroundRear:   a = 150.0f;  break;
                    case CT::rightSurroundRear:  a = -150.0f; break;
                    case CT::wideLeft:           a = 60.0f;   break;
                    case CT::wideRight:          a = -60.0f;  break;
                    case CT::topMiddle:          a = 0.0f;    e = 90.0f; break;
                    case CT::topFrontLeft:       a = 30.0f;   e = 45.0f; break;
                    case CT::topFrontCentre:     a = 0.0f;    e = 45.0f; break;
                    case CT::topFrontRight:      a = -30.0f;  e = 45.0f; break;
                    case CT::topRearLeft:        a = 135.0f;  e = 45.0f; break;
                    case CT::topRearCentre:      a = 180.0f;  e = 45.0f; break;
                    case CT::topRearRight:       a = -135.0f; e = 45.0f; break;
                    case CT::topSideLeft:        a = 90.0f;   e = 45.0f; break;
                    case CT::topSideRight:       a = -90.0f;  e = 45.0f; break;
                    default: break;
                }
                az[i] = a;
                el[i] = e;
            }
            JUCE_END_IGNORE_WARNINGS_GCC_LIKE
            break;
        }
    }
}

void BinauraliserProcessor::applyLayout (Layout mode, int n)
{
    n = juce::jlimit (1, maxSources, n);
    float az[maxSources], el[maxSources];
    juce::AudioChannelSet set = juce::AudioChannelSet::discreteChannels (n);
    if (auto* bus = getBus (true, 0))
        set = bus->getCurrentLayout();
    layoutAngles (mode, set, n, az, el);

    for (int i = 0; i < n; ++i)
        setSourcePosition (i, az[i], el[i]);

    layoutMode = (int) mode;
    layoutChannels = n;
    ++uiStamp;
}

void BinauraliserProcessor::setSourcePosition (int i, float az, float el)
{
    if (auto* p = apvts.getParameter (ParamID::az (i)))
        p->setValueNotifyingHost (p->convertTo0to1 (wrapAngle (az)));
    if (auto* p = apvts.getParameter (ParamID::el (i)))
        p->setValueNotifyingHost (p->convertTo0to1 (juce::jlimit (-90.0f, 90.0f, el)));
}

//==============================================================================
void BinauraliserProcessor::rebuildHrtf (double sampleRate)
{
    auto src = hrtfSource;
    if (src == nullptr)
        return;
    auto set = prepareHrtf (*src, sampleRate);
    {
        const juce::SpinLock::ScopedLockType sl (hrtfLock);
        if (hrtf != nullptr)
            retired.push_back (hrtf);
        hrtf = set;
    }
    // Les anciens jeux ne sont détruits qu'au prochain changement : le thread audio
    // a eu largement le temps d'adopter le nouveau (il n'en garde aucune référence
    // au-delà d'un bloc).
    if (retired.size() > 1)
        retired.erase (retired.begin(), retired.end() - 1);
}

void BinauraliserProcessor::setHrtfSource (std::shared_ptr<HrtfSource> src, const juce::File& file)
{
    {
        const juce::ScopedLock sl (infoLock);
        hrtfSource = std::move (src);
        sofaFile = file;
    }
    if (sr > 0.0)
        rebuildHrtf (sr);
    ++uiStamp;
}

bool BinauraliserProcessor::loadSofa (const juce::File& f, juce::String& error)
{
    auto src = HrtfSource::fromSofaFile (f, error);
    if (src == nullptr)
        return false;
    setHrtfSource (src, f);
    return true;
}

void BinauraliserProcessor::useBuiltInHrtf()
{
    setHrtfSource (HrtfSource::builtInKU100(), {});
}

juce::String BinauraliserProcessor::getHrtfName() const
{
    const juce::ScopedLock sl (infoLock);
    if (hrtfSource == nullptr) return {};
    return hrtfSource->name + " - " + juce::String (hrtfSource->numDirs) + " directions, "
         + juce::String (hrtfSource->sampleRate / 1000.0, 1) + " kHz";
}

juce::File BinauraliserProcessor::getSofaFile() const
{
    const juce::ScopedLock sl (infoLock);
    return sofaFile;
}

//==============================================================================
void BinauraliserProcessor::getStateInformation (juce::MemoryBlock& destData)
{
    juce::ValueTree root ("BINAURALISER");
    root.setProperty ("version", 1, nullptr);
    root.setProperty ("layoutChannels", layoutChannels, nullptr);
    root.setProperty ("layoutMode", layoutMode.load(), nullptr);
    root.setProperty ("sofa", getSofaFile().getFullPathName(), nullptr);
    root.appendChild (apvts.copyState(), nullptr);
    if (auto xml = root.createXml())
        copyXmlToBinary (*xml, destData);
}

void BinauraliserProcessor::setStateInformation (const void* data, int sizeInBytes)
{
    auto xml = getXmlFromBinary (data, sizeInBytes);
    if (xml == nullptr)
        return;
    auto root = juce::ValueTree::fromXml (*xml);
    if (! root.hasType ("BINAURALISER"))
        return;

    auto params = root.getChildWithName (apvts.state.getType());
    if (params.isValid())
        apvts.replaceState (params);

    layoutMode = juce::jlimit (0, 3, (int) root.getProperty ("layoutMode", 0));
    layoutChannels = (int) root.getProperty ("layoutChannels", 0);

    const juce::String path = root.getProperty ("sofa").toString();
    juce::String err;
    if (path.isNotEmpty() && juce::File::isAbsolutePath (path) && juce::File (path).existsAsFile())
    {
        if (! loadSofa (juce::File (path), err))
            useBuiltInHrtf();
    }
    else if (getSofaFile() != juce::File())
    {
        useBuiltInHrtf();
    }
    ++uiStamp;
}

//==============================================================================
juce::AudioProcessorEditor* BinauraliserProcessor::createEditor()
{
    return new BinauraliserEditor (*this);
}

juce::AudioProcessor* JUCE_CALLTYPE createPluginFilter()
{
    return new BinauraliserProcessor();
}
