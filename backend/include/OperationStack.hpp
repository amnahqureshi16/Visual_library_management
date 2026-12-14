#ifndef OPERATION_STACK_HPP
#define OPERATION_STACK_HPP

#include "BookNode.hpp"
#include <string>
#include <vector>

enum class OperationType {
    ADD_BOOK,
    DELETE_BOOK,
    UPDATE_BOOK,
    ISSUE_BOOK,
    RETURN_BOOK,
    ENQUEUE_REQUEST,
    PROCESS_REQUEST,
    CONFIG_UPDATE
};

/**
 * Node in the LIFO Linked Stack storing recent library operations
 * and snapshots required to perform real Undo operations.
 */
struct OperationNode {
    int operationID;
    OperationType type;
    std::string typeLabel;
    std::string description;
    std::string timestamp;
    bool undoable;
    BookRecord beforeState;
    BookRecord afterState;
    OperationNode* next;

    OperationNode(int opId,
                  OperationType t,
                  const std::string& label,
                  const std::string& desc,
                  const std::string& ts,
                  bool canUndo,
                  const BookRecord& beforeRec,
                  const BookRecord& afterRec)
        : operationID(opId),
          type(t),
          typeLabel(label),
          description(desc),
          timestamp(ts),
          undoable(canUndo),
          beforeState(beforeRec),
          afterState(afterRec),
          next(nullptr) {}
};

/**
 * Linked-List LIFO Stack for recent activity tracking and Undo support.
 */
class OperationStack {
private:
    OperationNode* topNode;
    int count;
    int maxHistory;
    int nextOpCounter;

    void trimExcess();

public:
    explicit OperationStack(int maxItems = 50);
    ~OperationStack();

    OperationStack(const OperationStack&) = delete;
    OperationStack& operator=(const OperationStack&) = delete;

    void push(OperationType type,
              const std::string& typeLabel,
              const std::string& description,
              const std::string& timestamp,
              bool undoable,
              const BookRecord& beforeState = BookRecord(),
              const BookRecord& afterState = BookRecord());

    bool pop(OperationNode& outCopy);
    const OperationNode* peek() const { return topNode; }
    bool isEmpty() const { return topNode == nullptr; }
    int size() const { return count; }
    void clear();

    std::vector<OperationNode> getRecent(int limit = 20) const;
    std::string toJson(int limit = 20) const;
};

#endif // OPERATION_STACK_HPP
