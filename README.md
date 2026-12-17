# Dippo: A Diphone Speech Synthesiser

Dippo is a lightweight concatenative diphone speech synthesizer.

This current version has been rewritten from scratch using C++.

## Overview & Core Concepts

Dippo is built completely from scratch using a concatenative diphone approach:

• **Phonemes vs. Diphones:** A phoneme is the smallest unit of sound that distinguishes one word from another (English features 44 baseline phonemes). Phonemes capture "steady-state" sounds. A diphone is a sound unit composed of two adjacent partial phonemes i.e. the second half of the first phoneme and the first half of the second phoneme and so captures the acoustic transition from the middle of one phoneme to the middle of the next. The synthesizer uses a set of pre-recorded diphone sound samples and concatenates diphone audio to produce speech output for a given text input.

• **Coarticulation Handling:** The most complex part of synthetic speech is the boundary transition between sounds. By recording these transitions (diphones) and "gluing" them together at the stable, stationary centres of phonemes, Dippo achieves a much more natural speech flow than basic phoneme playback as used in my [TOM](https://github.com/crispinprojects/tom) project.

• **Phonetic Matrix:** With 44 phonemes, there are theoretically \(44^2 = 1,936\) possible diphone permutations. Because many transitions never occur naturally in English, Dippo utilizes a streamlined collection of approximately 1,600 standard diphones.

• **Syllable-Free Synthesis:** Unlike alternative syllable-based engines (such as the [TOM](https://github.com/crispinprojects/tom) speech processor), Dippo handles phonetic transitions mid-syllable natively through predefined phoneme boundary cuts, eliminating the need for complex runtime syllable segmentation algorithms.

## Project Structure & Architecture

Source Directory Layout

```
dippo/
├── main.cp              # Application entry point     
├── g2p_engine.cpp      # Lookup word diphone mapping and Grapheme-to-Phoneme engine
├── g2p_engine.h        
├── diphone.c           # Embedded audio waveform data and acoustic indexing arrays
├── diphone.h           
├── synthesizer.c       # OLA and PSOLA vocoder execution
├── synthesizer.h       
└── Makefile            # Build project
```

## G2P Engine (g2p_engine.cpp)

Performs lookup of word diphone sequence mapping. 

If a word is not found in the dictionary, the Grapheme-to-Phoneme (G2P) engine is invoked. The G2P engine converts written spelling units (graphemes) into a sequence of phonemes that represents how the text should be pronounced. The phoneme sequence is then converted into a diphone sequence.

Grapheme-to-Phoneme predictive rule tree calculates pronunciation on the fly using a sliding window context:

```
char p = previous_char; // 1 character behind
char c = current_char;  // Target character
char n = next_char;     // 1 character ahead
char nn = char_2_ahead; // 2 characters ahead
char nnn = char_3_ahead;// 3 characters ahead
```

The  predict functions `predictA` through `predictZ` functions are the pronunciation rules.

**Example: predictA function**

```
std::string Dictionary::predictA(char p, char c, char n, char nn, char nnn) {
    (void)p;
    (void)c;
    // Long A: a + consonant + final e, as in cake and name.
    if (n != '_' && nn == 'e' && nnn == '_') {
        return "ey";
    }
    // Common ar pattern: car, star.
    if (n == 'r') {
        return "aa";
    }
    // Short-A fallback: cat, bag, map.  
    return "ae";
}
```

The patterns in the predict rules were learned from the [CMU Pronouncing Dictionary](http://www.speech.cs.cmu.edu/cgi-bin/cmudict#about)  which was used as the pronunciation corpus. This contains 134,000 words and their phoneme transcriptions. My CART-Based Grapheme-to-Phoneme (G2P) Rule Generator & Tester [project](https://github.com/crispinprojects/g2p-rule-generator) explains how I developed the G2P engine.

The G2P engine while not perfect always tries to achieve a pronunciation for a word not in the dictionary (unknown word).

## Synthesizer & Vocoder (synthesizer.cpp)

The vocoder is the component responsible for taking a diphone sequence and generating the final audio samples.  Dippo uses the  **overlap-add** (OLA) method by default to concatenate the recorded diphone raw audio units. OLA smooths the joins between recorded diphone units to eliminate audible clicks and digital discontinuities. At each diphone boundary join, it overlaps a short trailing tail of the outgoing unit with the opening segment of the incoming unit using complementary cross-fade windows.

Dippo version 0.4.3 includes a PSOLA (Pitch-Synchronous Overlap-Add) algorithm.  The OLA method windows audio at fixed intervals. The PSOLA method windows audio dynamically, centering each frame precisely on a pitch mark (glottal pulse epoch).

##  PSOLA

In speech synthesis, prosody is the rhythm, melody, and phrasing of spoken language, everything beyond the raw vowel and consonant sounds themselves. It is what makes a voice sound like a human conveying meaning rather than a robot reading a flat list of phonetic symbols.

The Three Pillars of Prosody

1. Intonation (Pitch Melody) 

* This is how a speaker's pitch rises and falls across a sentence (e.g., rising slightly to show more information is coming, and dropping at the end to signal a full stop).

* In the code this handled by PSOLA and the buildIntonationContour() method. The buildIntonationContour() generates the target frequency curve (145 Hz down to 110 Hz), and vocoderPsola() physically alters the spacing between glottal pitch pulses to bend the speaker's voice to match that melody.

2. Rhythm & Duration (Timing) 

* Stretching or compressing syllables to give sentences a natural cadence, especially final lengthening of a phrase, where humans naturally slow down on the last syllable before a pause or period.

* In the code rhythm and duration are handled by PSOLA localTempo. The if (dIdx + 2 >= diphones.size()) localTempo *= 0.88f; slows down the final two diphones by 12%, giving the end of the announcement a natural, unhurried finish.

3. Phrasing & Pauses 

* Breaking long strings of information into digestible chunks so the listener's brain can process separate ideas (such as separating the date from the event title and time).

* In the code phrasing and pauses are handled by comma pauses (pau_pau). The synthesizer speak function inserts "pau_pau" at commas and periods to create silent breathing spaces and triggers buildIntonationContour() to reset the pitch arc for the next clause.

The **Pitch-Synchronous Overlap-and-Add (PSOLA)** algorithm is a speech synthesis technique used to modify the **pitch** and **duration** of diphone-based speech segments while preserving naturalness. It works by:

1. **Pitch Marking**:

   - The input waveform is analyzed using an **AMDF (Average Magnitude Difference Function)** algorithm to detect pitch periods.
   - These periods are marked as **epochs** (instantaneous points of maximum excitation in the vocal tract).
   - Epochs define where each pitch cycle begins, enabling precise manipulation.

2. **Time-Pitch Modification**:

   - For **time-stretching**, epochs are spaced further apart or closer together.
   - For **pitch-shifting**, the spacing between epochs is adjusted while maintaining waveform integrity.
   - A **triangular window** is applied around each epoch to smoothly overlap and add segments.

3. **Overlap-and-Add (OLA)**:
   - Adjacent pitch periods are overlapped with a fading window to avoid discontinuities.
   - The amplitude scaling factor (`av`) controls loudness, while the tempo factor adjusts speed.

The main feature of PSOLA is that it preserves natural speech quality by synchronising modifications to natural pitch cycles.

## Compilation & Usage

## Prerequisites

Developed and tested on Debian 13 (Trixie). Requires standard compilation tools and ALSA utility packages:

```
sudo apt update
sudo apt install build-essential 
sudo apt install alsa-utils
```

## Building From Source

Compile the project using the Makefile which should be located in the source code directory.

```
./make
```

## Practical Verification Examples

1. **Baseline Example**

```
./dippo "hello world" -tempo 1.2
./dippo "dippo, is not a hippo" --psola --tempo 1.7
./dippo --help
./dippo --version
```
The help argument shows how to use the audio options.
```
./dippo --help
Dippo - diphone speech synthesiser
Usage: dippo "Phrase Text" [options]
Options:
  --tempo VALUE  Set tempo (default: 1.5)
  --psola        Use the PSOLA algorithm
  --version       Print version information
  --help          Print this help
```

2. **Date Phrase Example**

```
./dippo "Monday fourteenth December, Uncle Fred's birthday" --psola --tempo 1.7
```
Prosody is handled by both the PSOLA algorithm and the comma pauses used in the synthesizer speak function both working together.

3. **Unknown word (G2P Engine)**

When dippo encounters a word not in the dictionary (unknown word) it uses the G2P engine to predict its pronunciation.
The word "London"  is not in the dictionary and so is an unknown word. Use the phrase "Visit London" to check how the G2P engine pronounces the word London

```
./dippo "visit London" --psola --tempo 1.7
```

4. **Using debug**

```
./dippo "Bring warm clothes for the cold weather" --psola --tempo 1.7 --debug
```

The debug argument provides a print of the mapping of words to diphones in a sentence. Below is the console output for the test above.

```
Mode: PSOLA
Tempo: 1.7
Input text: "Bring warm clothes for the cold weather"
Using PSOLA
[G2P]     "bring" -> pau_b b_r r_ih ih_ng ng_pau 
[G2P]     "warm" -> pau_w w_ao ao_r r_m m_pau 
[LEXICON] "clothes" -> pau_k k_l l_ow ow_dh dh_z z_pau 
[G2P]     "for" -> pau_f f_ao ao_r r_pau 
[LEXICON] "the" -> pau_dh dh_ah ah_ah ah_pau 
[G2P]     "cold" -> pau_k k_ow ow_l l_d d_pau 
[LEXICON] "weather" -> pau_w w_eh eh_dh dh_uh uh_r r_pau 
Audio saved to diphone_out.wav
Playing audio in background...
Playing WAVE 'diphone_out.wav' : Signed 16 bit Little Endian, Rate 16000 Hz, Mono
```

## Speak Calendar

The dippo code base is used in the Gtk4 [Speak Calendar](https://github.com/crispinprojects/speakcalendar) project.

## License

Distributed under the **GPL-2.0-or-later**.

## Author

* **Alan Crispin** [Github](https://github.com/crispinprojects)


## Project Status

Active.

## Acknowledgements

* Acoustic Data: Uses the public base [diphone collection](https://github.com/hypnaceae/DiphoneSynth/blob/master/diphones_license.txt) compiled by Professor Alan W Black and Kevin Lenzo.

* Diphone collection and synthesis Alan W. Black and Kevin Lenzo [2000](https://www.cs.cmu.edu/~awb/papers/ICSLP2000_diphone.pdf)

* [Speech Synthesis](https://www.youtube.com/watch?v=eDjtEsOvouM&t=1459s) CMU Low resource NLP Bootcamp 2020  *Author:* Professor Alan W Black 

* Development managed using the [KATE](https://kate-editor.org/en-gb/) IDE. Kate is a feature-packed text editor for Linux, Windows and macOS, with syntax highlighting, multi-cursor editing and plugins.

* [Speak Calendar](https://github.com/crispinprojects/speakcalendar)


