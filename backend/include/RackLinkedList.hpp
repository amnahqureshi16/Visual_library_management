#ifndef RACK_LINKED_LIST_HPP
#define RACK_LINKED_LIST_HPP

#include "BookNode.hpp"
#include <string>
#include <vector>

/**
 * Singly Linked List representing one physical Subject-wise Library Rack.
 * Every subject rack (e.g., MathematicsRack, ComputerScienceRack) is an
 * independent instance of this class with its own `head` pointer.
 */
class RackLinkedList {
private:
    BookNode* head;               // Head pointer of this rack's singly linked list
    std::string rackCode;         // e.g., "Rack 01"
    std::string subjectName;      // e.g., "Mathematics"
    std::string listVariableName; // e.g., "MathematicsRack" (for educational DSA display)
    int totalShelves;             // Configurable (default 5)
    int shelfCapacity;            // Configurable (default 10)

    static std::string toLower(const std::string& s);

public:
    RackLinkedList(const std::string& code,
                   const std::string& subject,
                   const std::string& varName,
                   int shelves = 5,
                   int perShelfCap = 10);

    ~RackLinkedList();

    // Disable accidental shallow copies of raw linked-list pointers
    RackLinkedList(const RackLinkedList&) = delete;
    RackLinkedList& operator=(const RackLinkedList&) = delete;

    // --- Core Singly Linked List Operations ---
    bool insertBook(const BookNode& bookData, std::string& errorMessage);
    bool deleteBook(int bookID, BookRecord* deletedSnapshot = nullptr);
    BookNode* searchByID(int bookID) const;
    std::vector<BookNode*> searchByTitle(const std::string& query) const;
    std::vector<BookNode*> searchByAuthor(const std::string& query) const;
    std::vector<BookRecord> getAllBooks() const;
    int countBooks() const;
    bool updateBookDetails(int bookID,
                           const std::string& newTitle,
                           const std::string& newAuthor,
                           const std::string& newShelfNumber,
                           const std::string& newSpineColor,
                           std::string& errorMessage);
    std::vector<BookRecord> findAvailableBooks() const;
    void clear();

    // --- Capacity & Shelf Calculations ---
    bool isFull() const;
    bool isShelfFull(const std::string& shelfNumber) const;
    int countBooksInShelf(const std::string& shelfNumber) const;
    int countAvailableBooks() const;
    int countIssuedBooks() const;
    int getTotalCapacity() const;
    int getOccupiedSpaces() const;
    int getRemainingSpaces() const;
    double getOccupancyPercentage() const;

    // --- Configuration ---
    void setGeometry(int shelves, int perShelfCap);
    int getTotalShelves() const { return totalShelves; }
    int getShelfCapacity() const { return shelfCapacity; }
    bool isValidShelf(const std::string& shelfNumber) const;
    int getHighestOccupiedShelfIndex() const;
    int getMaxBooksOnAnyShelf() const;

    // --- Metadata & Inspection ---
    const std::string& getRackCode() const { return rackCode; }
    const std::string& getSubjectName() const { return subjectName; }
    const std::string& getListVariableName() const { return listVariableName; }
    BookNode* getHead() const { return head; }
    std::string getHeadAddressHex() const;

    // --- Serialization ---
    std::string toJson(bool includeNodes = true,
                       bool includeBorrowerInfo = true) const;
    std::string toLinkedListChainJson() const;
};

#endif // RACK_LINKED_LIST_HPP
