#ifndef SIA_ALGORITHMS_SEARCH_HPP
#define SIA_ALGORITHMS_SEARCH_HPP

#include <cstddef>
#include <vector>

namespace sia {
namespace algorithms {

// Pencarian berurutan pada data tak terurut. Kompleksitas O(n).
template <typename T, typename Key, typename Getter>
int linearSearch(const std::vector<T>& items, const Key& target, Getter getKey) {
    for (std::size_t i = 0; i < items.size(); ++i) {
        if (getKey(items[i]) == target) {
            return static_cast<int>(i);
        }
    }
    return -1;
}

// Pencarian biner pada data yang sudah terurut menurut key. Kompleksitas O(log n).
template <typename T, typename Key, typename Getter>
int binarySearch(const std::vector<T>& items, const Key& target, Getter getKey) {
    int left = 0;
    int right = static_cast<int>(items.size()) - 1;
    while (left <= right) {
        int mid = left + (right - left) / 2;
        Key current = getKey(items[static_cast<std::size_t>(mid)]);
        if (current == target) {
            return mid;
        }
        if (current < target) {
            left = mid + 1;
        } else {
            right = mid - 1;
        }
    }
    return -1;
}

}  // namespace algorithms
}  // namespace sia

#endif  // SIA_ALGORITHMS_SEARCH_HPP
