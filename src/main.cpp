 /*
  * Copyright 2026 Alan Crispin <crispinalan@gmail.com>
  * SPDX-License-Identifier: GPL-2.0-or-later
  */
 #include <iostream>
 #include <string>
 #include <stdexcept>

 #include "g2p_engine.h"
 #include "synthesizer.h"

 void print_help() {
     std::cout
     << "Dippo - diphone speech synthesiser\n"
     << "Usage: dippo \"Phrase Text\" [options]\n"
     << "Options:\n"
     << "  --tempo VALUE   Set tempo (default: 1.5)\n"
     << "  --psola         Use the PSOLA algorithm\n"
     << "  --debug         Print lexicon/G2P and diphone diagnostics\n"
     << "  --version       Print version information\n"
     << "  --help          Print this help\n";
 }

 void print_version() {
     std::cout << "DIPPO: Speech Synthesiser version 0.5.0\n";
 }

 int main(int argc, char* argv[]) {
     Dictionary voiceDict;
     Synthesizer engine;

     bool usePsola = false;
     bool debug = false;
     float tempo = 1.5f;

     std::string textInput;

     for (int i = 1; i < argc; ++i) {
         const std::string arg = argv[i];

         if (arg == "--help") {
             print_help();
             return 0;
         } else if (arg == "--version") {
             print_version();
             return 0;
         }
         else if (arg == "--psola") {
             usePsola = true;
         }
         else if (arg == "--debug") {
            debug = true;
         }
         else if (arg == "--tempo") {
             if (i + 1 >= argc) {
                 std::cerr << "Error: " << arg << " requires a value.\n";
                 return 1;
             }

             try {
                 std::size_t parsed = 0;
                 tempo = std::stof(argv[++i], &parsed);
                 if (parsed != std::string(argv[i]).size() || tempo <= 0.0f) {
                     throw std::invalid_argument("invalid tempo");
                 }
             } catch (const std::exception&) {
                 std::cerr << "Error: tempo must be a positive number.\n";
                 return 1;
             }
         } else {
             if (!textInput.empty()) {
                 textInput += ' ';
             }
             textInput += arg;
         }
     }

     if (textInput.empty()) {
         print_help();
         return 1;
     }
     std::cout << "Mode: " << (usePsola ? "PSOLA" : "OLA") << '\n'
     << "Tempo: " << tempo << '\n'
     << "Input text: \"" << textInput << "\"\n";
      engine.speak(textInput, &voiceDict, tempo, usePsola, debug);
     return 0;
 }

