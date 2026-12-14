#ifndef ISSUE_QUEUE_HPP
#define ISSUE_QUEUE_HPP

#include <string>
#include <vector>

/**
 * Node in the FIFO Linked Queue for pending book issue requests.
 */
struct IssueRequestNode {
    int requestID;
    int bookID;
    std::string bookTitle;
    std::string subject;
    std::string studentName;
    std::string studentID;
    std::string requestedAt;
    std::string status;
    std::string resolvedAt;
    IssueRequestNode* next;

    IssueRequestNode(int reqId,
                     int bId,
                     const std::string& title,
                     const std::string& subj,
                     const std::string& sName,
                     const std::string& sId,
                     const std::string& timestamp,
                     const std::string& requestStatus = "Pending",
                     const std::string& resolutionTime = "")
        : requestID(reqId),
          bookID(bId),
          bookTitle(title),
          subject(subj),
          studentName(sName),
          studentID(sId),
          requestedAt(timestamp),
          status(requestStatus),
          resolvedAt(resolutionTime),
          next(nullptr) {}
};

/**
 * Linked-List FIFO Queue managing book issue requests.
 */
class IssueRequestQueue {
private:
    IssueRequestNode* front;
    IssueRequestNode* rear;
    int count;
    int nextRequestCounter;

public:
    IssueRequestQueue();
    ~IssueRequestQueue();

    IssueRequestQueue(const IssueRequestQueue&) = delete;
    IssueRequestQueue& operator=(const IssueRequestQueue&) = delete;

    int enqueue(int bookID,
                const std::string& bookTitle,
                const std::string& subject,
                const std::string& studentName,
                const std::string& studentID,
                const std::string& timestamp);

    // Used only when restoring the persistent request ledger.
    bool restore(int requestID,
                 int bookID,
                 const std::string& bookTitle,
                 const std::string& subject,
                 const std::string& studentName,
                 const std::string& studentID,
                 const std::string& requestedAt,
                 const std::string& status,
                 const std::string& resolvedAt);

    bool dequeue(IssueRequestNode& outRequest);
    bool removeByRequestID(int requestID);
    bool requeueFront(const IssueRequestNode& request);
    IssueRequestNode* findByRequestID(int requestID);
    const IssueRequestNode* findByRequestID(int requestID) const;
    int pendingCount() const;
    const IssueRequestNode* peek() const { return front; }
    bool isEmpty() const { return front == nullptr; }
    int size() const { return count; }
    void clear();
    void setNextRequestCounter(int nextValue) { nextRequestCounter = nextValue; }

    std::vector<IssueRequestNode> toVector() const;
    std::string toJson() const;
};

#endif // ISSUE_QUEUE_HPP
