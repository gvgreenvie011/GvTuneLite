#pragma once

#include <juce_audio_basics/juce_audio_basics.h>
#include <atomic>
#include <vector>

// Motor de afinação do Gv Tune Lite:
//  1) detecta o pitch da voz (YIN),
//  2) escolhe a nota mais próxima da tonalidade/escala,
//  3) desloca o pitch com um "splicer" sincronizado ao período da voz
//     (os saltos de leitura são sempre múltiplos do período, o que evita cliques).
class PitchEngine
{
public:
    void prepare (double sampleRate, int maxBlockSize, int numChannels);
    void reset();

    // key: 0..11 (C..B), scale: 0 = Maior, 1 = Menor, 2 = Cromática
    // tune: 0..1 (1 = efeito robótico/instantâneo), mix: 0..1
    void setParameters (int key, int scale, float tune, float mix);

    void process (juce::AudioBuffer<float>& buffer);

    int getLatencySamples() const noexcept { return nominalDelay; }

    // Para a interface: nota MIDI detectada e nota de destino (-1 = sem voz)
    int getDetectedNote() const noexcept { return detectedNote.load(); }
    int getTargetNote()   const noexcept { return targetNoteOut.load(); }

private:
    // ---------- detecção ----------
    void pushAnalysisSample (float x);
    void analyse();
    float runYin();              // retorna frequência em Hz (0 = sem voz)
    int pickTargetNote (float midi);

    double sr = 44100.0;
    int decim = 1, decimCount = 0;
    float decimAcc = 0.0f;
    double anaRate = 44100.0;

    std::vector<float> anaRing, anaLinear, yinDiff;
    int anaWrite = 0, anaSize = 0;
    int yinWindow = 768, tauMin = 40, tauMax = 640;
    int hop = 256, hopCounter = 0;

    // ---------- estado da afinação ----------
    int   key = 0, scale = 0;
    float tune = 0.8f, mix = 1.0f;

    bool  voiced = false;
    float inputMidi = 60.0f;
    float periodSamples = 400.0f;   // período da voz em amostras (taxa cheia)
    int   currentNote = -1;
    float glideNote = 60.0f;
    float targetRatio = 1.0f, ratio = 1.0f, ratioCoef = 0.99f;

    std::atomic<int> detectedNote { -1 }, targetNoteOut { -1 };

    // ---------- deslocador de pitch ----------
    static constexpr int ringSize = 1 << 15;
    static constexpr int ringMask = ringSize - 1;
    std::vector<std::vector<float>> ring;
    juce::int64 writeIndex = 0;
    double headA = 0.0, headB = 0.0;   // A = cabeça atual, B = cabeça saindo (crossfade)
    bool  fading = false;
    int   fadeLen = 256, fadeCount = 0;
    int   nominalDelay = 960, minDelay = 576, maxDelay = 1440;

    float readCubic (const std::vector<float>& buf, double pos) const noexcept;
};
