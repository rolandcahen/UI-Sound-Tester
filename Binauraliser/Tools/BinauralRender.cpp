// Rendu hors ligne d'un fichier multicanal en binaural, avec exactement le même
// moteur que le plug-in.
//
//   BinauralRender entree.wav sortie.wav [options]
//
//   --layout pair|centre|pairs|bus   disposition par défaut (pair = cercle, paire avant)
//   --az  a1,a2,...                  azimuts en degrés (+ = gauche), remplacent la disposition
//   --el  e1,e2,...                  élévations en degrés
//   --gain g1,g2,...                 gains par source en dB
//   --dist d1,d2,...                 distances en mètres (défaut 3 m)
//   --floor dB,hauteur,absorption    réflexion du sol : niveau, hauteur des oreilles (m), absorption des aigus (%) ; --floor off
//   --ceiling dB,hauteur,absorption  réflexion du plafond : niveau, hauteur au-dessus des oreilles (m), absorption (%)
//   --rotation deg                   rotation de toute la scène
//   --master dB                      gain de sortie
//   --sofa fichier.sofa              autre HRTF que le KU100 par défaut
//   --float                          écrit en 32 bits flottants (sinon 24 bits, normalisé si saturation)

#include "../Source/PluginProcessor.h"
#include <juce_audio_formats/juce_audio_formats.h>
#include <cstdio>

static void setParam (BinauraliserProcessor& p, const juce::String& id, float v)
{
    auto* prm = p.apvts.getParameter (id);
    prm->setValueNotifyingHost (prm->convertTo0to1 (v));
}

static juce::Array<float> parseList (const juce::String& s)
{
    juce::Array<float> r;
    for (auto& t : juce::StringArray::fromTokens (s, ",;", ""))
        if (t.trim().isNotEmpty()) r.add (t.trim().getFloatValue());
    return r;
}

int main (int argc, char** argv)
{
    juce::ScopedJuceInitialiser_GUI init;
    juce::StringArray args;
    for (int i = 1; i < argc; ++i) args.add (juce::String::fromUTF8 (argv[i]));

    if (args.size() < 2)
    {
        std::printf ("usage : BinauralRender entree.wav sortie.wav [--layout pair|centre|pairs|bus] [--az ...] [--el ...]\n"
                     "        [--gain ...] [--rotation deg] [--master dB] [--sofa f.sofa] [--float]\n");
        return 1;
    }

    const juce::File inFile  = juce::File::getCurrentWorkingDirectory().getChildFile (args[0]);
    const juce::File outFile = juce::File::getCurrentWorkingDirectory().getChildFile (args[1]);
    auto opt = [&] (const char* name) -> juce::String
    {
        const int i = args.indexOf (name);
        return (i >= 0 && i + 1 < args.size()) ? args[i + 1] : juce::String();
    };

    juce::AudioFormatManager fm;
    fm.registerBasicFormats();
    std::unique_ptr<juce::AudioFormatReader> reader (fm.createReaderFor (inFile));
    if (reader == nullptr)
    {
        std::printf ("Impossible de lire %s\n", inFile.getFullPathName().toRawUTF8());
        return 1;
    }

    const int nCh = (int) reader->numChannels;
    const double sr = reader->sampleRate;
    const auto len = (int) reader->lengthInSamples;
    if (nCh < 1 || nCh > bn::maxSources)
    {
        std::printf ("%d canaux : le plug-in en accepte de 1 a %d\n", nCh, bn::maxSources);
        return 1;
    }

    BinauraliserProcessor p;
    juce::AudioProcessor::BusesLayout l;
    l.inputBuses.add (nCh == 2 ? juce::AudioChannelSet::stereo() : juce::AudioChannelSet::discreteChannels (nCh));
    l.outputBuses.add (juce::AudioChannelSet::stereo());
    p.setBusesLayout (l);

    if (auto sofa = opt ("--sofa"); sofa.isNotEmpty())
    {
        juce::String err;
        if (! p.loadSofa (juce::File::getCurrentWorkingDirectory().getChildFile (sofa), err))
        {
            std::printf ("SOFA illisible : %s\n", err.toRawUTF8());
            return 1;
        }
    }

    const int block = 512;
    p.prepareToPlay (sr, block);

    const juce::String lay = opt ("--layout");
    bn::Layout mode = bn::Layout::circleFrontPair;
    if (lay == "centre") mode = bn::Layout::circleFrontCentre;
    else if (lay == "pairs") mode = bn::Layout::pairs;
    else if (lay == "bus") mode = bn::Layout::busFormat;
    p.applyLayout (mode, nCh);

    const auto az = parseList (opt ("--az")), el = parseList (opt ("--el")), gn = parseList (opt ("--gain")), ds = parseList (opt ("--dist"));
    auto surface = [&] (const char* name, const char* gainId, const char* heightId, const char* dampId)
    {
        const auto v = opt (name);
        if (v.isEmpty()) return;
        if (v == "off") { setParam (p, gainId, -60.0f); return; }
        const auto l = parseList (v);
        if (l.size() > 0) setParam (p, gainId, l[0]);
        if (l.size() > 1) setParam (p, heightId, l[1]);
        if (l.size() > 2) setParam (p, dampId, l[2]);
    };
    surface ("--floor", "floorGain", "floorHeight", "floorDamp");
    surface ("--ceiling", "ceilGain", "ceilHeight", "ceilDamp");
    for (int i = 0; i < nCh; ++i)
    {
        if (i < az.size()) setParam (p, "az" + juce::String (i + 1), az[i]);
        if (i < el.size()) setParam (p, "el" + juce::String (i + 1), el[i]);
        if (i < gn.size()) setParam (p, "gain" + juce::String (i + 1), gn[i]);
        if (i < ds.size()) setParam (p, "dist" + juce::String (i + 1), ds[i]);
    }
    if (auto r = opt ("--rotation"); r.isNotEmpty()) setParam (p, "rotation", r.getFloatValue());
    if (auto m = opt ("--master"); m.isNotEmpty())   setParam (p, "master", m.getFloatValue());
    p.prepareToPlay (sr, block);   // positions prises en compte dès le premier échantillon

    std::printf ("%s : %d canaux, %.1f kHz, %.2f s\nHRTF : %s\n", inFile.getFileName().toRawUTF8(), nCh, sr / 1000.0,
                 len / sr, p.getHrtfName().toRawUTF8());
    std::printf ("Sol : %.1f dB, oreilles a %.2f m, absorption %.0f %%   Plafond : %.1f dB, %.2f m au-dessus des oreilles, absorption %.0f %%\n",
                 p.apvts.getRawParameterValue ("floorGain")->load(), p.apvts.getRawParameterValue ("floorHeight")->load(),
                 p.apvts.getRawParameterValue ("floorDamp")->load(),
                 p.apvts.getRawParameterValue ("ceilGain")->load(), p.apvts.getRawParameterValue ("ceilHeight")->load(),
                 p.apvts.getRawParameterValue ("ceilDamp")->load());
    for (int i = 0; i < nCh; ++i)
        std::printf ("  source %2d : az %7.1f   el %5.1f   dist %5.2f m   gain %5.1f dB\n", i + 1,
                     p.apvts.getRawParameterValue ("az" + juce::String (i + 1))->load(),
                     p.apvts.getRawParameterValue ("el" + juce::String (i + 1))->load(),
                     p.apvts.getRawParameterValue ("dist" + juce::String (i + 1))->load(),
                     p.apvts.getRawParameterValue ("gain" + juce::String (i + 1))->load());

    const int tail = (int) (sr * 0.3);
    const int total = len + tail;
    juce::AudioBuffer<float> out (2, total);
    juce::AudioBuffer<float> buf (juce::jmax (2, nCh), block);
    juce::MidiBuffer midi;

    for (int pos = 0; pos < total; pos += block)
    {
        const int n = juce::jmin (block, total - pos);
        buf.setSize (juce::jmax (2, nCh), n, false, false, true);
        buf.clear();
        if (pos < len)
            reader->read (&buf, 0, juce::jmin (n, len - pos), pos, true, true);
        p.processBlock (buf, midi);
        out.copyFrom (0, pos, buf, 0, 0, n);
        out.copyFrom (1, pos, buf, 1, 0, n);
    }

    const float peak = out.getMagnitude (0, total);
    const bool asFloat = args.contains ("--float");
    float gain = 1.0f;
    if (! asFloat && peak > 0.989f)
    {
        gain = 0.891f / peak;   // -1 dBFS
        out.applyGain (gain);
    }
    std::printf ("Crete : %.2f dBFS%s\n", juce::Decibels::gainToDecibels (peak),
                 gain != 1.0f ? juce::String::formatted (" -> normalise a -1 dBFS (%.2f dB)", juce::Decibels::gainToDecibels (gain)).toRawUTF8() : "");

    outFile.deleteFile();
    juce::WavAudioFormat wav;
    std::unique_ptr<juce::OutputStream> os (outFile.createOutputStream());
    auto writer = wav.createWriterFor (os, juce::AudioFormatWriterOptions().withSampleRate (sr).withNumChannels (2)
                                                                           .withBitsPerSample (asFloat ? 32 : 24)
                                                                           .withSampleFormat (asFloat ? juce::AudioFormatWriterOptions::SampleFormat::floatingPoint
                                                                                                      : juce::AudioFormatWriterOptions::SampleFormat::integral));
    if (writer == nullptr || ! writer->writeFromAudioSampleBuffer (out, 0, total))
    {
        std::printf ("Ecriture impossible : %s\n", outFile.getFullPathName().toRawUTF8());
        return 1;
    }
    writer.reset();
    std::printf ("Ecrit : %s\n", outFile.getFullPathName().toRawUTF8());
    return 0;
}
