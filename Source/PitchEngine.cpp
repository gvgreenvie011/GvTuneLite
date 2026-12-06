#include "PitchEngine.h"
#include <cmath>

namespace
{
    constexpr int scaleMasks[3][12] = {
        { 1,0,1,0,1,1,0,1,0,1,0,1 },   // Maior
        { 1,0,1,1,0,1,0,1,1,0,1,0 },   // Menor natural
        { 1,1,1,1,1,1,1,1,1,1,1,1 }    // Cromática
    };
}

void PitchEngine::prepare (double sampleRate, int /*maxBlockSize*/, int numChannels)
{
    sr = sampleRate;

    decim   = sr > 120000.0 ? 4 : (sr > 60000.0 ? 2 : 1);
    anaRate = sr / decim;

    yinWindow = juce::roundToInt (anaRate * 0.016);       // ~16 ms
    tauMin    = juce::roundToInt (anaRate / 1000.0);      // até 1000 Hz
    tauMax    = juce::roundToInt (anaRate / 70.0);        // a partir de 70 Hz
    hop       = juce::jmax (64, juce::roundToInt (anaRate * 0.0053)); // ~5 ms

    anaSize = yinWindow + tauMax + 2;
    anaRing.assign ((size_t) anaSize, 0.0f);
    anaLinear.assign ((size_t) anaSize, 0.0f);
    yinDiff.assign ((size_t) tauMax + 2, 0.0f);

    nominalDelay = juce::roundToInt (sr * 0.020);   // 20 ms de latência
    minDelay     = juce::roundToInt (sr * 0.012);
    maxDelay     = juce::roundToInt (sr * 0.030);

    ring.assign ((size_t) juce::jmax (1, numChannels), std::vector<float> ((size_t) ringSize, 0.0f));

    reset();
}

void PitchEngine::reset()
{
    for (auto& r : ring)
        std::fill (r.begin(), r.end(), 0.0f);
    std::fill (anaRing.begin(), anaRing.end(), 0.0f);

    anaWrite = 0; hopCounter = 0; decimCount = 0; decimAcc = 0.0f;
    writeIndex = 0;
    headA = -(double) nominalDelay - 1.0;
    headB = headA;
    fading = false; fadeCount = 0;
    voiced = false; currentNote = -1;
    ratio = targetRatio = 1.0f;
    periodSamples = (float) (sr * 0.01);
    detectedNote = -1; targetNoteOut = -1;
}

void PitchEngine::setParameters (int newKey, int newScale, float newTune, float newMix)
{
    key   = juce::jlimit (0, 11, newKey);
    scale = juce::jlimit (0, 2, newScale);
    tune  = juce::jlimit (0.0f, 1.0f, newTune);
    mix   = juce::jlimit (0.0f, 1.0f, newMix);

    const double smoothSec = 0.001 + (1.0 - tune) * 0.015;
    ratioCoef = (float) std::exp (-1.0 / (smoothSec * sr));
}

// ---------------------------------------------------------------- detecção

void PitchEngine::pushAnalysisSample (float x)
{
    decimAcc += x;
    if (++decimCount < decim)
        return;

    const float v = decimAcc / (float) decim;
    decimAcc = 0.0f; decimCount = 0;

    anaRing[(size_t) anaWrite] = v;
    anaWrite = (anaWrite + 1) % anaSize;

    if (++hopCounter >= hop)
    {
        hopCounter = 0;
        analyse();
    }
}

float PitchEngine::runYin()
{
    // copia o anel em ordem cronológica
    for (int i = 0; i < anaSize; ++i)
        anaLinear[(size_t) i] = anaRing[(size_t) ((anaWrite + i) % anaSize)];

    const float* x = anaLinear.data();

    double energy = 0.0;
    for (int j = 0; j < yinWindow; ++j)
        energy += (double) x[j] * x[j];

    if (std::sqrt (energy / yinWindow) < 0.003)   // abaixo de ~ -50 dB: silêncio
        return 0.0f;

    yinDiff[0] = 1.0f;
    double running = 0.0;

    for (int tau = 1; tau <= tauMax; ++tau)
    {
        float d = 0.0f;
        const float* y = x + tau;
        for (int j = 0; j < yinWindow; ++j)
        {
            const float diff = x[j] - y[j];
            d += diff * diff;
        }
        running += d;
        yinDiff[(size_t) tau] = running > 0.0 ? (float) (d * tau / running) : 1.0f;
    }

    constexpr float threshold = 0.15f;
    int best = -1;

    for (int tau = tauMin; tau < tauMax; ++tau)
    {
        if (yinDiff[(size_t) tau] < threshold)
        {
            while (tau + 1 < tauMax && yinDiff[(size_t) tau + 1] < yinDiff[(size_t) tau])
                ++tau;
            best = tau;
            break;
        }
    }

    if (best < 0)
        return 0.0f;

    // interpolação parabólica
    float refined = (float) best;
    if (best > 1 && best < tauMax)
    {
        const float a = yinDiff[(size_t) best - 1];
        const float b = yinDiff[(size_t) best];
        const float c = yinDiff[(size_t) best + 1];
        const float den = a - 2.0f * b + c;
        if (std::abs (den) > 1.0e-9f)
            refined += 0.5f * (a - c) / den;
    }

    return (float) (anaRate / refined);
}

int PitchEngine::pickTargetNote (float midi)
{
    const auto& mask = scaleMasks[scale];
    auto inScale = [&] (int n) { return mask[((n - key) % 12 + 12) % 12] != 0; };

    int best = -1;
    float bestDist = 1000.0f;
    for (int n = (int) std::floor (midi) - 2; n <= (int) std::ceil (midi) + 2; ++n)
    {
        if (! inScale (n))
            continue;
        const float d = std::abs (midi - (float) n);
        if (d < bestDist) { bestDist = d; best = n; }
    }

    // histerese: evita ficar pulando entre duas notas na fronteira
    if (currentNote >= 0 && inScale (currentNote)
        && std::abs (midi - (float) currentNote) <= bestDist + 0.2f)
        return currentNote;

    currentNote = best;
    return best;
}

void PitchEngine::analyse()
{
    const float hz = runYin();

    if (hz <= 0.0f)
    {
        voiced = false;
        currentNote = -1;
        targetRatio = 1.0f;
        detectedNote = -1;
        targetNoteOut = -1;
        return;
    }

    const float m = 69.0f + 12.0f * std::log2 (hz / 440.0f);
    inputMidi = m;
    periodSamples = (float) (sr / hz);

    if (! voiced)
    {
        glideNote = m;   // começo de frase: parte da nota cantada
        voiced = true;
    }

    const int note = pickTargetNote (m);

    const double hopSec    = (double) hop * decim / sr;
    const double retuneSec = 0.001 + std::pow (1.0 - tune, 2.0) * 0.4;
    const float  a = (float) (1.0 - std::exp (-hopSec / retuneSec));
    glideNote += ((float) note - glideNote) * a;

    const float strength  = 0.35f + 0.65f * tune;
    const float shift     = juce::jlimit (-12.0f, 12.0f, (glideNote - m) * strength);
    targetRatio = std::pow (2.0f, shift / 12.0f);

    detectedNote  = juce::roundToInt (m);
    targetNoteOut = note;
}

// ---------------------------------------------------------------- deslocador

float PitchEngine::readCubic (const std::vector<float>& buf, double pos) const noexcept
{
    const double fl = std::floor (pos);
    const auto   i  = (juce::int64) fl;
    const float  t  = (float) (pos - fl);

    const float y0 = buf[(size_t) ((i - 1) & ringMask)];
    const float y1 = buf[(size_t) ( i      & ringMask)];
    const float y2 = buf[(size_t) ((i + 1) & ringMask)];
    const float y3 = buf[(size_t) ((i + 2) & ringMask)];

    const float c1 = 0.5f * (y2 - y0);
    const float c2 = y0 - 2.5f * y1 + 2.0f * y2 - 0.5f * y3;
    const float c3 = 0.5f * (y3 - y0) + 1.5f * (y1 - y2);
    return ((c3 * t + c2) * t + c1) * t + y1;
}

void PitchEngine::process (juce::AudioBuffer<float>& buffer)
{
    const int numCh = juce::jmin (buffer.getNumChannels(), (int) ring.size());
    const int n     = buffer.getNumSamples();
    if (numCh <= 0)
        return;

    const float invCh  = 1.0f / (float) numCh;
    const int   maxFade = juce::roundToInt (sr * 0.006);

    for (int s = 0; s < n; ++s)
    {
        float mono = 0.0f;
        for (int ch = 0; ch < numCh; ++ch)
        {
            const float x = buffer.getSample (ch, s);
            ring[(size_t) ch][(size_t) (writeIndex & ringMask)] = x;
            mono += x;
        }
        ++writeIndex;
        pushAnalysisSample (mono * invCh);

        ratio = targetRatio + (ratio - targetRatio) * ratioCoef;

        headA += ratio;
        if (fading)
            headB += ratio;

        if (! fading)
        {
            const double delay = (double) writeIndex - headA;
            const double P = juce::jlimit (16.0, sr / 60.0, (double) periodSamples);
            double jump = 0.0;

            if (delay < minDelay)
                jump = -std::ceil (((double) nominalDelay - delay) / P) * P;
            else if (delay > maxDelay && delay - nominalDelay >= P)
                jump = std::floor ((delay - (double) nominalDelay) / P) * P;

            if (jump != 0.0)
            {
                headB = headA;
                headA += jump;
                fading = true;
                fadeCount = 0;
                fadeLen = juce::jlimit (32, juce::jmax (32, maxFade), juce::roundToInt (P));
            }
        }

        float g = 1.0f;
        if (fading)
            g = 0.5f - 0.5f * std::cos (juce::MathConstants<float>::pi * (float) fadeCount / (float) fadeLen);

        for (int ch = 0; ch < numCh; ++ch)
        {
            const auto& r = ring[(size_t) ch];
            float wet = readCubic (r, headA);
            if (fading)
                wet = readCubic (r, headB) * (1.0f - g) + wet * g;

            const float dry = r[(size_t) ((writeIndex - 1 - nominalDelay) & ringMask)];
            buffer.setSample (ch, s, dry * (1.0f - mix) + wet * mix);
        }

        if (fading && ++fadeCount >= fadeLen)
            fading = false;
    }
}
