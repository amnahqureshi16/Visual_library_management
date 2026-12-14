#ifndef BOOK_BST_HPP
#define BOOK_BST_HPP

#include <string>
#include <vector>

/**
 * Node in the Binary Search Tree, ordered by unique `bookID`.
 * Enables O(log n) average-case lookup by Book ID across all subject racks.
 */
struct BSTNode {
    int bookID;
    std::string title;
    std::string author;
    std::string subject;
    std::string rackCode;
    std::string shelfNumber;
    bool isAvailable;
    BSTNode* left;
    BSTNode* right;

    BSTNode(int id,
            const std::string& t,
            const std::string& a,
            const std::string& s,
            const std::string& rc,
            const std::string& sh,
            bool avail)
        : bookID(id),
          title(t),
          author(a),
          subject(s),
          rackCode(rc),
          shelfNumber(sh),
          isAvailable(avail),
          left(nullptr),
          right(nullptr) {}
};

/**
 * Binary Search Tree keyed by `bookID`.
 */
class BookBST {
private:
    BSTNode* root;
    int nodeCount;

    BSTNode* insertRec(BSTNode* node, const BSTNode& data, bool& inserted);
    BSTNode* deleteRec(BSTNode* node, int bookID, bool& deleted);
    BSTNode* findMin(BSTNode* node) const;
    BSTNode* searchRec(BSTNode* node, int bookID) const;
    void inorderRec(BSTNode* node, std::vector<BSTNode*>& out) const;
    void destroyRec(BSTNode* node);
    void serializeNodeJson(BSTNode* node, std::string& out, int depth, int maxDepth) const;
    int heightRec(BSTNode* node) const;

public:
    BookBST();
    ~BookBST();

    BookBST(const BookBST&) = delete;
    BookBST& operator=(const BookBST&) = delete;

    bool insert(int bookID,
                const std::string& title,
                const std::string& author,
                const std::string& subject,
                const std::string& rackCode,
                const std::string& shelfNumber,
                bool isAvailable);

    bool remove(int bookID);
    BSTNode* search(int bookID) const;
    void updateMetadata(int bookID,
                        const std::string& title,
                        const std::string& author,
                        const std::string& shelfNumber,
                        bool isAvailable);

    /**
     * Searches for a bookID while recording the visited node IDs
     * so the DSA Visualization UI can highlight the exact BST traversal path.
     */
    BSTNode* searchWithTrace(int bookID, std::vector<int>& visitedPath) const;

    std::vector<int> getInorderIDs() const;
    int size() const { return nodeCount; }
    int height() const;
    void clear();

    std::string toTreeJson(int maxNodesToRender = 63) const;
};

#endif // BOOK_BST_HPP
