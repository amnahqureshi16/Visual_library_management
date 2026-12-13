#include "../include/IssueQueue.hpp"
#include "../include/JsonHelper.hpp"
#include <sstream>

IssueRequestQueue::IssueRequestQueue()
    : front(nullptr), rear(nullptr), count(0), nextRequestCounter(1) {}

IssueRequestQueue::~IssueRequestQueue() {
    clear();
}

void IssueRequestQueue::clear() {
    IssueRequestNode* curr = front;
    while (curr != nullptr) {
        IssueRequestNode* toDelete = curr;
        curr = curr->next;
        delete toDelete;
    }
    front = nullptr;
    rear = nullptr;
    count = 0;
}

int IssueRequestQueue::enqueue(int bookID,
                               const std::string& bookTitle,
                               const std::string& subject,
                               const std::string& studentName,
                               const std::string& studentID,
                               const std::string& timestamp) {
    int reqId = nextRequestCounter++;
    IssueRequestNode* newNode = new IssueRequestNode(
        reqId, bookID, bookTitle, subject, studentName, studentID, timestamp
    );

    if (rear == nullptr) {
        front = rear = newNode;
    } else {
        rear->next = newNode;
        rear = newNode;
    }
    ++count;
    return reqId;
}

bool IssueRequestQueue::dequeue(IssueRequestNode& outRequest) {
    if (front == nullptr) return false;

    IssueRequestNode* toDelete = front;
    outRequest = *toDelete;
    outRequest.next = nullptr;

    front = front->next;
    if (front == nullptr) {
        rear = nullptr;
    }
    delete toDelete;
    --count;
    return true;
}

bool IssueRequestQueue::removeByRequestID(int requestID) {
    IssueRequestNode* prev = nullptr;
    IssueRequestNode* curr = front;
    while (curr) {
        if (curr->requestID == requestID) {
            if (prev) prev->next = curr->next;
            else front = curr->next;
            if (curr == rear) rear = prev;
            delete curr;
            --count;
            return true;
        }
        prev = curr;
        curr = curr->next;
    }
    return false;
}

bool IssueRequestQueue::requeueFront(const IssueRequestNode& request) {
    IssueRequestNode* newNode = new IssueRequestNode(
        request.requestID, request.bookID, request.bookTitle, request.subject,
        request.studentName, request.studentID, request.requestedAt,
        request.status, request.resolvedAt
    );
    newNode->next = front;
    front = newNode;
    if (rear == nullptr) rear = newNode;
    ++count;
    if (request.requestID >= nextRequestCounter) nextRequestCounter = request.requestID + 1;
    return true;
}

bool IssueRequestQueue::restore(int requestID,
                                int bookID,
                                const std::string& bookTitle,
                                const std::string& subject,
                                const std::string& studentName,
                                const std::string& studentID,
                                const std::string& requestedAt,
                                const std::string& status,
                                const std::string& resolvedAt) {
    if (requestID <= 0 || findByRequestID(requestID)) return false;
    IssueRequestNode* newNode = new IssueRequestNode(requestID, bookID, bookTitle, subject,
                                                      studentName, studentID, requestedAt,
                                                      status.empty() ? "Pending" : status, resolvedAt);
    if (rear == nullptr) front = rear = newNode;
    else { rear->next = newNode; rear = newNode; }
    ++count;
    if (requestID >= nextRequestCounter) nextRequestCounter = requestID + 1;
    return true;
}

IssueRequestNode* IssueRequestQueue::findByRequestID(int requestID) {
    for (IssueRequestNode* curr = front; curr; curr = curr->next)
        if (curr->requestID == requestID) return curr;
    return nullptr;
}

const IssueRequestNode* IssueRequestQueue::findByRequestID(int requestID) const {
    for (const IssueRequestNode* curr = front; curr; curr = curr->next)
        if (curr->requestID == requestID) return curr;
    return nullptr;
}

int IssueRequestQueue::pendingCount() const {
    int pending = 0;
    for (const IssueRequestNode* curr = front; curr; curr = curr->next)
        if (curr->status == "Pending") ++pending;
    return pending;
}

std::vector<IssueRequestNode> IssueRequestQueue::toVector() const {
    std::vector<IssueRequestNode> items;
    IssueRequestNode* curr = front;
    while (curr != nullptr) {
        items.push_back(*curr);
        curr = curr->next;
    }
    return items;
}

std::string IssueRequestQueue::toJson() const {
    std::ostringstream out;
    out << "{";
    out << "\"size\":" << pendingCount() << ",";
    out << "\"items\":[";
    IssueRequestNode* curr = front;
    int idx = 0;
    while (curr != nullptr) {
        if (curr->status != "Pending") { curr = curr->next; continue; }
        if (idx > 0) out << ",";
        out << "{";
        out << "\"position\":" << (idx + 1) << ",";
        out << "\"requestID\":" << curr->requestID << ",";
        out << "\"bookID\":" << curr->bookID << ",";
        out << "\"bookTitle\":" << JsonHelper::quote(curr->bookTitle) << ",";
        out << "\"subject\":" << JsonHelper::quote(curr->subject) << ",";
        out << "\"studentName\":" << JsonHelper::quote(curr->studentName) << ",";
        out << "\"studentID\":" << JsonHelper::quote(curr->studentID) << ",";
        out << "\"requestedAt\":" << JsonHelper::quote(curr->requestedAt) << ",";
        out << "\"status\":" << JsonHelper::quote(curr->status) << ",";
        out << "\"resolvedAt\":" << JsonHelper::quote(curr->resolvedAt);
        out << "}";
        curr = curr->next;
        ++idx;
    }
    out << "]}";
    return out.str();
}
