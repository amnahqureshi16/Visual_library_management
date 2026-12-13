#ifndef LIBRARY_SORTER_HPP
#define LIBRARY_SORTER_HPP

#include "BookNode.hpp"
#include <string>
#include <vector>

/**
 * Implements Merge Sort (O(n log n) guaranteed worst-case) from scratch in C++
 * to sort books alphabetically by Title or numerically by Book ID.
 */
class LibrarySorter {
public:
    enum class SortField {
        TITLE,
        BOOK_ID
    };

    static void mergeSort(std::vector<BookRecord>& books,
                          SortField field,
                          bool ascending = true);

private:
    static void mergeSortRange(std::vector<BookRecord>& arr,
                               int left,
                               int right,
                               SortField field,
                               bool ascending);

    static void merge(std::vector<BookRecord>& arr,
                      int left,
                      int mid,
                      int right,
                      SortField field,
                      bool ascending);

    static bool comesBefore(const BookRecord& a,
                            const BookRecord& b,
                            SortField field,
                            bool ascending);

    static std::string toLower(const std::string& s);
};

#endif // LIBRARY_SORTER_HPP
