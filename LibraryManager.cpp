#include "../include/LibraryManager.hpp"
#include "../include/JsonHelper.hpp"
#include <algorithm>
#include <cctype>
#include <ctime>
#include <fstream>
#include <iomanip>
#include <sstream>
#include <chrono>

LibraryManager::LibraryManager(const std::string& dataDirectory)
    : MathematicsRack("Rack 01", "Mathematics & Applied Sciences", "MathematicsRack", 5, 10),
      EnglishRack("Rack 02", "English Language & Literature", "EnglishRack", 5, 10),
      PhysicsRack("Rack 03", "Physics & Astronomy", "PhysicsRack", 5, 10),
      ChemistryRack("Rack 04", "Chemistry & Chemical Sciences", "ChemistryRack", 5, 10),
      ComputerScienceRack("Rack 05", "Computer Science & Information Technology", "ComputerScienceRack", 5, 10),
      BBARack("Rack 06", "Business Administration & Management", "BBARack", 5, 10),
      AccountingRack("Rack 07", "Accounting, Finance & Auditing", "AccountingRack", 5, 10),
      EconomicsRack("Rack 08", "Economics & Public Policy", "EconomicsRack", 5, 10),
      PsychologyRack("Rack 09", "Psychology & Behavioral Sciences", "PsychologyRack", 5, 10),
      SociologyRack("Rack 10", "Sociology & Social Research", "SociologyRack", 5, 10),
      UrduFictionRack("Rack 11", "Urdu Fiction", "UrduFictionRack", 5, 10),
      EnglishFictionRack("Rack 12", "English Fiction", "EnglishFictionRack", 5, 10),
      activityStack(50),
      dataDir(dataDirectory) {
    booksDbPath = dataDir + "/library_books.db";
    sampleDbPath = dataDir + "/sample_books.db";
    configFilePath = dataDir + "/library_config.cfg";
    studentsDbPath = dataDir + "/students.db";
    loanHistoryDbPath = dataDir + "/loan_history.db";
    issueRequestsDbPath = dataDir + "/issue_requests.db";
    sampleRequestsDbPath = dataDir + "/sample_requests.db";
}

std::vector<RackLinkedList*> LibraryManager::getAllRackPtrs() {
    return {
        &MathematicsRack,
        &EnglishRack,
        &PhysicsRack,
        &ChemistryRack,
        &ComputerScienceRack,
        &BBARack,
        &AccountingRack,
        &EconomicsRack,
        &PsychologyRack,
        &SociologyRack,
        &UrduFictionRack,
        &EnglishFictionRack
    };
}

std::vector<const RackLinkedList*> LibraryManager::getAllRackPtrsConst() const {
    return {
        &MathematicsRack,
        &EnglishRack,
        &PhysicsRack,
        &ChemistryRack,
        &ComputerScienceRack,
        &BBARack,
        &AccountingRack,
        &EconomicsRack,
        &PsychologyRack,
        &SociologyRack,
        &UrduFictionRack,
        &EnglishFictionRack
    };
}

std::string LibraryManager::toLower(const std::string& s) {
    std::string out = s;
    std::transform(out.begin(), out.end(), out.begin(), [](unsigned char c) {
        return static_cast<char>(std::tolower(c));
    });
    return out;
}

std::string LibraryManager::currentTimestamp() {
    std::time_t now = std::time(nullptr);
    std::tm* tmPtr = std::localtime(&now);
    char buf[32];
    if (tmPtr && std::strftime(buf, sizeof(buf), "%Y-%m-%d %H:%M:%S", tmPtr)) {
        return std::string(buf);
    }
    return "2026-01-01 00:00:00";
}

std::string LibraryManager::pickDefaultSpineColor(int bookID, const std::string& subject) {
    static const char* palette[] = {
        "#1E3A5F", // Deep Oxford Navy
        "#7C2D36", // Classic Burgundy
        "#2F5D50", // Library Forest Green
        "#8B5A2B", // Warm Leather Tan
        "#4A3F6B", // Academic Plum
        "#2A6270", // Slate Teal
        "#9A6B2F", // Ochre Gold
        "#5D3A3A", // Mahogany
        "#365314", // Olive Scholar
        "#3B4D6B"  // Steel Indigo
    };
    size_t hash = static_cast<size_t>(bookID >= 0 ? bookID : -bookID);
    for (unsigned char c : subject) hash = hash * 31 + c;
    return palette[hash % 10];
}

RackLinkedList* LibraryManager::findRack(const std::string& rackIdentifier) {
    std::string q = toLower(rackIdentifier);
    if (q == "mathematics" || q == "mathematics & applied sciences") q = "mathematics & applied sciences";
    if (q == "english" || q == "english literature" || q == "english language & literature") q = "english language & literature";
    if (q == "physics" || q == "physics & astronomy") q = "physics & astronomy";
    if (q == "chemistry" || q == "chemistry & chemical sciences") q = "chemistry & chemical sciences";
    if (q == "computer science" || q == "cs" || q == "computer science & information technology") q = "computer science & information technology";
    if (q == "bba" || q == "business administration (bba)") q = "business administration";
    if (q == "business administration" || q == "business administration & management") q = "business administration & management";
    if (q == "accounting" || q == "accounting & finance") q = "accounting and finance";
    if (q == "accounting and finance" || q == "accounting, finance & auditing") q = "accounting, finance & auditing";
    if (q == "economics" || q == "economics & public policy") q = "economics & public policy";
    if (q == "psychology" || q == "psychology & behavioral sciences") q = "psychology & behavioral sciences";
    if (q == "sociology" || q == "sociology & social research") q = "sociology & social research";
    if (q == "urdu" || q == "urdu fiction") q = "urdu fiction";
    if (q == "english fiction") q = "english fiction";

    for (RackLinkedList* rack : getAllRackPtrs()) {
        if (toLower(rack->getRackCode()) == q ||
            toLower(rack->getSubjectName()) == q ||
            toLower(rack->getListVariableName()) == q) {
            return rack;
        }
    }
    return nullptr;
}

const RackLinkedList* LibraryManager::findRackConst(const std::string& rackIdentifier) const {
    std::string q = toLower(rackIdentifier);
    if (q == "mathematics" || q == "mathematics & applied sciences") q = "mathematics & applied sciences";
    if (q == "english" || q == "english literature" || q == "english language & literature") q = "english language & literature";
    if (q == "physics" || q == "physics & astronomy") q = "physics & astronomy";
    if (q == "chemistry" || q == "chemistry & chemical sciences") q = "chemistry & chemical sciences";
    if (q == "computer science" || q == "cs" || q == "computer science & information technology") q = "computer science & information technology";
    if (q == "bba" || q == "business administration (bba)") q = "business administration";
    if (q == "business administration" || q == "business administration & management") q = "business administration & management";
    if (q == "accounting" || q == "accounting & finance") q = "accounting and finance";
    if (q == "accounting and finance" || q == "accounting, finance & auditing") q = "accounting, finance & auditing";
    if (q == "economics" || q == "economics & public policy") q = "economics & public policy";
    if (q == "psychology" || q == "psychology & behavioral sciences") q = "psychology & behavioral sciences";
    if (q == "sociology" || q == "sociology & social research") q = "sociology & social research";
    if (q == "urdu" || q == "urdu fiction") q = "urdu fiction";
    if (q == "english fiction") q = "english fiction";

    for (const RackLinkedList* rack : getAllRackPtrsConst()) {
        if (toLower(rack->getRackCode()) == q ||
            toLower(rack->getSubjectName()) == q ||
            toLower(rack->getListVariableName()) == q) {
            return rack;
        }
    }
    return nullptr;
}

std::string LibraryManager::escapeField(const std::string& s) {
    std::string out;
    out.reserve(s.size());
    for (char c : s) {
        if (c == '\\') out += "\\\\";
        else if (c == '|') out += "\\p";
        else if (c == '\n') out += "\\n";
        else if (c == '\r') continue;
        else out.push_back(c);
    }
    return out;
}

std::string LibraryManager::unescapeField(const std::string& s) {
    std::string out;
    out.reserve(s.size());
    for (size_t i = 0; i < s.size(); ++i) {
        if (s[i] == '\\' && i + 1 < s.size()) {
            char n = s[i + 1];
            if (n == '\\') { out.push_back('\\'); ++i; }
            else if (n == 'p') { out.push_back('|'); ++i; }
            else if (n == 'n') { out.push_back('\n'); ++i; }
            else out.push_back(s[i]);
        } else {
            out.push_back(s[i]);
        }
    }
    return out;
}

long long LibraryManager::currentMillis() const {
    return std::chrono::duration_cast<std::chrono::milliseconds>(
        std::chrono::system_clock::now().time_since_epoch()).count();
}

std::string LibraryManager::millisToDate(long long millis) {
    if (millis <= 0) return "";
    std::time_t seconds = static_cast<std::time_t>(millis / 1000);
    std::tm* tmPtr = std::gmtime(&seconds);
    char buf[32];
    if (tmPtr && std::strftime(buf, sizeof(buf), "%Y-%m-%d", tmPtr)) return std::string(buf);
    return "";
}

int LibraryManager::countActiveLoans(const std::string& studentID) const {
    int count = 0;
    for (const LoanHistoryRecord& r : loanHistory) {
        if (!r.returned && r.studentID == studentID) ++count;
    }
    return count;
}

int LibraryManager::nextTransactionID() const {
    int maxID = 0;
    for (const LoanHistoryRecord& r : loanHistory) if (r.transactionID > maxID) maxID = r.transactionID;
    return maxID + 1;
}

// Borrowers are stored as "Full Name (STUDENT-ID)". Older data used "(#2401001)", so the
// optional leading '#' and any padding are ignored when the ID is extracted.
static std::string extractBorrowerID(const std::string& borrower) {
    size_t open = borrower.rfind('(');
    size_t close = borrower.rfind(')');
    if (open == std::string::npos || close == std::string::npos || close <= open) return "";
    std::string id = borrower.substr(open + 1, close - open - 1);
    size_t first = id.find_first_not_of(" #\t");
    if (first == std::string::npos) return "";
    size_t last = id.find_last_not_of(" \t");
    return id.substr(first, last - first + 1);
}

static std::string formatTimestampFromMillis(long long millis) {
    std::time_t seconds = static_cast<std::time_t>(millis / 1000);
    std::tm* tmPtr = std::localtime(&seconds);
    char buf[32];
    if (tmPtr && std::strftime(buf, sizeof(buf), "%Y-%m-%d %H:%M:%S", tmPtr)) return std::string(buf);
    return "";
}

bool LibraryManager::getStudentIdentity(const std::string& studentID,
                                        const std::string& name,
                                        std::string& resolvedName) const {
    if (studentID.empty() || name.empty()) return false;
    std::string idLower = toLower(studentID);
    std::string nameLower = toLower(name);
    for (const StudentRecord& s : students) {
        if (toLower(s.studentID) == idLower && toLower(s.name) == nameLower) {
            resolvedName = s.name;
            return true;
        }
    }
    // Only registered students may sign in; otherwise requests and loans would be filed
    // under identities the administrator can never see.
    return false;
}

bool LibraryManager::loginStudent(const std::string& studentID,
                                  const std::string& name,
                                  std::string& resolvedName) {
    if (!getStudentIdentity(studentID, name, resolvedName)) return false;
    std::string previousLogin;
    for (StudentRecord& s : students) {
        if (s.studentID == studentID) {
            previousLogin = s.lastLogin;
            s.lastLogin = std::to_string(currentMillis());
            break;
        }
    }
    if (!saveStudents()) {
        for (StudentRecord& s : students) {
            if (s.studentID == studentID) {
                s.lastLogin = previousLogin;
                break;
            }
        }
        resolvedName.clear();
        return false;
    }
    return true;
}

bool LibraryManager::registerStudent(const std::string& studentID,
                                     const std::string& name,
                                     std::string& error) {
    if (studentID.empty() || name.empty()) {
        error = "Student ID and full name are required";
        return false;
    }
    if (studentID.find('|') != std::string::npos || name.find('|') != std::string::npos ||
        studentID.find('\n') != std::string::npos || name.find('\n') != std::string::npos) {
        error = "Student ID and name contain invalid characters";
        return false;
    }
    std::string idLower = toLower(studentID);
    for (const StudentRecord& s : students) {
        if (toLower(s.studentID) == idLower) {
            error = "This student ID is already registered. Please sign in.";
            return false;
        }
    }
    students.push_back({studentID, name, ""});
    if (!saveStudents()) {
        students.pop_back();
        error = "Could not save the new student";
        return false;
    }
    return true;
}

bool LibraryManager::addLoanRecord(int bookID,
                                   const std::string& studentID,
                                   const std::string& studentName) {
    if (studentID.empty()) return false;
    if (countActiveLoans(studentID) >= 3) return false;
    long long now = currentMillis();
    LoanHistoryRecord r;
    r.transactionID = nextTransactionID();
    r.studentID = studentID;
    r.studentName = studentName;
    r.bookID = bookID;
    r.issueDate = std::to_string(now);
    r.dueDate = std::to_string(now + 7LL * 24LL * 60LL * 60LL * 1000LL);
    r.returnDate = "0";
    r.fine = 0;
    r.returned = false;
    loanHistory.push_back(r);
    if (!saveLoanHistory()) {
        loanHistory.pop_back();
        return false;
    }
    return true;
}

bool LibraryManager::markLoanReturned(int bookID, const std::string& studentID) {
    long long now = currentMillis();
    for (LoanHistoryRecord& r : loanHistory) {
        if (!r.returned && r.studentID == studentID && r.bookID == bookID) {
            std::string oldReturn = r.returnDate;
            int oldFine = r.fine;
            bool oldReturned = r.returned;
            r.returned = true;
            r.returnDate = std::to_string(now);
            try {
                long long due = std::stoll(r.dueDate);
                if (now > due) r.fine = static_cast<int>((now - due) / (24LL * 60LL * 60LL * 1000LL) + 1);
            } catch (...) {}
            if (!saveLoanHistory()) {
                r.returned = oldReturned;
                r.returnDate = oldReturn;
                r.fine = oldFine;
                return true;
            }
            return true;
        }
    }
    // Books issued by the desk to a free-text borrower (or imported seed data) have no loan
    // record to close; the shelf state alone decides whether the return succeeds.
    return true;
}

// Keeps the shelf (which book is issued to whom) and the loan ledger (what a student sees in
// My Books) describing the same facts, whichever portal or data file they came from.
void LibraryManager::reconcileLoans() {
    const long long DAY = 24LL * 60LL * 60LL * 1000LL;
    long long now = currentMillis();
    bool loansChanged = false;
    bool booksChanged = false;

    // 1. An active loan must point at a book that is still issued to that student.
    for (LoanHistoryRecord& r : loanHistory) {
        if (r.returned) continue;
        BSTNode* indexed = bookIndexBST.search(r.bookID);
        const RackLinkedList* rack = indexed ? findRackConst(indexed->subject) : nullptr;
        const BookNode* node = rack ? rack->searchByID(r.bookID) : nullptr;
        bool stillIssued = node && !node->isAvailable && extractBorrowerID(node->issuedTo) == r.studentID;
        if (!stillIssued) {
            r.returned = true;
            r.returnDate = std::to_string(now);
            loansChanged = true;
        }
    }

    // 2. Every book issued to a registered student needs an active loan.
    for (RackLinkedList* rack : getAllRackPtrs()) {
        for (const BookRecord& rec : rack->getAllBooks()) {
            if (rec.isAvailable) continue;
            std::string studentID = extractBorrowerID(rec.issuedTo);
            if (studentID.empty()) continue;
            const StudentRecord* student = nullptr;
            for (const StudentRecord& s : students) if (s.studentID == studentID) { student = &s; break; }
            if (!student) continue;
            bool hasLoan = false;
            for (const LoanHistoryRecord& r : loanHistory) {
                if (!r.returned && r.studentID == studentID && r.bookID == rec.bookID) { hasLoan = true; break; }
            }
            if (hasLoan) continue;

            // Adopted seed loans are dated a few days back so a freshly cloned demo never
            // opens with every book already overdue.
            long long issuedAt = now - (1 + rec.bookID % 5) * DAY;
            LoanHistoryRecord loan;
            loan.transactionID = nextTransactionID();
            loan.studentID = student->studentID;
            loan.studentName = student->name;
            loan.bookID = rec.bookID;
            loan.issueDate = std::to_string(issuedAt);
            loan.dueDate = std::to_string(issuedAt + 7LL * DAY);
            loan.returnDate = "0";
            loan.fine = 0;
            loan.returned = false;
            loanHistory.push_back(loan);
            loansChanged = true;

            BookNode* node = rack->searchByID(rec.bookID);
            if (node) {
                node->issueDate = formatTimestampFromMillis(issuedAt);
                booksChanged = true;
            }
        }
    }

    if (loansChanged) saveLoanHistory();
    if (booksChanged) saveBooksToFile();
}

std::string LibraryManager::getStudentDashboardJson(const std::string& studentID) const {
    std::string name;
    std::string lastLogin;
    for (const StudentRecord& s : students) if (s.studentID == studentID) { name = s.name; lastLogin = s.lastLogin; break; }
    int active = 0, overdue = 0, pending = 0, history = 0;
    long long now = currentMillis();
    for (const LoanHistoryRecord& r : loanHistory) {
        if (r.studentID != studentID) continue;
        ++history;
        if (!r.returned) {
            ++active;
            try { if (std::stoll(r.dueDate) < now) ++overdue; } catch (...) {}
        }
    }
    for (const IssueRequestNode& r : issueQueue.toVector()) {
        if (r.studentID == studentID && r.status == "Pending") ++pending;
    }
    std::ostringstream out;
    out << "{";
    out << "\"activeLoans\":" << active << ",";
    out << "\"overdueLoans\":" << overdue << ",";
    out << "\"pendingRequests\":" << pending << ",";
    out << "\"historyCount\":" << history << ",";
    out << "\"studentID\":" << JsonHelper::quote(studentID) << ",";
    out << "\"lastLogin\":" << JsonHelper::quote(lastLogin) << ",";
    out << "\"loanLimit\":3,";
    out << "\"studentName\":" << JsonHelper::quote(name);
    out << "}";
    return out.str();
}

std::string LibraryManager::getStudentsJson() const {
    std::ostringstream out;
    long long now = currentMillis();
    out << "{\"count\":" << students.size() << ",\"students\":[";
    int idx = 0;
    for (const StudentRecord& s : students) {
        int active = 0, overdue = 0, pending = 0, history = 0, accepted = 0, rejected = 0;
        std::string borrowed;
        for (const LoanHistoryRecord& r : loanHistory) {
            if (r.studentID != s.studentID) continue;
            ++history;
            if (r.returned) continue;
            ++active;
            try { if (std::stoll(r.dueDate) < now) ++overdue; } catch (...) {}
            BSTNode* indexed = bookIndexBST.search(r.bookID);
            if (!borrowed.empty()) borrowed += "; ";
            borrowed += indexed ? indexed->title : "Book #" + std::to_string(r.bookID);
        }
        for (const IssueRequestNode& r : issueQueue.toVector()) {
            if (r.studentID != s.studentID) continue;
            if (r.status == "Pending") ++pending;
            else if (r.status == "Accepted") ++accepted;
            else if (r.status == "Rejected") ++rejected;
        }
        if (idx++) out << ",";
        out << "{";
        out << "\"studentID\":" << JsonHelper::quote(s.studentID) << ",";
        out << "\"name\":" << JsonHelper::quote(s.name) << ",";
        out << "\"lastLogin\":" << JsonHelper::quote(s.lastLogin) << ",";
        out << "\"activeLoans\":" << active << ",";
        out << "\"overdueLoans\":" << overdue << ",";
        out << "\"pendingRequests\":" << pending << ",";
        out << "\"acceptedRequests\":" << accepted << ",";
        out << "\"rejectedRequests\":" << rejected << ",";
        out << "\"historyCount\":" << history << ",";
        out << "\"borrowedTitles\":" << JsonHelper::quote(borrowed);
        out << "}";
    }
    out << "]}";
    return out.str();
}

std::string LibraryManager::getStudentLoansJson(const std::string& studentID) const {
    std::ostringstream out;
    out << "[";
    long long now = currentMillis();
    int idx = 0;
    for (const LoanHistoryRecord& r : loanHistory) {
        if (r.studentID != studentID || r.returned) continue;
        BSTNode* indexed = bookIndexBST.search(r.bookID);
        std::string title = indexed ? indexed->title : "Book #" + std::to_string(r.bookID);
        std::string subject = indexed ? indexed->subject : "";
        bool overdue = false;
        try { overdue = std::stoll(r.dueDate) < now; } catch (...) {}
        if (idx++) out << ",";
        out << "{";
        out << "\"bookID\":" << r.bookID << ",";
        out << "\"title\":" << JsonHelper::quote(title) << ",";
        out << "\"subject\":" << JsonHelper::quote(subject) << ",";
        out << "\"author\":" << JsonHelper::quote(indexed ? indexed->author : "") << ",";
        out << "\"rackCode\":" << JsonHelper::quote(indexed ? indexed->rackCode : "") << ",";
        out << "\"shelfNumber\":" << JsonHelper::quote(indexed ? indexed->shelfNumber : "") << ",";
        out << "\"issueDate\":" << JsonHelper::quote(r.issueDate) << ",";
        out << "\"dueDate\":" << JsonHelper::quote(r.dueDate) << ",";
        out << "\"overdue\":" << (overdue ? "true" : "false");
        out << "}";
    }
    out << "]";
    return out.str();
}

std::string LibraryManager::getStudentHistoryJson(const std::string& studentID) const {
    std::ostringstream out;
    out << "[";
    int idx = 0;
    for (const LoanHistoryRecord& r : loanHistory) {
        if (r.studentID != studentID) continue;
        BSTNode* indexed = bookIndexBST.search(r.bookID);
        std::string title = indexed ? indexed->title : "Book #" + std::to_string(r.bookID);
        if (idx++) out << ",";
        out << "{";
        out << "\"transactionID\":" << r.transactionID << ",";
        out << "\"bookID\":" << r.bookID << ",";
        out << "\"title\":" << JsonHelper::quote(title) << ",";
        out << "\"issueDate\":" << JsonHelper::quote(r.issueDate) << ",";
        out << "\"dueDate\":" << JsonHelper::quote(r.dueDate) << ",";
        out << "\"returnDate\":" << JsonHelper::quote(r.returnDate) << ",";
        out << "\"fine\":" << r.fine << ",";
        out << "\"returned\":" << (r.returned ? "true" : "false");
        out << "}";
    }
    out << "]";
    return out.str();
}

std::string LibraryManager::getStudentRequestsJson(const std::string& studentID) const {
    std::ostringstream out;
    out << "[";
    int idx = 0;
    for (const IssueRequestNode& r : issueQueue.toVector()) {
        if (r.studentID != studentID) continue;
        if (idx++) out << ",";
        out << "{";
        out << "\"requestID\":" << r.requestID << ",";
        out << "\"bookID\":" << r.bookID << ",";
        out << "\"bookTitle\":" << JsonHelper::quote(r.bookTitle) << ",";
        out << "\"subject\":" << JsonHelper::quote(r.subject) << ",";
        out << "\"requestedAt\":" << JsonHelper::quote(r.requestedAt) << ",";
        out << "\"status\":" << JsonHelper::quote(r.status) << ",";
        out << "\"resolvedAt\":" << JsonHelper::quote(r.resolvedAt);
        out << "}";
    }
    out << "]";
    return out.str();
}

int LibraryManager::requestIssueForStudent(int bookID,
                                           const std::string& studentID,
                                           const std::string& studentName,
                                           std::string& message) {
    if (studentID.empty() || studentName.empty()) {
        message = "Student identity is required.";
        return -1;
    }
    if (countActiveLoans(studentID) >= 3) {
        message = "Three-active-loan limit reached.";
        return -1;
    }
    for (const IssueRequestNode& r : issueQueue.toVector()) {
        if (r.studentID == studentID && r.bookID == bookID && r.status == "Pending") {
            message = "A pending request already exists for this book.";
            return -1;
        }
    }
    BSTNode* indexed = bookIndexBST.search(bookID);
    if (!indexed) {
        message = "Book ID #" + std::to_string(bookID) + " not found.";
        return -1;
    }
    RackLinkedList* rack = findRack(indexed->subject);
    BookNode* node = rack ? rack->searchByID(bookID) : nullptr;
    if (!node || !node->isAvailable) {
        message = "This book is currently issued and cannot be requested.";
        return -1;
    }
    for (const IssueRequestNode& r : issueQueue.toVector()) {
        if (r.bookID == bookID && r.status == "Pending") {
            message = "This book already has a pending student request.";
            return -1;
        }
    }
    int reqId = issueQueue.enqueue(bookID, indexed->title, indexed->subject,
                                   studentName, studentID, currentTimestamp());
    if (!saveIssueRequests()) {
        issueQueue.removeByRequestID(reqId);
        message = "Failed to persist the issue request.";
        return -1;
    }
    message = "Added issue request #" + std::to_string(reqId) + " for \"" + indexed->title + "\".";
    return reqId;
}

std::string LibraryManager::getAdminRequestsJson() const {
    std::ostringstream out;
    out << "[";
    int index = 0;
    for (const IssueRequestNode& r : issueQueue.toVector()) {
        if (index++) out << ",";
        BSTNode* book = bookIndexBST.search(r.bookID);
        out << "{";
        out << "\"requestID\":" << r.requestID << ",";
        out << "\"bookID\":" << r.bookID << ",";
        out << "\"bookTitle\":" << JsonHelper::quote(r.bookTitle) << ",";
        out << "\"subject\":" << JsonHelper::quote(r.subject) << ",";
        out << "\"studentName\":" << JsonHelper::quote(r.studentName) << ",";
        out << "\"studentID\":" << JsonHelper::quote(r.studentID) << ",";
        out << "\"requestedAt\":" << JsonHelper::quote(r.requestedAt) << ",";
        out << "\"status\":" << JsonHelper::quote(r.status) << ",";
        out << "\"resolvedAt\":" << JsonHelper::quote(r.resolvedAt) << ",";
        out << "\"bookAvailable\":" << ((book && book->isAvailable) ? "true" : "false");
        out << "}";
    }
    out << "]";
    return out.str();
}

bool LibraryManager::resolveIssueRequest(int requestID, bool accept, std::string& message) {
    IssueRequestNode* request = issueQueue.findByRequestID(requestID);
    if (!request) { message = "Request #" + std::to_string(requestID) + " was not found."; return false; }
    if (request->status != "Pending") {
        message = "Request #" + std::to_string(requestID) + " is already " + request->status + ".";
        return false;
    }
    if (!accept) {
        request->status = "Rejected";
        request->resolvedAt = currentTimestamp();
        if (!saveIssueRequests()) {
            request->status = "Pending";
            request->resolvedAt.clear();
            message = "Failed to persist the rejected request.";
            return false;
        }
        message = "Request #" + std::to_string(requestID) + " was rejected; the book remains available.";
        return true;
    }

    if (request->studentID.empty()) { message = "The request has no student ID and cannot be accepted."; return false; }
    std::string borrower = request->studentName + " (" + request->studentID + ")";
    std::string issueMessage;
    if (!issueBook(request->bookID, borrower, issueMessage, true)) {
        message = "Could not accept request #" + std::to_string(requestID) + ": " + issueMessage;
        return false;
    }
    request->status = "Accepted";
    request->resolvedAt = currentTimestamp();
    if (!saveIssueRequests()) {
        // The book issue is already durable; retain a clear recovery message rather than hiding it.
        message = "Book was issued, but the request status could not be saved. Please retry after checking data permissions.";
        return false;
    }
    message = "Request #" + std::to_string(requestID) + " accepted. " + issueMessage;
    return true;
}

bool LibraryManager::returnBookForStudent(int bookID,
                                          const std::string& studentID,
                                          std::string& message) {
    BSTNode* indexed = bookIndexBST.search(bookID);
    if (!indexed) {
        message = "Book ID #" + std::to_string(bookID) + " does not exist.";
        return false;
    }
    RackLinkedList* rack = findRack(indexed->subject);
    BookNode* node = rack ? rack->searchByID(bookID) : nullptr;
    if (!node || node->isAvailable) {
        message = "This book is not currently issued.";
        return false;
    }
    bool owned = (extractBorrowerID(node->issuedTo) == studentID);
    if (!owned) {
        for (const LoanHistoryRecord& r : loanHistory) {
            if (!r.returned && r.studentID == studentID && r.bookID == bookID) {
                owned = true;
                break;
            }
        }
    }
    if (!owned) {
        message = "You cannot return a book issued to another borrower.";
        return false;
    }
    bool returned = returnBook(bookID, message, true);
    return returned;
}

bool LibraryManager::loadConfig() {
    std::ifstream in(configFilePath);
    if (!in.is_open()) return false;
    std::string line;
    int shelves = config.shelvesPerRack;
    int cap = config.shelfCapacity;
    while (std::getline(in, line)) {
        size_t eq = line.find('=');
        if (eq == std::string::npos) continue;
        std::string k = line.substr(0, eq);
        std::string v = line.substr(eq + 1);
        try {
            if (k == "shelvesPerRack") shelves = std::stoi(v);
            else if (k == "shelfCapacity") cap = std::stoi(v);
        } catch (...) {}
    }
    if (shelves >= 1 && shelves <= 12) config.shelvesPerRack = shelves;
    if (cap >= 1 && cap <= 30) config.shelfCapacity = cap;
    for (RackLinkedList* r : getAllRackPtrs()) {
        r->setGeometry(config.shelvesPerRack, config.shelfCapacity);
    }
    return true;
}

bool LibraryManager::saveConfig() const {
    std::ofstream out(configFilePath);
    if (!out.is_open()) return false;
    out << "shelvesPerRack=" << config.shelvesPerRack << "\n";
    out << "shelfCapacity=" << config.shelfCapacity << "\n";
    return true;
}

bool LibraryManager::loadStudents() {
    students.clear();
    std::ifstream in(studentsDbPath);
    if (!in.is_open()) return false;
    std::string line;
    while (std::getline(in, line)) {
        if (line.empty() || line[0] == '#') continue;
        std::vector<std::string> cols;
        std::string cur;
        for (size_t i = 0; i < line.size(); ++i) {
            if (line[i] == '|') { cols.push_back(unescapeField(cur)); cur.clear(); }
            else cur.push_back(line[i]);
        }
        cols.push_back(unescapeField(cur));
        if (cols.size() >= 2) students.push_back({cols[0], cols[1], cols.size() > 2 ? cols[2] : ""});
    }
    return true;
}

bool LibraryManager::saveStudents() const {
    std::ofstream out(studentsDbPath);
    if (!out.is_open()) return false;
    out << "# studentID|name|lastLogin\n";
    for (const StudentRecord& s : students) {
        out << escapeField(s.studentID) << "|" << escapeField(s.name) << "|" << escapeField(s.lastLogin) << "\n";
    }
    return true;
}

bool LibraryManager::loadLoanHistory() {
    loanHistory.clear();
    std::ifstream in(loanHistoryDbPath);
    if (!in.is_open()) return false;
    std::string line;
    while (std::getline(in, line)) {
        if (line.empty() || line[0] == '#') continue;
        std::vector<std::string> cols;
        std::string cur;
        for (size_t i = 0; i < line.size(); ++i) {
            if (line[i] == '|') { cols.push_back(unescapeField(cur)); cur.clear(); }
            else cur.push_back(line[i]);
        }
        cols.push_back(unescapeField(cur));
        if (cols.size() < 9) continue;
        LoanHistoryRecord r;
        try {
            r.transactionID = std::stoi(cols[0]);
            r.bookID = std::stoi(cols[3]);
            r.fine = std::stoi(cols[7]);
        } catch (...) { continue; }
        r.studentID = cols[1];
        r.studentName = cols[2];
        r.issueDate = cols[4];
        r.dueDate = cols[5];
        r.returnDate = cols[6];
        r.returned = (cols[8] == "1" || cols[8] == "true");
        loanHistory.push_back(r);
    }
    return true;
}

bool LibraryManager::saveLoanHistory() const {
    std::ofstream out(loanHistoryDbPath);
    if (!out.is_open()) return false;
    out << "# transactionID|studentID|studentName|bookID|issueDate|dueDate|returnDate|fine|returned\n";
    for (const LoanHistoryRecord& r : loanHistory) {
        out << r.transactionID << "|" << escapeField(r.studentID) << "|" << escapeField(r.studentName)
            << "|" << r.bookID << "|" << escapeField(r.issueDate) << "|" << escapeField(r.dueDate)
            << "|" << escapeField(r.returnDate) << "|" << r.fine << "|" << (r.returned ? "1" : "0") << "\n";
    }
    return true;
}

bool LibraryManager::loadIssueRequests(const std::string& path) {
    issueQueue.clear();
    std::ifstream in(path.empty() ? issueRequestsDbPath : path);
    int maxID = 0;
    if (!in.is_open()) { issueQueue.setNextRequestCounter(1); return false; }
    std::string line;
    while (std::getline(in, line)) {
        if (line.empty() || line[0] == '#') continue;
        std::vector<std::string> cols;
        std::string cur;
        for (size_t i = 0; i < line.size(); ++i) {
            if (line[i] == '|') { cols.push_back(unescapeField(cur)); cur.clear(); }
            else cur.push_back(line[i]);
        }
        cols.push_back(unescapeField(cur));
        if (cols.size() < 5) continue;
        int bookID = 0;
        int requestID = 0;
        size_t offset = 0;
        // New ledger: requestID|bookID|title|subject|studentName|studentID|requestedAt|status|resolvedAt.
        // Older five-column queues are still readable and are restored as Pending.
        if (cols.size() >= 9) {
            try { requestID = std::stoi(cols[0]); bookID = std::stoi(cols[1]); } catch (...) { continue; }
            offset = 1;
        } else {
            try { bookID = std::stoi(cols[0]); } catch (...) { continue; }
        }
        BSTNode* indexed = bookIndexBST.search(bookID);
        std::string title = cols.size() > offset + 1 ? cols[offset + 1] : (indexed ? indexed->title : "");
        std::string subject = cols.size() > offset + 2 ? cols[offset + 2] : (indexed ? indexed->subject : "");
        std::string requestedAt = cols.size() > offset + 5 ? cols[offset + 5] : currentTimestamp();
        std::string status = cols.size() > offset + 6 ? cols[offset + 6] : "Pending";
        std::string resolvedAt = cols.size() > offset + 7 ? cols[offset + 7] : "";
        if (requestID > 0) issueQueue.restore(requestID, bookID, title, subject, cols[offset + 3], cols[offset + 4], requestedAt, status, resolvedAt);
        else issueQueue.enqueue(bookID, title, subject, cols[offset + 3], cols[offset + 4], requestedAt);
    }
    issueQueue.toVector();
    for (const IssueRequestNode& r : issueQueue.toVector()) if (r.requestID > maxID) maxID = r.requestID;
    issueQueue.setNextRequestCounter(maxID + 1);
    return true;
}

bool LibraryManager::saveIssueRequests() const {
    std::ofstream out(issueRequestsDbPath);
    if (!out.is_open()) return false;
    out << "# requestID|bookID|title|subject|studentName|studentID|requestedAt|status|resolvedAt\n";
    for (const IssueRequestNode& r : issueQueue.toVector()) {
        out << r.requestID << "|" << r.bookID << "|" << escapeField(r.bookTitle) << "|" << escapeField(r.subject)
            << "|" << escapeField(r.studentName) << "|" << escapeField(r.studentID) << "|"
            << escapeField(r.requestedAt) << "|" << escapeField(r.status) << "|" << escapeField(r.resolvedAt) << "\n";
    }
    return true;
}

bool LibraryManager::loadBooksFromFile(const std::string& path) {
    std::ifstream in(path);
    if (!in.is_open()) return false;

    for (RackLinkedList* r : getAllRackPtrs()) {
        r->clear();
    }
    bookIndexBST.clear();

    std::string line;
    int loaded = 0;
    while (std::getline(in, line)) {
        if (line.empty() || line[0] == '#') continue;

        std::vector<std::string> cols;
        std::string current;
        for (size_t i = 0; i < line.size(); ++i) {
            if (line[i] == '|') {
                cols.push_back(unescapeField(current));
                current.clear();
            } else {
                current.push_back(line[i]);
            }
        }
        cols.push_back(unescapeField(current));
        if (cols.size() < 6) continue;

        int id = 0;
        try { id = std::stoi(cols[0]); } catch (...) { continue; }

        std::string title = cols[1];
        std::string author = cols[2];
        std::string subject = cols[3];
        std::string shelf = cols[4];
        bool avail = (cols[5] == "1" || cols[5] == "true");
        std::string issuedTo = cols.size() > 6 ? cols[6] : "";
        std::string issueDate = cols.size() > 7 ? cols[7] : "";
        std::string color = (cols.size() > 8 && !cols[8].empty())
                                ? cols[8]
                                : pickDefaultSpineColor(id, subject);

        RackLinkedList* rack = findRack(subject);
        if (!rack) continue;

        BookNode node(id, title, author, rack->getSubjectName(), shelf, avail, issuedTo, issueDate, color);
        std::string err;
        if (rack->insertBook(node, err)) {
            bookIndexBST.insert(id, title, author, rack->getSubjectName(), rack->getRackCode(), shelf, avail);
            ++loaded;
        }
    }
    return loaded > 0;
}

bool LibraryManager::saveBooksToFile() const {
    std::ofstream out(booksDbPath);
    if (!out.is_open()) return false;
    out << "# bookID|title|author|subject|shelfNumber|isAvailable|issuedTo|issueDate|spineColor\n";
    for (const RackLinkedList* rack : getAllRackPtrsConst()) {
        std::vector<BookRecord> books = rack->getAllBooks();
        for (const BookRecord& b : books) {
            out << b.bookID << "|"
                << escapeField(b.title) << "|"
                << escapeField(b.author) << "|"
                << escapeField(b.subject) << "|"
                << escapeField(b.shelfNumber) << "|"
                << (b.isAvailable ? "1" : "0") << "|"
                << escapeField(b.issuedTo) << "|"
                << escapeField(b.issueDate) << "|"
                << escapeField(b.spineColor) << "\n";
        }
    }
    return true;
}

void LibraryManager::seedBuiltInSampleData() {
    for (RackLinkedList* r : getAllRackPtrs()) r->clear();
    bookIndexBST.clear();

    struct SeedItem { int id; const char* title; const char* author; const char* subj; const char* shelf; bool avail; const char* borrower; const char* color; };
    static const SeedItem seeds[] = {
        {101, "Calculus", "James Stewart", "Mathematics", "Shelf 01", true, "", "#1E3A5F"},
        {102, "Linear Algebra", "Gilbert Strang", "Mathematics", "Shelf 01", true, "", "#7C2D36"},
        {103, "Discrete Mathematics", "Kenneth Rosen", "Mathematics", "Shelf 01", false, "Ayesha Khan (CS-214)", "#2F5D50"},
        {104, "Probability and Statistics", "Sheldon Ross", "Mathematics", "Shelf 02", true, "", "#8B5A2B"},
        {105, "Differential Equations", "Dennis G. Zill", "Mathematics", "Shelf 02", true, "", "#4A3F6B"},
        {106, "Engineering Mathematics", "Erwin Kreyszig", "Mathematics", "Shelf 03", true, "", "#2A6270"},
        {107, "Numerical Analysis", "Richard Burden", "Mathematics", "Shelf 03", true, "", "#9A6B2F"},
        {108, "Abstract Algebra", "David S. Dummit", "Mathematics", "Shelf 04", true, "", "#5D3A3A"},
        {109, "Real Analysis", "Walter Rudin", "Mathematics", "Shelf 04", true, "", "#365314"},
        {110, "Applied Mathematics", "J. David Logan", "Mathematics", "Shelf 05", true, "", "#3B4D6B"},
        {501, "Data Structures and Algorithms", "Thomas H. Cormen", "Computer Science", "Shelf 01", true, "", "#1E3A5F"},
        {502, "Object Oriented Programming", "Robert Lafore", "Computer Science", "Shelf 01", true, "", "#7C2D36"},
        {503, "Database Systems", "Abraham Silberschatz", "Computer Science", "Shelf 01", false, "Bilal Ahmed (SE-109)", "#2F5D50"},
        {504, "Operating Systems", "Andrew S. Tanenbaum", "Computer Science", "Shelf 02", true, "", "#8B5A2B"},
        {505, "Computer Networks", "James F. Kurose", "Computer Science", "Shelf 02", true, "", "#4A3F6B"},
        {506, "Artificial Intelligence", "Stuart Russell", "Computer Science", "Shelf 03", true, "", "#2A6270"},
        {507, "Software Engineering", "Ian Sommerville", "Computer Science", "Shelf 03", true, "", "#9A6B2F"},
        {508, "Web Development", "Jon Duckett", "Computer Science", "Shelf 04", true, "", "#5D3A3A"},
        {509, "Machine Learning", "Tom M. Mitchell", "Computer Science", "Shelf 04", true, "", "#365314"},
        {510, "Computer Architecture", "David A. Patterson", "Computer Science", "Shelf 05", true, "", "#3B4D6B"}
    };

    std::string err;
    for (const auto& s : seeds) {
        RackLinkedList* r = findRack(s.subj);
        if (r) {
            BookNode node(s.id, s.title, s.author, r->getSubjectName(), s.shelf, s.avail, s.borrower, s.avail ? "" : "2026-12-01 10:15:00", s.color);
            if (r->insertBook(node, err)) {
                bookIndexBST.insert(s.id, s.title, s.author, r->getSubjectName(), r->getRackCode(), s.shelf, s.avail);
            }
        }
    }
    saveBooksToFile();
}

void LibraryManager::rebuildBST() {
    bookIndexBST.clear();
    for (const RackLinkedList* r : getAllRackPtrsConst()) {
        for (const BookRecord& b : r->getAllBooks()) {
            bookIndexBST.insert(b.bookID, b.title, b.author, b.subject, b.rackCode, b.shelfNumber, b.isAvailable);
        }
    }
}

void LibraryManager::initialize() {
    loadConfig();
    if (!loadBooksFromFile(booksDbPath)) {
        if (loadBooksFromFile(sampleDbPath)) {
            saveBooksToFile();
        } else {
            seedBuiltInSampleData();
        }
    }
    loadStudents();
    loadLoanHistory();
    if (!loadIssueRequests() && loadIssueRequests(sampleRequestsDbPath)) {
        saveIssueRequests();
    }
    reconcileLoans();
    saveConfig();

    activityStack.push(
        OperationType::CONFIG_UPDATE,
        "SYSTEM_INIT",
        "Library catalogue loaded from storage.",
        currentTimestamp(),
        false
    );
}

bool LibraryManager::addBook(int bookID,
                             const std::string& title,
                             const std::string& author,
                             const std::string& subjectOrRack,
                             const std::string& shelfNumber,
                             const std::string& spineColor,
                             std::string& message,
                             bool recordUndo) {
    if (bookID <= 0) {
        message = "Book ID must be a positive integer.";
        return false;
    }
    if (title.empty() || author.empty()) {
        message = "Book title and author are required.";
        return false;
    }

    RackLinkedList* targetRack = findRack(subjectOrRack);
    if (!targetRack) {
        message = "Unknown subject or rack: '" + subjectOrRack + "'.";
        return false;
    }

    // Check global uniqueness across all subject racks using O(log n) BST lookup.
    if (BSTNode* existing = bookIndexBST.search(bookID)) {
        message = "Book ID " + std::to_string(bookID) + " already exists in " +
                  existing->rackCode + " (" + existing->subject + "): \"" + existing->title + "\".";
        return false;
    }

    std::string color = spineColor.empty() ? pickDefaultSpineColor(bookID, targetRack->getSubjectName()) : spineColor;
    BookNode newBook(bookID, title, author, targetRack->getSubjectName(), shelfNumber, true, "", "", color);

    std::string err;
    if (!targetRack->insertBook(newBook, err)) {
        message = err;
        return false;
    }

    bookIndexBST.insert(bookID, title, author, targetRack->getSubjectName(),
                        targetRack->getRackCode(), shelfNumber, true);
    saveBooksToFile();

    BookRecord afterRec = BookRecord::fromNode(targetRack->searchByID(bookID),
                                               targetRack->getRackCode(),
                                               targetRack->getListVariableName());

    if (recordUndo) {
        activityStack.push(
            OperationType::ADD_BOOK,
            "ADD_BOOK",
            "Inserted #" + std::to_string(bookID) + " \"" + title + "\" into " +
            targetRack->getRackCode() + " (" + shelfNumber + ").",
            currentTimestamp(),
            true,
            BookRecord(),
            afterRec
        );
    }

    message = "Book \"" + title + "\" (ID #" + std::to_string(bookID) + ") added to " +
              targetRack->getRackCode() + " – " + targetRack->getSubjectName() + " (" + shelfNumber + ").";
    return true;
}

bool LibraryManager::deleteBook(int bookID, std::string& message, bool recordUndo) {
    BSTNode* indexed = bookIndexBST.search(bookID);
    if (!indexed) {
        message = "Book ID #" + std::to_string(bookID) + " was not found in the library.";
        return false;
    }

    RackLinkedList* rack = findRack(indexed->subject);
    if (!rack) {
        message = "Internal error: Rack for subject '" + indexed->subject + "' not found.";
        return false;
    }

    BookRecord snapshot;
    if (!rack->deleteBook(bookID, &snapshot)) {
        message = "Failed to delete book #" + std::to_string(bookID) + ".";
        return false;
    }

    bookIndexBST.remove(bookID);
    saveBooksToFile();

    if (recordUndo) {
        activityStack.push(
            OperationType::DELETE_BOOK,
            "DELETE_BOOK",
            "Removed book #" + std::to_string(bookID) + " \"" + snapshot.title + "\" from " +
            rack->getRackCode() + ".",
            currentTimestamp(),
            true,
            snapshot,
            BookRecord()
        );
    }

    message = "Deleted \"" + snapshot.title + "\" (ID #" + std::to_string(bookID) + ") from " +
              rack->getRackCode() + ".";
    return true;
}

bool LibraryManager::updateBook(int bookID,
                                const std::string& title,
                                const std::string& author,
                                const std::string& newSubjectOrRack,
                                const std::string& newShelfNumber,
                                const std::string& newSpineColor,
                                std::string& message) {
    BSTNode* indexed = bookIndexBST.search(bookID);
    if (!indexed) {
        message = "Book ID #" + std::to_string(bookID) + " not found.";
        return false;
    }

    RackLinkedList* currentRack = findRack(indexed->subject);
    if (!currentRack) {
        message = "Source rack not found.";
        return false;
    }

    BookNode* existingNode = currentRack->searchByID(bookID);
    if (!existingNode) {
        message = "Book not found.";
        return false;
    }

    BookRecord beforeRec = BookRecord::fromNode(existingNode, currentRack->getRackCode(), currentRack->getListVariableName());
    RackLinkedList* targetRack = newSubjectOrRack.empty() ? currentRack : findRack(newSubjectOrRack);
    if (!targetRack) {
        message = "Target rack/subject '" + newSubjectOrRack + "' is invalid.";
        return false;
    }

    std::string finalTitle = title.empty() ? beforeRec.title : title;
    std::string finalAuthor = author.empty() ? beforeRec.author : author;
    std::string finalShelf = newShelfNumber.empty() ? beforeRec.shelfNumber : newShelfNumber;
    std::string finalColor = newSpineColor.empty() ? beforeRec.spineColor : newSpineColor;

    if (targetRack == currentRack) {
        std::string err;
        if (!currentRack->updateBookDetails(bookID, finalTitle, finalAuthor, finalShelf, finalColor, err)) {
            message = err;
            return false;
        }
        bookIndexBST.updateMetadata(bookID, finalTitle, finalAuthor, finalShelf, existingNode->isAvailable);
    } else {
        // Move node between independent Rack Linked Lists
        BookNode moved(bookID, finalTitle, finalAuthor, targetRack->getSubjectName(), finalShelf,
                       beforeRec.isAvailable, beforeRec.issuedTo, beforeRec.issueDate, finalColor);
        std::string err;
        if (!targetRack->insertBook(moved, err)) {
            message = err;
            return false;
        }
        currentRack->deleteBook(bookID, nullptr);
        bookIndexBST.remove(bookID);
        bookIndexBST.insert(bookID, finalTitle, finalAuthor, targetRack->getSubjectName(),
                            targetRack->getRackCode(), finalShelf, beforeRec.isAvailable);
    }

    saveBooksToFile();
    BookRecord afterRec = BookRecord::fromNode(targetRack->searchByID(bookID), targetRack->getRackCode(), targetRack->getListVariableName());

    activityStack.push(
        OperationType::UPDATE_BOOK,
        "UPDATE_BOOK",
        "Updated #" + std::to_string(bookID) + " \"" + finalTitle + "\" (" + targetRack->getRackCode() + ", " + finalShelf + ").",
        currentTimestamp(),
        true,
        beforeRec,
        afterRec
    );

    message = "Updated book #" + std::to_string(bookID) + " \"" + finalTitle + "\".";
    return true;
}

bool LibraryManager::issueBook(int bookID,
                               const std::string& borrowerName,
                               std::string& message,
                               bool recordUndo) {
    if (borrowerName.empty()) {
        message = "Borrower name or Student ID is required to issue a book.";
        return false;
    }

    BSTNode* indexed = bookIndexBST.search(bookID);
    if (!indexed) {
        message = "Book ID #" + std::to_string(bookID) + " does not exist.";
        return false;
    }

    RackLinkedList* rack = findRack(indexed->subject);
    BookNode* node = rack ? rack->searchByID(bookID) : nullptr;
    if (!node) {
        message = "Book not found.";
        return false;
    }

    if (!node->isAvailable) {
        message = "\"" + node->title + "\" (ID #" + std::to_string(bookID) + ") is already issued to " +
                  (node->issuedTo.empty() ? "a borrower" : node->issuedTo) + ".";
        return false;
    }

    {
        std::string limitStudentID = extractBorrowerID(borrowerName);
        if (!limitStudentID.empty() && countActiveLoans(limitStudentID) >= 3) {
            message = "Three-active-loan limit reached.";
            return false;
        }
    }

    BookRecord beforeRec = BookRecord::fromNode(node, rack->getRackCode(), rack->getListVariableName());

    node->isAvailable = false;
    node->issuedTo = borrowerName;
    node->issueDate = currentTimestamp();

    bookIndexBST.updateMetadata(bookID, node->title, node->author, node->shelfNumber, false);
    if (!saveBooksToFile()) {
        node->isAvailable = beforeRec.isAvailable;
        node->issuedTo = beforeRec.issuedTo;
        node->issueDate = beforeRec.issueDate;
        bookIndexBST.updateMetadata(bookID, node->title, node->author, node->shelfNumber, beforeRec.isAvailable);
        message = "Failed to persist the issued book state.";
        return false;
    }

    std::string loanStudentID = extractBorrowerID(borrowerName);
    if (!loanStudentID.empty()) {
        std::string studentName = borrowerName.substr(0, borrowerName.rfind('('));
        while (!studentName.empty() && studentName.back() == ' ') studentName.pop_back();
        if (!addLoanRecord(bookID, loanStudentID, studentName)) {
            node->isAvailable = beforeRec.isAvailable;
            node->issuedTo = beforeRec.issuedTo;
            node->issueDate = beforeRec.issueDate;
            bookIndexBST.updateMetadata(bookID, node->title, node->author, node->shelfNumber, beforeRec.isAvailable);
            saveBooksToFile();
            message = "Failed to persist the student loan record.";
            return false;
        }
    }

    BookRecord afterRec = BookRecord::fromNode(node, rack->getRackCode(), rack->getListVariableName());
    if (recordUndo) {
        activityStack.push(
            OperationType::ISSUE_BOOK,
            "ISSUE_BOOK",
            "Issued #" + std::to_string(bookID) + " \"" + node->title + "\" to " + borrowerName + ".",
            currentTimestamp(),
            true,
            beforeRec,
            afterRec
        );
    }

    message = "Issued \"" + node->title + "\" (ID #" + std::to_string(bookID) + ") to " + borrowerName + ".";
    return true;
}

bool LibraryManager::returnBook(int bookID,
                                std::string& message,
                                bool recordUndo) {
    BSTNode* indexed = bookIndexBST.search(bookID);
    if (!indexed) {
        message = "Book ID #" + std::to_string(bookID) + " does not exist.";
        return false;
    }

    RackLinkedList* rack = findRack(indexed->subject);
    BookNode* node = rack ? rack->searchByID(bookID) : nullptr;
    if (!node) {
        message = "Book not found.";
        return false;
    }

    if (node->isAvailable) {
        message = "\"" + node->title + "\" (ID #" + std::to_string(bookID) + ") is already marked Available on " + node->shelfNumber + ".";
        return false;
    }

    BookRecord beforeRec = BookRecord::fromNode(node, rack->getRackCode(), rack->getListVariableName());
    std::string prevBorrower = node->issuedTo;

    node->isAvailable = true;
    node->issuedTo.clear();
    node->issueDate.clear();

    bookIndexBST.updateMetadata(bookID, node->title, node->author, node->shelfNumber, true);
    if (!saveBooksToFile()) {
        node->isAvailable = beforeRec.isAvailable;
        node->issuedTo = beforeRec.issuedTo;
        node->issueDate = beforeRec.issueDate;
        bookIndexBST.updateMetadata(bookID, node->title, node->author, node->shelfNumber, beforeRec.isAvailable);
        message = "Failed to persist the returned book state.";
        return false;
    }

    std::string prevStudentID = extractBorrowerID(prevBorrower);
    if (!prevStudentID.empty()) {
        if (!markLoanReturned(bookID, prevStudentID)) {
            node->isAvailable = beforeRec.isAvailable;
            node->issuedTo = beforeRec.issuedTo;
            node->issueDate = beforeRec.issueDate;
            bookIndexBST.updateMetadata(bookID, node->title, node->author, node->shelfNumber, beforeRec.isAvailable);
            saveBooksToFile();
            message = "Failed to persist the student loan return.";
            return false;
        }
    }

    BookRecord afterRec = BookRecord::fromNode(node, rack->getRackCode(), rack->getListVariableName());
    if (recordUndo) {
        activityStack.push(
            OperationType::RETURN_BOOK,
            "RETURN_BOOK",
            "Returned #" + std::to_string(bookID) + " \"" + node->title + "\" from " + prevBorrower + ".",
            currentTimestamp(),
            true,
            beforeRec,
            afterRec
        );
    }

    message = "Returned \"" + node->title + "\" (ID #" + std::to_string(bookID) + "). Status is now Available on " + node->shelfNumber + ".";
    return true;
}

int LibraryManager::enqueueIssueRequest(int bookID,
                                        const std::string& studentName,
                                        const std::string& studentID,
                                        std::string& message) {
    if (studentName.empty()) {
        message = "Student name is required for issue request.";
        return -1;
    }
    BSTNode* indexed = bookIndexBST.search(bookID);
    if (!indexed) {
        message = "Book ID #" + std::to_string(bookID) + " not found.";
        return -1;
    }
    RackLinkedList* rack = findRack(indexed->subject);
    BookNode* node = rack ? rack->searchByID(bookID) : nullptr;
    if (!node || !node->isAvailable) {
        message = "This book is currently issued and cannot be requested.";
        return -1;
    }
    for (const IssueRequestNode& r : issueQueue.toVector()) {
        if (r.bookID == bookID && r.status == "Pending") {
            message = "This book already has a pending student request.";
            return -1;
        }
    }

    int reqId = issueQueue.enqueue(bookID, indexed->title, indexed->subject,
                                   studentName, studentID, currentTimestamp());
    if (!saveIssueRequests()) {
        issueQueue.removeByRequestID(reqId);
        message = "Failed to persist the issue request.";
        return -1;
    }
    activityStack.push(
        OperationType::ENQUEUE_REQUEST,
        "QUEUE_ENQUEUE",
        "Book request #" + std::to_string(reqId) + " for \"" + indexed->title + "\" by " + studentName + ".",
        currentTimestamp(),
        false
    );
    message = "Added issue request #" + std::to_string(reqId) + " for \"" + indexed->title + "\".";
    return reqId;
}

bool LibraryManager::processNextIssueRequest(std::string& message) {
    int pendingID = 0;
    for (const IssueRequestNode& request : issueQueue.toVector()) {
        if (request.status == "Pending") { pendingID = request.requestID; break; }
    }
    if (pendingID == 0) {
        message = "There are no pending requests.";
        return false;
    }
    const IssueRequestNode* pending = issueQueue.findByRequestID(pendingID);
    BSTNode* indexed = pending ? bookIndexBST.search(pending->bookID) : nullptr;
    RackLinkedList* rack = indexed ? findRack(indexed->subject) : nullptr;
    BookNode* node = rack ? rack->searchByID(pending->bookID) : nullptr;
    if (!node) {
        message = "The requested book no longer exists; leave it pending for admin review.";
        return false;
    }
    if (!node->isAvailable) {
        message = "\"" + node->title + "\" is still issued; the request stays pending.";
        return false;
    }
    if (!pending->studentID.empty() && countActiveLoans(pending->studentID) >= 3) {
        message = "Three-active-loan limit reached; the request stays pending.";
        return false;
    }

    return resolveIssueRequest(pendingID, true, message);
}

bool LibraryManager::undoLastOperation(std::string& message) {
    if (activityStack.isEmpty()) {
        message = "Nothing to undo.";
        return false;
    }

    OperationNode topOp(0, OperationType::CONFIG_UPDATE, "", "", "", false, BookRecord(), BookRecord());
    if (!activityStack.peek() || !activityStack.peek()->undoable) {
        message = "The latest action (" + (activityStack.peek() ? activityStack.peek()->typeLabel : "NONE") +
                  ") is a non-reversible system log entry.";
        return false;
    }

    activityStack.pop(topOp);
    std::string dummyMsg;

    switch (topOp.type) {
        case OperationType::ADD_BOOK: {
            if (deleteBook(topOp.afterState.bookID, dummyMsg, false)) {
                message = "Undo ADD_BOOK: Removed #" + std::to_string(topOp.afterState.bookID) +
                          " \"" + topOp.afterState.title + "\".";
                return true;
            }
            message = "Undo failed: " + dummyMsg;
            return false;
        }
        case OperationType::DELETE_BOOK: {
            RackLinkedList* r = findRack(topOp.beforeState.subject);
            if (!r) {
                message = "Undo failed: original rack not found.";
                return false;
            }
            BookNode node(topOp.beforeState.bookID, topOp.beforeState.title, topOp.beforeState.author,
                          r->getSubjectName(), topOp.beforeState.shelfNumber, topOp.beforeState.isAvailable,
                          topOp.beforeState.issuedTo, topOp.beforeState.issueDate, topOp.beforeState.spineColor);
            if (r->insertBook(node, dummyMsg)) {
                bookIndexBST.insert(node.bookID, node.title, node.author, r->getSubjectName(),
                                    r->getRackCode(), node.shelfNumber, node.isAvailable);
                saveBooksToFile();
                message = "Undo DELETE_BOOK: Restored #" + std::to_string(node.bookID) + " \"" + node.title + "\".";
                return true;
            }
            message = "Undo failed: " + dummyMsg;
            return false;
        }
        case OperationType::UPDATE_BOOK: {
            // Remove afterState and restore beforeState cleanly across racks if moved
            RackLinkedList* afterRack = findRack(topOp.afterState.subject);
            RackLinkedList* beforeRack = findRack(topOp.beforeState.subject);
            if (afterRack) afterRack->deleteBook(topOp.afterState.bookID, nullptr);
            bookIndexBST.remove(topOp.afterState.bookID);
            if (beforeRack) {
                BookNode node(topOp.beforeState.bookID, topOp.beforeState.title, topOp.beforeState.author,
                              beforeRack->getSubjectName(), topOp.beforeState.shelfNumber,
                              topOp.beforeState.isAvailable, topOp.beforeState.issuedTo,
                              topOp.beforeState.issueDate, topOp.beforeState.spineColor);
                beforeRack->insertBook(node, dummyMsg);
                bookIndexBST.insert(node.bookID, node.title, node.author, beforeRack->getSubjectName(),
                                    beforeRack->getRackCode(), node.shelfNumber, node.isAvailable);
            }
            saveBooksToFile();
            message = "Undo UPDATE_BOOK: Reverted #" + std::to_string(topOp.beforeState.bookID) +
                      " \"" + topOp.beforeState.title + "\".";
            return true;
        }
        case OperationType::ISSUE_BOOK: {
            const std::string undoneStudentID = extractBorrowerID(topOp.afterState.issuedTo);
            if (returnBook(topOp.afterState.bookID, dummyMsg, false)) {
                // An accepted request whose issue was undone goes back to the admin's queue.
                IssueRequestNode* reopened = nullptr;
                for (const IssueRequestNode& r : issueQueue.toVector()) {
                    if (r.status == "Accepted" && r.bookID == topOp.afterState.bookID && r.studentID == undoneStudentID) {
                        IssueRequestNode* live = issueQueue.findByRequestID(r.requestID);
                        if (live) reopened = live;
                    }
                }
                if (reopened) {
                    reopened->status = "Pending";
                    reopened->resolvedAt.clear();
                    saveIssueRequests();
                }
                message = "Undo ISSUE_BOOK: Reverted #" + std::to_string(topOp.afterState.bookID) + " back to Available.";
                return true;
            }
            message = "Undo failed: " + dummyMsg;
            return false;
        }
        case OperationType::RETURN_BOOK: {
            if (issueBook(topOp.beforeState.bookID, topOp.beforeState.issuedTo, dummyMsg, false)) {
                message = "Undo RETURN_BOOK: Restored issued status for #" + std::to_string(topOp.beforeState.bookID) + ".";
                return true;
            }
            message = "Undo failed: " + dummyMsg;
            return false;
        }
        default:
            message = "Operation cannot be undone.";
            return false;
    }
}

std::vector<BookRecord> LibraryManager::getAllBooksSorted(const std::string& subjectFilter,
                                                          const std::string& sortBy,
                                                          const std::string& sortOrder) const {
    std::vector<BookRecord> results;
    if (!subjectFilter.empty() && toLower(subjectFilter) != "all") {
        const RackLinkedList* rack = findRackConst(subjectFilter);
        if (rack) results = rack->getAllBooks();
    } else {
        for (const RackLinkedList* rack : getAllRackPtrsConst()) {
            std::vector<BookRecord> rBooks = rack->getAllBooks();
            results.insert(results.end(), rBooks.begin(), rBooks.end());
        }
    }

    bool asc = (toLower(sortOrder) != "desc");
    if (toLower(sortBy) == "title") {
        LibrarySorter::mergeSort(results, LibrarySorter::SortField::TITLE, asc);
    } else if (toLower(sortBy) == "id" || toLower(sortBy) == "bookid") {
        LibrarySorter::mergeSort(results, LibrarySorter::SortField::BOOK_ID, asc);
    }
    return results;
}

std::vector<BookRecord> LibraryManager::searchBooks(const std::string& query,
                                                    const std::string& mode,
                                                    const std::string& subjectFilter,
                                                    const std::string& sortBy,
                                                    const std::string& sortOrder) const {
    std::vector<BookRecord> results;
    std::string qLower = toLower(query);
    std::string mLower = toLower(mode);

    // If searching strictly by exact Book ID, leverage our O(log n) Binary Search Tree!
    if (mLower == "id" && !query.empty()) {
        try {
            int targetId = std::stoi(query);
            BSTNode* found = bookIndexBST.search(targetId);
            if (found) {
                const RackLinkedList* r = findRackConst(found->subject);
                const BookNode* bn = r ? r->searchByID(targetId) : nullptr;
                if (bn && (subjectFilter.empty() || toLower(subjectFilter) == "all" ||
                           toLower(r->getSubjectName()) == toLower(subjectFilter) ||
                           toLower(r->getRackCode()) == toLower(subjectFilter))) {
                    results.push_back(BookRecord::fromNode(bn, r->getRackCode(), r->getListVariableName()));
                }
            }
            return results;
        } catch (...) {
            // Fall through to substring check if non-numeric
        }
    }

    for (const RackLinkedList* rack : getAllRackPtrsConst()) {
        if (!subjectFilter.empty() && toLower(subjectFilter) != "all") {
            const RackLinkedList* filterRack = findRackConst(subjectFilter);
            if (filterRack && filterRack != rack) continue;
        }

        for (const BookRecord& b : rack->getAllBooks()) {
            if (qLower.empty()) {
                results.push_back(b);
                continue;
            }
            bool match = false;
            if (mLower == "title") {
                match = (toLower(b.title).find(qLower) != std::string::npos);
            } else if (mLower == "author") {
                match = (toLower(b.author).find(qLower) != std::string::npos);
            } else if (mLower == "id") {
                match = (std::to_string(b.bookID).find(qLower) != std::string::npos);
            } else {
                // "all" mode searches title, author, subject, and book ID
                match = (toLower(b.title).find(qLower) != std::string::npos) ||
                        (toLower(b.author).find(qLower) != std::string::npos) ||
                        (toLower(b.subject).find(qLower) != std::string::npos) ||
                        (std::to_string(b.bookID).find(qLower) != std::string::npos);
            }
            if (match) results.push_back(b);
        }
    }

    bool asc = (toLower(sortOrder) != "desc");
    if (toLower(sortBy) == "title") {
        LibrarySorter::mergeSort(results, LibrarySorter::SortField::TITLE, asc);
    } else if (toLower(sortBy) == "id" || toLower(sortBy) == "bookid") {
        LibrarySorter::mergeSort(results, LibrarySorter::SortField::BOOK_ID, asc);
    }
    return results;
}

bool LibraryManager::updateSettings(int shelvesPerRack, int shelfCapacity, std::string& message) {
    if (shelvesPerRack < 1 || shelvesPerRack > 12) {
        message = "Shelves per rack must be between 1 and 12.";
        return false;
    }
    if (shelfCapacity < 1 || shelfCapacity > 25) {
        message = "Capacity per shelf must be between 1 and 25.";
        return false;
    }

    // Validate against currently placed books so no physical book becomes orphaned
    for (const RackLinkedList* rack : getAllRackPtrsConst()) {
        int maxShelfUsed = rack->getHighestOccupiedShelfIndex();
        if (shelvesPerRack < maxShelfUsed) {
            message = "Cannot reduce shelves to " + std::to_string(shelvesPerRack) + ": " +
                      rack->getRackCode() + " (" + rack->getSubjectName() + ") has books on Shelf " +
                      std::to_string(maxShelfUsed) + ".";
            return false;
        }
        int maxOnShelf = rack->getMaxBooksOnAnyShelf();
        if (shelfCapacity < maxOnShelf) {
            message = "Cannot reduce shelf capacity to " + std::to_string(shelfCapacity) + ": " +
                      rack->getRackCode() + " (" + rack->getSubjectName() + ") currently has " +
                      std::to_string(maxOnShelf) + " books on a single shelf.";
            return false;
        }
    }

    config.shelvesPerRack = shelvesPerRack;
    config.shelfCapacity = shelfCapacity;
    for (RackLinkedList* rack : getAllRackPtrs()) {
        rack->setGeometry(shelvesPerRack, shelfCapacity);
    }
    saveConfig();

    activityStack.push(
        OperationType::CONFIG_UPDATE,
        "CONFIG_UPDATE",
        "Updated rack geometry to " + std::to_string(shelvesPerRack) + " shelves/rack x " +
        std::to_string(shelfCapacity) + " books/shelf (" + std::to_string(config.rackCapacity()) + " per rack).",
        currentTimestamp(),
        false
    );

    message = "Updated configuration: " + std::to_string(shelvesPerRack) + " shelves x " +
              std::to_string(shelfCapacity) + " books per shelf (" +
              std::to_string(config.rackCapacity()) + " capacity per rack).";
    return true;
}

bool LibraryManager::resetToSampleData(std::string& message) {
    if (!loadIssueRequests(sampleRequestsDbPath)) {
        issueQueue.clear();
    }
    saveIssueRequests();
    if (!loadBooksFromFile(sampleDbPath)) {
        seedBuiltInSampleData();
    } else {
        saveBooksToFile();
    }
    reconcileLoans();
    activityStack.push(
        OperationType::CONFIG_UPDATE,
        "RESET_DATA",
        "Reset the library to the sample catalogue and requests.",
        currentTimestamp(),
        false
    );
    message = "Library catalog and demonstration requests reset to the sample dataset.";
    return true;
}

static std::string serializeBookList(const std::vector<BookRecord>& books,
                                     bool includeBorrowerInfo = true) {
    std::ostringstream out;
    out << "[";
    for (size_t i = 0; i < books.size(); ++i) {
        const BookRecord& b = books[i];
        if (i > 0) out << ",";
        out << "{";
        out << "\"bookID\":" << b.bookID << ",";
        out << "\"title\":" << JsonHelper::quote(b.title) << ",";
        out << "\"author\":" << JsonHelper::quote(b.author) << ",";
        out << "\"subject\":" << JsonHelper::quote(b.subject) << ",";
        out << "\"rackCode\":" << JsonHelper::quote(b.rackCode) << ",";
        out << "\"rackName\":" << JsonHelper::quote(b.rackName) << ",";
        out << "\"shelfNumber\":" << JsonHelper::quote(b.shelfNumber) << ",";
        out << "\"isAvailable\":" << (b.isAvailable ? "true" : "false") << ",";
        if (includeBorrowerInfo) {
            out << "\"issuedTo\":" << JsonHelper::quote(b.issuedTo) << ",";
            out << "\"issueDate\":" << JsonHelper::quote(b.issueDate) << ",";
        }
        out << "\"spineColor\":" << JsonHelper::quote(b.spineColor);
        out << "}";
    }
    out << "]";
    return out.str();
}

std::string LibraryManager::getDashboardJson() const {
    auto racks = getAllRackPtrsConst();
    int totalRacks = static_cast<int>(racks.size());
    int totalShelves = totalRacks * config.shelvesPerRack;
    int totalCapacity = 0;
    int totalBooks = 0;
    int availableBooks = 0;
    int issuedBooks = 0;

    for (const RackLinkedList* r : racks) {
        totalCapacity += r->getTotalCapacity();
        totalBooks += r->countBooks();
        availableBooks += r->countAvailableBooks();
        issuedBooks += r->countIssuedBooks();
    }
    int remainingSpace = totalCapacity - totalBooks;
    if (remainingSpace < 0) remainingSpace = 0;
    double occPct = totalCapacity > 0 ? (totalBooks * 100.0 / totalCapacity) : 0.0;

    std::ostringstream out;
    out << "{";
    out << "\"libraryName\":\"Aurelia University Central Library\",";
    out << "\"totalRacks\":" << totalRacks << ",";
    out << "\"totalShelves\":" << totalShelves << ",";
    out << "\"shelvesPerRack\":" << config.shelvesPerRack << ",";
    out << "\"shelfCapacity\":" << config.shelfCapacity << ",";
    out << "\"totalBooks\":" << totalBooks << ",";
    out << "\"availableBooks\":" << availableBooks << ",";
    out << "\"issuedBooks\":" << issuedBooks << ",";
    out << "\"totalCapacity\":" << totalCapacity << ",";
    out << "\"occupiedSpaces\":" << totalBooks << ",";
    out << "\"remainingSpaces\":" << remainingSpace << ",";
    out << "\"occupancyPercent\":" << std::fixed << std::setprecision(1) << occPct << ",";
    out << "\"pendingRequests\":" << issueQueue.pendingCount() << ",";
    out << "\"bstSize\":" << bookIndexBST.size() << ",";
    out << "\"racks\":[";
    for (size_t i = 0; i < racks.size(); ++i) {
        if (i > 0) out << ",";
        out << racks[i]->toJson(false);
    }
    out << "],";
    out << "\"recentActivities\":" << activityStack.toJson(12);
    out << "}";
    return out.str();
}

std::string LibraryManager::getAllRacksJson(bool includeNodes,
                                            bool includeBorrowerInfo) const {
    auto racks = getAllRackPtrsConst();
    std::ostringstream out;
    out << "{\"racks\":[";
    for (size_t i = 0; i < racks.size(); ++i) {
        if (i > 0) out << ",";
        out << racks[i]->toJson(includeNodes, includeBorrowerInfo);
    }
    out << "]}";
    return out.str();
}

std::string LibraryManager::getSingleRackJson(const std::string& rackIdentifier,
                                              const std::string& sortBy,
                                              const std::string& sortOrder,
                                              bool includeBorrowerInfo) const {
    const RackLinkedList* rack = findRackConst(rackIdentifier);
    if (!rack) {
        return "{\"error\":\"Rack not found\"}";
    }
    std::ostringstream out;
    out << "{";
    out << "\"rack\":" << rack->toJson(true, includeBorrowerInfo) << ",";
    out << "\"linkedListChain\":" << rack->toLinkedListChainJson() << ",";
    std::vector<BookRecord> sorted = getAllBooksSorted(rack->getSubjectName(), sortBy, sortOrder);
    out << "\"sortedBooks\":" << serializeBookList(sorted, includeBorrowerInfo);
    out << "}";
    return out.str();
}

std::string LibraryManager::getBooksJson(const std::string& subjectFilter,
                                         const std::string& sortBy,
                                         const std::string& sortOrder,
                                         bool includeBorrowerInfo) const {
    std::vector<BookRecord> books = getAllBooksSorted(subjectFilter, sortBy, sortOrder);
    std::ostringstream out;
    out << "{";
    out << "\"count\":" << books.size() << ",";
    out << "\"sortBy\":" << JsonHelper::quote(sortBy.empty() ? "insertion" : sortBy) << ",";
    out << "\"sortOrder\":" << JsonHelper::quote(sortOrder.empty() ? "asc" : sortOrder) << ",";
    out << "\"books\":" << serializeBookList(books, includeBorrowerInfo);
    out << "}";
    return out.str();
}

std::string LibraryManager::getSearchJson(const std::string& query,
                                          const std::string& mode,
                                          const std::string& subjectFilter,
                                          const std::string& sortBy,
                                          const std::string& sortOrder,
                                          bool includeBorrowerInfo) const {
    std::vector<BookRecord> matches = searchBooks(query, mode, subjectFilter, sortBy, sortOrder);
    std::vector<int> bstTrace;
    bool usedBst = false;
    if (toLower(mode) == "id" && !query.empty()) {
        try {
            int id = std::stoi(query);
            bookIndexBST.searchWithTrace(id, bstTrace);
            usedBst = true;
        } catch (...) {}
    }

    std::ostringstream out;
    out << "{";
    out << "\"query\":" << JsonHelper::quote(query) << ",";
    out << "\"mode\":" << JsonHelper::quote(mode.empty() ? "all" : mode) << ",";
    out << "\"usedBST\":" << (usedBst ? "true" : "false") << ",";
    out << "\"bstTrace\":[";
    for (size_t i = 0; i < bstTrace.size(); ++i) {
        if (i > 0) out << ",";
        out << bstTrace[i];
    }
    out << "],";
    out << "\"count\":" << matches.size() << ",";
    out << "\"results\":" << serializeBookList(matches, includeBorrowerInfo);
    out << "}";
    return out.str();
}

std::string LibraryManager::getCirculationJson() const {
    std::vector<BookRecord> all = getAllBooksSorted("all", "id", "asc");
    std::vector<BookRecord> issued;
    std::vector<BookRecord> available;
    for (const BookRecord& b : all) {
        if (b.isAvailable) available.push_back(b);
        else issued.push_back(b);
    }

    std::ostringstream out;
    out << "{";
    out << "\"issuedCount\":" << issued.size() << ",";
    out << "\"availableCount\":" << available.size() << ",";
    out << "\"issuedBooks\":" << serializeBookList(issued) << ",";
    out << "\"availableBooks\":" << serializeBookList(available) << ",";
    out << "\"issueQueue\":" << issueQueue.toJson() << ",";
    out << "\"recentStack\":" << activityStack.toJson(15);
    out << "}";
    return out.str();
}

std::string LibraryManager::getDsaSnapshotJson(const std::string& rackIdentifier, int traceBookId) const {
    const RackLinkedList* rack = findRackConst(rackIdentifier.empty() ? "Rack 01" : rackIdentifier);
    if (!rack) rack = &MathematicsRack;

    std::vector<int> tracePath;
    bool foundInBst = false;
    if (traceBookId > 0) {
        foundInBst = (bookIndexBST.searchWithTrace(traceBookId, tracePath) != nullptr);
    }

    std::ostringstream out;
    out << "{";
    out << "\"selectedRack\":" << rack->toLinkedListChainJson() << ",";
    out << "\"allRacksSummary\":[";
    auto racks = getAllRackPtrsConst();
    for (size_t i = 0; i < racks.size(); ++i) {
        if (i > 0) out << ",";
        out << "{";
        out << "\"rackCode\":" << JsonHelper::quote(racks[i]->getRackCode()) << ",";
        out << "\"subject\":" << JsonHelper::quote(racks[i]->getSubjectName()) << ",";
        out << "\"listName\":" << JsonHelper::quote(racks[i]->getListVariableName()) << ",";
        out << "\"headAddress\":" << JsonHelper::quote(racks[i]->getHeadAddressHex()) << ",";
        out << "\"nodeCount\":" << racks[i]->countBooks();
        out << "}";
    }
    out << "],";
    out << "\"bst\":" << bookIndexBST.toTreeJson() << ",";
    out << "\"bstTrace\":{";
    out << "\"targetID\":" << traceBookId << ",";
    out << "\"found\":" << (foundInBst ? "true" : "false") << ",";
    out << "\"path\":[";
    for (size_t i = 0; i < tracePath.size(); ++i) {
        if (i > 0) out << ",";
        out << tracePath[i];
    }
    out << "]},";
    out << "\"queue\":" << issueQueue.toJson() << ",";
    out << "\"stack\":" << activityStack.toJson(15);
    out << "}";
    return out.str();
}

std::string LibraryManager::getStatisticsJson() const {
    return getDashboardJson();
}

std::string LibraryManager::getSettingsJson() const {
    auto racks = getAllRackPtrsConst();
    int minShelvesAllowed = 1;
    int minShelfCapAllowed = 1;
    for (const RackLinkedList* r : racks) {
        minShelvesAllowed = std::max(minShelvesAllowed, r->getHighestOccupiedShelfIndex());
        minShelfCapAllowed = std::max(minShelfCapAllowed, r->getMaxBooksOnAnyShelf());
    }

    std::ostringstream out;
    out << "{";
    out << "\"shelvesPerRack\":" << config.shelvesPerRack << ",";
    out << "\"shelfCapacity\":" << config.shelfCapacity << ",";
    out << "\"rackCapacity\":" << config.rackCapacity() << ",";
    out << "\"totalRacks\":" << racks.size() << ",";
    out << "\"totalLibraryCapacity\":" << (config.rackCapacity() * static_cast<int>(racks.size())) << ",";
    out << "\"minShelvesAllowed\":" << minShelvesAllowed << ",";
    out << "\"minShelfCapacityAllowed\":" << minShelfCapAllowed << ",";
    out << "\"totalBooksInMemory\":" << bookIndexBST.size() << ",";
    out << "\"booksDbPath\":" << JsonHelper::quote(booksDbPath) << ",";
    out << "\"configFilePath\":" << JsonHelper::quote(configFilePath);
    out << "}";
    return out.str();
}
