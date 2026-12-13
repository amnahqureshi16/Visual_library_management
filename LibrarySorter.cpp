#include "../include/LibrarySorter.hpp"
#include <algorithm>
#include <cctype>

std::string LibrarySorter::toLower(const std::string& s) {
    std::string out = s;
    std::transform(out.begin(), out.end(), out.begin(), [](unsigned char c) {
        return static_cast<char>(std::tolower(c));
    });
    return out;
}

bool LibrarySorter::comesBefore(const BookRecord& a,
                                const BookRecord& b,
                                SortField field,
                                bool ascending) {
    if (field == SortField::BOOK_ID) {
        return ascending ? (a.bookID <= b.bookID) : (a.bookID >= b.bookID);
    }
    std::string la = toLower(a.title);
    std::string lb = toLower(b.title);
    if (la == lb) {
        return ascending ? (a.bookID <= b.bookID) : (a.bookID >= b.bookID);
    }
    return ascending ? (la < lb) : (la > lb);
}

void LibrarySorter::merge(std::vector<BookRecord>& arr,
                          int left,
                          int mid,
                          int right,
                          SortField field,
                          bool ascending) {
    int n1 = mid - left + 1;
    int n2 = right - mid;

    std::vector<BookRecord> leftPart(n1);
    std::vector<BookRecord> rightPart(n2);

    for (int i = 0; i < n1; ++i) leftPart[i] = arr[left + i];
    for (int j = 0; j < n2; ++j) rightPart[j] = arr[mid + 1 + j];

    int i = 0, j = 0, k = left;
    while (i < n1 && j < n2) {
        if (comesBefore(leftPart[i], rightPart[j], field, ascending)) {
            arr[k++] = leftPart[i++];
        } else {
            arr[k++] = rightPart[j++];
        }
    }

    while (i < n1) arr[k++] = leftPart[i++];
    while (j < n2) arr[k++] = rightPart[j++];
}

void LibrarySorter::mergeSortRange(std::vector<BookRecord>& arr,
                                   int left,
                                   int right,
                                   SortField field,
                                   bool ascending) {
    if (left >= right) return;
    int mid = left + (right - left) / 2;
    mergeSortRange(arr, left, mid, field, ascending);
    mergeSortRange(arr, mid + 1, right, field, ascending);
    merge(arr, left, mid, right, field, ascending);
}

void LibrarySorter::mergeSort(std::vector<BookRecord>& books,
                              SortField field,
                              bool ascending) {
    if (books.size() <= 1) return;
    mergeSortRange(books, 0, static_cast<int>(books.size()) - 1, field, ascending);
}
