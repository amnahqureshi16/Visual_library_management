#include "../include/RackLinkedList.hpp"
#include "../include/JsonHelper.hpp"
#include <algorithm>
#include <cctype>
#include <cstdint>
#include <iomanip>
#include <sstream>

RackLinkedList::RackLinkedList(const std::string& code,
                               const std::string& subject,
                               const std::string& varName,
                               int shelves,
                               int perShelfCap)
    : head(nullptr),
      rackCode(code),
      subjectName(subject),
      listVariableName(varName),
      totalShelves(shelves),
      shelfCapacity(perShelfCap) {}

RackLinkedList::~RackLinkedList() {
    clear();
}

std::string RackLinkedList::toLower(const std::string& s) {
    std::string out = s;
    std::transform(out.begin(), out.end(), out.begin(), [](unsigned char c) {
        return static_cast<char>(std::tolower(c));
    });
    return out;
}

void RackLinkedList::clear() {
    BookNode* curr = head;
    while (curr != nullptr) {
        BookNode* toDelete = curr;
        curr = curr->next;
        delete toDelete;
    }
    head = nullptr;
}

bool RackLinkedList::isValidShelf(const std::string& shelfNumber) const {
    for (int i = 1; i <= totalShelves; ++i) {
        std::ostringstream oss;
        oss << "Shelf " << std::setw(2) << std::setfill('0') << i;
        if (shelfNumber == oss.str()) return true;
    }
    return false;
}

int RackLinkedList::countBooks() const {
    int count = 0;
    BookNode* curr = head;
    while (curr != nullptr) {
        ++count;
        curr = curr->next;
    }
    return count;
}

int RackLinkedList::countBooksInShelf(const std::string& shelfNumber) const {
    int count = 0;
    BookNode* curr = head;
    while (curr != nullptr) {
        if (curr->shelfNumber == shelfNumber) {
            ++count;
        }
        curr = curr->next;
    }
    return count;
}

int RackLinkedList::countAvailableBooks() const {
    int count = 0;
    BookNode* curr = head;
    while (curr != nullptr) {
        if (curr->isAvailable) {
            ++count;
        }
        curr = curr->next;
    }
    return count;
}

int RackLinkedList::countIssuedBooks() const {
    int count = 0;
    BookNode* curr = head;
    while (curr != nullptr) {
        if (!curr->isAvailable) {
            ++count;
        }
        curr = curr->next;
    }
    return count;
}

int RackLinkedList::getTotalCapacity() const {
    return totalShelves * shelfCapacity;
}

int RackLinkedList::getOccupiedSpaces() const {
    return countBooks();
}

int RackLinkedList::getRemainingSpaces() const {
    int rem = getTotalCapacity() - getOccupiedSpaces();
    return rem < 0 ? 0 : rem;
}

double RackLinkedList::getOccupancyPercentage() const {
    int cap = getTotalCapacity();
    if (cap <= 0) return 0.0;
    return (static_cast<double>(getOccupiedSpaces()) * 100.0) / static_cast<double>(cap);
}

bool RackLinkedList::isFull() const {
    return getOccupiedSpaces() >= getTotalCapacity();
}

bool RackLinkedList::isShelfFull(const std::string& shelfNumber) const {
    return countBooksInShelf(shelfNumber) >= shelfCapacity;
}

void RackLinkedList::setGeometry(int shelves, int perShelfCap) {
    totalShelves = shelves;
    shelfCapacity = perShelfCap;
}

int RackLinkedList::getHighestOccupiedShelfIndex() const {
    int maxIdx = 0;
    BookNode* curr = head;
    while (curr != nullptr) {
        // Expected format: "Shelf 01", "Shelf 02", ...
        size_t pos = curr->shelfNumber.find(' ');
        if (pos != std::string::npos) {
            try {
                int idx = std::stoi(curr->shelfNumber.substr(pos + 1));
                if (idx > maxIdx) maxIdx = idx;
            } catch (...) {}
        }
        curr = curr->next;
    }
    return maxIdx;
}

int RackLinkedList::getMaxBooksOnAnyShelf() const {
    int maxCount = 0;
    for (int i = 1; i <= totalShelves; ++i) {
        std::ostringstream oss;
        oss << "Shelf " << std::setw(2) << std::setfill('0') << i;
        int c = countBooksInShelf(oss.str());
        if (c > maxCount) maxCount = c;
    }
    return maxCount;
}

bool RackLinkedList::insertBook(const BookNode& bookData, std::string& errorMessage) {
    if (isFull()) {
        errorMessage = rackCode + " (" + subjectName + ") is completely full (" +
                       std::to_string(getTotalCapacity()) + "/" +
                       std::to_string(getTotalCapacity()) + " books).";
        return false;
    }

    if (!isValidShelf(bookData.shelfNumber)) {
        errorMessage = "Invalid shelf '" + bookData.shelfNumber + "' for " + rackCode +
                       ". Expected Shelf 01 to Shelf " +
                       (totalShelves < 10 ? "0" : "") + std::to_string(totalShelves) + ".";
        return false;
    }

    if (isShelfFull(bookData.shelfNumber)) {
        errorMessage = bookData.shelfNumber + " in " + rackCode + " (" + subjectName +
                       ") is full (" + std::to_string(shelfCapacity) + "/" +
                       std::to_string(shelfCapacity) + " books). Please select another shelf.";
        return false;
    }

    if (searchByID(bookData.bookID) != nullptr) {
        errorMessage = "Duplicate Book ID " + std::to_string(bookData.bookID) +
                       " already exists in " + rackCode + ".";
        return false;
    }

    // Allocate new singly linked list node on the heap
    BookNode* newNode = new BookNode(
        bookData.bookID,
        bookData.title,
        bookData.author,
        subjectName,
        bookData.shelfNumber,
        bookData.isAvailable,
        bookData.issuedTo,
        bookData.issueDate,
        bookData.spineColor
    );

    // Append at tail so shelf insertion order stays natural left-to-right
    if (head == nullptr) {
        head = newNode;
    } else {
        BookNode* curr = head;
        while (curr->next != nullptr) {
            curr = curr->next;
        }
        curr->next = newNode;
    }

    return true;
}

bool RackLinkedList::deleteBook(int bookID, BookRecord* deletedSnapshot) {
    if (head == nullptr) return false;

    if (head->bookID == bookID) {
        BookNode* toDelete = head;
        if (deletedSnapshot) {
            *deletedSnapshot = BookRecord::fromNode(toDelete, rackCode, listVariableName);
        }
        head = head->next;
        delete toDelete;
        return true;
    }

    BookNode* prev = head;
    BookNode* curr = head->next;
    while (curr != nullptr) {
        if (curr->bookID == bookID) {
            if (deletedSnapshot) {
                *deletedSnapshot = BookRecord::fromNode(curr, rackCode, listVariableName);
            }
            prev->next = curr->next;
            delete curr;
            return true;
        }
        prev = curr;
        curr = curr->next;
    }
    return false;
}

BookNode* RackLinkedList::searchByID(int bookID) const {
    BookNode* curr = head;
    while (curr != nullptr) {
        if (curr->bookID == bookID) {
            return curr;
        }
        curr = curr->next;
    }
    return nullptr;
}

std::vector<BookNode*> RackLinkedList::searchByTitle(const std::string& query) const {
    std::vector<BookNode*> matches;
    std::string q = toLower(query);
    BookNode* curr = head;
    while (curr != nullptr) {
        if (toLower(curr->title).find(q) != std::string::npos) {
            matches.push_back(curr);
        }
        curr = curr->next;
    }
    return matches;
}

std::vector<BookNode*> RackLinkedList::searchByAuthor(const std::string& query) const {
    std::vector<BookNode*> matches;
    std::string q = toLower(query);
    BookNode* curr = head;
    while (curr != nullptr) {
        if (toLower(curr->author).find(q) != std::string::npos) {
            matches.push_back(curr);
        }
        curr = curr->next;
    }
    return matches;
}

std::vector<BookRecord> RackLinkedList::getAllBooks() const {
    std::vector<BookRecord> records;
    BookNode* curr = head;
    while (curr != nullptr) {
        records.push_back(BookRecord::fromNode(curr, rackCode, listVariableName));
        curr = curr->next;
    }
    return records;
}

std::vector<BookRecord> RackLinkedList::findAvailableBooks() const {
    std::vector<BookRecord> records;
    BookNode* curr = head;
    while (curr != nullptr) {
        if (curr->isAvailable) {
            records.push_back(BookRecord::fromNode(curr, rackCode, listVariableName));
        }
        curr = curr->next;
    }
    return records;
}

bool RackLinkedList::updateBookDetails(int bookID,
                                       const std::string& newTitle,
                                       const std::string& newAuthor,
                                       const std::string& newShelfNumber,
                                       const std::string& newSpineColor,
                                       std::string& errorMessage) {
    BookNode* target = searchByID(bookID);
    if (!target) {
        errorMessage = "Book ID " + std::to_string(bookID) + " not found in " + rackCode + ".";
        return false;
    }

    if (!newShelfNumber.empty() && newShelfNumber != target->shelfNumber) {
        if (!isValidShelf(newShelfNumber)) {
            errorMessage = "Invalid shelf '" + newShelfNumber + "' for " + rackCode + ".";
            return false;
        }
        if (isShelfFull(newShelfNumber)) {
            errorMessage = newShelfNumber + " in " + rackCode + " is already full (" +
                           std::to_string(shelfCapacity) + "/" +
                           std::to_string(shelfCapacity) + ").";
            return false;
        }
        target->shelfNumber = newShelfNumber;
    }

    if (!newTitle.empty()) target->title = newTitle;
    if (!newAuthor.empty()) target->author = newAuthor;
    if (!newSpineColor.empty()) target->spineColor = newSpineColor;

    return true;
}

std::string RackLinkedList::getHeadAddressHex() const {
    if (head == nullptr) return "NULL";
    std::ostringstream oss;
    oss << "0x" << std::hex << reinterpret_cast<uintptr_t>(head);
    return oss.str();
}

std::string RackLinkedList::toJson(bool includeNodes, bool includeBorrowerInfo) const {
    std::ostringstream out;
    int occupied = getOccupiedSpaces();
    int totalCap = getTotalCapacity();
    int remaining = getRemainingSpaces();
    int availBooks = countAvailableBooks();
    int issuedBooks = countIssuedBooks();

    out << "{";
    out << "\"rackCode\":" << JsonHelper::quote(rackCode) << ",";
    out << "\"subject\":" << JsonHelper::quote(subjectName) << ",";
    out << "\"listName\":" << JsonHelper::quote(listVariableName) << ",";
    out << "\"headAddress\":" << JsonHelper::quote(getHeadAddressHex()) << ",";
    out << "\"totalShelves\":" << totalShelves << ",";
    out << "\"shelfCapacity\":" << shelfCapacity << ",";
    out << "\"totalCapacity\":" << totalCap << ",";
    out << "\"occupiedSpaces\":" << occupied << ",";
    out << "\"availableSpaces\":" << remaining << ",";
    out << "\"availableBooks\":" << availBooks << ",";
    out << "\"issuedBooks\":" << issuedBooks << ",";
    out << "\"occupancyPercent\":" << std::fixed << std::setprecision(1) << getOccupancyPercentage() << ",";

    // Per-shelf breakdown
    out << "\"shelves\":[";
    for (int i = 1; i <= totalShelves; ++i) {
        std::ostringstream shName;
        shName << "Shelf " << std::setw(2) << std::setfill('0') << i;
        std::string sStr = shName.str();
        int sOcc = countBooksInShelf(sStr);
        int sRem = shelfCapacity - sOcc;
        if (sRem < 0) sRem = 0;

        if (i > 1) out << ",";
        out << "{";
        out << "\"shelfNumber\":" << JsonHelper::quote(sStr) << ",";
        out << "\"capacity\":" << shelfCapacity << ",";
        out << "\"occupied\":" << sOcc << ",";
        out << "\"remaining\":" << sRem;
        if (includeNodes) {
            out << ",\"books\":[";
            bool firstBook = true;
            BookNode* curr = head;
            while (curr != nullptr) {
                if (curr->shelfNumber == sStr) {
                    if (!firstBook) out << ",";
                    firstBook = false;
                    out << "{";
                    out << "\"bookID\":" << curr->bookID << ",";
                    out << "\"title\":" << JsonHelper::quote(curr->title) << ",";
                    out << "\"author\":" << JsonHelper::quote(curr->author) << ",";
                    out << "\"subject\":" << JsonHelper::quote(curr->subject) << ",";
                    out << "\"rackCode\":" << JsonHelper::quote(rackCode) << ",";
                    out << "\"shelfNumber\":" << JsonHelper::quote(curr->shelfNumber) << ",";
                    out << "\"isAvailable\":" << (curr->isAvailable ? "true" : "false") << ",";
                    if (includeBorrowerInfo) {
                        out << "\"issuedTo\":" << JsonHelper::quote(curr->issuedTo) << ",";
                        out << "\"issueDate\":" << JsonHelper::quote(curr->issueDate) << ",";
                    }
                    out << "\"spineColor\":" << JsonHelper::quote(curr->spineColor);
                    out << "}";
                }
                curr = curr->next;
            }
            out << "]";
        }
        out << "}";
    }
    out << "]";

    if (includeNodes) {
        out << ",\"books\":[";
        BookNode* curr = head;
        bool first = true;
        while (curr != nullptr) {
            if (!first) out << ",";
            first = false;
            out << "{";
            out << "\"bookID\":" << curr->bookID << ",";
            out << "\"title\":" << JsonHelper::quote(curr->title) << ",";
            out << "\"author\":" << JsonHelper::quote(curr->author) << ",";
            out << "\"subject\":" << JsonHelper::quote(curr->subject) << ",";
            out << "\"rackCode\":" << JsonHelper::quote(rackCode) << ",";
            out << "\"shelfNumber\":" << JsonHelper::quote(curr->shelfNumber) << ",";
            out << "\"isAvailable\":" << (curr->isAvailable ? "true" : "false") << ",";
            if (includeBorrowerInfo) {
                out << "\"issuedTo\":" << JsonHelper::quote(curr->issuedTo) << ",";
                out << "\"issueDate\":" << JsonHelper::quote(curr->issueDate) << ",";
            }
            out << "\"spineColor\":" << JsonHelper::quote(curr->spineColor);
            out << "}";
            curr = curr->next;
        }
        out << "]";
    }

    out << "}";
    return out.str();
}

std::string RackLinkedList::toLinkedListChainJson() const {
    std::ostringstream out;
    out << "{";
    out << "\"rackCode\":" << JsonHelper::quote(rackCode) << ",";
    out << "\"subject\":" << JsonHelper::quote(subjectName) << ",";
    out << "\"listName\":" << JsonHelper::quote(listVariableName) << ",";
    out << "\"headAddress\":" << JsonHelper::quote(getHeadAddressHex()) << ",";
    out << "\"nodeCount\":" << countBooks() << ",";
    out << "\"nodes\":[";

    BookNode* curr = head;
    int index = 0;
    while (curr != nullptr) {
        if (index > 0) out << ",";
        std::ostringstream addr, nextAddr;
        addr << "0x" << std::hex << reinterpret_cast<uintptr_t>(curr);
        if (curr->next) {
            nextAddr << "0x" << std::hex << reinterpret_cast<uintptr_t>(curr->next);
        } else {
            nextAddr << "NULL";
        }

        out << "{";
        out << "\"index\":" << index << ",";
        out << "\"address\":" << JsonHelper::quote(addr.str()) << ",";
        out << "\"nextAddress\":" << JsonHelper::quote(nextAddr.str()) << ",";
        out << "\"bookID\":" << curr->bookID << ",";
        out << "\"title\":" << JsonHelper::quote(curr->title) << ",";
        out << "\"shelfNumber\":" << JsonHelper::quote(curr->shelfNumber) << ",";
        out << "\"isAvailable\":" << (curr->isAvailable ? "true" : "false");
        out << "}";

        curr = curr->next;
        ++index;
    }

    out << "]}";
    return out.str();
}
