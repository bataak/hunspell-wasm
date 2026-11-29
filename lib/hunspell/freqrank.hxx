/* Frequency-based reranking of Hunspell suggestions.
 *
 * Hunspell orders suggestions by the stage that produced them (REP, MAP,
 * swaps, ...) and, inside a stage, by the order of the rules in the .aff
 * file.  It has no notion of how likely a candidate is.  FreqRank adds an
 * optional final stage that reorders the suggestion list by a noisy-channel
 * style score
 *
 *     score(c | x) = d(c, x) - lambda * log P(c)
 *
 * where d is an optimal-string-alignment distance in which a vowel/vowel
 * substitution costs 0.5, a consonant/consonant substitution 1.5, any other
 * substitution, insertion, deletion or adjacent transposition 1, and
 * P(c) = (f(c) + 1) / (N + V) is the add-one estimate from a word-form
 * frequency list.  Lower scores come first; ties keep Hunspell's order.
 * If none of the candidates occurs in the frequency list the list is left
 * as it is: without corpus evidence the distance alone ranks worse than
 * Hunspell's stage order.
 *
 * Suggestions produced by a REP rule whose pattern is the whole misspelled
 * word (e.g. "REP руу$ уруу") are explicit corrections written by the
 * dictionary author; they stay in front of all other suggestions and are
 * only ranked among themselves.  With REPCOST set, a candidate obtained by
 * applying one specific REP rule to the misspelled word (pattern of at
 * least REPMIN characters, or anchored with ^ or $) has its distance
 * lowered to REPCOST, so the author's rules survive frequency ranking.
 *
 * The frequency file is plain UTF-8 text:
 *     # comment
 *     VOWELS аэоөуүиыеёюя      (characters treated as vowels; also turns on
 *                               the vowel-shift suggestion stage)
 *     LAMBDA 0.5               (optional, default 0.5)
 *     CAP 4                    (optional: log(f+1) is capped at this value,
 *                               so frequency cannot outweigh a whole edit)
 *     FLOOR 20                 (optional: counts below this are raised to it,
 *                               treating rare forms like unseen ones;
 *                               with no candidate at or above it the list
 *                               keeps Hunspell's order)
 *     TRANS 0.75               (optional: transposition cost, default 1)
 *     PAIRS 0.5 дт зс          (optional: cost of substituting the two
 *                               consonants of each pair, default 1.5)
 *     REPCOST 0.4              (optional: distance of a candidate made by
 *                               one specific REP rule; off by default)
 *     REPMIN 3                 (optional: shortest unanchored REP pattern,
 *                               in characters, that counts as specific;
 *                               default 3)
 *     word<TAB>count           (one surface form per line, lowercase)
 *
 * Nothing changes unless a frequency file is loaded.
 */
#ifndef FREQRANK_HXX_
#define FREQRANK_HXX_

#include <cstdint>
#include <string>
#include <vector>

#include "w_char.hxx"

class FreqRank {
 public:
  // Load a frequency file; returns the number of entries (0 on failure).
  size_t load(const char* path);
  bool loaded() const { return !offsets.empty(); }
  const std::vector<unsigned short>& vowel_set() const { return vowels; }
  // Reorder slst for the misspelled word (UTF-8 dictionaries only).
  void rank(const std::string& word, std::vector<std::string>& slst, int langnum,
            const std::vector<replentry>* reptable = NULL) const;

 private:
  std::string blob;                  // sorted words, '\0'-terminated
  std::vector<uint32_t> offsets;     // start of each word in blob
  std::vector<uint32_t> counts;      // frequency of each word
  std::vector<unsigned short> vowels;  // sorted UTF-16 code units
  std::vector<std::pair<unsigned short, unsigned short> > pairs;
  double lambda = 0.5;
  double logcap = -1.0;
  double floor_count = 0.0;
  double trans_cost = 1.0;
  double pair_cost = 1.5;
  double rep_cost = -1.0;
  size_t rep_min = 3;
  double logden = 0.0;               // log(N + V)

  uint32_t lookup(const std::string& w) const;
  bool is_vowel(unsigned short c) const;
  bool is_pair(unsigned short a, unsigned short b) const;
  void sort_by_score(const std::string& word, std::vector<std::string>& slst,
                     int langnum, const std::vector<std::string>& repouts) const;
  std::vector<std::string> rep_outputs(const std::string& lw,
                                       const std::vector<replentry>* reptable) const;
  double distance(const std::vector<unsigned short>& a,
                  const std::vector<unsigned short>& b,
                  const std::vector<unsigned short>& al,
                  const std::vector<unsigned short>& bl) const;
};

#endif
