 /*
  * dippo synthesizer
  * Copyright 2026 Alan Crispin <crispinalan@gmail.com>
  * SPDX-License-Identifier: GPL-2.0-or-later
  */
#include "synthesizer.h"
#include "diphone.h" // Needed for DiphoneEntry and finding diphones
#include "g2p_engine.h"
#include <cmath>
#include <cstdlib>  // For system()
#include <iostream>
#include <thread>   // For threading
#include <chrono>   // For sleep
#include <cmath>
#include <algorithm>
// PSOLA
constexpr int kSampleRate = 16000;
constexpr double kPi = 3.14159265358979323846;
/**
 * @brief Synthesizer constructor.
 */
Synthesizer::Synthesizer() {
    // Empty for now
}
/**
 * @brief Generates spoken audio from a text string using the provided dictionary and tempo.
 * @param text The input text to be spoken.
 * @param dict Pointer to the Dictionary instance for diphone lookup or generation.
 * @param tempo Tempo factor (value between 1.0 – 2.0 where 10 = 1.0).
 */
void Synthesizer::speak(const std::string &text, Dictionary *dict, float tempo, bool usePsola, bool debug)
{
    if (usePsola) std::cout << "Using PSOLA" << std::endl;

    std::vector<std::string> tokens;
    std::string currentWord;

    for (char c : text) {
        if (std::isspace(static_cast<unsigned char>(c))) {
            if (!currentWord.empty()) {
                tokens.push_back(currentWord);
                currentWord.clear();
            }
        } else if (c == ',' || c == ';' || c == '.' || c == ':') {
            if (!currentWord.empty()) {
                tokens.push_back(currentWord);
                currentWord.clear();
            }
            tokens.push_back("<PAUSE>");
        } else {
            currentWord += static_cast<char>(std::tolower(static_cast<unsigned char>(c)));
        }
    }
    if (!currentWord.empty()) {
        tokens.push_back(currentWord);
    }

    std::vector<std::string> allDiphones;
    for (const std::string &token : tokens) {
        if (token == "<PAUSE>") {
            if (debug) {
                std::cout << "[PAUSE]   <PAUSE> -> pau_pau pau_pau\n";
            }
            allDiphones.push_back("pau_pau");
            allDiphones.push_back("pau_pau");
            continue;
        }

        auto diphones = dict->transcribeWordDecisionTree(token);

        if (debug) {
            const char* sourceTag = dict->isInLexicon(token) ? "[LEXICON]" : "[G2P]    ";
            std::cout << sourceTag << " \"" << token << "\" -> ";
            for (const auto& d : diphones) {
                std::cout << d;
                if (!Diphone::findDiphoneEntry(d.c_str())) {
                    std::cout << "(MISSING!)";
                }
                std::cout << ' ';
            }
            std::cout << '\n';
        }

        allDiphones.insert(allDiphones.end(), diphones.begin(), diphones.end());
    }

    if (!allDiphones.empty()) {
        std::vector<int16_t> audio = usePsola
        ? vocoderPsola(allDiphones, tempo)
        : vocoder(allDiphones, tempo);
        saveAndPlay(audio);
    }
}

/**
 * @brief Vocoder that converts a list of diphone names into raw PCM samples.
 * @param diphones List of diphone identifiers to synthesize.
 * @param tempoFactor Tempo scaling factor (e.g., 1.0 = normal speed).
 * @return Vector of signed 16‑bit audio samples ready for playback.
 */
std::vector<int16_t> Synthesizer::vocoder(const std::vector<std::string> &diphones, float tempoFactor) {
    std::vector<int16_t> output;
    const int FRAME_SIZE = 160;
    const int analysis_step = 80;
    int synthesis_step = static_cast<int>(analysis_step / tempoFactor);
    int currentOutStart = 0;

    for (const std::string &name : diphones) {
        DiphoneEntry* entry = Diphone::findDiphoneEntry(name.c_str());
        if (!entry) continue;

        const int16_t* source = reinterpret_cast<const int16_t*>(entry->data + 44);
        int sourceSamples = (entry->size - 44) / sizeof(int16_t);

        int currentIn = 0;
        int currentOut = currentOutStart;

        while (currentIn + FRAME_SIZE < sourceSamples) {
            if (currentOut + FRAME_SIZE > static_cast<int>(output.size())) {
                output.resize(currentOut + FRAME_SIZE, 0);
            }

            for (int i = 0; i < FRAME_SIZE; ++i) {
                // TRIANGLE WINDOW:
                // Fade in for the first half, Fade out for the second half
                float window;
                if (i < FRAME_SIZE / 2)
                    window = static_cast<float>(i) / (FRAME_SIZE / 2);
                else
                    window = static_cast<float>(FRAME_SIZE - i) / (FRAME_SIZE / 2);

                int32_t currentSample = output[currentOut + i];
                // Apply the window to the source to smooth the edges
                int32_t newSample = static_cast<int32_t>(source[currentIn + i] * window);

                int32_t combined = currentSample + newSample;
                output[currentOut + i] = static_cast<int16_t>(std::max(-32768, std::min(32767, combined)));
            }

            currentIn += analysis_step;
            currentOut += synthesis_step;
        }
        // the next diphone must overlap with the end of the last one
        currentOutStart = currentOut - synthesis_step;
    }

    // Normalization logic
    if (output.empty()) return output;
    int16_t maxVal = 0;
    for (int16_t sample : output) {
        if (std::abs(sample) > maxVal) maxVal = std::abs(sample);
    }

    if (maxVal > 0) {
        float scaleFactor = 29500.0f / maxVal;
        for (size_t i = 0; i < output.size(); ++i) {
            int32_t amplified = static_cast<int32_t>(output[i] * scaleFactor);
            output[i] = static_cast<int16_t>(std::max(-32768, std::min(32767, amplified)));
        }
    }
    return output;
}
/**
 * @brief Writes the generated audio buffer to a WAV file and plays it back.
 * @param buffer Vector of signed 16‑bit PCM samples produced by the vocoder.
 */
void Synthesizer::saveAndPlay(const std::vector<int16_t> &buffer) {
    // Write to WAV file
    FILE* file = fopen("diphone_out.wav", "wb");
    if (file) {
        writeWavHeader(file, buffer.size() * sizeof(int16_t));
        fwrite(buffer.data(), sizeof(int16_t), buffer.size(), file);
        fclose(file);
        
        // Print a message and play audio using system call in background
        std::cout << "Audio saved to diphone_out.wav" << std::endl;
        std::cout << "Playing audio in background..." << std::endl;
        
        // Run aplay in background thread
        std::thread playThread([]() {
            int result = system("aplay diphone_out.wav");
            if (result != 0) {
                std::cerr << "Failed to play audio with aplay" << std::endl;
            }
        });
        
        playThread.join(); // Wait for playback to finish
    } else {
        std::cerr << "Failed to save audio file!" << std::endl;
    }
}
/**
 * @brief Writes a minimal RIFF/WAV header to the given file.
 * @param file Pointer to an open FILE for writing.
 * @param dataSize Size of the audio data in bytes (excluding header).
 */
void Synthesizer::writeWavHeader(FILE *file, int dataSize) {
    // RIFF Header
    fwrite("RIFF", 1, 4, file);
    int fileSize = 36 + dataSize;
    fwrite(&fileSize, sizeof(int), 1, file);
    // WAVE Format
    fwrite("WAVEfmt ", 1, 8, file);
    int fmtSize = 16;
    fwrite(&fmtSize, sizeof(int), 1, file);
    // Format information
    short format = 1; // PCM
    fwrite(&format, sizeof(short), 1, file);
    short channels = 1; // Mono
    fwrite(&channels, sizeof(short), 1, file);
    int sampleRate = 16000;
    fwrite(&sampleRate, sizeof(int), 1, file);
    int byteRate = sampleRate * 2;
    fwrite(&byteRate, sizeof(int), 1, file);
    short blockAlign = 2;
    fwrite(&blockAlign, sizeof(short), 1, file);
    short bps = 16;
    fwrite(&bps, sizeof(short), 1, file);
    // Data chunk
    fwrite("data", 1, 4, file);
    fwrite(&dataSize, sizeof(int), 1, file);
}

//=================================================================
// PSOLA
//==================================================================
// Snap candidate epoch to the local energy peak within [minBound, maxBound]
int Synthesizer::refineEpoch(const int16_t* data, int candidate, int minBound, int maxBound, int searchRadius)
{
    int start = std::max(minBound, candidate - searchRadius);
    int end   = std::min(maxBound, candidate + searchRadius);
    int bestPos = candidate;
    int32_t maxAmp = -1;

    for (int i = start; i <= end; ++i) {
        int32_t amp = std::abs(static_cast<int32_t>(data[i]));
        if (amp > maxAmp) {
            maxAmp = amp;
            bestPos = i;
        }
    }
    return bestPos;
}
// Track glottal closure instants (epochs) by advancing period-by-period
std::vector<int> Synthesizer::extractPitchMarks(const int16_t* data, int numSamples, int minPeriod, int maxPeriod)
{
std::vector<int> marks;
if (!data || numSamples < maxPeriod * 2) {
    return marks;
}
int pos = maxPeriod;
while (pos + maxPeriod < numSamples) {
    int bestLag = minPeriod;
    float minNormDiff = 1e9f;

    // Normalized AMDF over one analysis window
    for (int lag = minPeriod; lag <= maxPeriod; ++lag) {
        float diffSum = 0.0f;
        float energySum = 1.0f; // avoid division by zero
        for (int k = 0; k < lag; ++k) {
            float s1 = static_cast<float>(data[pos + k]);
            float s2 = static_cast<float>(data[pos + k - lag]);
            diffSum += std::abs(s1 - s2);
            energySum += std::abs(s1) + std::abs(s2);
        }
        float normAmdf = diffSum / energySum;
        if (normAmdf < minNormDiff) {
            minNormDiff = normAmdf;
            bestLag = lag;
        }
    }
    // If periodicity is weak (unvoiced consonant or silence), use nominal spacing
    int step = (minNormDiff < 0.45f) ? bestLag : 114;
    int epoch = refineEpoch(data, pos, 0, numSamples - 1, step / 3);
    if (marks.empty() || epoch > marks.back() + minPeriod / 2) {
        marks.push_back(epoch);
    }
    pos += step;
}
return marks;
}

std::vector<float> Synthesizer::buildIntonationContour(const std::vector<std::string>& diphones)
{
    const std::size_t n = diphones.size();
    std::vector<float> contour(n, 130.0f);
    if (n <= 1) return contour;

    const float topPitch   = 145.0f;
    const float floorPitch = 110.0f;

    // Split diphones into clauses wherever "pau_pau" occurs
    std::size_t clauseStart = 0;
    while (clauseStart < n) {
        std::size_t clauseEnd = clauseStart;
        while (clauseEnd < n && diphones[clauseEnd] != "pau_pau") {
            ++clauseEnd;
        }

        std::size_t clauseLen = clauseEnd - clauseStart;
        if (clauseLen > 0) {
            bool isFinalClause = (clauseEnd >= n - 2);
            float startF0 = (clauseStart == 0) ? topPitch : (topPitch - 10.0f); // 135 Hz reset on new clauses
            float endF0   = isFinalClause ? floorPitch : (floorPitch + 12.0f);  // 122 Hz continuation, 110 Hz final stop

            for (std::size_t j = 0; j < clauseLen; ++j) {
                float progress = (clauseLen > 1)
                ? static_cast<float>(j) / static_cast<float>(clauseLen - 1)
                : 0.0f;
                contour[clauseStart + j] = startF0 - progress * (startF0 - endF0);
            }
        }

        clauseStart = clauseEnd + 1;
    }

    return contour;
}



/**
 * @brief PSOLA vocoder with tempo factor.
 *
 *
 * @param diphones Space-separated list of diphones (e.g., "pau_d d_ih ih_p p_pau pau_ow ow_ih")
 * @param tempoFactor Time-stretch factor (1.0 = normal speed)
 */
std::vector<int16_t> Synthesizer::vocoderPsola(const std::vector<std::string>& diphones, float tempoFactor)
{
std::vector<int16_t> output;
if (diphones.empty()) return output;
if (tempoFactor <= 0.1f) tempoFactor = 1.0f;
//const std::vector<float> pitchContour = buildIntonationContour(diphones.size());
const std::vector<float> pitchContour = buildIntonationContour(diphones);
int outCursor = 160; // 10 ms initial lead-in silence
for (std::size_t dIdx = 0; dIdx < diphones.size(); ++dIdx) {
    DiphoneEntry* entry = Diphone::findDiphoneEntry(diphones[dIdx].c_str());
    if (!entry || !entry->data || entry->size <= 44) continue;
    const int16_t* source = reinterpret_cast<const int16_t*>(entry->data + 44);
    const int sourceSamples = static_cast<int>((entry->size - 44) / sizeof(int16_t));
    // Slight phrase-final lengthening on the last two diphones for natural cadence
    float localTempo = tempoFactor;
    if (dIdx + 2 >= diphones.size()) {
        localTempo *= 0.88f;
    }
    const float targetF0 = pitchContour[dIdx];
    const int synthPeriod = std::clamp(static_cast<int>(kSampleRate / targetF0), 55, 220);
    std::vector<int> marks = extractPitchMarks(source, sourceSamples);
    if (marks.size() < 3) {
        // Fallback for very short burst consonants: direct overlap copy
        int requiredSize = outCursor + sourceSamples;
        if (static_cast<int>(output.size()) < requiredSize) {
            output.resize(requiredSize, 0);
        }
        for (int k = 0; k < sourceSamples; ++k) {
            int32_t mixed = static_cast<int32_t>(output[outCursor + k]) + source[k];
            output[outCursor + k] = static_cast<int16_t>(std::clamp(mixed, -32768, 32767));
        }
        outCursor += std::max(1, static_cast<int>(sourceSamples / localTempo) - 60);
        continue;
    }
    float virtualTime = static_cast<float>(marks.front());
    std::size_t mIdx = 0;
    while (mIdx + 1 < marks.size()) {
        while (mIdx + 1 < marks.size() && marks[mIdx] < static_cast<int>(virtualTime)) {
            ++mIdx;
        }
        if (mIdx + 1 >= marks.size()) break;

        int curEpoch = marks[mIdx];
        int analysisPeriod = std::clamp(marks[mIdx + 1] - curEpoch, 55, 220);
        int halfWin = analysisPeriod;
        int winLen = halfWin * 2;

        int srcStart = curEpoch - halfWin;
        if (srcStart >= 0 && srcStart + winLen < sourceSamples) {
            int dstStart = outCursor - halfWin;
            if (dstStart >= 0) {
                if (dstStart + winLen >= static_cast<int>(output.size())) {
                    output.resize(dstStart + winLen + 1, 0);
                }
                for (int k = 0; k < winLen; ++k) {
                    // Hann window preserves energy cleanly during pitch modification
                    float w = 0.5f * (1.0f - static_cast<float>(std::cos((2.0 * kPi * k) / (winLen - 1))));
                    int32_t sample = static_cast<int32_t>(source[srcStart + k] * w);
                    int32_t combined = static_cast<int32_t>(output[dstStart + k]) + sample;
                    output[dstStart + k] = static_cast<int16_t>(std::clamp(combined, -32768, 32767));
                }
            }
        }
        outCursor += synthPeriod;
        virtualTime += static_cast<float>(synthPeriod) * localTempo;
    }
}
// Normalize peak amplitude to match OLA loudness
int16_t maxVal = 0;
for (int16_t s : output) {
    int16_t a = static_cast<int16_t>(std::abs(static_cast<int>(s)));
    if (a > maxVal) maxVal = a;
}
if (maxVal > 0) {
    float scale = 29500.0f / static_cast<float>(maxVal);
    for (int16_t& s : output) {
        int32_t scaled = static_cast<int32_t>(s * scale);
        s = static_cast<int16_t>(std::clamp(scaled, -32768, 32767));
    }
}
return output;
}






