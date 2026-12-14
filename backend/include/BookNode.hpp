#ifndef BOOK_NODE_HPP
#define BOOK_NODE_HPP

#include <string>

/**
 * Core BookNode structure for each Rack's Singly Linked List.
 * Each rack maintains its own independent chain of BookNode objects
 * connected via the `next` pointer.
 */
struct BookNode {
    int bookID;
    std::string title;
    std::string author;
    std::string subject;
    std::string shelfNumber;   // e.g., "Shelf 01" .. "Shelf 05"
    bool isAvailable;          // true = on shelf & available, false = issued (still physically cataloged on shelf)
    std::string issuedTo;      // Borrower name / Student ID when issued
    std::string issueDate;     // Date/time string when issued
    std::string spineColor;    // Hex color for realistic book spine rendering
    BookNode* next;            // Pointer to next book in this rack's singly linked list

    BookNode(int id = 0,
             const std::string& t = "",
             const std::string& a = "",
             const std::string& s = "",
             const std::string& shelf = "Shelf 01",
             bool avail = true,
             const std::string& borrower = "",
             const std::string& iDate = "",
             const std::string& color = "#2C4A6E")
        : bookID(id),
          title(t),
          author(a),
          subject(s),
          shelfNumber(shelf),
          isAvailable(avail),
          issuedTo(borrower),
          issueDate(iDate),
          spineColor(color),
          next(nullptr) {}
};

/**
 * Snapshot value object used for Undo stack, sorting results, and API serialization
 * without exposing raw heap pointers outside the data structures.
 */
struct BookRecord {
    int bookID = 0;
    std::string title;
    std::string author;
    std::string subject;
    std::string rackCode;
    std::string rackName;
    std::string shelfNumber;
    bool isAvailable = true;
    std::string issuedTo;
    std::string issueDate;
    std::string spineColor = "#2C4A6E";

    static BookRecord fromNode(const BookNode* node,
                               const std::string& rackCode = "",
                               const std::string& rackName = "") {
        BookRecord rec;
        if (!node) return rec;
        rec.bookID = node->bookID;
        rec.title = node->title;
        rec.author = node->author;
        rec.subject = node->subject;
        rec.rackCode = rackCode;
        rec.rackName = rackName;
        rec.shelfNumber = node->shelfNumber;
        rec.isAvailable = node->isAvailable;
        rec.issuedTo = node->issuedTo;
        rec.issueDate = node->issueDate;
        rec.spineColor = node->spineColor;
        return rec;
    }
};

/**
 * Configurable library rack geometry.
 */
struct LibraryConfig {
    int shelvesPerRack = 5;
    int shelfCapacity = 10;

    int rackCapacity() const {
        return shelvesPerRack * shelfCapacity;
    }
};

#endif // BOOK_NODE_HPP
