# Aurelia University — Smart Visual University Library Management System

A full-stack **C++17 Data Structures & Algorithms (DSA)** + **Visual Web Interface** library management system where every physical subject rack is backed by its own independent C++ Singly Linked List, indexed by a C++ Binary Search Tree, served through a native C++17 HTTP REST server, and rendered as realistic multi-shelf wooden bookcases.

---

## 1. System Architecture & Folder Structure

```text
SystemLibraryManagementSystem_DSA/
├── README.md                          # Documentation, compile/run steps & DSA viva guide
├── Makefile                           # Cross-platform build script (g++)
├── build.bat                          # Windows compiler auto-detector (g++ / clang++ / MSVC)
├── run.bat                            # Builds if needed, opens browser & starts C++ server
│
├── backend/
│   ├── include/
│   │   ├── BookNode.hpp               # BookNode struct, BookRecord & LibraryConfig
│   │   ├── RackLinkedList.hpp         # Singly Linked List class for a Subject Rack
│   │   ├── BookBST.hpp                # Binary Search Tree (keyed by bookID)
│   │   ├── IssueQueue.hpp             # FIFO Linked Queue for issue requests
│   │   ├── OperationStack.hpp         # LIFO Linked Stack for activity feed & Undo
│   │   ├── LibrarySorter.hpp          # C++ Merge Sort (Title & Book ID)
│   │   ├── LibraryManager.hpp         # Holds the 12 named Racks + File Persistence
│   │   ├── JsonHelper.hpp             # Dependency-free JSON serializer/parser
│   │   └── HttpServer.hpp             # Native C++17 HTTP/1.1 Server (Winsock2 / POSIX)
│   └── src/
│       ├── RackLinkedList.cpp
│       ├── BookBST.cpp
│       ├── IssueQueue.cpp
│       ├── OperationStack.cpp
│       ├── LibrarySorter.cpp
│       ├── LibraryManager.cpp
│       ├── HttpServer.cpp
│       └── main.cpp
│
├── data/
│   ├── sample_books.db                # Pre-populated catalog across all 12 subjects
│   ├── sample_requests.db             # Demonstration student request ledger
│   ├── library_books.db               # Active persisted library state
│   └── library_config.cfg             # Configurable shelvesPerRack & shelfCapacity
│
└── frontend/
    ├── index.html                     # 10-page responsive UI shell
    ├── css/styles.css                 # Ivory/Navy/Sage/Yellow theme & 3D bookshelves
    └── js/
        ├── api.js                     # REST client calling C++ backend endpoints
        ├── visualShelf.js             # Physical rack, shelf, spine/cover & slot renderer
        ├── dsaVisualizer.js           # Linked List, BST SVG, Queue, Stack & Sort views
        ├── charts.js                  # SVG analytics charts & shelf heatmap
        └── app.js                     # Page controllers, modals & live synchronization
```

---

## 2. How the 12 Separate Linked Lists Connect to Individual Racks

Inside `LibraryManager.hpp` (`backend/include/LibraryManager.hpp`), the system declares **12 completely independent `RackLinkedList` objects**:

- `MathematicsRack` → **Rack 01 – Mathematics**
- `EnglishRack` → **Rack 02 – English Literature**
- `PhysicsRack` → **Rack 03 – Physics**
- `ChemistryRack` → **Rack 04 – Chemistry**
- `ComputerScienceRack` → **Rack 05 – Computer Science**
- `BBARack` → **Rack 06 – Business Administration**
- `AccountingRack` → **Rack 07 – Accounting and Finance**
- `EconomicsRack` → **Rack 08 – Economics**
- `PsychologyRack` → **Rack 09 – Psychology**
- `SociologyRack` → **Rack 10 – Sociology**
- `UrduFictionRack` → **Rack 11 – Urdu Fiction**
- `EnglishFictionRack` → **Rack 12 – English Fiction**

Each `RackLinkedList` maintains:
1. Its own **`BookNode* head`** pointer pointing to heap-allocated `BookNode` structs (`new BookNode(...)`).
2. Its own rack identity (`rackCode`, `subjectName`, `listVariableName`) and shelf geometry (`totalShelves`, `shelfCapacity`).
3. When a user adds a book to **Computer Science**, `LibraryManager::addBook` resolves `ComputerScienceRack`, validates shelf capacity (`countBooksInShelf(shelf) < shelfCapacity`), allocates a `BookNode`, and links it exclusively into `ComputerScienceRack`'s chain.
4. When a book is deleted, `deleteBook` unlinks and `delete`s the exact `BookNode*` from that rack's linked list and removes its key from `BookBST`.
5. The frontend **never** stores or simulates linked lists in JavaScript; every UI action sends an HTTP request to the C++ backend, which mutates the C++ data structures, saves to `data/library_books.db`, and returns updated JSON.

---

## 3. Data Structures & Algorithms Implemented in C++

| Data Structure / Algorithm | C++ Class | Purpose in Library | Time Complexity |
| :--- | :--- | :--- | :--- |
| **Singly Linked List (×12)** | `RackLinkedList` | Independent dynamic storage per subject rack (`head -> BookNode -> ... -> NULL`) | Insert tail: `O(n)`, Delete: `O(n)`, Traverse: `O(n)` |
| **Binary Search Tree** | `BookBST` | Global fast lookup by `bookID`, uniqueness validation, and search-path tracing | Search / Insert / Delete: `O(log n)` average |
| **FIFO Queue (Linked)** | `IssueRequestQueue` | Manages pending student book issue requests strictly First-In, First-Out | Enqueue: `O(1)`, Dequeue: `O(1)` |
| **LIFO Stack (Linked)** | `OperationStack` | Tracks recent library activities and powers real **Undo** (`Pop` & revert) | Push: `O(1)`, Pop: `O(1)` |
| **Merge Sort** | `LibrarySorter` | Sorts book collections alphabetically by Title or numerically by Book ID | Guaranteed `O(n log n)` |

---

## 4. How to Compile and Run Locally

### Option A: Windows (One-Click)
1. Ensure a C++17 compiler is installed (e.g., MinGW-w64 `g++`, `clang++`, or MSVC `cl`).
   - Quick install via PowerShell if needed:
     ```powershell
     winget install BrechtSanders.WinLibs.POSIX.UCRT
     ```
2. Double-click **`run.bat`** (or run `.\build.bat` then `.\library_server.exe 8080 data frontend` in terminal).
3. Open **http://localhost:8080** in your browser.

### Option B: Manual `g++` Command (Windows)
```powershell
g++ -std=c++17 -O2 -Wall -Wextra -Ibackend/include ^
  backend/src/main.cpp backend/src/RackLinkedList.cpp backend/src/BookBST.cpp ^
  backend/src/IssueQueue.cpp backend/src/OperationStack.cpp backend/src/LibrarySorter.cpp ^
  backend/src/LibraryManager.cpp backend/src/HttpServer.cpp ^
  -o library_server.exe -lws2_32

.\library_server.exe 8080 data frontend
```

### Option C: Linux / macOS
```bash
make
./library_server 8080 data frontend
```
Then visit **http://localhost:8080**.

### Portal sign-in and request workflow

- Students can sign in with a seeded student ID and matching name from `data/students.db` (for example, `2401001` / `Amina Rahman`).
- The demonstration administrator password is `admin123`. For a real deployment, set the `SMART_LIBRARY_ADMIN_PASSWORD` environment variable before starting the server.
- A student searches the shared catalogue and requests a book. The administrator opens **Book Requests** and uses the single **Accept** or **Reject** action. Accepting records the request as Accepted, issues the book, updates its rack status, and makes it appear in that student's **My Books**. Rejecting records Rejected and leaves the book available.

### GitHub-ready contents

Commit the source folders `backend/` and `frontend/`, build/run files (`Makefile`, `build.bat`, `run.bat`, `run-docker.bat`, `Dockerfile`, and `docker-compose.yml`), `README.md`, `.gitignore`, `.dockerignore`, and the seed/configuration data `data/sample_books.db`, `data/sample_requests.db`, `data/students.db`, and `data/library_config.cfg`.

Do not commit compiled binaries or the runtime data files ignored by `.gitignore`; each clone creates its own active library, loans, and request ledger when it starts. No Node.js dependencies are required, so there is no `package.json`, lock file, or `node_modules` directory to upload.

### Option D: Docker (Recommended on Windows 11 with Smart App Control Enabled)
If Windows 11 **Smart App Control** blocks locally compiled unsigned `.exe` binaries on your machine, run the exact same C++17 backend inside Docker:
```powershell
.\run-docker.bat
```
Or manually:
```powershell
docker compose up -d --build
```
Then open **http://localhost:8080**.

## 5. Portal features (latest upgrade)

- **Student portal** — *My Library* dashboard, **Finding Book** (search), **Visual Library**, **Book Requests**, **My Books** (with **Book Recommendations**: pick a category to see the available books in it) and **My Profile**. Choosing a recommendation opens the Visual Library, switches to the right rack, and lifts and glows the exact book on its shelf.
- **Admin portal** — all catalogue tools plus **Book Requests** (one **Accept** and one **Reject** action per pending request), **Students** (every registered student with loans, requests and history) and **My Profile**. The Undo action on an accepted issue reopens its request as Pending.
- **One data source** — both portals read the same C++ backend, so request status, My Books, availability, rack occupancy and dashboard counts always agree. To restore the seed data, stop the server and delete the runtime files in `data/` (`library_books.db`, `loan_history.db`, `issue_requests.db`, `custom_racks.db`, `demo_data_seeded.flag`); they are rebuilt from the sample files on the next start (16 issued books held by registered students, 8 sample requests).
- **Colour language** — green = available book, red = issued book, yellow = empty shelf space. A located book glows gold when available and red when issued.
- **Layout** — responsive from phones to wide desktops (sidebar becomes a drawer below 880 px, tables become cards below 760 px, shelves scroll sideways on narrow screens). Book spine widths follow title length.
- Frontend styling lives in `frontend/css/styles.css` plus `frontend/css/library-polish.css` (loaded last).
- The HTTP server handles each connection on its own thread (guarded by a mutex), so an idle browser connection cannot stall other requests. On Linux the `Makefile` links with `-pthread`.
