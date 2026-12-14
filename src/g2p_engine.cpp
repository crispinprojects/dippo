 /*
  * Copyright 2026 Alan Crispin <crispinalan@gmail.com>
  * SPDX-License-Identifier: GPL-2.0-or-later
  */
#include "g2p_engine.h"
#include <algorithm>
#include <cctype>
#include <sstream>
#include <iostream>
#include <functional>

Dictionary::Dictionary() {
    initializeLexicon();
    setupG2PRules();
}

/**
 * @brief Populates the internal lexicon with pre-defined diphone sequences.
 * @details This handles common calendar words, months and numbers
 *  to ensure 100% accuracy for the most frequent terms.
 */
void Dictionary::initializeLexicon() {
    if (!m_data.empty()) return; // Only do this once!

    //days of week
    m_data["monday"] = {"pau_m", "m_ah", "ah_n", "n_d", "d_ey", "ey_pau"};
    m_data["tuesday"] = {"pau_t", "t_uw", "uw_z", "z_d", "d_ey", "ey_pau"};
    m_data["wednesday"] = {"pau_w", "w_eh", "eh_n", "n_z", "z_d", "d_ey", "ey_pau"};
    m_data["thursday"] = {"pau_th", "th_er", "er_z", "z_d", "d_ey", "ey_pau"};
    m_data["friday"] = {"pau_f", "f_r", "r_ay", "ay_d", "d_ey", "ey_pau"};
    m_data["saturday"] = {"pau_s", "s_ae", "ae_t", "t_er", "er_d", "d_ey", "ey_pau"};
    m_data["sunday"] = {"pau_s", "s_ah", "ah_n", "n_d", "d_ey", "ey_pau"};
    //months
    m_data["january"] = {"pau_jh", "jh_ae", "ae_n", "n_y", "y_uw", "uw_eh", "eh_r", "r_iy", "iy_pau"};
    m_data["february"] = {"pau_f", "f_eh", "eh_b", "b_y", "y_uw", "uw_eh", "eh_r", "r_iy", "iy_pau"};
    //m_data["february"] = {"pau_f", "f_eh", "eh_b", "b_r", "r_uw", "uw_eh", "eh_r", "r_iy", "iy_pau"};
    m_data["march"] = {"pau_m", "m_aa", "aa_r", "r_ch", "ch_pau"};
    m_data["april"] = {"pau_ey", "ey_p", "p_r", "r_ah", "ah_l", "l_pau"};
    m_data["may"] = {"pau_m", "m_ey", "ey_pau"};
    m_data["june"] = {"pau_jh", "jh_uw", "uw_n", "n_pau"};
    m_data["july"] = {"pau_jh", "jh_uh", "uh_l", "l_ay", "ay_pau"};
    m_data["august"] = {"pau_ao", "ao_g", "g_ah", "ah_s", "s_t", "t_pau"};
    m_data["september"] = {"pau_s", "s_eh", "eh_p", "p_t", "t_eh", "eh_m", "m_b", "b_er", "er_pau"};
    m_data["october"] = {"pau_aa", "aa_k", "k_t", "t_ow", "ow_b", "b_er", "er_pau"};
    m_data["november"] = {"pau_n", "n_ow", "ow_v", "v_eh", "eh_m", "m_b", "b_er", "er_pau"};
    m_data["december"] = {"pau_d", "d_iy", "iy_s", "s_eh", "eh_m", "m_b", "b_er", "er_pau"};
    //day ordinals
    m_data["first"] = {"pau_f", "f_er", "er_s", "s_t", "t_pau"};
    m_data["second"] = {"pau_s", "s_eh", "eh_k", "k_ah", "ah_n", "n_d", "d_pau"};
    m_data["third"] = {"pau_th", "th_er", "er_er", "er_d", "d_pau"};

    m_data["fourth"] = {"pau_f", "f_ao", "ao_r", "r_th", "th_pau"};
    m_data["fifth"] = {"pau_f", "f_ih", "ih_f", "f_th", "th_pau"};
    m_data["sixth"] = {"pau_s", "s_ih", "ih_k", "k_s", "s_th", "th_pau"};
    m_data["seventh"] = {"pau_s", "s_eh", "eh_v", "v_ah", "ah_n", "n_th", "th_pau"};
    m_data["eighth"] = {"pau_ey", "ey_t", "t_th", "th_pau"};
    m_data["ninth"] = {"pau_n", "n_ay", "ay_n", "n_th", "th_pau"};
    m_data["tenth"] = {"pau_t", "t_eh", "eh_eh", "eh_n", "n_th", "th_pau"};
    m_data["eleventh"] = {"pau_ih", "ih_l", "l_eh", "eh_eh", "eh_v", "v_ah", "ah_n", "n_th", "th_pau"};
    m_data["twelfth"] = {"pau_t", "t_w", "w_eh", "eh_l", "l_f", "f_th", "th_pau"};
    m_data["thirteenth"] = {"pau_th", "th_er", "er_er", "er_t", "t_iy", "iy_iy", "iy_n", "n_th", "th_pau"};
    m_data["fourteenth"] = {"pau_f", "f_ao", "ao_ao", "ao_r", "r_t", "t_iy", "iy_iy", "iy_n", "n_th", "th_th", "th_pau"};
    m_data["fifteenth"] = {"pau_f", "f_ih", "ih_f", "f_t", "t_iy", "iy_iy", "iy_n", "n_th", "th_pau"};
    m_data["sixteenth"] = {"pau_s", "s_ih", "ih_k", "k_s", "s_t", "t_iy", "iy_iy", "iy_n", "n_th", "th_pau"};
    m_data["seventeenth"]= {"pau_s", "s_eh", "eh_v", "v_eh", "eh_n", "n_t", "t_iy", "iy_n", "n_th", "th_pau"};
    m_data["eighteenth"] = {"pau_ey", "ey_t", "t_iy", "iy_n", "n_th", "th_pau"};
    m_data["nineteenth"] = {"pau_n", "n_ay", "ay_ay", "ay_n", "n_t", "t_iy", "iy_iy", "iy_n", "n_th", "th_th", "th_pau"};
    m_data["twentieth"] = {"pau_t", "t_w", "w_eh", "eh_eh", "eh_n", "n_t", "t_iy", "iy_eh", "eh_eh", "eh_th", "th_pau"};
    m_data["twenty-first"] = {"pau_t", "t_w", "w_eh", "eh_n", "n_t", "t_iy", "iy_f", "f_er", "er_s", "s_t", "t_pau"};
    m_data["twenty-second"] = {"pau_t", "t_w", "w_eh", "eh_n", "n_t", "t_iy", "iy_s", "s_eh", "eh_k", "k_ah", "ah_n", "n_d", "d_pau"};;
    m_data["twenty-third"] = {"pau_t", "t_w", "w_eh", "eh_n", "n_t", "t_iy", "iy_th", "th_er", "er_d", "d_pau"};
    m_data["twenty-fourth"] = {"pau_t", "t_w", "w_eh", "eh_n", "n_t", "t_iy", "iy_f", "f_ao", "ao_r", "r_th", "th_pau"};
    m_data["twenty-fifth"] = {"pau_t", "t_w", "w_eh", "eh_n", "n_t", "t_iy","iy_f" , "f_ih", "ih_f", "f_th", "th_pau"};
    m_data["twenty-sixth"] = {"pau_t", "t_w", "w_eh", "eh_n", "n_t", "t_iy","iy_s" , "s_ih", "ih_k", "k_s", "s_th", "th_pau"};
    m_data["twenty-seventh"] = {"pau_t", "t_w", "w_eh", "eh_n", "n_t", "t_iy", "iy_s", "s_eh", "eh_v", "v_ah", "ah_n", "n_th", "th_pau"};
    m_data["twenty-eighth"] =  {"pau_t", "t_w", "w_eh", "eh_n", "n_t", "t_iy","iy_ey", "ey_t", "t_th", "th_pau"};
    m_data["twenty-ninth"] = {"pau_t", "t_w", "w_eh", "eh_n", "n_t", "t_iy", "iy_n", "n_ay", "ay_n", "n_th", "th_pau"};
    m_data["thirtieth"] = {"pau_th", "th_er", "er_er", "er_t", "t_iy", "iy_eh", "eh_eh", "eh_th", "th_pau"};
    m_data["thirty-first"] = {"pau_th", "th_er", "er_t", "t_iy","iy_f", "f_er", "er_s", "s_t", "t_pau"};


    // The Time Suffixes
    m_data["am"] = {"pau_ey", "ey_eh", "eh_m", "m_pau"};
    m_data["pm"] = {"pau_p", "p_iy", "iy_eh", "eh_m", "m_pau"};
    m_data["o"]  = {"pau_ow", "ow_ow", "ow_pau"};

    // Numbers 1-12 (Essential for Hours)
    m_data["one"]   = {"pau_w", "w_ah", "ah_n", "n_pau"};
    m_data["two"]   = {"pau_t", "t_uw", "uw_pau"};
    m_data["three"] = {"pau_th", "th_r", "r_iy", "iy_pau"};
    m_data["four"]  = {"pau_f", "f_ao", "ao_r", "r_pau"};
    m_data["five"]  = {"pau_f", "f_ay", "ay_v", "v_pau"};
    m_data["six"]   = {"pau_s", "s_ih", "ih_k", "k_s", "s_pau"};
    m_data["seven"] = {"pau_s", "s_eh", "eh_v", "v_ah", "ah_n", "n_pau"};
    m_data["eight"] = {"pau_ey", "ey_t", "t_pau"};
    m_data["nine"]  = {"pau_n", "n_ay", "ay_n", "n_pau"};
    m_data["ten"]   = {"pau_t", "t_eh", "eh_n", "n_pau"};
    m_data["eleven"]= {"pau_iy", "iy_l", "l_eh", "eh_v", "v_ah", "ah_n", "n_pau"};
    m_data["twelve"]= {"pau_t", "t_w", "w_eh", "eh_l", "l_v", "v_pau"};

    m_data["zero"] = {"pau_z", "z_iy", "iy_iy", "iy_r", "r_ow", "ow_pau"};

    // --- Teens ---
    m_data["thirteen"] = {"pau_th", "th_er", "er_t", "t_iy", "iy_n", "n_pau"};
    m_data["fourteen"] = {"pau_f", "f_ao", "ao_r", "r_t", "t_iy", "iy_n", "n_pau"};
    m_data["fifteen"]  = {"pau_f", "f_ih", "ih_f", "f_t", "t_iy", "iy_n", "n_pau"};
    m_data["sixteen"]  = {"pau_s", "s_ih", "ih_k", "k_s", "s_t", "t_iy", "iy_n", "n_pau"};
    m_data["seventeen"]= {"pau_s", "s_eh", "eh_v", "v_ah", "ah_n", "n_t", "t_iy", "iy_n", "n_pau"};
    m_data["eighteen"] = {"pau_ey", "ey_t", "t_iy", "iy_n", "n_pau"};
    m_data["nineteen"] = {"pau_n", "n_ay", "ay_n", "n_t", "t_iy", "iy_n", "n_pau"};

    // --- Decade Bases ---
    m_data["twenty"] = {"pau_t", "t_w", "w_eh", "eh_n", "n_t", "t_iy", "iy_pau"};
    m_data["thirty"]   = {"pau_th", "th_er", "er_t", "t_iy", "iy_pau"};
    // Fixed duplicate entry
    //m_data["thirty"] = {"pau_th", "th_er", "er_t", "t_iy"};
    m_data["forty"]    = {"pau_f", "f_ao", "ao_r", "r_t", "t_iy", "iy_pau"};
    m_data["fifty"]    = {"pau_f", "f_ih", "ih_f", "f_t", "t_iy", "iy_pau"};

    //AM/PM
    m_data["am"]   = {"pau_ey", "ey_eh", "eh_m", "m_pau"};
    m_data["pm"]   = {"pau_p", "p_iy", "iy_eh", "eh_m", "m_pau"};
    m_data["o"]    = {"pau_ow", "ow_ow", "ow_pau"};

    //test words
    m_data["dippo"] = {"pau_d", "d_ih", "ih_p", "p_pau", "pau_ow", "ow_pau"};
    m_data["hippo"] = {"pau_hh", "hh_ih", "ih_p", "p_pau", "pau_ow", "ow_pau"};
    m_data["calendar"] = {"pau_k", "k_ae", "ae_l", "l_ah", "ah_n", "n_d", "d_er", "er_pau"};

    //word exception list
    //A words
    m_data["are"] = {"pau_aa", "aa_r", "r_pau"};

    //B words
    m_data["baby"] = {"pau_b", "b_eh", "eh_iy", "iy_b", "b_iy", "iy_pau"};
    m_data["birth"] = {"pau_b", "b_uh", "uh_r", "r_th", "th_pau"};
    m_data["birthday"] = {"pau_b", "b_er", "er_er", "er_th", "th_d", "d_ey", "ey_pau"};
    m_data["boxing"] = {"pau_b", "b_aa", "aa_aa", "aa_k", "k_s", "s_ih", "ih_ng", "ng_pau"};
    m_data["break"] = {"pau_b", "b_r", "r_eh", "eh_iy", "iy_k", "k_pau"};
    m_data["business"] = {"b_ih", "ih_z", "z_n", "ah ah_s", "s_pau"};    
    m_data["busy"] = {"pau_b", "b_ih", "ih_z", "z_iy", "iy_pau"};


    //C words
    m_data["cafe"] = {"pau_k", "k_ah", "ah_f", "f_ey", "ey_ey"};
    m_data["choir"] = {"pau_k", "k_w", "w_ay", "ay_er", "er_pau"};
    m_data["colonel"] = {"pau_k", "k_er", "er_n", "n_ah", "ah_l", "l_pau"};

    // D words
    m_data["debt"] = {"pau_d", "d_eh", "eh_t", "t_pau"};
    m_data["does"] = {"pau_d", "d_ah", "ah_z", "z_pau"};

    //E words
    m_data["education"] = {"pau_eh", "eh_jh", "jh_ah", "ah_k", "k_eh", "eh_iy", "iy_sh", "sh_ah", "ah_n", "n_pau"};
    m_data["event"] = {"pau_ih", "ih_v", "v_eh", "eh_eh", "eh_n", "n_t", "t_pau"};
    m_data["events"] = {"pau_ih", "ih_v", "v_eh", "eh_n", "n_t", "t_z", "z_pau"};
    m_data["eye"] = {"pau_aa", "aa_iy", "iy_pau"};

    //G words
    m_data["garage"] = {"pau_g", "g_uh", "uh_r", "r_aa", "aa_zh", "zh_pau"};
    m_data["good"] = {"pau_g", "g_uh", "uh_d", "d_pau"};

    //H words
    m_data["health"] = {"pau_hh", "hh_eh", "eh_eh", "eh_l", "l_th", "th_pau"};
    // HH AH L OW or HH AH0 L OW1
    m_data["hello"] = {"pau_hh", "hh_ah", "ah_l", "l_ow", "ow_ow", "ow_pau"};
    m_data["high"] = {"pau_hh", "hh_aa", "aa_iy", "iy_pau"};

    //M words
    m_data["message"] = {"pau_m", "m_eh", "eh_s", "s_ah", "ah_jh", "jh_pau"};
    m_data["my"] = {"pau_m", "m_ay", "ay_ay", "ay_pau"};
    //N words
    m_data["notification"] = {"pau_n", "n_ow", "ow_ow", "ow_t", "t_ah", "ah_f", "f_ah", "ah_k", "k_ey", "ey_ey", "ey_sh", "sh_ah", "ah_n", "n_pau"};

    // O words
    m_data["once"] = {"pau_w", "w_ah", "ah_n", "n_s", "s_pau"};

    //P words
    m_data["pilates"] = {"pau_p", "p_ih", "ih_ih", "ih_l", "l_aa", "aa_aa", "aa_t", "t_iy", "iy_iy", "iy_s", "s_pau"};
    //Q words
    m_data["quote"] = {"pau_k", "k_w", "w_w", "w_ow", "ow_ow", "ow_t", "t_pau"};
    //R words
    m_data["radio"] = {"pau_r", "r_ey", "ey_ey", "ey_d", "d_iy", "iy_ow", "ow_ow", "ow_pau"};

    // S words
    m_data["says"] = {"pau_s", "s_eh", "eh_z", "z_pau"};
    m_data["said"] = {"pau_s", "s_eh", "eh_d", "d_pau"};
    m_data["station"] = {"pau_s", "s_t", "t_ey", "ey_ey", "ey_sh", "sh_ah", "ah_n", "n_pau"};

    //T words
    m_data["tax"] = {"pau_t", "t_ae", "ae_ae", "ae_k", "k_s", "s_pau"};
    m_data["taxi"] = {"pau_t", "t_ae", "ae_ae", "ae_k", "k_s", "s_iy", "iy_pau"};
    m_data["the"] = {"pau_dh", "dh_ah", "ah_ah", "ah_pau"};
    m_data["through"] = {"pau_th", "th_r", "r_uw", "uw_pau"};

    m_data["venue"] = {"pau_v", "v_eh", "eh_n", "n_y", "y_uw", "uw_pau"};

    // W words
    m_data["walk"] = {"pau_w", "w_w", "w_ao", "ao_ao", "ao_k", "k_k", "k_pau"};
    m_data["who"] = {"pau_hh", "hh_uw", "uw_pau"};
    m_data["what"] = {"pau_w", "w_ah", "ah_t", "t_pau"};
    m_data["was"] = {"pau_w", "w_ah", "ah_z", "z_pau"};
    m_data["world"] = {"pau_w", "w_uh", "uh_l", "l_d",  "d_pau"};

    //m_data["you"] = {"pau_y", "y_uw", "uw_uw", "uw_pau"};

}

/**
 * @brief Sets up the core Grapheme-to-Phoneme (G2P) mapping rules.
 * @details Initializes maps for basic consonants
 */
void Dictionary::setupG2PRules() {
    // Basic Consonants (every letter must be accounted for)
    m_consonantMap['b'] = "b";  m_consonantMap['c'] = "k";  m_consonantMap['d'] = "d";
    m_consonantMap['f'] = "f";  m_consonantMap['g'] = "g";  m_consonantMap['h'] = "hh";
    m_consonantMap['j'] = "jh"; m_consonantMap['k'] = "k";  m_consonantMap['l'] = "l";
    m_consonantMap['m'] = "m";  m_consonantMap['n'] = "n";  m_consonantMap['p'] = "p";
    m_consonantMap['q'] = "k";  m_consonantMap['r'] = "r";  m_consonantMap['s'] = "s";
    m_consonantMap['t'] = "t";  m_consonantMap['v'] = "v";  m_consonantMap['w'] = "w";
    m_consonantMap['x'] = "ks"; m_consonantMap['y'] = "y";  m_consonantMap['z'] = "z";
}


std::vector<std::string> Dictionary::buildDiphoneList(const std::vector<std::string>& phonemes)
{
    std::vector<std::string> result;
    if (phonemes.empty()) return result;
    result.push_back("pau_" + phonemes.front());
    for (size_t i = 0; i < phonemes.size() - 1; ++i) {
        result.push_back(phonemes[i] + "_" + phonemes[i+1]);
    }
    result.push_back(phonemes.back() + "_pau");
    
    return result;
}

//predictA to predictZ decision tree model

/**
 * @brief Predict phoneme based on character and context
 *
 * predictA to predictZ are decision tree models derived from my
 * CART-Based Grapheme-to-Phoneme (G2P) Rule Generator & Tester project
 * https://github.com/crispinprojects/g2p-rule-generator
 *
 * This function uses the predict functions to determine the appropriate phoneme for a given character,
 * taking into account its surrounding characters.
 *
 * @param p Previous character
 * @param c Current character
 * @param n Next character
 * @param nn Character after next
 * @param nnn Character two positions after next
 * @return std string
 */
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
    // Removed the old n == 'b'/'d'/'g' -> "ah" rule:
    // it made words such as bag sound like bug.
    return "ae";
}



std::string Dictionary::predictB(char p, char c, char n, char nn, char nnn) {
	(void)p; (void)c; (void)n; (void)nn; (void)nnn; // Suppress unused parameter warnings
    return "b";
}

std::string Dictionary::predictC(char p, char c, char n, char nn, char nnn) // Added nn
{
    (void)p; (void)c; (void)n; (void)nn; (void)nnn; // Suppress unused parameter warnings
    if (n == 'h') return "ch";
    if (n == 'e' || n == 'i' || n == 'y') return "s";
    return "k";
}


std::string Dictionary::predictD(char p, char c, char n, char nn, char nnn) {
	(void)p; (void)c; (void)n; (void)nn; (void)nnn; // Suppress unused parameter warnings
    return "d";
}


std::string Dictionary::predictE(char p, char c, char n, char nn, char nnn) {
    (void)c;
    //(void)nn;
    (void)nnn;

    // Final e is commonly silent: make, these.
    if (n == '_') {
        return "silent";
    }

    // In yes and yellow, the e after initial y is usually short e.
    if (p == 'y') {
        return "eh";
    }

    // Magic-E before r: here, mere, severe
    if (n == 'r' && nn == 'e' && nnn == '_') {
        return "iy";
    }
    // Common r-controlled e: her, term.
    if (n == 'r') {
        return "er";
    }

    // Short-E fallback: bed, ten, yes, yellow.
    (void)p;
    return "eh";
}


std::string Dictionary::predictF(char p, char c, char n, char nn, char nnn) {
	(void)p; (void)c; (void)n; (void)nn; (void)nnn; // Suppress unused parameter warnings
    return "f";
}

std::string Dictionary::predictG(char p, char c, char n, char nn, char nnn) {
	(void)p; (void)c; (void)n; (void)nn; (void)nnn; // Suppress unused parameter warnings
    return "g";
}

std::string Dictionary::predictH(char p, char c, char n, char nn, char nnn) {
    (void)c;
    (void)nn;
    (void)nnn;

    // In these common digraphs, h is not a separate /hh/ sound.
    // The preceding letter's rule or a grapheme rule should handle the pair.
    if (p == 'c' || p == 's' || p == 't') return "silent";

    // Some common wh spellings do not pronounce h separately.
    if (p == 'w') return "silent";

    // Pronounced-h fallback: hat, ahead, the.
    (void)n;
    return "hh";
}

std::string Dictionary::predictI(char p, char c, char n, char nn, char nnn) {
	(void)p; (void)c; (void)n; (void)nn; (void)nnn; // Suppress unused parameter warnings
    if (n != '_' && nn == 'e' && nnn == '_') return "ay"; // Magic E: Like, Kite
    if (n == 'g' && nn == 'h') return "ay";              // Night, Light
    return "ih";                                          // Bit, Sit
}

std::string Dictionary::predictJ(char p, char c, char n, char nn, char nnn) {
	(void)p; (void)c; (void)n; (void)nn; (void)nnn; // Suppress unused parameter warnings
    return "jh";
}

std::string Dictionary::predictK(char p, char c, char n, char nn, char nnn) {
	(void)p; (void)c; (void)n; (void)nn; (void)nnn; // Suppress unused parameter warnings
    return "k";
}

std::string Dictionary::predictL(char p, char c, char n, char nn, char nnn) {
	(void)p; (void)c; (void)n; (void)nn; (void)nnn; // Suppress unused parameter warnings
    return "l";
}

std::string Dictionary::predictM(char p, char c, char n, char nn, char nnn) {
	(void)p; (void)c; (void)n; (void)nn; (void)nnn; // Suppress unused parameter warnings
    return "m";
}

std::string Dictionary::predictN(char p, char c, char n, char nn, char nnn) {
	(void)p; (void)c; (void)n; (void)nn; (void)nnn; // Suppress unused parameter warnings
    return "n";
}

std::string Dictionary::predictO(char p, char c, char n, char nn, char nnn) {
	(void)p; (void)c; (void)n; (void)nn; (void)nnn; // Suppress unused parameter warnings
    // 1. Terminal Magic E (Quote, Note, Rope) - MUST BE AT TOP
    if (n != '_' && nn == 'e' && nnn == '_') return "ow";

    // 2. Common patterns
    if (n == 'r' || n == 'f') return "ao";
    if (n == 'u' || n == 'o') return "uw";

    // 3. Most common 'o' sound (Hot, Box, Dot)
    return "aa";
}

std::string Dictionary::predictP(char p, char c, char n, char nn, char nnn)
{
    (void)p; (void)c; (void)n; (void)nn; (void)nnn; // Suppress unused parameter warnings
    if (n == 'h') return "f";
    return "p";
}

std::string Dictionary::predictQ(char p, char c, char n, char nn, char nnn) {
	(void)p; (void)c; (void)n; (void)nn; (void)nnn; // Suppress unused parameter warnings
    return "k"; // We return 'k', and let the 'u' handle the 'w'
}



std::string Dictionary::predictR(char p, char c, char n, char nn, char nnn) {
	(void)p; (void)c; (void)n; (void)nn; (void)nnn; // Suppress unused parameter warnings
    return "r";
}

std::string Dictionary::predictS(char p, char c, char n, char nn, char nnn) {
	(void)p; (void)c; (void)n; (void)nn; (void)nnn; // Suppress unused parameter warnings
    if (p == '\'') return "z";
    if (p == 'd') return "z";
    if (p == 'g') return "z";
    if (p == 'm') return "z";
    if (nn == '1') return "z";
    return "s";
}


std::string Dictionary::predictT(char p, char c, char n, char nn, char nnn) {
    (void)p;
    (void)c;
    (void)nn;
    (void)nnn;

    // This retains your existing treatment of "th".
    // It does not distinguish the sounds in thin and this.
    if (n == 'h') return "th";

    return "t";
}


std::string Dictionary::predictU(char p, char c, char n, char nn, char nnn) {
	(void)p; (void)c; (void)n; (void)nn; (void)nnn; // Suppress unused parameter warnings
    if (p == 'q') return "w";                            // Qu -> w
    if (n != '_' && nn == 'e' && nnn == '_') return "uw"; // Magic E: Mute, Tube
    return "ah";                                          // But, Cut
}
std::string Dictionary::predictV(char p, char c, char n, char nn, char nnn) {
	(void)p; (void)c; (void)n; (void)nn; (void)nnn; // Suppress unused parameter warnings
    return "v";
}

std::string Dictionary::predictW(char p, char c, char n, char nn, char nnn) {
	(void)p; (void)c; (void)n; (void)nn; (void)nnn; // Suppress unused parameter warnings
    return "w";
}

std::string Dictionary::predictX(char p, char c, char n, char nn, char nnn) {
	(void)p; (void)c; (void)n; (void)nn; (void)nnn; // Suppress unused parameter warnings
    return "ks"; // Note: You'll need a diphone for "ks" or handle this as two phonemes
}

std::string Dictionary::predictY(char p, char c, char n, char nn, char nnn) {
    (void)c;

    // Initial y is consonantal: yes, yellow.
    if (p == '_') {
        return "y";
    }

    // The y in the common -ycle spelling is /ay/: cycle.
    if (n == 'c' && nn == 'l' && nnn == 'e') {
        return "ay";
    }

    if (n == '_') {
        // Common final -ay: day, play.
        if (p == 'a') {
            return "ey";
        }

        // Common final -y after a consonant: happy, city, my.
        return "iy";
    }

    // Medial y is variable; retain the existing fallback for this test.
    return "ay";
}


std::string Dictionary::predictZ(char p, char c, char n, char nn, char nnn) {
	(void)p; (void)c; (void)n; (void)nn; (void)nnn; // Suppress unused parameter warnings
    return "z";
}


/**
 * @brief Grapheme-to-Phoneme (G2P) model.
 * @param word The input string to be synthesized.
 * @return A vector containing the generated diphone sequence.
 * @details manual diphone sequence lookup, followed by trained decision tree model.
 */


/**
 * @brief Normalizes an integer day into its ordinal word form.
 * @param day The day of the month (1-31).
 * @return A string such as "first", "second", etc.
 */
std::string Dictionary::getOrdinalStr(int day)
{
    static const std::vector<std::string> ordinals = {
        "", // 0 (ignored)
        "first", "second", "third", "fourth", "fifth",
        "sixth", "seventh", "eighth", "ninth", "tenth",
        "eleventh", "twelfth", "thirteenth", "fourteenth", "fifteenth",
        "sixteenth", "seventeenth", "eighteenth", "nineteenth", "twentieth",
        "twenty-first", "twenty-second", "twenty-third", "twenty-fourth", "twenty-fifth",
        "twenty-sixth", "twenty-seventh", "twenty-eighth", "twenty-ninth", "thirtieth",
        "thirty-first"
    };

    if (day >= 1 && day <= 31) {
        return ordinals[day];
    }

    return ""; // Return empty if date is invalid
}


/**
 * @brief Converts an integer day into its cardinal word form for speech
 * @param number The number (1-59) as 59 minutes
 * @return A string such as "one", "two", etc.
 */
std::string Dictionary::getCardinalStr(int number)
{
    static const std::vector<std::string> cardinals = {
        "", "one", "two", "three", "four", "five", "six", "seven", "eight", "nine", "ten",
        "eleven", "twelve", "thirteen", "fourteen", "fifteen", "sixteen", "seventeen",
        "eighteen", "nineteen", "twenty", "twenty one", "twenty two", "twenty three",
        "twenty four", "twenty five", "twenty six", "twenty seven", "twenty eight",
        "twenty nine", "thirty", "thirty one", "thirty two", "thirty three",
        "thirty four", "thirty five", "thirty six", "thirty seven", "thirty eight",
        "thirty nine", "forty", "forty one", "forty two", "forty three", "forty four",
        "forty five", "forty six", "forty seven", "forty eight", "forty nine", "fifty",
        "fifty one", "fifty two", "fifty three", "fifty four", "fifty five",
        "fifty six", "fifty seven", "fifty eight", "fifty nine"
    };

    if (number >= 1 && number <= 59) {
        return cardinals[number];
    }

    return ""; // Return empty if date is invalid
}

/**
 * @brief Converts a 24-hour time into a natural language phrase.
 * @param hour The hour (0-23).
 * @param minute The minute (0-59).
 * @param isAllDay Flag to bypass time generation for all-day events.
 * @return A formatted string like "ten o five am".
 */
std::string Dictionary::getTimePhrase(int hour, int minute, bool isAllDay)
{
    //if (isAllDay) return "all day";
    if (isAllDay) return "";

    std::string timePhrase = "";

    int hour12 = (hour == 0 || hour == 12) ? 12 : hour % 12;
    std::string ampm = (hour < 12) ? "am" : "pm";
    // add hour words
    timePhrase.append(getCardinalStr(hour12));
    timePhrase.append(" ");

    if (minute == 0) {
        timePhrase.append(ampm);
        timePhrase.append(" ");
    } else if (minute < 10) {
        timePhrase.append(" o ");
        timePhrase.append(getCardinalStr(minute));
        timePhrase.append(" ");
        timePhrase.append(ampm);
        timePhrase.append(" ");

    } else {
        timePhrase.append(getCardinalStr(minute));
        timePhrase.append(" ");
        timePhrase.append(ampm);
        timePhrase.append(" ");
    }

    return timePhrase;
}


/**
 * @brief Grapheme-to-Phoneme (G2P) model.
 * @param word The input string to be synthesized.
 * @return A vector containing the generated diphone sequence.
 * @details manual diphone sequence lookup, followed by trained decision tree model.
 */
std::vector<std::string> Dictionary::transcribeWordDecisionTree(const std::string& word)
{
    // 1. Clean and lowercase the input safely.
    std::string cleaned = word;
    std::transform(
        cleaned.begin(), cleaned.end(), cleaned.begin(),
                   [](unsigned char ch) {
                       return static_cast<char>(std::tolower(ch));
                   });
    cleaned.erase(
        cleaned.begin(),
                  std::find_if(cleaned.begin(), cleaned.end(),
                               [](unsigned char ch) { return !std::isspace(ch); }));
    cleaned.erase(
        std::find_if(cleaned.rbegin(), cleaned.rend(),
                     [](unsigned char ch) { return !std::isspace(ch); }).base(),
                  cleaned.end());

    if (cleaned.empty()) {
        return {};
    }

    // 2. Handle abbreviations.
    if (cleaned == "mr") {
        cleaned = "mister";
    } else if (cleaned == "mrs") {
        cleaned = "missus";
    }

    // 3. Return a manually specified pronunciation if available.
    const auto lexiconEntry = m_data.find(cleaned);
    if (lexiconEntry != m_data.end()) {
        return lexiconEntry->second;
    }

    // 4. Multi-letter grapheme table (list longest patterns first: 3 -> 2).
    // Using a plain array lets the compiler count the entries automatically.
    struct GraphemeRule {
        std::string_view pattern;
        std::string_view phoneme;
    };

    static constexpr GraphemeRule kGraphemeRules[] = {
        // 3-letter patterns
        {"igh", "ay"}, // night, light

        // 2-letter standard digraphs
        {"ee",  "iy"},
        {"ea",  "iy"},
        {"oa",  "ow"},
        {"ai",  "ey"},
        {"oo",  "uw"},
        {"th",  "th"},
        {"sh",  "sh"},
        {"ch",  "ch"},
        {"oi",  "oy"},
        {"oy",  "oy"},
        {"aw",  "ao"},
        {"au",  "ao"}
    };

    // Padding supplies boundary context for the single-letter prediction methods.
    const std::string w = "_" + cleaned + "___";
    std::vector<std::string> phonemes;

    const auto predictLetter = [this, &w](std::size_t i) -> std::string {
        const char p   = w[i - 1];
        const char c   = w[i];
        const char n   = w[i + 1];
        const char nn  = w[i + 2];
        const char nnn = w[i + 3];
        switch (c) {
            case 'a': return predictA(p, c, n, nn, nnn);
            case 'b': return predictB(p, c, n, nn, nnn);
            case 'c': return predictC(p, c, n, nn, nnn);
            case 'd': return predictD(p, c, n, nn, nnn);
            case 'e': return predictE(p, c, n, nn, nnn);
            case 'f': return predictF(p, c, n, nn, nnn);
            case 'g': return predictG(p, c, n, nn, nnn);
            case 'h': return predictH(p, c, n, nn, nnn);
            case 'i': return predictI(p, c, n, nn, nnn);
            case 'j': return predictJ(p, c, n, nn, nnn);
            case 'k': return predictK(p, c, n, nn, nnn);
            case 'l': return predictL(p, c, n, nn, nnn);
            case 'm': return predictM(p, c, n, nn, nnn);
            case 'n': return predictN(p, c, n, nn, nnn);
            case 'o': return predictO(p, c, n, nn, nnn);
            case 'p': return predictP(p, c, n, nn, nnn);
            case 'q': return predictQ(p, c, n, nn, nnn);
            case 'r': return predictR(p, c, n, nn, nnn);
            case 's': return predictS(p, c, n, nn, nnn);
            case 't': return predictT(p, c, n, nn, nnn);
            case 'u': return predictU(p, c, n, nn, nnn);
            case 'v': return predictV(p, c, n, nn, nnn);
            case 'w': return predictW(p, c, n, nn, nnn);
            case 'x': return predictX(p, c, n, nn, nnn);
            case 'y': return predictY(p, c, n, nn, nnn);
            case 'z': return predictZ(p, c, n, nn, nnn);
            default: {
                const auto it = m_consonantMap.find(c);
                return it != m_consonantMap.end() ? it->second : std::string();
            }
        }
    };

    // 5. Scan spelling and emit phonemes.
    for (std::size_t i = 0; i < cleaned.size();) {
        std::string output;
        std::size_t lettersConsumed = 1;

        // Contextual 2-letter exceptions (bread/head/dead and oar/boar)
        // if (i + 2 < cleaned.size() && cleaned.compare(i, 2, "ea") == 0 &&
        //     (cleaned[i + 2] == 'd' || cleaned[i + 2] == 't')) {
        //     output = "eh";
        // lettersConsumed = 2;
        // }

        if (i + 2 < cleaned.size() && cleaned.compare(i, 2, "ea") == 0 &&
            (cleaned[i + 2] == 'd' || cleaned[i + 2] == 't') &&
            cleaned != "read" && cleaned != "bead" && cleaned != "lead" &&
            cleaned != "beat" && cleaned != "heat" && cleaned != "meat" &&
            cleaned != "seat" && cleaned != "neat" && cleaned != "treat") {
            output = "eh";
        lettersConsumed = 2;
            }
            else if (i + 2 < cleaned.size() && cleaned.compare(i, 3, "oar") == 0) {
                output = "ao";
                lettersConsumed = 2; // Consumes "oa", leaving 'r' for the next step
            } else {
                // Check the lookup table
                for (const auto& rule : kGraphemeRules) {
                    if (i + rule.pattern.size() <= cleaned.size() &&
                        cleaned.compare(i, rule.pattern.size(), rule.pattern) == 0) {
                        output = std::string(rule.phoneme);
                    lettersConsumed = rule.pattern.size();
                    break;
                        }
                }
            }

            // Single-letter fallback
            if (lettersConsumed == 1) {
                if (cleaned[i] == 'y' && i == cleaned.size() - 1 &&
                    cleaned.substr(0, i).find_first_of("aeiou") == std::string::npos) {
                    output = "ay"; // fly, cry, sky
                    } else {
                        output = predictLetter(i + 1);
                    }
            }

            if (!output.empty() && output != "silent") {
                phonemes.push_back(output);
            }

            i += lettersConsumed;
    }

    return buildDiphoneList(phonemes);
}
