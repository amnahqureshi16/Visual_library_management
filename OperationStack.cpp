#include "../include/OperationStack.hpp"
#include "../include/JsonHelper.hpp"
#include <sstream>

OperationStack::OperationStack(int maxItems)
    : topNode(nullptr), count(0), maxHistory(maxItems), nextOpCounter(1) {}

OperationStack::~OperationStack() {
    clear();
}

void OperationStack::clear() {
    OperationNode* curr = topNode;
    while (curr != nullptr) {
        OperationNode* toDelete = curr;
        curr = curr->next;
        delete toDelete;
    }
    topNode = nullptr;
    count = 0;
}

void OperationStack::trimExcess() {
    if (count <= maxHistory) return;
    OperationNode* curr = topNode;
    for (int i = 1; i < maxHistory && curr != nullptr; ++i) {
        curr = curr->next;
    }
    if (curr != nullptr && curr->next != nullptr) {
        OperationNode* tail = curr->next;
        curr->next = nullptr;
        while (tail != nullptr) {
            OperationNode* toDelete = tail;
            tail = tail->next;
            delete toDelete;
            --count;
        }
    }
}

void OperationStack::push(OperationType type,
                          const std::string& typeLabel,
                          const std::string& description,
                          const std::string& timestamp,
                          bool undoable,
                          const BookRecord& beforeState,
                          const BookRecord& afterState) {
    int opId = nextOpCounter++;
    OperationNode* newNode = new OperationNode(
        opId, type, typeLabel, description, timestamp, undoable, beforeState, afterState
    );
    newNode->next = topNode;
    topNode = newNode;
    ++count;
    trimExcess();
}

bool OperationStack::pop(OperationNode& outCopy) {
    if (topNode == nullptr) return false;
    OperationNode* toDelete = topNode;
    outCopy = *toDelete;
    outCopy.next = nullptr;
    topNode = topNode->next;
    delete toDelete;
    --count;
    return true;
}

std::vector<OperationNode> OperationStack::getRecent(int limit) const {
    std::vector<OperationNode> items;
    OperationNode* curr = topNode;
    int taken = 0;
    while (curr != nullptr && taken < limit) {
        items.push_back(*curr);
        curr = curr->next;
        ++taken;
    }
    return items;
}

std::string OperationStack::toJson(int limit) const {
    std::ostringstream out;
    out << "{";
    out << "\"size\":" << count << ",";
    out << "\"canUndo\":" << (topNode != nullptr && topNode->undoable ? "true" : "false") << ",";
    out << "\"items\":[";
    OperationNode* curr = topNode;
    int taken = 0;
    while (curr != nullptr && taken < limit) {
        if (taken > 0) out << ",";
        out << "{";
        out << "\"operationID\":" << curr->operationID << ",";
        out << "\"type\":" << JsonHelper::quote(curr->typeLabel) << ",";
        out << "\"description\":" << JsonHelper::quote(curr->description) << ",";
        out << "\"timestamp\":" << JsonHelper::quote(curr->timestamp) << ",";
        out << "\"undoable\":" << (curr->undoable ? "true" : "false") << ",";
        out << "\"isTop\":" << (taken == 0 ? "true" : "false");
        out << "}";
        curr = curr->next;
        ++taken;
    }
    out << "]}";
    return out.str();
}
