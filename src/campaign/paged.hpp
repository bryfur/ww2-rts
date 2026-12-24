// A number for every square of the chart of which nearly all are nothing: only the pages of 4,096 squares in which something stands take room, and to wipe it out costs no more than what there was.
// One for each country at war, on two charts, would be hundreds of megabytes otherwise.
#pragma once
#include <cstddef>
#include <cstdint>
#include <vector>

namespace campaign {
template <class T> class Paged {
public:
    void assign(size_t squares) { size_ = squares, page_.assign((squares >> kBits) + 1, 0), data_.assign(kSize, T{}); }       // all nothing
    void clear() { size_ = 0, page_.clear(), data_.clear(); }
    size_t size() const { return size_; }
    bool empty() const { return !size_; }
    T operator[](size_t c) const { return data_[size_t(page_[c >> kBits]) << kBits | (c & (kSize - 1))]; }
    T& at(size_t c) {                                           // to write there
        uint16_t& p = page_[c >> kBits];
        if (!p) p = uint16_t(data_.size() >> kBits), data_.resize(data_.size() + kSize, T{});
        return data_[size_t(p) << kBits | (c & (kSize - 1))];
    }
private:
    static constexpr int kBits = 12;
    static constexpr size_t kSize = size_t(1) << kBits;
    size_t size_ = 0;
    std::vector<uint16_t> page_;                                // 0: the empty one, which stands first in `data_`
    std::vector<T> data_;
};
}  // namespace campaign
