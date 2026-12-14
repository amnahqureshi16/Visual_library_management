#include "../include/BookBST.hpp"
#include "../include/JsonHelper.hpp"
#include <algorithm>
#include <sstream>

BookBST::BookBST() : root(nullptr), nodeCount(0) {}

BookBST::~BookBST() {
    clear();
}

void BookBST::clear() {
    destroyRec(root);
    root = nullptr;
    nodeCount = 0;
}

void BookBST::destroyRec(BSTNode* node) {
    if (!node) return;
    destroyRec(node->left);
    destroyRec(node->right);
    delete node;
}

BSTNode* BookBST::insertRec(BSTNode* node, const BSTNode& data, bool& inserted) {
    if (node == nullptr) {
        inserted = true;
        ++nodeCount;
        return new BSTNode(data.bookID, data.title, data.author, data.subject,
                           data.rackCode, data.shelfNumber, data.isAvailable);
    }
    if (data.bookID < node->bookID) {
        node->left = insertRec(node->left, data, inserted);
    } else if (data.bookID > node->bookID) {
        node->right = insertRec(node->right, data, inserted);
    } else {
        // Duplicate ID not inserted
        inserted = false;
    }
    return node;
}

bool BookBST::insert(int bookID,
                     const std::string& title,
                     const std::string& author,
                     const std::string& subject,
                     const std::string& rackCode,
                     const std::string& shelfNumber,
                     bool isAvailable) {
    bool inserted = false;
    BSTNode data(bookID, title, author, subject, rackCode, shelfNumber, isAvailable);
    root = insertRec(root, data, inserted);
    return inserted;
}

BSTNode* BookBST::findMin(BSTNode* node) const {
    while (node && node->left != nullptr) {
        node = node->left;
    }
    return node;
}

BSTNode* BookBST::deleteRec(BSTNode* node, int bookID, bool& deleted) {
    if (node == nullptr) return nullptr;

    if (bookID < node->bookID) {
        node->left = deleteRec(node->left, bookID, deleted);
    } else if (bookID > node->bookID) {
        node->right = deleteRec(node->right, bookID, deleted);
    } else {
        deleted = true;
        if (node->left == nullptr) {
            BSTNode* rightChild = node->right;
            delete node;
            --nodeCount;
            return rightChild;
        }
        if (node->right == nullptr) {
            BSTNode* leftChild = node->left;
            delete node;
            --nodeCount;
            return leftChild;
        }
        // Two children: replace with in-order successor (minimum in right subtree)
        BSTNode* successor = findMin(node->right);
        node->bookID = successor->bookID;
        node->title = successor->title;
        node->author = successor->author;
        node->subject = successor->subject;
        node->rackCode = successor->rackCode;
        node->shelfNumber = successor->shelfNumber;
        node->isAvailable = successor->isAvailable;

        bool dummy = false;
        node->right = deleteRec(node->right, successor->bookID, dummy);
    }
    return node;
}

bool BookBST::remove(int bookID) {
    bool deleted = false;
    root = deleteRec(root, bookID, deleted);
    return deleted;
}

BSTNode* BookBST::searchRec(BSTNode* node, int bookID) const {
    if (node == nullptr || node->bookID == bookID) {
        return node;
    }
    if (bookID < node->bookID) {
        return searchRec(node->left, bookID);
    }
    return searchRec(node->right, bookID);
}

BSTNode* BookBST::search(int bookID) const {
    return searchRec(root, bookID);
}

void BookBST::updateMetadata(int bookID,
                             const std::string& title,
                             const std::string& author,
                             const std::string& shelfNumber,
                             bool isAvailable) {
    BSTNode* node = search(bookID);
    if (!node) return;
    if (!title.empty()) node->title = title;
    if (!author.empty()) node->author = author;
    if (!shelfNumber.empty()) node->shelfNumber = shelfNumber;
    node->isAvailable = isAvailable;
}

BSTNode* BookBST::searchWithTrace(int bookID, std::vector<int>& visitedPath) const {
    visitedPath.clear();
    BSTNode* curr = root;
    while (curr != nullptr) {
        visitedPath.push_back(curr->bookID);
        if (bookID == curr->bookID) {
            return curr;
        } else if (bookID < curr->bookID) {
            curr = curr->left;
        } else {
            curr = curr->right;
        }
    }
    return nullptr;
}

void BookBST::inorderRec(BSTNode* node, std::vector<BSTNode*>& out) const {
    if (!node) return;
    inorderRec(node->left, out);
    out.push_back(node);
    inorderRec(node->right, out);
}

std::vector<int> BookBST::getInorderIDs() const {
    std::vector<BSTNode*> nodes;
    inorderRec(root, nodes);
    std::vector<int> ids;
    ids.reserve(nodes.size());
    for (BSTNode* n : nodes) {
        ids.push_back(n->bookID);
    }
    return ids;
}

int BookBST::heightRec(BSTNode* node) const {
    if (!node) return 0;
    return 1 + std::max(heightRec(node->left), heightRec(node->right));
}

int BookBST::height() const {
    return heightRec(root);
}

void BookBST::serializeNodeJson(BSTNode* node, std::string& out, int depth, int maxDepth) const {
    if (!node || depth > maxDepth) {
        out += "null";
        return;
    }
    out += "{";
    out += "\"bookID\":" + std::to_string(node->bookID) + ",";
    out += "\"title\":" + JsonHelper::quote(node->title) + ",";
    out += "\"subject\":" + JsonHelper::quote(node->subject) + ",";
    out += "\"rackCode\":" + JsonHelper::quote(node->rackCode) + ",";
    out += "\"isAvailable\":" + std::string(node->isAvailable ? "true" : "false") + ",";
    out += "\"left\":";
    serializeNodeJson(node->left, out, depth + 1, maxDepth);
    out += ",\"right\":";
    serializeNodeJson(node->right, out, depth + 1, maxDepth);
    out += "}";
}

std::string BookBST::toTreeJson(int /*maxNodesToRender*/) const {
    std::ostringstream out;
    out << "{";
    out << "\"nodeCount\":" << nodeCount << ",";
    out << "\"height\":" << height() << ",";

    std::vector<int> inorder = getInorderIDs();
    out << "\"inorderSample\":[";
    size_t limit = std::min<size_t>(inorder.size(), 25);
    for (size_t i = 0; i < limit; ++i) {
        if (i > 0) out << ",";
        out << inorder[i];
    }
    out << "],";

    std::string treeStr;
    serializeNodeJson(root, treeStr, 0, 5); // Depth <= 5 keeps SVG crisp & readable
    out << "\"root\":" << treeStr;
    out << "}";
    return out.str();
}
