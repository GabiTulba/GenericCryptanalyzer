#include "sbox.h"

using namespace std;

const ProbTableLine *SBox::find_row(const dynamic_bitset<> &input) const {
    auto row = prob_table->find(input);
    if (row == prob_table->end() || row->second.empty()) {
        return nullptr;
    }
    return &row->second;
}

double SBox::get_best_prob() { return table_row == nullptr ? 0.0 : (*table_row)[0].second; }

SBox::SBox(size_t in_size, size_t out_size, ProbTablePtr prob_table, bool is_exhaustive) noexcept(false)
    : AbstractBox(in_size, out_size), prob_table(prob_table), table_row(nullptr), table_idx(0),
      is_exhaustive(is_exhaustive) {
    if (prob_table == nullptr || prob_table->empty()) {
        throw std::logic_error("prob_table must be non-null and non-empty");
    }
    if (in_size != prob_table->begin()->first.size()) {
        throw std::logic_error("input size must be equal with prob_table's input size");
    }

    // The input starts as the zero difference, which must map to the zero output difference with probability 1
    table_row = find_row(in_bits);
    if (table_row == nullptr) {
        throw std::logic_error("prob_table must have an entry for the zero input difference");
    }
    if (out_size != (*table_row)[0].first.size()) {
        throw std::logic_error("output size must be equal with prob_table's element size");
    }
}

void SBox::determine_next() {
    if (table_row == nullptr) {
        // The input has no possible output
        is_det = true;
        prob = 0.0;
        return;
    }
    if ((table_idx < table_row->size() && is_exhaustive) || table_idx == 0) {
        const ProbEntry &entry = (*table_row)[table_idx];
        out_bits = entry.first;
        prob = entry.second;
        table_idx++;
    }
    if (table_idx == table_row->size() || !is_exhaustive) {
        is_det = true;
    }
}

void SBox::reset_determination() {
    AbstractBox::reset_determination();
    table_idx = 0;
    // An input that is not in the table has no outputs, so the box stays determined until its input changes
    is_det = (table_row == nullptr);
}

void SBox::set_input(dynamic_bitset<> bits, const BitsRange &rng) {
    AbstractBox::set_input(bits, rng);
    table_row = find_row(in_bits);
    table_idx = 0;
    is_det = (table_row == nullptr);
}
