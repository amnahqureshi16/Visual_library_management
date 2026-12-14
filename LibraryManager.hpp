#ifndef LIBRARY_MANAGER_HPP
#define LIBRARY_MANAGER_HPP

#include "BookBST.hpp"
#include "BookNode.hpp"
#include "IssueQueue.hpp"
#include "LibrarySorter.hpp"
#include "OperationStack.hpp"
#include "RackLinkedList.hpp"
#include <string>
#include <vector>

struct StudentRecord {
    std::string studentID;
    std::string name;
    std::string lastLogin;
};

struct LoanHistoryRecord {
    int transactionID = 0;
    std::string studentID;
    std::string studentName;
    int bookID = 0;
    std::string issueDate;
    std::string dueDate;
    std::string returnDate;
    int fine = 0;
    bool returned = false;
};

/**
 * Central C++ coordinator managing the independent Subject Rack Linked Lists,
 * the BookBST index, the FIFO IssueRequestQueue, the LIFO OperationStack,
 * Merge Sort queries, and file persistence.
 */
class LibraryManager {
private:
    LibraryConfig config;

    // Independent Singly Linked Lists (one per University Subject Rack)
    RackLinkedList MathematicsRack;
    RackLinkedList EnglishRack;
    RackLinkedList PhysicsRack;
    RackLinkedList ChemistryRack;
    RackLinkedList ComputerScienceRack;
    RackLinkedList BBARack;
    RackLinkedList AccountingRack;
    RackLinkedList EconomicsRack;
    RackLinkedList PsychologyRack;
    RackLinkedList SociologyRack;
    RackLinkedList UrduFictionRack;
    RackLinkedList EnglishFictionRack;

    // Additional C++ Data Structures
    BookBST bookIndexBST;
    IssueRequestQueue issueQueue;
    OperationStack activityStack;

    // Persistence file paths
    std::string dataDir;
    std::string booksDbPath;
    std::string sampleDbPath;
    std::string configFilePath;
    std::string studentsDbPath;
    std::string loanHistoryDbPath;
    std::string issueRequestsDbPath;
    std::string sampleRequestsDbPath;

    std::vector<StudentRecord> students;
    std::vector<LoanHistoryRecord> loanHistory;

    // Helper lookup returning a pointer to a member RackLinkedList instance.
    std::vector<RackLinkedList*> getAllRackPtrs();
    std::vector<const RackLinkedList*> getAllRackPtrsConst() const;
    RackLinkedList* findRack(const std::string& rackIdentifier);
    const RackLinkedList* findRackConst(const std::string& rackIdentifier) const;

    static std::string currentTimestamp();
    static std::string toLower(const std::string& s);
    static std::string escapeField(const std::string& s);
    static std::string unescapeField(const std::string& s);
    static std::string pickDefaultSpineColor(int bookID, const std::string& subject);

    bool loadConfig();
    bool saveConfig() const;
    bool loadStudents();
    bool saveStudents() const;
    bool loadLoanHistory();
    bool saveLoanHistory() const;
    bool loadIssueRequests(const std::string& path = "");
    bool saveIssueRequests() const;
    int countActiveLoans(const std::string& studentID) const;
    int nextTransactionID() const;
    long long currentMillis() const;
    static std::string millisToDate(long long millis);
    bool getStudentIdentity(const std::string& studentID,
                            const std::string& name,
                            std::string& resolvedName) const;
    bool addLoanRecord(int bookID,
                       const std::string& studentID,
                       const std::string& studentName);
    bool markLoanReturned(int bookID, const std::string& studentID);
    void reconcileLoans();
    bool loadBooksFromFile(const std::string& path);
    bool saveBooksToFile() const;
    void seedBuiltInSampleData();
    void rebuildBST();

public:
    explicit LibraryManager(const std::string& dataDirectory = "data");

    void initialize();

    // --- Book CRUD (updates actual Rack Linked List + BST + Stack + File) ---
    bool addBook(int bookID,
                 const std::string& title,
                 const std::string& author,
                 const std::string& subjectOrRack,
                 const std::string& shelfNumber,
                 const std::string& spineColor,
                 std::string& message,
                 bool recordUndo = true);

    bool deleteBook(int bookID, std::string& message, bool recordUndo = true);

    bool updateBook(int bookID,
                    const std::string& title,
                    const std::string& author,
                    const std::string& newSubjectOrRack,
                    const std::string& newShelfNumber,
                    const std::string& newSpineColor,
                    std::string& message);

    // --- Issue & Return + FIFO Queue ---
    bool issueBook(int bookID,
                   const std::string& borrowerName,
                   std::string& message,
                   bool recordUndo = true);

    bool returnBook(int bookID,
                    std::string& message,
                    bool recordUndo = true);

    int enqueueIssueRequest(int bookID,
                            const std::string& studentName,
                            const std::string& studentID,
                            std::string& message);

    bool processNextIssueRequest(std::string& message);
    std::string getAdminRequestsJson() const;
    bool resolveIssueRequest(int requestID, bool accept, std::string& message);

    // --- Student portal ---
    bool loginStudent(const std::string& studentID,
                      const std::string& name,
                      std::string& resolvedName);
    // Registers a new student. Returns false and sets error if the ID is taken/invalid or saving fails.
    bool registerStudent(const std::string& studentID,
                         const std::string& name,
                         std::string& error);
    std::string getStudentsJson() const;
    std::string getStudentDashboardJson(const std::string& studentID) const;
    std::string getStudentLoansJson(const std::string& studentID) const;
    std::string getStudentHistoryJson(const std::string& studentID) const;
    std::string getStudentRequestsJson(const std::string& studentID) const;
    int requestIssueForStudent(int bookID,
                               const std::string& studentID,
                               const std::string& studentName,
                               std::string& message);
    bool returnBookForStudent(int bookID,
                              const std::string& studentID,
                              std::string& message);

    // --- Undo Stack ---
    bool undoLastOperation(std::string& message);

    // --- Search & Sorting ---
    std::vector<BookRecord> searchBooks(const std::string& query,
                                        const std::string& mode,
                                        const std::string& subjectFilter,
                                        const std::string& sortBy,
                                        const std::string& sortOrder) const;

    std::vector<BookRecord> getAllBooksSorted(const std::string& subjectFilter,
                                              const std::string& sortBy,
                                              const std::string& sortOrder) const;

    // --- Settings & Reset ---
    bool updateSettings(int shelvesPerRack, int shelfCapacity, std::string& message);
    bool resetToSampleData(std::string& message);

    // --- JSON Endpoints Serializers ---
    std::string getDashboardJson() const;
    std::string getAllRacksJson(bool includeNodes = true,
                                bool includeBorrowerInfo = true) const;
    std::string getSingleRackJson(const std::string& rackIdentifier,
                                  const std::string& sortBy = "shelf",
                                  const std::string& sortOrder = "asc",
                                  bool includeBorrowerInfo = true) const;
    std::string getBooksJson(const std::string& subjectFilter,
                             const std::string& sortBy,
                             const std::string& sortOrder,
                             bool includeBorrowerInfo = true) const;
    std::string getSearchJson(const std::string& query,
                              const std::string& mode,
                              const std::string& subjectFilter,
                              const std::string& sortBy,
                              const std::string& sortOrder,
                              bool includeBorrowerInfo = true) const;
    std::string getCirculationJson() const;
    std::string getDsaSnapshotJson(const std::string& rackIdentifier, int traceBookId) const;
    std::string getStatisticsJson() const;
    std::string getSettingsJson() const;
};

#endif // LIBRARY_MANAGER_HPP
