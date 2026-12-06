#include "../Source/PluginProcessor.h"
#include <juce_dsp/juce_dsp.h>
#include <cstdio>

static int fails = 0;
static void check (bool ok, const juce::String& what)
{
    std::printf ("%s  %s\n", ok ? "OK  " : "FAIL", what.toRawUTF8());
    if (! ok) ++fails;
}

static void setParam (BinauraliserProcessor& p, const juce::String& id, float v)
{
    auto* prm = p.apvts.getParameter (id);
    prm->setValueNotifyingHost (prm->convertTo0to1 (v));
}

static double energy (const float* x, int n) { double e = 0; for (int i = 0; i < n; ++i) e += (double) x[i] * x[i]; return e; }

// Retard (en échantillons) de b par rapport à a, par intercorrélation
static int lagOf (const float* a, const float* b, int n, int maxLag)
{
    int best = 0; double bestV = -1e30;
    for (int l = -maxLag; l <= maxLag; ++l)
    {
        double s = 0;
        for (int i = 0; i < n; ++i) { const int j = i + l; if (j >= 0 && j < n) s += (double) a[i] * b[j]; }
        if (s > bestV) { bestV = s; best = l; }
    }
    return best;
}

// Réponse impulsionnelle binaurale d'une source mono placée en (az, el)
static void impulse (double sr, float az, float el, juce::AudioBuffer<float>& out,
                     float dist = 3.0f, float floorDb = -60.0f, float floorH = 1.5f, float ceilDb = -60.0f, float ceilH = 1.5f,
                     int len = 1024, float floorDamp = 0.0f)
{
    BinauraliserProcessor p;
    juce::AudioProcessor::BusesLayout l;
    l.inputBuses.add (juce::AudioChannelSet::mono());
    l.outputBuses.add (juce::AudioChannelSet::stereo());
    p.setBusesLayout (l);
    p.prepareToPlay (sr, 512);
    setParam (p, "az1", az);
    setParam (p, "el1", el);
    setParam (p, "dist1", dist);
    setParam (p, "floorGain", floorDb);
    setParam (p, "floorHeight", floorH);
    setParam (p, "ceilGain", ceilDb);
    setParam (p, "ceilHeight", ceilH);
    setParam (p, "floorDamp", floorDamp);
    setParam (p, "ceilDamp", 0.0f);
    juce::AudioBuffer<float> buf (2, len);
    buf.clear();
    buf.setSample (0, 0, 1.0f);
    juce::MidiBuffer midi;
    p.processBlock (buf, midi);
    out.makeCopyOf (buf);
}

int main()
{
    juce::ScopedJuceInitialiser_GUI init;

    // 1. HRTF embarquée
    auto src = bn::HrtfSource::builtInKU100();
    check (src != nullptr && src->numDirs == 4050 && src->length == 128 && src->sampleRate == 48000.0,
           "HRTF KU100 embarquee : " + juce::String (src ? src->numDirs : 0) + " directions");

    const auto t0 = juce::Time::getMillisecondCounterHiRes();
    auto set48 = bn::prepareHrtf (*src, 48000.0);
    const auto t1 = juce::Time::getMillisecondCounterHiRes();
    auto set96 = bn::prepareHrtf (*src, 96000.0);
    const auto t2 = juce::Time::getMillisecondCounterHiRes();
    std::printf ("      preparation 48 kHz : %.0f ms, 96 kHz : %.0f ms ; ITD max %.1f / %.1f echantillons\n",
                 t1 - t0, t2 - t1, set48->maxDelay, set96->maxDelay);
    check (set48->length == 128 && set96->length == 256, "longueur des filtres 128 @48k / 256 @96k");
    check (set48->maxDelay > 25.0f && set48->maxDelay < 40.0f, "ITD maximal plausible (~0,6-0,8 ms)");

    // 2. Latéralisation à 48 et 96 kHz, 44,1 kHz
    for (double sr : { 44100.0, 48000.0, 96000.0 })
    {
        const juce::String tag = " @" + juce::String (sr / 1000.0, 1) + "k";
        juce::AudioBuffer<float> b;

        impulse (sr, 90.0f, 0.0f, b);
        const double eL = energy (b.getReadPointer (0), 1024), eR = energy (b.getReadPointer (1), 1024);
        const int lag = lagOf (b.getReadPointer (0), b.getReadPointer (1), 1024, (int) (sr * 0.0015));
        const double itdMs = 1000.0 * lag / sr;
        check (10.0 * std::log10 (eL / eR) > 6.0, "source a +90 (gauche) : oreille gauche plus forte de "
                                                   + juce::String (10.0 * std::log10 (eL / eR), 1) + " dB" + tag);
        check (itdMs > 0.5 && itdMs < 0.9, "source a +90 : oreille droite en retard de " + juce::String (itdMs, 3) + " ms" + tag);

        impulse (sr, -90.0f, 0.0f, b);
        const double eL2 = energy (b.getReadPointer (0), 1024), eR2 = energy (b.getReadPointer (1), 1024);
        check (10.0 * std::log10 (eR2 / eL2) > 6.0, "source a -90 (droite) : oreille droite plus forte" + tag);

        impulse (sr, 0.0f, 0.0f, b);
        const double eL3 = energy (b.getReadPointer (0), 1024), eR3 = energy (b.getReadPointer (1), 1024);
        check (std::abs (10.0 * std::log10 (eL3 / eR3)) < 1.5, "source frontale : equilibre L/R ("
                                                                + juce::String (10.0 * std::log10 (eL3 / eR3), 2) + " dB)" + tag);
        check (std::abs (10.0 * std::log10 (0.5 * (eL3 + eR3))) < 1.0, "source frontale : gain ~0 dB" + tag);
    }

    // 2b. Distance et premières réflexions (48 kHz)
    {
        juce::AudioBuffer<float> a, b;
        impulse (48000.0, 0.0f, 0.0f, a, 3.0f);
        impulse (48000.0, 0.0f, 0.0f, b, 1.5f);
        const double ea = energy (a.getReadPointer (0), 1024), eb = energy (b.getReadPointer (0), 1024);
        check (std::abs (10.0 * std::log10 (eb / ea) - 6.02) < 0.1, "distance 1,5 m au lieu de 3 m : +"
                                                                    + juce::String (10.0 * std::log10 (eb / ea), 2) + " dB (loi en 1/r)");

        // Source devant à 3 m, oreilles à 1,5 m du sol, sol à 0 dB : image à sqrt(3² + 3²) = 4,243 m
        const int n = 4096;
        juce::AudioBuffer<float> d, f, c;
        impulse (48000.0, 0.0f, 0.0f, d, 3.0f, -60.0f, 1.5f, -60.0f, 1.5f, n);
        impulse (48000.0, 0.0f, 0.0f, f, 3.0f, 0.0f, 1.5f, -60.0f, 1.5f, n);
        impulse (48000.0, 0.0f, 0.0f, c, 3.0f, -60.0f, 1.5f, -6.0f, 1.0f, n);
        juce::AudioBuffer<float> rf (2, n), rc (2, n);
        for (int e = 0; e < 2; ++e)
        {
            rf.copyFrom (e, 0, f, e, 0, n); rf.addFrom (e, 0, d, e, 0, n, -1.0f);
            rc.copyFrom (e, 0, c, e, 0, n); rc.addFrom (e, 0, d, e, 0, n, -1.0f);
        }
        auto onset = [] (const float* x, int len) { float pk = 0; for (int i = 0; i < len; ++i) pk = juce::jmax (pk, std::abs (x[i]));
                                                    for (int i = 0; i < len; ++i) if (std::abs (x[i]) > 0.3f * pk) return i; return -1; };
        const double rImgF = std::sqrt (9.0 + 9.0);
        const int expF = (int) std::lround ((rImgF - 3.0) / 343.0 * 48000.0);
        const int gotF = onset (rf.getReadPointer (0), n) - onset (d.getReadPointer (0), n);
        check (std::abs (gotF - expF) <= 3, "reflexion du sol : retard " + juce::String (gotF) + " ech. (attendu ~" + juce::String (expF) + ")");
        const double ratioF = 10.0 * std::log10 ((energy (rf.getReadPointer (0), n) + energy (rf.getReadPointer (1), n))
                                                / (energy (d.getReadPointer (0), n) + energy (d.getReadPointer (1), n)));
        check (ratioF < -1.0 && ratioF > -10.0, "reflexion du sol : niveau " + juce::String (ratioF, 1) + " dB par rapport au direct (1/r : "
                                                  + juce::String (20.0 * std::log10 (3.0 / rImgF), 1) + " dB + filtrage HRTF en elevation)");

        // Plafond 1 m au-dessus des oreilles, -6 dB : image à 2 m de haut -> sqrt(9 + 4)
        const double rImgC = std::sqrt (9.0 + 4.0);
        const int expC = (int) std::lround ((rImgC - 3.0) / 343.0 * 48000.0);
        const int gotC = onset (rc.getReadPointer (0), n) - onset (d.getReadPointer (0), n);
        check (std::abs (gotC - expC) <= 3, "reflexion du plafond : retard " + juce::String (gotC) + " ech. (attendu ~" + juce::String (expC) + ")");

        juce::AudioBuffer<float> both;
        impulse (48000.0, 0.0f, 0.0f, both, 3.0f, 0.0f, 1.5f, -6.0f, 1.0f, n);
        double diff = 0;
        for (int e = 0; e < 2; ++e)
            for (int i = 0; i < n; ++i)
                diff = juce::jmax (diff, (double) std::abs (both.getSample (e, i) - (d.getSample (e, i) + rf.getSample (e, i) + rc.getSample (e, i))));
        check (diff < 1.0e-4, "sol + plafond = somme des deux reflexions (pas de 2e reflexion)");

        // Absorption des aigus : 100 % (coupure 1 kHz) sur la réflexion du sol
        juce::AudioBuffer<float> fa, ra (2, n);
        impulse (48000.0, 0.0f, 0.0f, fa, 3.0f, 0.0f, 1.5f, -60.0f, 1.5f, n, 100.0f);
        for (int e = 0; e < 2; ++e) { ra.copyFrom (e, 0, fa, e, 0, n); ra.addFrom (e, 0, d, e, 0, n, -1.0f); }
        auto bandDb = [&] (const juce::AudioBuffer<float>& a, const juce::AudioBuffer<float>& b, double lo, double hi)
        {
            juce::dsp::FFT fft (12);
            std::vector<float> A (8192, 0.0f), B (8192, 0.0f);
            std::copy (a.getReadPointer (0), a.getReadPointer (0) + n, A.begin());
            std::copy (b.getReadPointer (0), b.getReadPointer (0) + n, B.begin());
            fft.performFrequencyOnlyForwardTransform (A.data());
            fft.performFrequencyOnlyForwardTransform (B.data());
            double ea = 0, eb = 0;
            for (int k = 0; k <= 2048; ++k)
            {
                const double f = k * 48000.0 / 4096.0;
                if (f >= lo && f < hi) { ea += (double) A[(size_t) k] * A[(size_t) k]; eb += (double) B[(size_t) k] * B[(size_t) k]; }
            }
            return 10.0 * std::log10 (ea / eb);
        };
        const double lowDiff = bandDb (ra, rf, 100.0, 400.0), highDiff = bandDb (ra, rf, 6000.0, 16000.0);
        check (std::abs (lowDiff) < 1.0 && highDiff < -12.0, "absorption des aigus 100 % : graves " + juce::String (lowDiff, 1)
                                                               + " dB, aigus 6-16 kHz " + juce::String (highDiff, 1) + " dB");
    }

    // 3. Disposition par défaut pour 8 canaux discrets (cercle, paire avant, sens horaire)
    {
        BinauraliserProcessor p;
        juce::AudioProcessor::BusesLayout l;
        l.inputBuses.add (juce::AudioChannelSet::discreteChannels (8));
        l.outputBuses.add (juce::AudioChannelSet::stereo());
        check (p.setBusesLayout (l), "layout 8 entrees -> stereo accepte");
        p.prepareToPlay (48000, 512);
        const float expect[8] = { 22.5f, -22.5f, -67.5f, -112.5f, -157.5f, 157.5f, 112.5f, 67.5f };
        bool ok = p.getNumSources() == 8;
        juce::String got;
        for (int i = 0; i < 8; ++i)
        {
            const float a = p.apvts.getRawParameterValue ("az" + juce::String (i + 1))->load();
            got << juce::String (a, 1) << " ";
            ok = ok && std::abs (a - expect[i]) < 0.06f;
        }
        check (ok, "8 sources autour de l'auditeur : " + got);

        // Sortie de même largeur que l'entrée (hôtes qui l'imposent)
        juce::AudioProcessor::BusesLayout l2;
        l2.inputBuses.add (juce::AudioChannelSet::discreteChannels (8));
        l2.outputBuses.add (juce::AudioChannelSet::discreteChannels (8));
        check (p.checkBusesLayoutSupported (l2), "layout 8 -> 8 accepte (binaural sur 1-2)");

        // 5.1 : angles standard
        BinauraliserProcessor q;
        juce::AudioProcessor::BusesLayout l3;
        l3.inputBuses.add (juce::AudioChannelSet::create5point1());
        l3.outputBuses.add (juce::AudioChannelSet::stereo());
        q.setBusesLayout (l3);
        q.prepareToPlay (48000, 512);
        q.applyLayout (bn::Layout::busFormat, 6);
        juce::String g51;
        for (int i = 0; i < 6; ++i) g51 << q.channelName (i) << "=" << juce::String (q.apvts.getRawParameterValue ("az" + juce::String (i + 1))->load(), 0) << " ";
        const auto c = juce::AudioChannelSet::create5point1();
        const int ls = c.getChannelIndexForType (juce::AudioChannelSet::leftSurround);
        check (std::abs (q.apvts.getRawParameterValue ("az" + juce::String (ls + 1))->load() - 110.0f) < 0.1f, "5.1 au format de la piste : " + g51);

        // 4. Rendu 8 canaux de bruit : pas de NaN, niveau raisonnable, mouvement sans clic
        juce::Random rnd (1);
        juce::AudioBuffer<float> buf (8, 300);   // bloc de taille irrégulière
        juce::MidiBuffer midi;
        float prevL = 0.0f, maxJump = 0.0f, peak = 0.0f;
        bool finite = true;
        for (int blk = 0; blk < 400; ++blk)
        {
            for (int ch = 0; ch < 8; ++ch)
                for (int s = 0; s < 300; ++s)
                    buf.setSample (ch, s, ch == 0 ? 0.25f * std::sin (0.02f * (float) (blk * 300 + s)) : 0.0f);
            // la source 1 tourne autour de la tête pendant le rendu
            setParam (p, "az1", -180.0f + 360.0f * (float) blk / 400.0f);
            p.processBlock (buf, midi);
            for (int s = 0; s < 300; ++s)
            {
                const float v = buf.getSample (0, s);
                finite = finite && std::isfinite (v);
                maxJump = juce::jmax (maxJump, std::abs (v - prevL));
                peak = juce::jmax (peak, std::abs (v));
                prevL = v;
            }
        }
        check (finite, "rendu fini (pas de NaN)");
        check (maxJump < 0.05f, "source en mouvement sans discontinuite (saut max " + juce::String (maxJump, 4) + ", crete " + juce::String (peak, 3) + ")");

        // 5. Sauvegarde / restauration
        setParam (p, "az3", 45.0f);
        setParam (p, "el3", 30.0f);
        juce::MemoryBlock mb;
        p.getStateInformation (mb);
        BinauraliserProcessor r;
        r.setBusesLayout (l);
        r.setStateInformation (mb.getData(), (int) mb.getSize());
        r.prepareToPlay (48000, 512);   // ne doit pas écraser les positions restaurées
        check (std::abs (r.apvts.getRawParameterValue ("az3")->load() - 45.0f) < 0.06f
               && std::abs (r.apvts.getRawParameterValue ("el3")->load() - 30.0f) < 0.06f,
               "etat sauve/restaure (positions conservees)");

        if (auto* ed = r.createEditor())
        {
            ed->setSize (1060, 760);
            r.setStateInformation (mb.getData(), (int) mb.getSize());
            auto img = ed->createComponentSnapshot (ed->getLocalBounds(), true, 1.0f);
            juce::File f (juce::File::getCurrentWorkingDirectory().getChildFile ("editor.png"));
            f.deleteFile();
            juce::FileOutputStream os (f);
            juce::PNGImageFormat().writeImageToStream (img, os);
            delete ed;
        }
    }

    std::printf (fails ? "\n%d ECHEC(S)\n" : "\nTOUS LES TESTS PASSENT\n", fails);
    return fails;
}
