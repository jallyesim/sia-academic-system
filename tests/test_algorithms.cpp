#include <cstddef>
#include <string>
#include <vector>

#include "algorithms/Search.hpp"
#include "algorithms/Sort.hpp"
#include "models/Student.hpp"
#include "test_common.hpp"

namespace {

using sia::algorithms::binarySearch;
using sia::algorithms::bubbleSort;
using sia::algorithms::linearSearch;
using sia::algorithms::mergeSort;
using sia::algorithms::selectionSort;
using sia::models::Student;
using sia::tests::Results;

bool ascending(const std::vector<int>& values) {
    for (std::size_t i = 0; i + 1 < values.size(); ++i) {
        if (values[i] > values[i + 1]) {
            return false;
        }
    }
    return true;
}

void expectSorted(Results& results, const std::vector<int>& input) {
    std::vector<int> expected = input;
    std::vector<int> bubble = input;
    std::vector<int> selection = input;
    std::vector<int> merge = input;

    mergeSort(expected, [](int a, int b) { return a < b; });
    bubbleSort(bubble, [](int a, int b) { return a < b; });
    selectionSort(selection, [](int a, int b) { return a < b; });
    mergeSort(merge, [](int a, int b) { return a < b; });

    SIA_CHECK(results, ascending(bubble));
    SIA_CHECK(results, ascending(selection));
    SIA_CHECK(results, ascending(merge));
    SIA_CHECK(results, bubble == expected);
    SIA_CHECK(results, selection == expected);
    SIA_CHECK(results, merge == expected);
}

}  // namespace

int main() {
    Results results;

    expectSorted(results, std::vector<int>());
    expectSorted(results, std::vector<int>(1, 7));
    expectSorted(results, {5, 1, 4, 2, 8});
    expectSorted(results, {3, 3, 1, 1, 2});
    expectSorted(results, {1, 2, 3, 4, 5});

    const std::vector<int> unsorted = {9, 2, 7, 4, 1};
    SIA_CHECK(results, linearSearch(unsorted, 7, [](int value) { return value; }) == 2);
    SIA_CHECK(results, linearSearch(unsorted, 99, [](int value) { return value; }) == -1);

    const std::vector<int> sorted = {1, 3, 5, 7, 9};
    SIA_CHECK(results, binarySearch(sorted, 1, [](int value) { return value; }) == 0);
    SIA_CHECK(results, binarySearch(sorted, 9, [](int value) { return value; }) == 4);
    SIA_CHECK(results, binarySearch(sorted, 5, [](int value) { return value; }) == 2);
    SIA_CHECK(results, binarySearch(sorted, 4, [](int value) { return value; }) == -1);

    std::vector<Student> students;
    Student a;
    a.nim = "20230003";
    a.nama = "Citra";
    Student b;
    b.nim = "20230001";
    b.nama = "Andi";
    Student c;
    c.nim = "20230002";
    c.nama = "Budi";
    students.push_back(a);
    students.push_back(b);
    students.push_back(c);

    mergeSort(students, [](const Student& x, const Student& y) { return x.nim < y.nim; });
    SIA_CHECK(results, students[0].nim == "20230001");
    SIA_CHECK(results, binarySearch(students, std::string("20230002"),
                                    [](const Student& s) { return s.nim; }) == 1);
    SIA_CHECK(results, linearSearch(students, std::string("20230003"),
                                    [](const Student& s) { return s.nim; }) == 2);

    // W7: stabilitas pengurutan — nilai kunci duplikat tidak boleh dibedakan.
    struct Tagged {
        int key;
        int tag;
    };
    std::vector<Tagged> tagged;
    tagged.push_back({2, 1});
    tagged.push_back({1, 2});
    tagged.push_back({2, 3});
    tagged.push_back({1, 4});
    tagged.push_back({2, 5});

    std::vector<Tagged> bubble = tagged;
    std::vector<Tagged> selection = tagged;
    std::vector<Tagged> merge = tagged;
    bubbleSort(bubble, [](const Tagged& x, const Tagged& y) { return x.key < y.key; });
    selectionSort(selection, [](const Tagged& x, const Tagged& y) { return x.key < y.key; });
    mergeSort(merge, [](const Tagged& x, const Tagged& y) { return x.key < y.key; });

    // Bubble dan merge stabil; selection hanya dijamin terurut.
    SIA_CHECK(results, bubble[0].key == 1 && bubble[1].key == 1 &&
                       bubble[2].key == 2 && bubble[3].key == 2 && bubble[4].key == 2);
    SIA_CHECK(results, selection[0].key == 1 && selection[1].key == 1 &&
                       selection[2].key == 2 && selection[3].key == 2 &&
                       selection[4].key == 2);
    SIA_CHECK(results, merge[0].tag == 2 && merge[1].tag == 4 &&
                       merge[2].tag == 1 && merge[3].tag == 3 && merge[4].tag == 5);

    return results.summary("test_algorithms");
}
