#include "Hrtf.h"
#include <juce_dsp/juce_dsp.h>
#include <BinaryData.h>
#include <atomic>
#include <complex>
#include <thread>

extern "C"
{
   #include "mysofa.h"
}

namespace bn
{
//==============================================================================
int maxTapsFor (double sampleRate)
{
    // 256 échantillons à 48 kHz (5,3 ms) : largement assez pour des HRIR en champ libre
    const int n = (int) std::ceil (sampleRate * 256.0 / 48000.0);
    return (n + 3) & ~3;
}

int maxDelayFor (double sampleRate)
{
    return (int) std::ceil (sampleRate * 0.0025);   // 2,5 ms
}

//==============================================================================
static juce::String mysofaError (int err)
{
    switch (err)
    {
        case MYSOFA_INVALID_FORMAT:             return "format de fichier invalide";
        case MYSOFA_UNSUPPORTED_FORMAT:         return "format non pris en charge";
        case MYSOFA_NO_MEMORY:                  return "memoire insuffisante";
        case MYSOFA_READ_ERROR:                 return "erreur de lecture";
        case MYSOFA_INVALID_ATTRIBUTES:         return "attributs SOFA invalides (SimpleFreeFieldHRIR attendu)";
        case MYSOFA_INVALID_DIMENSIONS:         return "dimensions invalides";
        case MYSOFA_INVALID_COORDINATE_TYPE:    return "type de coordonnees invalide";
        case MYSOFA_ONLY_THE_SAME_SAMPLING_RATE_SUPPORTED: return "frequences d'echantillonnage multiples";
        default:                                return "erreur " + juce::String (err);
    }
}

static std::shared_ptr<HrtfSource> fromMysofa (MYSOFA_HRTF* h, const juce::String& name, juce::String& error)
{
    struct Guard { MYSOFA_HRTF* p; ~Guard() { if (p != nullptr) mysofa_free (p); } } guard { h };

    if (const int err = mysofa_check (h); err != MYSOFA_OK)
    {
        error = mysofaError (err);
        return nullptr;
    }
    if (h->R != 2 || h->N == 0 || h->M == 0 || h->C != 3)
    {
        error = "le fichier doit contenir des reponses pour 2 oreilles";
        return nullptr;
    }

    mysofa_tocartesian (h);

    auto s = std::make_shared<HrtfSource>();
    s->sampleRate = h->DataSamplingRate.elements > 0 ? (double) h->DataSamplingRate.values[0] : 48000.0;
    s->length     = (int) h->N;
    s->numDirs    = (int) h->M;
    s->name       = name;

    if (char* d = mysofa_getAttribute (h->attributes, (char*) "ListenerShortName"))
        s->description = juce::String::fromUTF8 (d);
    if (char* d = mysofa_getAttribute (h->attributes, (char*) "DatabaseName"))
        s->description = juce::String::fromUTF8 (d) + (s->description.isNotEmpty() ? " / " + s->description : juce::String());

    s->dirs.resize ((size_t) s->numDirs * 3);
    for (int m = 0; m < s->numDirs; ++m)
    {
        const float* p = h->SourcePosition.values + m * 3;
        const float len = std::sqrt (p[0] * p[0] + p[1] * p[1] + p[2] * p[2]);
        for (int k = 0; k < 3; ++k)
            s->dirs[(size_t) (m * 3 + k)] = len > 0.0f ? p[k] / len : (k == 0 ? 1.0f : 0.0f);
    }

    s->irs.assign (h->DataIR.values, h->DataIR.values + (size_t) s->numDirs * 2 * (size_t) s->length);

    s->extraDelay.assign ((size_t) s->numDirs * 2, 0.0f);
    if (h->DataDelay.elements == 2)
    {
        for (int m = 0; m < s->numDirs; ++m)
            for (int e = 0; e < 2; ++e)
                s->extraDelay[(size_t) (m * 2 + e)] = h->DataDelay.values[e];
    }
    else if (h->DataDelay.elements == (unsigned) (s->numDirs * 2))
    {
        std::copy (h->DataDelay.values, h->DataDelay.values + s->numDirs * 2, s->extraDelay.begin());
    }
    return s;
}

std::shared_ptr<HrtfSource> HrtfSource::fromSofaFile (const juce::File& f, juce::String& error)
{
    int err = 0;
    auto* h = mysofa_load (f.getFullPathName().toRawUTF8(), &err);
    if (h == nullptr)
    {
        error = mysofaError (err);
        return nullptr;
    }
    return fromMysofa (h, f.getFileNameWithoutExtension(), error);
}

std::shared_ptr<HrtfSource> HrtfSource::fromSofaMemory (const void* data, size_t size,
                                                        const juce::String& name, juce::String& error)
{
    int err = 0;
    auto* h = mysofa_load_data ((const char*) data, size, &err);
    if (h == nullptr)
    {
        error = mysofaError (err);
        return nullptr;
    }
    return fromMysofa (h, name, error);
}

std::shared_ptr<HrtfSource> HrtfSource::fromBinary (const void* data, size_t size, const juce::String& name)
{
    juce::MemoryInputStream in (data, size, false);
    char magic[4] = {};
    if (in.read (magic, 4) != 4 || std::memcmp (magic, "BNHR", 4) != 0 || in.readInt() != 1)
        return nullptr;

    auto s = std::make_shared<HrtfSource>();
    s->sampleRate = in.readDouble();
    s->numDirs    = in.readInt();
    s->length     = in.readInt();
    s->name       = name;
    if (s->numDirs <= 0 || s->length <= 0
        || (size_t) in.getNumBytesRemaining() != sizeof (float) * (size_t) s->numDirs * (3 + 2 * (size_t) s->length))
        return nullptr;

    s->dirs.resize ((size_t) s->numDirs * 3);
    s->irs.resize ((size_t) s->numDirs * 2 * (size_t) s->length);
    for (auto& v : s->dirs) v = in.readFloat();
    for (auto& v : s->irs)  v = in.readFloat();
    s->extraDelay.assign ((size_t) s->numDirs * 2, 0.0f);
    return s;
}

std::shared_ptr<HrtfSource> HrtfSource::builtInKU100()
{
    static std::shared_ptr<HrtfSource> cached = []
    {
        auto s = fromBinary (BinaryData::KU100_THK_4deg_hrir, (size_t) BinaryData::KU100_THK_4deg_hrirSize,
                             juce::String::fromUTF8 ("Neumann KU100 (TH K\xc3\xb6ln)"));
        jassert (s != nullptr);
        if (s != nullptr)
            s->description = "HRIR_FULL2DEG, B. Bernschuetz, TH Koeln - CC BY-SA 3.0";
        return s;
    }();
    return cached;
}

//==============================================================================
namespace
{
    double besselI0 (double x)
    {
        double sum = 1.0, term = 1.0;
        for (int k = 1; k < 40; ++k)
        {
            term *= (x / (2.0 * k)) * (x / (2.0 * k));
            sum += term;
            if (term < 1.0e-12 * sum) break;
        }
        return sum;
    }

    // Rééchantillonnage d'une réponse impulsionnelle par sinus cardinal fenêtré
    // (Kaiser), gain conservé. Le noyau est tabulé une fois pour toutes.
    struct Resampler
    {
        explicit Resampler (double r) : ratio (r), c (std::min (1.0, r)), halfWidth (16.0 / c)
        {
            const double beta = 8.0, i0b = besselI0 (beta);
            table.resize ((size_t) (halfWidth * res) + 2);
            for (size_t i = 0; i < table.size(); ++i)
            {
                const double u = (double) i / res;
                const double a = juce::MathConstants<double>::pi * c * u;
                const double sinc = u < 1.0e-12 ? 1.0 : std::sin (a) / a;
                const double q = juce::jmin (1.0, u / halfWidth);
                table[i] = (float) (c * sinc * besselI0 (beta * std::sqrt (1.0 - q * q)) / i0b / ratio);
            }
        }

        void process (const float* x, int n, float* y, int ny) const
        {
            for (int i = 0; i < ny; ++i)
            {
                const double t = (double) i / ratio;
                const int k0 = juce::jmax (0, (int) std::ceil (t - halfWidth));
                const int k1 = juce::jmin (n - 1, (int) std::floor (t + halfWidth));
                float sum = 0.0f;
                for (int k = k0; k <= k1; ++k)
                {
                    const double pos = std::abs (t - (double) k) * res;
                    const auto j = (size_t) pos;
                    if (j + 1 >= table.size()) continue;
                    const float f = (float) (pos - (double) j);
                    sum += x[k] * (table[j] + f * (table[j + 1] - table[j]));
                }
                y[i] = sum;
            }
        }

        double ratio, c, halfWidth;
        static constexpr double res = 512.0;
        std::vector<float> table;
    };

    // Instant d'arrivée : premier passage à -20 dB du pic (interpolé linéairement)
    float onsetOf (const float* h, int n)
    {
        float peak = 0.0f;
        for (int i = 0; i < n; ++i) peak = juce::jmax (peak, std::abs (h[i]));
        if (peak <= 0.0f) return 0.0f;
        const float thr = peak * 0.1f;
        for (int i = 0; i < n; ++i)
        {
            const float b = std::abs (h[i]);
            if (b >= thr)
            {
                if (i == 0) return 0.0f;
                const float a = std::abs (h[i - 1]);
                return (float) (i - 1) + (thr - a) / juce::jmax (1.0e-12f, b - a);
            }
        }
        return 0.0f;
    }

    // Conversion en phase minimale par le cepstre réel
    struct MinPhase
    {
        explicit MinPhase (int order) : fft (order), n (1 << order), a ((size_t) n), b ((size_t) n) {}

        void process (const float* in, int inLen, float* out, int outLen)
        {
            using C = std::complex<float>;
            for (int i = 0; i < n; ++i) a[(size_t) i] = C (i < inLen ? in[i] : 0.0f, 0.0f);
            fft.perform (a.data(), b.data(), false);

            float maxMag = 0.0f;
            for (auto& v : b) maxMag = juce::jmax (maxMag, std::abs (v));
            const float floorMag = juce::jmax (1.0e-20f, maxMag * 1.0e-5f);   // -100 dB
            for (int i = 0; i < n; ++i)
                a[(size_t) i] = C (std::log (juce::jmax (floorMag, std::abs (b[(size_t) i]))), 0.0f);

            fft.perform (a.data(), b.data(), true);          // cepstre réel

            const int half = n / 2;
            a[0] = C (b[0].real(), 0.0f);
            for (int i = 1; i < half; ++i) a[(size_t) i] = C (2.0f * b[(size_t) i].real(), 0.0f);
            a[(size_t) half] = C (b[(size_t) half].real(), 0.0f);
            for (int i = half + 1; i < n; ++i) a[(size_t) i] = C (0.0f, 0.0f);

            fft.perform (a.data(), b.data(), false);
            for (int i = 0; i < n; ++i) a[(size_t) i] = std::exp (b[(size_t) i]);
            fft.perform (a.data(), b.data(), true);

            for (int i = 0; i < outLen; ++i) out[i] = b[(size_t) i].real();

            // Petite fenêtre de sortie (1/8 de la longueur) pour éviter la troncature brutale
            const int fade = juce::jmax (1, outLen / 8);
            for (int i = 0; i < fade; ++i)
                out[outLen - fade + i] *= 0.5f * (1.0f + std::cos (juce::MathConstants<float>::pi * (float) (i + 1) / (float) fade));
        }

        juce::dsp::FFT fft;
        int n;
        std::vector<std::complex<float>> a, b;
    };
}

std::shared_ptr<const HrtfSet> prepareHrtf (const HrtfSource& src, double sampleRate)
{
    static std::atomic<int> nextId { 1 };
    auto set = std::make_shared<HrtfSet>();
    set->id          = nextId++;
    set->sampleRate  = sampleRate;
    set->numDirs     = src.numDirs;
    set->dirs        = src.dirs;
    set->name        = src.name;
    set->description = src.description;

    const double ratio = sampleRate / src.sampleRate;
    const bool needResample = std::abs (ratio - 1.0) > 1.0e-9;
    const int  resLen = juce::jmax (1, (int) std::ceil (src.length * ratio));
    const int  outLen = juce::jmin ((resLen + 3) & ~3, maxTapsFor (sampleRate));
    set->length = outLen;

    int order = 9;
    while ((1 << order) < juce::jmax (resLen, outLen) * 8) ++order;

    set->irs.assign ((size_t) src.numDirs * 2 * (size_t) outLen, 0.0f);
    set->delays.assign ((size_t) src.numDirs * 2, 0.0f);
    const Resampler resampler (ratio);

    auto work = [&] (int first, int last)
    {
        MinPhase mp (order);
        std::vector<float> tmp ((size_t) resLen);
        for (int m = first; m < last; ++m)
        {
            for (int e = 0; e < 2; ++e)
            {
                const float* x = src.irs.data() + ((size_t) m * 2 + (size_t) e) * (size_t) src.length;
                if (needResample)
                    resampler.process (x, src.length, tmp.data(), resLen);
                else
                    std::copy (x, x + src.length, tmp.begin());

                set->delays[(size_t) (m * 2 + e)] = onsetOf (tmp.data(), resLen)
                                                  + src.extraDelay[(size_t) (m * 2 + e)] * (float) ratio;
                mp.process (tmp.data(), resLen, set->irs.data() + ((size_t) m * 2 + (size_t) e) * (size_t) outLen, outLen);
            }
        }
    };

    const int numThreads = juce::jlimit (1, 8, (int) std::thread::hardware_concurrency());
    std::vector<std::thread> threads;
    const int per = (src.numDirs + numThreads - 1) / numThreads;
    for (int t = 1; t < numThreads; ++t)
        if (t * per < src.numDirs)
            threads.emplace_back (work, t * per, juce::jmin (src.numDirs, (t + 1) * per));
    work (0, juce::jmin (src.numDirs, per));
    for (auto& th : threads) th.join();

    // Retards relatifs : la plus petite arrivée devient 0
    const float minD = *std::min_element (set->delays.begin(), set->delays.end());
    const float maxAllowed = (float) maxDelayFor (sampleRate);
    for (auto& d : set->delays)
        d = juce::jlimit (0.0f, maxAllowed, d - minD);
    set->maxDelay = *std::max_element (set->delays.begin(), set->delays.end());

    // Normalisation : la direction frontale (0°, 0°) a une énergie moyenne de 1
    int front = 0;
    float best = -2.0f;
    for (int m = 0; m < set->numDirs; ++m)
        if (set->dirs[(size_t) m * 3] > best) { best = set->dirs[(size_t) m * 3]; front = m; }

    double energy = 0.0;
    for (int k = 0; k < 2 * outLen; ++k)
    {
        const float v = set->irs[(size_t) front * 2 * (size_t) outLen + (size_t) k];
        energy += (double) v * v;
    }
    energy *= 0.5;
    if (energy > 0.0)
    {
        const float g = (float) (1.0 / std::sqrt (energy));
        for (auto& v : set->irs) v *= g;
    }
    return set;
}

//==============================================================================
void HrtfSet::interpolate (float azimuthDeg, float elevationDeg,
                           float* left, float* right, float& delayLeft, float& delayRight) const
{
    float v[3];
    directionToVector (azimuthDeg, elevationDeg, v);

    constexpr int K = 4;
    int   idx[K]  = { -1, -1, -1, -1 };
    float dots[K] = { -3.0f, -3.0f, -3.0f, -3.0f };

    for (int m = 0; m < numDirs; ++m)
    {
        const float* d = dirs.data() + (size_t) m * 3;
        const float dot = d[0] * v[0] + d[1] * v[1] + d[2] * v[2];
        if (dot <= dots[K - 1])
            continue;
        int j = K - 1;
        while (j > 0 && dot > dots[j - 1]) { dots[j] = dots[j - 1]; idx[j] = idx[j - 1]; --j; }
        dots[j] = dot;
        idx[j] = m;
    }

    float w[K], sum = 0.0f;
    for (int k = 0; k < K; ++k)
    {
        w[k] = idx[k] < 0 ? 0.0f : 1.0f / (juce::jmax (0.0f, 1.0f - dots[k]) + 1.0e-7f);
        sum += w[k];
    }

    std::fill (left,  left  + length, 0.0f);
    std::fill (right, right + length, 0.0f);
    delayLeft = delayRight = 0.0f;

    for (int k = 0; k < K; ++k)
    {
        if (idx[k] < 0) continue;
        const float wk = w[k] / sum;
        const float* l = irs.data() + (size_t) idx[k] * 2 * (size_t) length;
        juce::FloatVectorOperations::addWithMultiply (left,  l,          wk, length);
        juce::FloatVectorOperations::addWithMultiply (right, l + length, wk, length);
        delayLeft  += wk * delays[(size_t) idx[k] * 2];
        delayRight += wk * delays[(size_t) idx[k] * 2 + 1];
    }
}
}
