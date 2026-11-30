#define BOOST_TEST_MODULE Test CipherAnalyzer
#include <boost/test/included/unit_test.hpp>
#include <builders/cipheranalyzerbuilder.h>
#include <builders/identityboxbuilder.h>
#include <builders/pboxbuilder.h>
#include <builders/roundbuilder.h>
#include <builders/sboxbuilder.h>
#include <src/helpers/helpers.h>

/*
 * A toy 8-bit SPN (two 4-bit S-boxes followed by a bit permutation), 4 rounds.
 *
 * The best 4-round differential characteristic has probability 9/4096:
 *
 *   round 1: 0x06 -> S 0x04 -> P 0x80   p = 3/8
 *   round 2: 0x80 -> S 0xd0 -> P 0x61   p = 1/4
 *   round 3: 0x61 -> S 0xaa -> P 0x0f   p = 1/16
 *   round 4: 0x0f -> S 0x0d -> P 0x94   p = 3/8
 */
namespace {

const vector<size_t> sbox_0{0x8, 0xa, 0xb, 0x1, 0xf, 0x5, 0x0, 0x3, 0x4, 0xd, 0x7, 0x2, 0xe, 0x6, 0x9, 0xc};
const vector<size_t> sbox_1{0xb, 0x7, 0x8, 0xc, 0x2, 0x3, 0x1, 0x9, 0x4, 0xa, 0xe, 0x6, 0xf, 0xd, 0x0, 0x5};
const vector<size_t> bit_perm{7, 5, 3, 1, 0, 4, 6, 2};

const size_t block_bits = 8;
const size_t round_cnt = 4;
const vector<double> exact_opt_probs{1.0, 3.0 / 8, 3.0 / 32, 3.0 / 256}; // best for 0..3 rounds
const double exact_best = 9.0 / 4096;                                    // best for 4 rounds
const double second_best = 1.0 / 512;                                    // best from any other input

CipherAnalyzerPtr build_cipher(double global_thresh) {
    RoundBuilderPtr round_builder = make_round_builder();
    round_builder->add_builder("Src", make_identitybox_builder(block_bits));
    round_builder->add_builder("S0", make_sbox_builder(4, 4, compute_diff_dist_table(sbox_0), true));
    round_builder->add_builder("S1", make_sbox_builder(4, 4, compute_diff_dist_table(sbox_1), true));
    round_builder->add_builder("P", make_pbox_builder(bit_perm));

    round_builder->add_connection("Src", "S0", BitsRange(0, 4), BitsRange(0, 4));
    round_builder->add_connection("Src", "S1", BitsRange(4, 4), BitsRange(0, 4));
    round_builder->add_connection("S0", "P", BitsRange(0, 4), BitsRange(0, 4));
    round_builder->add_connection("S1", "P", BitsRange(0, 4), BitsRange(4, 4));
    round_builder->set_src("Src");
    round_builder->set_dst("P");

    CipherAnalyzerBuilderPtr cipher_builder = make_cipher_analyzer_builder();
    cipher_builder->add_round_builder("Round", round_builder);
    for (size_t i = 0; i < round_cnt; i++) {
        cipher_builder->add_round_name("Round");
    }
    cipher_builder->set_opt_probs(exact_opt_probs);
    cipher_builder->set_global_thresh(global_thresh);

    return cipher_builder->build();
}

// Runs the search for one input difference and returns the best probability it reports.
double best_for_input(CipherAnalyzerPtr &cipher, const dynamic_bitset<> &input) {
    double best = 0.0;
    cipher->set_input(input, BitsRange(0, block_bits));
    auto [output, prob] = cipher->get_next_state();
    while (output.size() > 0) {
        best = max(best, prob);
        auto [next_output, next_prob] = cipher->get_next_state();
        output = next_output, prob = next_prob;
    }
    return best;
}

} // namespace

BOOST_AUTO_TEST_SUITE(test_cipher_analyzer_optimality)

BOOST_AUTO_TEST_CASE(finds_optimum_from_cold_start) {
    CipherAnalyzerPtr cipher = build_cipher(0.0);
    BOOST_TEST(best_for_input(cipher, to_dynamic_bitset(0x06U, block_bits)) == exact_best);
}

BOOST_AUTO_TEST_CASE(finds_optimum_with_known_lower_bound) {
    CipherAnalyzerPtr cipher = build_cipher(second_best);
    BOOST_TEST(best_for_input(cipher, to_dynamic_bitset(0x06U, block_bits)) == exact_best);
}

BOOST_AUTO_TEST_CASE(exhaustive_search_finds_optimum) {
    CipherAnalyzerPtr cipher = build_cipher(0.0);
    double best = 0.0;
    for (size_t weight = 1; weight <= block_bits; weight++) {
        dynamic_bitset<> input(block_bits);
        input.set(0, weight, 1);
        do {
            best = max(best, best_for_input(cipher, input));
        } while (increment_bits(input));
    }
    BOOST_TEST(best == exact_best);
}

BOOST_AUTO_TEST_SUITE_END()
