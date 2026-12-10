#ifndef SIA_ALGORITHMS_SORT_HPP
#define SIA_ALGORITHMS_SORT_HPP

#include <cstddef>
#include <vector>

namespace sia {
namespace algorithms {

namespace detail {

template <typename T, typename Compare>
void mergeRange(std::vector<T>& items, std::vector<T>& buffer, std::size_t left,
                std::size_t middle, std::size_t right, Compare less) {
    std::size_t i = left;
    std::size_t j = middle;
    std::size_t k = left;
    while (i < middle && j < right) {
        if (less(items[j], items[i])) {
            buffer[k++] = items[j++];
        } else {
            buffer[k++] = items[i++];
        }
    }
    while (i < middle) {
        buffer[k++] = items[i++];
    }
    while (j < right) {
        buffer[k++] = items[j++];
    }
    for (std::size_t pos = left; pos < right; ++pos) {
        items[pos] = buffer[pos];
    }
}

template <typename T, typename Compare>
void mergeSortRange(std::vector<T>& items, std::vector<T>& buffer, std::size_t left,
                    std::size_t right, Compare less) {
    if (right - left <= 1) {
        return;
    }
    std::size_t middle = left + (right - left) / 2;
    mergeSortRange(items, buffer, left, middle, less);
    mergeSortRange(items, buffer, middle, right, less);
    mergeRange(items, buffer, left, middle, right, less);
}

}  // namespace detail

// Bubble sort dengan early-exit. O(n^2) terburuk, O(n) terbaik, stabil.
template <typename T, typename Compare>
void bubbleSort(std::vector<T>& items, Compare less) {
    std::size_t n = items.size();
    for (std::size_t i = 0; i + 1 < n; ++i) {
        bool swapped = false;
        for (std::size_t j = 0; j + 1 < n - i; ++j) {
            if (less(items[j + 1], items[j])) {
                T temp = items[j];
                items[j] = items[j + 1];
                items[j + 1] = temp;
                swapped = true;
            }
        }
        if (!swapped) {
            break;
        }
    }
}

// Selection sort. O(n^2) pada semua kasus, O(1) ruang tambahan.
template <typename T, typename Compare>
void selectionSort(std::vector<T>& items, Compare less) {
    std::size_t n = items.size();
    for (std::size_t i = 0; i + 1 < n; ++i) {
        std::size_t best = i;
        for (std::size_t j = i + 1; j < n; ++j) {
            if (less(items[j], items[best])) {
                best = j;
            }
        }
        if (best != i) {
            T temp = items[i];
            items[i] = items[best];
            items[best] = temp;
        }
    }
}

// Merge sort. O(n log n), O(n) ruang tambahan, stabil.
template <typename T, typename Compare>
void mergeSort(std::vector<T>& items, Compare less) {
    if (items.size() < 2) {
        return;
    }
    std::vector<T> buffer(items.size());
    detail::mergeSortRange(items, buffer, 0, items.size(), less);
}

}  // namespace algorithms
}  // namespace sia

#endif  // SIA_ALGORITHMS_SORT_HPP
