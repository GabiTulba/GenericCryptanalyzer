#define BOOST_TEST_MODULE Test RoundFunction
#include <boost/test/included/unit_test.hpp>
#include <builders/identityboxbuilder.h>
#include <builders/pboxbuilder.h>
#include <builders/roundbuilder.h>
#include <builders/sboxbuilder.h>
#include <src/helpers/helpers.h>

/*
 * An 8-bit round where S-boxes feed other S-boxes directly:
 *   input -> S0 (bits 0..3), S1 (bits 4..7) -> bit wiring -> S2, S3 -> bit permutation P
 *
 * From input 0x70 only S1 is active, and its output alone sets the inputs of S2 and S3:
 *
 *   S1 output 0x7, p = 3/8: S2 gets 0x8 (best 1/4), S3 gets 0x5 (best 3/8) -> at most 9/256
 *   S1 output 0xb, p = 1/4: S2 gets 0x0 (1),        S3 gets 0xd (best 1/2) -> 1/8 = the optimum, output 0xc4
 */
namespace {

const vector<size_t> sbox_0{0xa, 0x0, 0x1, 0x4, 0x7, 0xe, 0xf, 0x2, 0xc, 0xb, 0x3, 0x9, 0xd, 0x8, 0x5, 0x6};
const vector<size_t> sbox_1{0xf, 0xe, 0x6, 0xb, 0x1, 0x4, 0x5, 0x8, 0x9, 0xd, 0x0, 0x3, 0xc, 0x7, 0xa, 0x2};
const vector<size_t> sbox_2{0x5, 0x1, 0x4, 0xc, 0x3, 0xd, 0x6, 0x9, 0x2, 0x0, 0xe, 0xf, 0xb, 0x8, 0x7, 0xa};
const vector<size_t> sbox_3{0x1, 0xe, 0x8, 0x0, 0xd, 0x7, 0x5, 0xb, 0x6, 0xa, 0xc, 0x2, 0x9, 0x4, 0xf, 0x3};
// Input bit j of S2/S3 (j < 4 for S2) comes from output bit wiring[j] of S0/S1 (< 4 for S0)
const vector<size_t> wiring{2, 1, 3, 6, 5, 0, 4, 7};
const vector<size_t> bit_perm{0, 7, 4, 1, 3, 2, 6, 5};

const size_t block_bits = 8;
const double best_prob = 1.0 / 8;
const double second_best_prob = 3.0 / 32; // best from any input other than 0x70

RoundFunctionPtr build_round() {
    RoundBuilderPtr round_builder = make_round_builder();
    round_builder->add_builder("Src", make_identitybox_builder(block_bits));
    round_builder->add_builder("S0", make_sbox_builder(4, 4, compute_diff_dist_table(sbox_0), true));
    round_builder->add_builder("S1", make_sbox_builder(4, 4, compute_diff_dist_table(sbox_1), true));
    round_builder->add_builder("S2", make_sbox_builder(4, 4, compute_diff_dist_table(sbox_2), true));
    round_builder->add_builder("S3", make_sbox_builder(4, 4, compute_diff_dist_table(sbox_3), true));
    round_builder->add_builder("P", make_pbox_builder(bit_perm));

    round_builder->add_connection("Src", "S0", BitsRange(0, 4), BitsRange(0, 4));
    round_builder->add_connection("Src", "S1", BitsRange(4, 4), BitsRange(0, 4));
    for (size_t j = 0; j < block_bits; j++) {
        size_t bit = wiring[j];
        round_builder->add_connection(bit < 4 ? "S0" : "S1", j < 4 ? "S2" : "S3", BitsRange(bit % 4, 1),
                                      BitsRange(j % 4, 1));
    }
    round_builder->add_connection("S2", "P", BitsRange(0, 4), BitsRange(0, 4));
    round_builder->add_connection("S3", "P", BitsRange(0, 4), BitsRange(4, 4));
    round_builder->set_src("Src");
    round_builder->set_dst("P");

    return round_builder->build();
}

// Returns the most likely output of the round for `input` among those at or above `thresh`
ProbEntry best_output(unsigned int input, double thresh) {
    RoundFunctionPtr round = build_round();
    round->set_input(to_dynamic_bitset(input, block_bits), BitsRange(0, block_bits));
    round->set_threshold(thresh);

    ProbEntry best{dynamic_bitset<>(0), 0.0};
    for (ProbEntry entry = round->get_next_state(); entry.first.size() > 0; entry = round->get_next_state()) {
        if (entry.second > best.second) {
            best = entry;
        }
    }
    return best;
}

} // namespace

BOOST_AUTO_TEST_SUITE(test_round_function_optimality)

BOOST_AUTO_TEST_CASE(finds_optimum_without_threshold) {
    auto [output, prob] = best_output(0x70U, 0.0);
    BOOST_TEST(prob == best_prob);
    BOOST_TEST(output == to_dynamic_bitset(0xc4U, block_bits));
}

// The regression: S1's most likely output fails the bound, and the search used to give up on S1's other outputs
BOOST_AUTO_TEST_CASE(finds_optimum_after_a_more_likely_output_fails) {
    auto [output, prob] = best_output(0x70U, second_best_prob);
    BOOST_TEST(prob == best_prob);
    BOOST_TEST(output == to_dynamic_bitset(0xc4U, block_bits));
}

BOOST_AUTO_TEST_SUITE_END()
