/*
  * Copyright 2026 Alan Crispin <crispinalan@gmail.com>
  * SPDX-License-Identifier: GPL-2.0-or-later
*/

#ifndef SYNTHESIZER_H
#define SYNTHESIZER_H

#include <string>
#include <vector>
#include <cstdint>
#include <iostream>

class Dictionary;

class Synthesizer {
public:
    explicit Synthesizer();

    // The main vocoder logic
    std::vector<int16_t> vocoder(const std::vector<std::string> &diphones, float tempoFactor);
    //void speak(const std::string &text, Dictionary *dict, float tempo);
    void speak(const std::string &text, Dictionary *dict, float tempo, bool usePsola = false);


    std::vector<int16_t> vocoderPsola(const std::vector<std::string>& diphones, float tempoFactor);

private:
    // Internal helper for WAV files
    void writeWavHeader(FILE *file, int dataSize);
    void saveAndPlay(const std::vector<int16_t> &buffer);

    // PSOLA
    //constexpr int kSampleRate = 16000;
    //constexpr double kPi = 3.14159265358979323846;

    int refineEpoch(const int16_t* data, int candidate, int minBound, int maxBound, int searchRadius);
    std::vector<int> extractPitchMarks(const int16_t* data, int numSamples, int minPeriod = 55, int maxPeriod = 200);
    //std::vector<float> buildIntonationContour(std::size_t numDiphones);
    std::vector<float> buildIntonationContour(const std::vector<std::string>& diphones);
};

#endif // SYNTHESIZER_H
