/**
 * Smart Library — Visual Library Management System
 * Main Frontend Controller (synchronised with the library server API)
 */
(() => {
  const esc = (s) => VisualShelf.escHtml(s);

  const state = {
    currentPage: "dashboard",
    racks: [],
    config: { shelvesPerRack: 5, shelfCapacity: 10 },
    displayMode: "spine",
    visualFilter: "all",
    highlightBookId: null,
    highlightQuery: "",
    selectedRackDetail: "Rack 01",
    recCategory: "",
    booksCache: [],
    session: null,
    loginRole: "student",
    requestFilter: "all",
    studentFilter: "",
    studentsCache: [],
    located: null          // { book, matches } for the book currently lifted on the shelf
  };

  const isStudentSession = () => !!state.session && state.session.role === "student";
  const isAdminSession = () => !!state.session && state.session.role === "admin";

  const STUDENT_PAGES = ["dashboard", "visual-library", "search-books", "requests", "my-books", "profile"];

  const PAGE_META = {
    "dashboard": ["Library Dashboard", "Real-time overview of the library collection, shelves and circulation"],
    "visual-library": ["Visual Library Hall", "Physical subject-wise bookshelves — click any book to inspect or any yellow slot to add"],
    "subject-racks": ["Subject-wise Racks", "Every university department has its own rack"],
    "rack-details": ["Rack Details", "Shelf-level view and a sortable book table for each rack"],
    "book-management": ["Book Management", "Add, update, delete, filter and sort the book catalogue"],
    "search-books": ["Search & Visual Book Locator", "Search by title, book ID or author and locate the book on its shelf"],
    "issue-return": ["Issue & Return Circulation Desk", "Issue books directly, return them, and see what is currently issued"],
    "statistics": ["Library Statistics & Analytics", "Rack capacity utilisation and availability ratio"]
        ,"requests": ["Book Requests", "Request a book or review the current request status"]
    ,"students": ["Registered Students", "Student accounts with their loans and request history"]
    ,"my-books": ["My Books", "Books currently issued to your account"]
    ,"profile": ["My Profile", "Your library account and activity summary"]
  };

  // The same page can read differently for each portal.
  const STUDENT_PAGE_META = {
    "dashboard": ["My Library", "Your loans, requests and recommended reading"],
    "search-books": ["Finding Book", "Search the catalog, browse recommendations and request a book"],
    "visual-library": ["Visual Library", "Browse the physical shelves — select a book to inspect it or request it"]
  };

  function pageMeta(pageId) {
    if (isStudentSession() && STUDENT_PAGE_META[pageId]) return STUDENT_PAGE_META[pageId];
    return PAGE_META[pageId] || ["Library", ""];
  }

  function showToast(message, type = "info") {
    const container = document.getElementById("toastContainer");
    const el = document.createElement("div");
    el.className = `toast ${type}`;
    el.textContent = message;
    container.appendChild(el);
    setTimeout(() => el.remove(), 4200);
  }

  async function checkBackendHealth() {
    const pill = document.getElementById("backendStatusPill");
    if (!pill) return;
    try {
      await LibraryAPI.health();
      pill.className = "backend-pill online";
      pill.innerHTML = `<span class="status-dot"></span><span>Server: Connected</span>`;
    } catch {
      pill.className = "backend-pill offline";
      pill.innerHTML = `<span class="status-dot"></span><span>Server: Offline</span>`;
    }
  }

  function populateRackAndShelfSelectors(shelvesPerRack = state.config.shelvesPerRack) {
    const racks = state.racks;
    const shelfOpts = [];
    for (let i = 1; i <= shelvesPerRack; i++) {
      const label = `Shelf ${String(i).padStart(2, "0")}`;
      shelfOpts.push(`<option value="${label}">${label}</option>`);
    }
    const shelfHtml = shelfOpts.join("");
    ["bmShelf", "mAddShelf"].forEach((id) => {
      const el = document.getElementById(id);
      if (el) {
        const prev = el.value;
        el.innerHTML = shelfHtml;
        if (prev && [...el.options].some((o) => o.value === prev)) el.value = prev;
      }
    });

    const subjectOpts = racks.map(
      (r) => `<option value="${esc(r.subject)}">${esc(r.rackCode)} – ${esc(r.subject)}</option>`
    ).join("");
    const allPlusSubjects = `<option value="all">All ${racks.length} Subject Racks</option>` + subjectOpts;

    ["bmSubject", "mAddSubject"].forEach((id) => {
      const el = document.getElementById(id);
      if (el) {
        const prev = el.value;
        el.innerHTML = subjectOpts;
        if (prev && [...el.options].some((o) => o.value === prev)) el.value = prev;
      }
    });

    ["visualRackFilter", "bmFilterSubject", "searchSubjectSelect"].forEach((id) => {
      const el = document.getElementById(id);
      if (el) {
        const prev = el.value;
        el.innerHTML = allPlusSubjects;
        if (prev && [...el.options].some((o) => o.value === prev)) el.value = prev;
      }
    });

    const rackCodeOpts = racks.map(
      (r) => `<option value="${esc(r.rackCode)}">${esc(r.rackCode)} – ${esc(r.subject)}</option>`
    ).join("");
    ["rackDetailSelect"].forEach((id) => {
      const el = document.getElementById(id);
      if (el) {
        el.innerHTML = rackCodeOpts;
        el.value = state.selectedRackDetail;
      }
    });
  }

  async function refreshMetadata() {
    const racksRes = await LibraryAPI.getRacks(false);
    state.racks = racksRes.racks || [];
    if (state.session && state.session.role === "student") {
      const firstRack = state.racks[0] || {};
      state.config = { shelvesPerRack: firstRack.totalShelves || 5, shelfCapacity: firstRack.shelfCapacity || 10 };
      populateRackAndShelfSelectors(state.config.shelvesPerRack);
      return;
    }
    const settingsRes = await LibraryAPI.getSettings();
    state.config = {
      shelvesPerRack: settingsRes.shelvesPerRack,
      shelfCapacity: settingsRes.shelfCapacity
    };
    populateRackAndShelfSelectors(settingsRes.shelvesPerRack);
    updateCapacityHint("bmSubject", "bmShelf", "bmCapacityHint");
    updateCapacityHint("mAddSubject", "mAddShelf", "mAddCapacityHint");
  }

  function updateCapacityHint(subjectSelectId, shelfSelectId, hintId) {
    const subjEl = document.getElementById(subjectSelectId);
    const shelfEl = document.getElementById(shelfSelectId);
    const hintEl = document.getElementById(hintId);
    if (!subjEl || !shelfEl || !hintEl) return;

    const rack = state.racks.find((r) => r.subject === subjEl.value);
    if (!rack) {
      hintEl.textContent = "";
      return;
    }
    const shelf = (rack.shelves || []).find((s) => s.shelfNumber === shelfEl.value);
    const sOcc = shelf ? shelf.occupied : 0;
    const sCap = shelf ? shelf.capacity : rack.shelfCapacity;
    const fullBadge = sOcc >= sCap ? ` — <strong style="color:#B43C3C;">SHELF FULL!</strong>` : "";
    hintEl.innerHTML = `<strong>${esc(rack.rackCode)}:</strong> ${rack.occupiedSpaces}/${rack.totalCapacity} occupied (${rack.availableSpaces} free) • <strong>${esc(shelfEl.value)}:</strong> ${sOcc}/${sCap} books${fullBadge}`;
  }

  // ---------------- Navigation ----------------
  async function navigateTo(pageId, extra = {}) {
    if (isStudentSession() && !STUDENT_PAGES.includes(pageId)) pageId = "dashboard";
    if (isAdminSession() && pageId === "my-books") pageId = "dashboard";
    state.currentPage = pageId;
    document.querySelectorAll(".nav-item").forEach((btn) => {
      btn.classList.toggle("active", btn.dataset.page === pageId);
    });
    document.querySelectorAll(".page-view").forEach((sec) => {
      sec.classList.toggle("active", sec.id === `page-${pageId}`);
    });
    const meta = pageMeta(pageId);
    const titleEl = document.getElementById("pageTitle");
    const subtitleEl = document.getElementById("pageSubtitle");
    titleEl.textContent = meta[0];
    subtitleEl.textContent = meta[1];
    titleEl.title = meta[0];
    subtitleEl.title = meta[1];
    closeSidebar();
    document.getElementById("contentViewport").scrollTop = 0;
    window.scrollTo({ top: 0 });

    await renderCurrentPage(extra);
  }

  function setSidebarOpen(open) {
    document.getElementById("sidebar").classList.toggle("open", open);
    document.getElementById("mobileMenuBtn").setAttribute("aria-expanded", String(open));
  }
  function closeSidebar() { setSidebarOpen(false); }

  async function renderCurrentPage(extra = {}) {
    try {
      await refreshMetadata();
      switch (state.currentPage) {
        case "dashboard": state.session && state.session.role === "student" ? await renderStudentDashboard() : await renderDashboard(); break;
        case "visual-library": await renderVisualLibrary(extra); break;
        case "subject-racks": await renderSubjectRacks(); break;
        case "rack-details": await renderRackDetails(); break;
        case "book-management": await renderBookManagement(); break;
        case "search-books": await renderSearchPage(extra); break;
        case "issue-return": await renderCirculation(); break;
        case "statistics": await renderStatistics(); break;
        case "requests": await renderRequests(); break;
        case "students": await renderStudents(); break;
        case "my-books": await renderMyBooks(); break;
        case "profile": await renderProfile(); break;
      }
    } catch (err) {
      showToast(err.message || "Failed to load data from the server", "error");
    }
  }

  function formatDate(value) {
    const n = Number(value);
    if (Number.isFinite(n) && n > 100000000000) {
      return new Date(n).toLocaleDateString(undefined, { day: "2-digit", month: "short", year: "numeric" });
    }
    return value && value !== "0" ? String(value) : "—";
  }

  function formatDateTime(value) {
    const n = Number(value);
    if (Number.isFinite(n) && n > 100000000000) {
      return new Date(n).toLocaleString(undefined, { day: "2-digit", month: "short", year: "numeric", hour: "2-digit", minute: "2-digit" });
    }
    return value ? String(value).slice(0, 16) : "—";
  }

  function statusBadge(status) {
    const cls = status === "Accepted" ? "badge-green" : status === "Rejected" ? "badge-red" : "badge-yellow";
    return `<span class="badge ${cls}">${esc(status || "Pending")}</span>`;
  }

  function bookStatusBadge(isAvailable) {
    return `<span class="badge ${isAvailable ? "badge-available" : "badge-issued"}">${isAvailable ? "Available" : "Issued"}</span>`;
  }

  // ---------------- Student: Book Recommendations (My Books page) ----------------
  /** Available books in the chosen category, skipping books the student already holds or has a pending request for. */
  function pickRecommendations(catalogBooks, loans, requests, category, limit) {
    const blocked = new Set([
      ...loans.map((l) => l.bookID),
      ...requests.filter((r) => r.status === "Pending").map((r) => r.bookID)
    ]);
    return catalogBooks
      .filter((b) => b.subject === category && b.isAvailable && !blocked.has(b.bookID))
      .sort((a, b) => a.title.localeCompare(b.title))
      .slice(0, limit)
      .map((book) => ({ book, reason: "Available now" }));
  }

  function renderRecommendationCards(recommendations, category) {
    if (!category) {
      return `<p class="muted recommendation-empty">Select a category above to see book recommendations.</p>`;
    }
    if (!recommendations.length) {
      return `<p class="muted recommendation-empty">No available books to recommend in this category right now.</p>`;
    }
    return recommendations.map(({ book, reason }) => `
      <article class="recommendation-item" role="button" tabindex="0"
               data-locate-book="${book.bookID}" data-locate-subj="${esc(book.subject)}"
               aria-label="Show ${esc(book.title)} on its shelf in the Visual Library">
        <div class="rec-spine" style="--book-color:${VisualShelf.colourForBook(book)}" aria-hidden="true"><span>${esc(book.title)}</span></div>
        <div class="recommendation-copy">
          <span class="recommendation-subject">${esc(book.subject)}</span>
          <strong>${esc(book.title)}</strong>
          <span class="rec-author">by ${esc(book.author)}</span>
          <span class="rec-meta">${esc(book.rackCode)} · ${esc(book.shelfNumber)} · Book #${book.bookID}</span>
          <span class="rec-reason">${esc(reason)}</span>
        </div>
        <div class="recommendation-footer">
          <button class="btn btn-primary btn-sm" type="button" data-locate-book="${book.bookID}" data-locate-subj="${esc(book.subject)}">Show on shelf</button>
          <button class="btn btn-outline btn-sm" type="button" data-request-book="${book.bookID}">Request</button>
        </div>
      </article>
    `).join("");
  }

  async function renderMyBooksRecommendations() {
    const select = document.getElementById("recCategorySelect");
    const grid = document.getElementById("myBooksRecommendationsGrid");
    const [catalog, loans, requests] = await Promise.all([
      LibraryAPI.getBooks("all", "title", "asc"),
      LibraryAPI.getStudentLoans(),
      LibraryAPI.getStudentRequests()
    ]);
    const books = catalog.books || [];
    const subjects = [...new Set(books.map((b) => b.subject))].sort((a, b) => a.localeCompare(b));
    if (!subjects.includes(state.recCategory)) state.recCategory = "";
    select.innerHTML = `<option value="">Select a category…</option>` +
      subjects.map((s) => `<option value="${esc(s)}">${esc(s)}</option>`).join("");
    select.value = state.recCategory;
    grid.innerHTML = renderRecommendationCards(
      state.recCategory ? pickRecommendations(books, loans || [], requests || [], state.recCategory, 12) : [],
      state.recCategory
    );
  }

  async function renderStudentDashboard() {
    const [data, requests] = await Promise.all([
      LibraryAPI.getStudentDashboard(),
      LibraryAPI.getStudentRequests()
    ]);
    const latest = [...requests].sort((a, b) => String(b.requestedAt).localeCompare(String(a.requestedAt))).slice(0, 3);
    document.getElementById("page-dashboard").innerHTML = `
      <div class="card student-welcome"><div><p class="eyebrow">Student portal</p><h2>Welcome back, ${esc(data.studentName || state.session.studentName)}</h2><p class="muted">Browse the catalog, place a request, and follow its decision here.</p></div></div>
      <div class="kpi-grid">
        <div class="kpi-card accent-navy"><span class="kpi-label">My Books</span><span class="kpi-value">${data.activeLoans}</span><span class="kpi-sub">Currently issued · limit ${data.loanLimit || 3}</span></div>
        <div class="kpi-card accent-yellow"><span class="kpi-label">Pending Requests</span><span class="kpi-value">${data.pendingRequests}</span><span class="kpi-sub">Awaiting admin decision</span></div>
        <div class="kpi-card accent-green"><span class="kpi-label">Overdue</span><span class="kpi-value">${data.overdueLoans}</span><span class="kpi-sub">Books past their due date</span></div>
        <div class="kpi-card accent-navy"><span class="kpi-label">Loan History</span><span class="kpi-value">${data.historyCount}</span><span class="kpi-sub">All recorded loans</span></div>
      </div>
      <div class="card recommendations-card" aria-labelledby="dashRecommendationsHeading">
        <div class="card-header">
          <div><h2 id="dashRecommendationsHeading">Finding Book</h2><p class="muted">Search the shared catalog, then request the book you need.</p></div>
          <button class="btn btn-primary" type="button" data-goto="search-books">Search the catalog</button>
        </div>
      </div>
      <div class="card">
        <div class="card-header"><div><h2>Latest request activity</h2><p class="muted">The most recent decisions from the library desk.</p></div><button class="btn btn-outline btn-sm" type="button" data-goto="requests">All requests</button></div>
        <ul class="profile-list">${latest.length ? latest.map((r) => `<li><span class="pl-main">${esc(r.bookTitle)}<small>Requested ${esc(formatDateTime(r.requestedAt))}</small></span><span class="pl-end">${statusBadge(r.status)}</span></li>`).join("") : `<li><span class="pl-empty">You have not requested any books yet.</span></li>`}</ul>
      </div>`;
  }

  // ---------------- Book requests (both portals) ----------------
  function requestRank(status) { return status === "Pending" ? 0 : 1; }

  /** Student: find a catalogue book by title, author or ID and request it from the results. */
  async function searchRequestBooks() {
    const box = document.getElementById("studentRequestResults");
    const q = document.getElementById("studentRequestQuery").value.trim();
    if (!q) { box.classList.add("hidden"); box.innerHTML = ""; return; }
    const [res, requests, loans] = await Promise.all([
      LibraryAPI.searchBooks(q, "all", "all", "title", "asc"),
      LibraryAPI.getStudentRequests(),
      LibraryAPI.getStudentLoans()
    ]);
    const pending = new Set((requests || []).filter((r) => r.status === "Pending").map((r) => r.bookID));
    const held = new Set((loans || []).map((l) => l.bookID));
    const items = res.results || [];
    box.classList.remove("hidden");
    if (!items.length) { box.innerHTML = `<p class="muted request-results-empty">No books match "${esc(q)}".</p>`; return; }
    box.innerHTML = items.slice(0, 8).map((b) => {
      let action = `<button class="btn btn-primary btn-sm" type="button" data-request-book="${b.bookID}">Request</button>`;
      if (held.has(b.bookID)) action = `<span class="badge badge-green">Issued to you</span>`;
      else if (pending.has(b.bookID)) action = `<span class="badge badge-yellow">Requested</span>`;
      else if (!b.isAvailable) action = `<span class="badge badge-red">Issued</span>`;
      return `<div class="request-result">
        <div class="request-result-copy"><strong>${esc(b.title)}</strong><span class="muted">by ${esc(b.author)} · Book #${b.bookID} · ${esc(b.rackCode)} · ${esc(b.shelfNumber)}</span></div>
        <div class="request-result-action">${action}</div>
      </div>`;
    }).join("") + (items.length > 8 ? `<p class="muted request-results-empty">Showing 8 of ${items.length} matches. Refine your search to narrow it down.</p>` : "");
  }

  async function renderRequests() {
    const student = isStudentSession();
    const rows = student ? await LibraryAPI.getStudentRequests() : await LibraryAPI.getAdminRequests();
    document.getElementById("requestPageHeading").textContent = student ? "My Book Requests" : "Student Book Requests";
    document.getElementById("requestPageDescription").textContent = student
      ? "Request an available catalog book and follow the result."
      : "Accept issues the book to that student at once. Reject leaves the book available.";
    document.getElementById("studentRequestForm").classList.toggle("hidden", !student);
    if (student) await searchRequestBooks(); else document.getElementById("studentRequestResults").classList.add("hidden");

    const counts = { all: rows.length, Pending: 0, Accepted: 0, Rejected: 0 };
    rows.forEach((r) => { if (counts[r.status] !== undefined) counts[r.status] += 1; });
    document.getElementById("requestSummary").innerHTML = ["all", "Pending", "Accepted", "Rejected"].map((key) => `
      <button type="button" class="request-filter ${state.requestFilter === key ? "active" : ""}" data-request-filter="${key}" aria-pressed="${state.requestFilter === key}">
        ${key === "all" ? "All requests" : key}<span class="count">${counts[key]}</span>
      </button>`).join("");

    const visible = rows
      .filter((r) => state.requestFilter === "all" || r.status === state.requestFilter)
      .sort((a, b) => requestRank(a.status) - requestRank(b.status) || String(b.requestedAt).localeCompare(String(a.requestedAt)));

    document.getElementById("requestsTableHead").innerHTML = student
      ? "<tr><th>Request</th><th>Book</th><th>Subject</th><th>Requested</th><th>Status</th></tr>"
      : "<tr><th>Request</th><th>Student</th><th>Book</th><th>Requested</th><th>Status</th><th>Action</th></tr>";

    const resolvedNote = (r) => r.resolvedAt ? `<span class="muted">${esc(r.status)} ${esc(formatDateTime(r.resolvedAt))}</span>` : "";
    const emptyCols = student ? 5 : 6;
    document.getElementById("requestsTableBody").innerHTML = visible.length ? visible.map((r) => {
      const bookCell = `<span class="cell-title"><strong>${esc(r.bookTitle)}</strong><span class="muted">Book #${r.bookID}</span></span>`;
      if (student) {
        return `<tr>
          <td data-label="Request">#${r.requestID}</td>
          <td data-label="Book">${bookCell}</td>
          <td data-label="Subject">${esc(r.subject)}</td>
          <td data-label="Requested">${esc(formatDateTime(r.requestedAt))}</td>
          <td data-label="Status">${statusBadge(r.status)}${resolvedNote(r)}</td>
        </tr>`;
      }
      const canAccept = r.bookAvailable !== false;
      const action = r.status === "Pending"
        ? `<div class="request-actions">
             <button class="btn btn-sage btn-sm" type="button" data-request-action="accept" data-request-id="${r.requestID}" ${canAccept ? "" : "disabled title=\"This book is currently issued to someone else\""}>Accept</button>
             <button class="btn btn-danger btn-sm" type="button" data-request-action="reject" data-request-id="${r.requestID}">Reject</button>
           </div>`
        : `<span class="muted">Decided</span>`;
      return `<tr>
        <td data-label="Request">#${r.requestID}</td>
        <td data-label="Student"><span class="cell-title">${esc(r.studentName)}<span class="muted">${esc(r.studentID)}</span></span></td>
        <td data-label="Book">${bookCell}</td>
        <td data-label="Requested">${esc(formatDateTime(r.requestedAt))}</td>
        <td data-label="Status">${statusBadge(r.status)}${resolvedNote(r)}</td>
        <td data-label="Action">${action}</td>
      </tr>`;
    }).join("") : `<tr><td colspan="${emptyCols}" class="table-empty">${rows.length ? "No requests with this status." : "No requests yet."}</td></tr>`;
  }

  // ---------------- Student: My Books ----------------
  async function renderMyBooks() {
    const loans = await LibraryAPI.getStudentLoans();
    document.getElementById("myBooksTableBody").innerHTML = loans.length ? loans.map((loan) => `
      <tr>
        <td data-label="ID">#${loan.bookID}</td>
        <td data-label="Book"><span class="cell-title"><strong>${esc(loan.title)}</strong><span class="muted">${esc(loan.author || "")}</span></span></td>
        <td data-label="Subject">${esc(loan.subject)}</td>
        <td data-label="Rack / Shelf">${esc(loan.rackCode || "—")}${loan.shelfNumber ? ` · ${esc(loan.shelfNumber)}` : ""}</td>
        <td data-label="Issued">${esc(formatDate(loan.issueDate))}</td>
        <td data-label="Due">${esc(formatDate(loan.dueDate))}</td>
        <td data-label="Status"><span class="badge ${loan.overdue ? "badge-red" : "badge-issued"}">${loan.overdue ? "Overdue" : "Issued to you"}</span></td>
        <td data-label="Action"><button class="btn btn-sage btn-sm" type="button" data-student-return="${loan.bookID}">Return book</button></td>
      </tr>`).join("") : `<tr><td colspan="8" class="table-empty">No books are currently issued to you. Accepted requests appear here.</td></tr>`;
    await renderMyBooksRecommendations();
  }

  // ---------------- Admin: Students ----------------
  async function renderStudents() {
    const res = await LibraryAPI.getAdminStudents();
    state.studentsCache = res.students || [];
    paintStudents();
  }

  function paintStudents() {
    const q = state.studentFilter.trim().toLowerCase();
    const all = state.studentsCache;
    const rows = all.filter((s) => !q || s.name.toLowerCase().includes(q) || s.studentID.toLowerCase().includes(q));
    const totals = all.reduce((t, s) => ({ loans: t.loans + s.activeLoans, pending: t.pending + s.pendingRequests, overdue: t.overdue + s.overdueLoans }), { loans: 0, pending: 0, overdue: 0 });
    document.getElementById("studentsSummary").innerHTML = `
      <span class="badge badge-navy">${all.length} students</span>
      <span class="badge badge-issued">${totals.loans} books issued</span>
      <span class="badge badge-yellow">${totals.pending} pending requests</span>
      ${totals.overdue ? `<span class="badge badge-red">${totals.overdue} overdue</span>` : ""}`;
    document.getElementById("studentsTableBody").innerHTML = rows.length ? rows.map((s) => `
      <tr>
        <td data-label="Student"><span class="cell-title"><strong>${esc(s.name)}</strong><span class="muted">${esc(s.studentID)}</span></span></td>
        <td data-label="Books issued">${s.activeLoans ? `<span class="cell-title">${s.activeLoans}${s.overdueLoans ? ` <span class="badge badge-red">${s.overdueLoans} overdue</span>` : ""}<span class="muted">${esc(s.borrowedTitles)}</span></span>` : "—"}</td>
        <td data-label="Pending">${s.pendingRequests || "—"}</td>
        <td data-label="Accepted">${s.acceptedRequests || "—"}</td>
        <td data-label="Rejected">${s.rejectedRequests || "—"}</td>
        <td data-label="History">${s.historyCount || "—"}</td>
        <td data-label="Last sign-in">${s.lastLogin ? esc(formatDateTime(s.lastLogin)) : "Never"}</td>
      </tr>`).join("") : `<tr><td colspan="7" class="table-empty">No students match "${esc(state.studentFilter)}".</td></tr>`;
  }

  // ---------------- Profile (both portals) ----------------
  function profileList(items, emptyText, details = false) {
    if (!items.length) return `<ul class="profile-list"><li><span class="pl-empty">${esc(emptyText)}</span></li></ul>`;
    return `<ul class="profile-list ${details ? "details" : ""}">${items.join("")}</ul>`;
  }
  const detailRow = (label, value) => `<li><span class="pl-main">${esc(label)}</span><span class="pl-end">${esc(value)}</span></li>`;

  async function renderProfile() {
    const student = isStudentSession();
    let identity, role, cards, blocks;

    if (student) {
      const [stats, loans, requests] = await Promise.all([
        LibraryAPI.getStudentDashboard(), LibraryAPI.getStudentLoans(), LibraryAPI.getStudentRequests()
      ]);
      const latest = [...requests].sort((a, b) => String(b.requestedAt).localeCompare(String(a.requestedAt))).slice(0, 4);
      identity = { initial: state.session.studentName, name: state.session.studentName, sub: "Smart Library student", idLabel: "Student ID", id: state.session.studentID };
      role = "Student";
      cards = [["Books issued", stats.activeLoans], ["Pending requests", stats.pendingRequests], ["Overdue", stats.overdueLoans], ["Loan history", stats.historyCount]];
      blocks = `
        <div class="profile-columns">
          <div class="profile-block"><h4>Currently borrowed</h4>${profileList(loans.slice(0, 4).map((l) => `<li><span class="pl-main">${esc(l.title)}<small>${esc(l.rackCode || "")}${l.shelfNumber ? " · " + esc(l.shelfNumber) : ""}</small></span><span class="pl-end">Due ${esc(formatDate(l.dueDate))}</span></li>`), "No books are issued to you right now.")}</div>
          <div class="profile-block"><h4>Recent requests</h4>${profileList(latest.map((r) => `<li><span class="pl-main">${esc(r.bookTitle)}<small>${esc(formatDateTime(r.requestedAt))}</small></span><span class="pl-end">${statusBadge(r.status)}</span></li>`), "You have not requested any books yet.")}</div>
        </div>
        <div class="profile-columns">
          <div class="profile-block"><h4>Account details</h4>${profileList([
            detailRow("Full name", state.session.studentName),
            detailRow("Student ID", state.session.studentID),
            detailRow("Account type", "Student"),
            detailRow("Loan limit", `${stats.loanLimit || 3} books at a time`),
            detailRow("Last sign-in", stats.lastLogin ? formatDateTime(stats.lastLogin) : "This session")
          ], "", true)}</div>
          <div class="profile-block"><h4>Quick links</h4><div class="request-actions"><button class="btn btn-primary btn-sm" type="button" data-goto="my-books">My Books</button><button class="btn btn-outline btn-sm" type="button" data-goto="requests">My requests</button><button class="btn btn-outline btn-sm" type="button" data-goto="search-books">Finding Book</button></div></div>
        </div>`;
    } else {
      const [stats, requests, studentsRes] = await Promise.all([
        LibraryAPI.getDashboard(), LibraryAPI.getAdminRequests(), LibraryAPI.getAdminStudents()
      ]);
      const pending = requests.filter((r) => r.status === "Pending").slice(0, 4);
      identity = { initial: "A", name: "Library Administrator", sub: "Smart Library — Visual Library", idLabel: "Access level", id: "Administrator" };
      role = "Admin";
      cards = [["Catalog books", stats.totalBooks], ["Issued books", stats.issuedBooks], ["Pending requests", stats.pendingRequests], ["Registered students", studentsRes.count]];
      blocks = `
        <div class="profile-columns">
          <div class="profile-block"><h4>Waiting for a decision</h4>${profileList(pending.map((r) => `<li><span class="pl-main">${esc(r.bookTitle)}<small>${esc(r.studentName)} · ${esc(r.studentID)}</small></span><span class="pl-end">${esc(formatDateTime(r.requestedAt))}</span></li>`), "No requests are waiting.")}${pending.length ? `<div style="margin-top:12px"><button class="btn btn-primary btn-sm" type="button" data-goto="requests">Review requests</button></div>` : ""}</div>
          <div class="profile-block"><h4>Account details</h4>${profileList([
            detailRow("Display name", "Library Administrator"),
            detailRow("Account type", "Administrator"),
            detailRow("Library", "Smart Library — Visual Library"),
            detailRow("Available books", `${stats.availableBooks} of ${stats.totalBooks}`),
            detailRow("Shelf occupancy", `${stats.occupancyPercent}%`)
          ], "", true)}</div>
        </div>`;
    }

    document.getElementById("profileContent").innerHTML = `
      <div class="profile-layout">
        <div class="profile-identity-panel">
          <div class="profile-avatar-large">${esc(identity.initial.charAt(0).toUpperCase())}</div>
          <span class="profile-status">Active account</span>
          <span class="profile-kicker">${student ? "Student account" : "Administrator"}</span>
          <h3>${esc(identity.name)}</h3>
          <p>${esc(identity.sub)}</p>
          <div class="profile-id-block"><span>${identity.idLabel}</span><strong>${esc(identity.id)}</strong></div>
        </div>
        <div class="profile-activity-panel">
          <div class="profile-section-heading"><div><span class="profile-kicker">Library snapshot</span><h3>Account activity</h3></div><span class="profile-role-chip">${role}</span></div>
          <div class="profile-stats-grid four">${cards.map(([label, value]) => `<div class="profile-stat-card"><span class="profile-stat-label">${label}</span><strong class="profile-stat-value">${value}</strong><span class="profile-stat-note">Live shared data</span></div>`).join("")}</div>
          ${blocks}
        </div>
      </div>`;
  }

  // ---------------- 1. DASHBOARD ----------------
  async function renderDashboard() {
    const data = await LibraryAPI.getDashboard();

    document.getElementById("dashboardKpis").innerHTML = `
      <div class="kpi-card accent-navy">
        <span class="kpi-label">Total Racks</span>
        <span class="kpi-value">${data.totalRacks}</span>
        <span class="kpi-sub">Subject racks</span>
      </div>
      <div class="kpi-card accent-navy">
        <span class="kpi-label">Total Shelves</span>
        <span class="kpi-value">${data.totalShelves}</span>
        <span class="kpi-sub">${data.shelvesPerRack} shelves × ${data.shelfCapacity} slots</span>
      </div>
      <div class="kpi-card accent-green">
        <span class="kpi-label">Total Books</span>
        <span class="kpi-value">${data.totalBooks}</span>
        <span class="kpi-sub">In the catalogue</span>
      </div>
      <div class="kpi-card accent-green">
        <span class="kpi-label">Available Books</span>
        <span class="kpi-value">${data.availableBooks}</span>
        <span class="kpi-sub">Ready for borrowing</span>
      </div>
      <div class="kpi-card accent-red">
        <span class="kpi-label">Issued Books</span>
        <span class="kpi-value">${data.issuedBooks}</span>
        <span class="kpi-sub">Pending requests: ${data.pendingRequests}</span>
      </div>
      <div class="kpi-card accent-navy">
        <span class="kpi-label">Overall Capacity</span>
        <span class="kpi-value">${data.totalCapacity}</span>
        <span class="kpi-sub">Total physical slots</span>
      </div>
      <div class="kpi-card accent-green">
        <span class="kpi-label">Occupied Space</span>
        <span class="kpi-value">${data.occupiedSpaces}</span>
        <span class="kpi-sub">${data.occupancyPercent}% occupied</span>
      </div>
      <div class="kpi-card accent-yellow">
        <span class="kpi-label">Remaining Space</span>
        <span class="kpi-value">${data.remainingSpaces}</span>
        <span class="kpi-sub">Available empty shelf slots</span>
      </div>
    `;

    document.getElementById("dashboardCapacityHero").innerHTML = `
      <div class="capacity-hero-stats">
        <div>
          <h2 style="margin:0; color:#1B2A4A;">Overall Library Storage Utilization</h2>
          <p class="muted">Green = available books on the shelf, red = issued books still catalogued on their shelf, yellow = empty shelf space.</p>
        </div>
        <div style="display:flex; gap:8px; flex-wrap:wrap; align-items:center;">
          <span class="cap-pill green">Available books: ${data.availableBooks}</span>
          <span class="cap-pill red">Issued: ${data.issuedBooks}</span>
          <span class="cap-pill yellow">Empty space: ${data.remainingSpaces}</span>
          <span class="cap-pill navy">Capacity: ${data.totalCapacity}</span>
        </div>
      </div>
      ${VisualShelf.renderCapacityBar(data.occupiedSpaces, data.totalCapacity, false, data.issuedBooks)}
    `;

    document.getElementById("dashboardRackBars").innerHTML = (data.racks || []).map((r) => `
      <div class="rack-mini-row" data-open-rack="${esc(r.rackCode)}">
        <div class="rack-mini-top">
          <span><strong>${esc(r.rackCode)}</strong> – ${esc(r.subject)}</span>
          <span>${r.occupiedSpaces}/${r.totalCapacity} (${r.occupancyPercent}%)</span>
        </div>
        ${VisualShelf.renderCapacityBar(r.occupiedSpaces, r.totalCapacity, true, r.issuedBooks)}
      </div>
    `).join("");

    const activities = ((data.recentActivities && data.recentActivities.items) || []).filter((a) => a.type !== "SYSTEM_INIT" && a.type !== "RESET_DATA");
    document.getElementById("dashboardActivityList").innerHTML = activities.length
      ? activities.map((act) => `
        <div class="activity-item">
          <div class="activity-top">
            <span class="badge ${act.isTop ? "badge-green" : "badge-navy"}">${esc(act.type)}</span>
            <span class="muted" style="font-size:0.74rem;">${esc(act.timestamp)}</span>
          </div>
          <div style="font-size:0.84rem;">${esc(act.description)}</div>
        </div>
      `).join("")
      : `<p class="muted">No recent operations recorded yet.</p>`;
  }

  // ---------------- 2. VISUAL LIBRARY ----------------
  async function renderVisualLibrary(extra = {}) {
    if (extra.filterSubject) {
      state.visualFilter = extra.filterSubject;
    }
    if (extra.highlightBookId) {
      state.highlightBookId = Number(extra.highlightBookId);
    }

    const res = await LibraryAPI.getRacks(true);
    const allRacks = res.racks || [];
    let racks = allRacks;
    if (state.visualFilter && state.visualFilter !== "all") {
      racks = allRacks.filter((r) => r.subject === state.visualFilter || r.rackCode === state.visualFilter);
      if (!racks.length) { state.visualFilter = "all"; racks = allRacks; }
    }
    const filterEl = document.getElementById("visualRackFilter");
    if (filterEl) filterEl.value = state.visualFilter;

    // Resolve the located book from live rack data so the banner always shows its real
    // rack, shelf and status (a book may have been issued or returned since it was found).
    let located = null;
    if (state.highlightBookId) {
      for (const rack of allRacks) {
        for (const shelf of rack.shelves || []) {
          const book = (shelf.books || []).find((b) => Number(b.bookID) === Number(state.highlightBookId));
          if (book) located = { book, rack, shelf };
        }
      }
      if (!located) state.highlightBookId = null;
    }

    const container = document.getElementById("visualRacksContainer");
    container.classList.toggle("has-located", !!located);
    container.innerHTML = racks.map((r) =>
      VisualShelf.renderWoodenRack(r, {
        displayMode: state.displayMode,
        highlightBookId: state.highlightBookId,
        highlightQuery: state.highlightQuery,
        onInspectRack: isAdminSession(),
        canAddBook: isAdminSession(),
        enhancedVisuals: true
      })
    ).join("");

    renderLocateBanner(located);

    if (located && extra.scroll !== false) {
      const targetEl = container.querySelector(`.book-slot-item[data-book-id="${state.highlightBookId}"]`);
      if (targetEl) {
        // Wait one frame so the freshly inserted book is laid out before it lifts and scrolls into view.
        requestAnimationFrame(() => targetEl.scrollIntoView({ behavior: "smooth", block: "center", inline: "center" }));
      }
    }
  }

  function renderLocateBanner(located) {
    const banner = document.getElementById("visualLocateBanner");
    if (!located) {
      banner.classList.add("hidden");
      banner.innerHTML = "";
      return;
    }
    const { book, rack, shelf } = located;
    const matches = (state.located && state.located.matches) || [];
    const others = matches.filter((m) => Number(m.bookID) !== Number(book.bookID)).slice(0, 6);
    banner.className = `locate-banner ${book.isAvailable ? "is-available" : "is-issued"}`;
    banner.innerHTML = `
      <div class="locate-banner-copy">
        <strong>${esc(book.title)}</strong>
        <span>by ${esc(book.author)} · Book #${book.bookID} · ${esc(rack.rackCode)} – ${esc(rack.subject)} · ${esc(shelf.shelfNumber)}</span>
      </div>
      ${bookStatusBadge(book.isAvailable)}
      <div class="locate-banner-actions">
        ${isStudentSession() && book.isAvailable ? `<button class="btn btn-primary btn-sm" type="button" data-request-book="${book.bookID}">Request this book</button>` : ""}
        <button class="btn btn-outline btn-sm" type="button" data-inspect-book="${book.bookID}">Details</button>
        <button class="btn btn-outline btn-sm" type="button" id="locateBannerClear">Clear</button>
      </div>
      ${others.length ? `<div class="locate-matches"><span>Other matches:</span>${others.map((m) => `<button type="button" class="locate-match-chip" data-locate-book="${m.bookID}" data-locate-subj="${esc(m.subject)}" title="${esc(m.title)}">${esc(m.title)}</button>`).join("")}</div>` : ""}`;
  }

  function clearLocatedBook() {
    state.highlightBookId = null;
    state.highlightQuery = "";
    state.located = null;
    document.getElementById("visualHighlightInput").value = "";
  }

  /**
   * Finds a book by ID or title/author text, switches the Visual Library to the rack that
   * holds it, and lifts the actual book off its shelf.
   */
  async function locateBookByQuery(query) {
    const q = String(query || "").trim();
    if (!q) { clearLocatedBook(); await renderVisualLibrary(); return; }
    const isId = /^\d+$/.test(q);
    let res = await LibraryAPI.searchBooks(q, isId ? "id" : "all", "all", "title", "asc");
    let results = res.results || [];
    if (!results.length && isId) {
      res = await LibraryAPI.searchBooks(q, "all", "all", "title", "asc");
      results = res.results || [];
    }
    if (!results.length) {
      showToast(`No book in the library matches "${q}".`, "error");
      return;
    }
    const exact = results.find((b) => String(b.bookID) === q || b.title.toLowerCase() === q.toLowerCase());
    const best = exact || results[0];
    state.located = { matches: results };
    state.highlightQuery = "";
    state.highlightBookId = best.bookID;
    state.visualFilter = best.subject;
    await renderVisualLibrary();
  }

  async function locateBookById(bookID, subject) {
    state.located = state.located || { matches: [] };
    state.highlightQuery = "";
    state.highlightBookId = Number(bookID);
    if (subject) state.visualFilter = subject;
    if (state.currentPage !== "visual-library") {
      await navigateTo("visual-library", { filterSubject: subject || undefined, highlightBookId: bookID });
    } else {
      await renderVisualLibrary({ filterSubject: subject || undefined, highlightBookId: bookID });
    }
  }

  // ---------------- 3. SUBJECT-WISE RACKS ----------------
  async function renderSubjectRacks() {
    const res = await LibraryAPI.getRacks(false);
    const racks = res.racks || [];
    document.getElementById("subjectRacksGrid").innerHTML = racks.map((r) => `
      <div class="rack-summary-card">
        <div class="rack-card-top">
          <div>
            <span class="badge badge-navy">${esc(r.rackCode)}</span>
            <h3 style="margin-top:6px;">${esc(r.subject)}</h3>
            <div class="muted" style="font-size:0.8rem;">${r.occupiedSpaces} of ${r.totalCapacity} spaces used</div>
          </div>
          <span class="badge ${r.occupancyPercent >= 80 ? "badge-red" : "badge-green"}">${r.occupancyPercent}% Full</span>
        </div>

        <div class="rack-stats-grid">
          <div class="rack-stat-cell"><strong>${r.totalShelves} × ${r.shelfCapacity}</strong><span>Shelves/Cap</span></div>
          <div class="rack-stat-cell"><strong style="color:#3B6044;">${r.occupiedSpaces}</strong><span>Occupied</span></div>
          <div class="rack-stat-cell"><strong style="color:#8A6708;">${r.availableSpaces}</strong><span>Available</span></div>
        </div>

        ${VisualShelf.renderCapacityBar(r.occupiedSpaces, r.totalCapacity, false, r.issuedBooks)}

        <div style="display:flex; justify-content:space-between; font-size:0.8rem; color:#5F6B7D;">
          <span>Available Books: <strong>${r.availableBooks}</strong></span>
          <span>Issued: <strong>${r.issuedBooks}</strong></span>
          <span>Total Cap: <strong>${r.totalCapacity}</strong></span>
        </div>

        <div style="display:flex; gap:8px;">
          <button class="btn btn-primary btn-sm" style="flex:1;" data-open-rack="${esc(r.rackCode)}">Open Rack Details</button>
          <button class="btn btn-outline btn-sm" data-open-visual="${esc(r.subject)}">Visual Shelves</button>
        </div>
      </div>
    `).join("");
  }

  // ---------------- 4. RACK DETAILS ----------------
  async function renderRackDetails() {
    const sortBy = document.getElementById("rackDetailSortBy").value || "shelf";
    const sortOrder = "asc";
    const data = await LibraryAPI.getRack(state.selectedRackDetail, sortBy, sortOrder);
    if (!data.rack) return;

    const r = data.rack;

    document.getElementById("rackDetailStatsCard").innerHTML = `
      <div class="capacity-hero-stats">
        <div>
          <h2 style="margin:0; color:#1B2A4A;">${esc(r.rackCode)} – ${esc(r.subject)}</h2>
          <p class="muted">${r.totalShelves} shelves × ${r.shelfCapacity} books/shelf</p>
        </div>
        <div style="display:flex; gap:8px; flex-wrap:wrap;">
          <span class="cap-pill navy">Capacity: ${r.totalCapacity}</span>
          <span class="cap-pill green">Available books: ${r.availableBooks}</span>
          <span class="cap-pill red">Issued: ${r.issuedBooks}</span>
          <span class="cap-pill yellow">Empty space: ${r.availableSpaces}</span>
        </div>
      </div>
      ${VisualShelf.renderCapacityBar(r.occupiedSpaces, r.totalCapacity, false, r.issuedBooks)}
    `;

    document.getElementById("rackDetailVisualContainer").innerHTML = VisualShelf.renderWoodenRack(r, {
      displayMode: state.displayMode,
      highlightBookId: null,
      onInspectRack: false,
      canAddBook: true,
      enhancedVisuals: true
    });

    const books = data.sortedBooks || [];
    document.getElementById("rackDetailTableBody").innerHTML = books.length
      ? books.map((b) => `
        <tr>
          <td><code>#${b.bookID}</code></td>
          <td><strong>${esc(b.title)}</strong></td>
          <td>${esc(b.author)}</td>
          <td>${esc(b.shelfNumber)}</td>
          <td><span class="badge ${b.isAvailable ? "badge-green" : "badge-red"}">${b.isAvailable ? "Available" : "Issued"}</span></td>
          <td>
            <button class="btn btn-outline btn-sm" data-inspect-book="${b.bookID}">Details</button>
            <button class="btn btn-danger btn-sm" data-delete-book="${b.bookID}">Delete</button>
          </td>
        </tr>
      `).join("")
      : `<tr><td colspan="6" class="muted">No books in this rack yet.</td></tr>`;
  }

  // ---------------- 5. BOOK MANAGEMENT ----------------
  async function renderBookManagement() {
    const filter = document.getElementById("bmFilterSubject").value || "all";
    const sortBy = document.getElementById("bmSortBy").value || "id";
    const sortOrder = document.getElementById("bmSortOrder").value || "asc";

    const res = await LibraryAPI.getBooks(filter, sortBy, sortOrder);
    state.booksCache = res.books || [];

    document.getElementById("bmTableBody").innerHTML = state.booksCache.length
      ? state.booksCache.map((b) => `
        <tr>
          <td><code>#${b.bookID}</code></td>
          <td><strong>${esc(b.title)}</strong></td>
          <td>${esc(b.author)}</td>
          <td>${esc(b.rackCode)} • ${esc(b.shelfNumber)}<br><small class="muted">${esc(b.subject)}</small></td>
          <td><span class="badge ${b.isAvailable ? "badge-green" : "badge-red"}">${b.isAvailable ? "Available" : "Issued"}</span></td>
          <td style="white-space:nowrap;">
            <button class="btn btn-outline btn-sm" data-edit-book="${b.bookID}">Edit</button>
            <button class="btn btn-outline btn-sm" data-locate-book="${b.bookID}" data-locate-subj="${esc(b.subject)}">Locate</button>
            <button class="btn btn-danger btn-sm" data-delete-book="${b.bookID}">Delete</button>
          </td>
        </tr>
      `).join("")
      : `<tr><td colspan="6" class="muted">No books match this filter.</td></tr>`;
  }

  function resetBookForm() {
    document.getElementById("bmMode").value = "add";
    document.getElementById("bookFormHeading").textContent = "Add New Book";
    document.getElementById("bmSubmitBtn").textContent = "Add Book";
    document.getElementById("bmBookID").disabled = false;
    document.getElementById("bookManageForm").reset();
    document.getElementById("bmColor").value = "#1E3A5F";
    updateCapacityHint("bmSubject", "bmShelf", "bmCapacityHint");
  }

  // ---------------- 6. SEARCH BOOKS ----------------
  async function renderSearchPage(extra = {}) {
    if (extra.query !== undefined) {
      document.getElementById("searchQueryInput").value = extra.query;
    }
    const q = document.getElementById("searchQueryInput").value.trim();
    const mode = "all";
    const subject = document.getElementById("searchSubjectSelect").value || "all";
    const sortBy = "title";

    const res = await LibraryAPI.searchBooks(q, mode, subject, sortBy, "asc");

    const items = res.results || [];
    document.getElementById("searchResultsGrid").innerHTML = items.length
      ? items.map((b) => `
        <div class="search-result-card">
          <div class="search-result-top">
            <span class="badge badge-navy">${esc(b.rackCode)} • ${esc(b.shelfNumber)}</span>
            <span class="badge ${b.isAvailable ? "badge-green" : "badge-red"}">${b.isAvailable ? "Available" : "Issued"}</span>
          </div>
          <h3>${esc(b.title)}</h3>
          <div class="muted">by ${esc(b.author)} • ID: <code>#${b.bookID}</code></div>
          <div style="font-size:0.82rem;">Subject: <strong>${esc(b.subject)}</strong></div>
          ${!b.isAvailable ? `<div style="font-size:0.8rem; color:var(--danger);">Issued to: ${esc(b.issuedTo)}</div>` : ""}
          <div style="display:flex; gap:8px; margin-top:auto; padding-top:6px; flex-wrap:wrap;">
            ${state.session && state.session.role === "student" && b.isAvailable ? `<button class="btn btn-primary btn-sm" style="flex:1;" data-request-book="${b.bookID}">Request book</button>` : ""}
            <button class="btn ${state.session && state.session.role === "student" && b.isAvailable ? "btn-outline" : "btn-primary"} btn-sm" style="flex:1;" data-locate-book="${b.bookID}" data-locate-subj="${esc(b.subject)}">Locate in Visual Rack</button>
            <button class="btn btn-outline btn-sm" data-inspect-book="${b.bookID}">Details</button>
          </div>
        </div>
      `).join("")
      : `<div class="card"><p class="muted">No books matched your search query.</p></div>`;
  }

  // ---------------- 7. ISSUE & RETURN ----------------
  async function renderCirculation() {
    const data = await LibraryAPI.getCirculation();
    const avail = data.availableBooks || [];
    const issued = data.issuedBooks || [];

    const availSel = document.getElementById("issueBookSelect");
    availSel.innerHTML = `<option value="">-- Choose an available book --</option>` +
      avail.map((b) => `<option value="${b.bookID}">#${b.bookID} — ${esc(b.title)} (${esc(b.rackCode)})</option>`).join("");

    const retSel = document.getElementById("returnBookSelect");
    retSel.innerHTML = `<option value="">-- Choose an issued book --</option>` +
      issued.map((b) => `<option value="${b.bookID}">#${b.bookID} — ${esc(b.title)} (${esc(b.issuedTo)})</option>`).join("");

    document.getElementById("issuedBooksTableBody").innerHTML = issued.length
      ? issued.map((b) => `
        <tr>
          <td><code>#${b.bookID}</code></td>
          <td><strong>${esc(b.title)}</strong></td>
          <td>${esc(b.rackCode)} • ${esc(b.shelfNumber)}</td>
          <td>${esc(b.issuedTo)}<br><small class="muted">${esc(b.issueDate)}</small></td>
          <td><button class="btn btn-sage btn-sm" data-quick-return="${b.bookID}">Return</button></td>
        </tr>
      `).join("")
      : `<tr><td colspan="5" class="muted">All books are currently available on shelves.</td></tr>`;
  }

  // ---------------- 9. LIBRARY STATISTICS ----------------
  async function renderStatistics() {
    const data = await LibraryAPI.getStatistics();
    document.getElementById("statsKpiGrid").innerHTML = `
      <div class="kpi-card accent-navy"><span class="kpi-label">Total Capacity</span><span class="kpi-value">${data.totalCapacity}</span></div>
      <div class="kpi-card accent-green"><span class="kpi-label">Occupied Spaces</span><span class="kpi-value">${data.occupiedSpaces}</span></div>
      <div class="kpi-card accent-yellow"><span class="kpi-label">Available Spaces</span><span class="kpi-value">${data.remainingSpaces}</span></div>
      <div class="kpi-card accent-navy"><span class="kpi-label">Occupancy Rate</span><span class="kpi-value">${data.occupancyPercent}%</span></div>
    `;
    document.getElementById("statsBarChart").innerHTML = LibraryCharts.renderRackStackedBarChart(data.racks || []);
    document.getElementById("statsDonutChart").innerHTML = LibraryCharts.renderAvailabilityDonut(data);
  }

  // ---------------- MODALS ----------------
  async function openBookDetailModal(bookID) {
    const res = await LibraryAPI.searchBooks(String(bookID), "id", "all", "id", "asc");
    const book = (res.results || [])[0];
    if (!book) {
      showToast(`Book #${bookID} not found.`, "error");
      return;
    }

    document.getElementById("modalBookTitle").textContent = `${book.title} (#${book.bookID})`;
    document.getElementById("modalBookBody").innerHTML = `
      <div style="display:flex; flex-direction:column; gap:8px;">
        <div class="diag-row"><span>Book ID</span><code>#${book.bookID}</code></div>
        <div class="diag-row"><span>Author</span><strong>${esc(book.author)}</strong></div>
        <div class="diag-row"><span>Subject / Rack</span><strong>${esc(book.rackCode)} – ${esc(book.subject)}</strong></div>
        <div class="diag-row"><span>Shelf Location</span><strong>${esc(book.shelfNumber)}</strong></div>
        <div class="diag-row"><span>Status</span><span class="badge ${book.isAvailable ? "badge-green" : "badge-red"}">${book.isAvailable ? "Available on Shelf" : "Issued"}</span></div>
        ${!book.isAvailable ? `<div class="diag-row"><span>Issued To</span><strong>${esc(book.issuedTo)} (${esc(book.issueDate)})</strong></div>` : ""}
      </div>
    `;

    const actions = document.getElementById("modalBookActions");
    actions.innerHTML = "";

    const locateBtn = document.createElement("button");
    locateBtn.className = "btn btn-outline btn-sm";
    locateBtn.textContent = "Locate on Shelf";
    locateBtn.onclick = () => {
      closeBookDetailModal();
      state.located = null;
      locateBookById(book.bookID, book.subject);
    };
    actions.appendChild(locateBtn);

    if (book.isAvailable && (!state.session || state.session.role === "admin")) {
      const issueBtn = document.createElement("button");
      issueBtn.className = "btn btn-primary btn-sm";
      issueBtn.textContent = "Issue Book";
      issueBtn.onclick = async () => {
        const borrower = prompt(`Enter Student/Borrower Name & ID to issue "${book.title}":`, "Student (ID-101)");
        if (!borrower) return;
        try {
          const r = await LibraryAPI.issueBook(book.bookID, borrower);
          showToast(r.message, "success");
          closeBookDetailModal();
          await renderCurrentPage();
        } catch (err) {
          showToast(err.message, "error");
        }
      };
      actions.appendChild(issueBtn);
    } else if (!book.isAvailable && (!state.session || state.session.role === "admin")) {
      const retBtn = document.createElement("button");
      retBtn.className = "btn btn-sage btn-sm";
      retBtn.textContent = "Return Book";
      retBtn.onclick = async () => {
        try {
          const r = await LibraryAPI.returnBook(book.bookID);
          showToast(r.message, "success");
          closeBookDetailModal();
          await renderCurrentPage();
        } catch (err) {
          showToast(err.message, "error");
        }
      };
      actions.appendChild(retBtn);
    }

    if (!state.session || state.session.role === "admin") {
      const delBtn = document.createElement("button");
      delBtn.className = "btn btn-danger btn-sm";
      delBtn.textContent = "Delete Book";
      delBtn.onclick = async () => {
        if (!confirm(`Delete "${book.title}" (#${book.bookID}) from the catalogue?`)) return;
        try {
          const r = await LibraryAPI.deleteBook(book.bookID);
          showToast(r.message, "success");
          closeBookDetailModal();
          await renderCurrentPage();
        } catch (err) {
          showToast(err.message, "error");
        }
      };
      actions.appendChild(delBtn);
    }

    document.getElementById("bookDetailModal").classList.remove("hidden");
  }

  function closeBookDetailModal() {
    document.getElementById("bookDetailModal").classList.add("hidden");
  }

  function openAddBookModal(prefillSubject = null, prefillShelf = null) {
    document.getElementById("modalAddBookForm").reset();
    document.getElementById("mAddColor").value = "#1E3A5F";
    if (prefillSubject) document.getElementById("mAddSubject").value = prefillSubject;
    if (prefillShelf) document.getElementById("mAddShelf").value = prefillShelf;
    updateCapacityHint("mAddSubject", "mAddShelf", "mAddCapacityHint");
    document.getElementById("addBookModal").classList.remove("hidden");
  }

  function closeAddBookModal() {
    document.getElementById("addBookModal").classList.add("hidden");
  }

  // ---------------- EVENT BINDINGS ----------------
  function bindEvents() {
    document.querySelectorAll("[data-login-role]").forEach((btn) => btn.addEventListener("click", () => {
      state.loginRole = btn.dataset.loginRole;
      document.querySelectorAll("[data-login-role]").forEach((tab) => tab.classList.toggle("active", tab === btn));
      document.getElementById("studentLoginFields").classList.toggle("hidden", state.loginRole !== "student");
      document.getElementById("adminLoginFields").classList.toggle("hidden", state.loginRole !== "admin");
      document.getElementById("loginStudentId").required = state.loginRole === "student";
      document.getElementById("loginStudentName").required = state.loginRole === "student";
      document.getElementById("loginAdminPassword").required = state.loginRole === "admin";
      state.signupMode = false;
      updateLoginMode();
    }));
    function updateLoginMode() {
      const isAdmin = state.loginRole === "admin";
      const signup = !isAdmin && state.signupMode;
      document.getElementById("loginSubmitBtn").textContent = isAdmin ? "Sign in as Admin" : (signup ? "Create Student Account" : "Sign in as Student");
      document.getElementById("signupToggleRow").classList.toggle("hidden", isAdmin);
      document.getElementById("signupPrompt").textContent = signup ? "Already registered?" : "New student?";
      document.getElementById("signupToggle").textContent = signup ? "Sign in" : "Sign up";
    }
    document.getElementById("signupToggle").addEventListener("click", (e) => {
      e.preventDefault();
      state.signupMode = !state.signupMode;
      updateLoginMode();
    });
    document.getElementById("loginForm").addEventListener("submit", async (e) => {
      e.preventDefault();
      try {
        const studentFn = state.signupMode ? LibraryAPI.signupStudent : LibraryAPI.loginStudent;
        const result = state.loginRole === "student"
          ? await studentFn(document.getElementById("loginStudentId").value.trim(), document.getElementById("loginStudentName").value.trim())
          : await LibraryAPI.loginAdmin(document.getElementById("loginAdminPassword").value);
        await applySession(result);
      } catch (err) { showToast(err.message, "error"); }
    });
    document.getElementById("profileBtn").addEventListener("click", () => navigateTo("profile"));
    document.getElementById("logoutBtn").addEventListener("click", async () => {
      try { await LibraryAPI.logout(); } catch { /* the session is dropped on the client either way */ }
      document.body.classList.remove("authenticated");
      window.location.replace("/");
    });
    let requestSearchTimer = null;
    document.getElementById("studentRequestForm").addEventListener("submit", (e) => {
      e.preventDefault();
      searchRequestBooks().catch((err) => showToast(err.message, "error"));
    });
    document.getElementById("studentRequestQuery").addEventListener("input", () => {
      clearTimeout(requestSearchTimer);
      requestSearchTimer = setTimeout(() => searchRequestBooks().catch((err) => showToast(err.message, "error")), 300);
    });
    document.querySelectorAll(".nav-item").forEach((btn) => {
      btn.addEventListener("click", () => navigateTo(btn.dataset.page));
    });

    document.getElementById("mobileMenuBtn").addEventListener("click", () => {
      setSidebarOpen(!document.getElementById("sidebar").classList.contains("open"));
    });
    document.getElementById("sidebarScrim").addEventListener("click", closeSidebar);
    document.addEventListener("keydown", (e) => {
      if (e.key !== "Escape") return;
      closeSidebar();
      closeBookDetailModal();
      closeAddBookModal();
    });

    document.getElementById("openAddBookModalBtn").addEventListener("click", () => openAddBookModal());
    document.getElementById("closeAddBookModal").addEventListener("click", closeAddBookModal);
    document.getElementById("cancelAddBookModal").addEventListener("click", closeAddBookModal);
    document.getElementById("closeBookDetailModal").addEventListener("click", closeBookDetailModal);

    // Quick topbar search
    const runQuickSearch = () => {
      const q = document.getElementById("quickSearchInput").value.trim();
      navigateTo("search-books", { query: q });
    };
    document.getElementById("quickSearchBtn").addEventListener("click", runQuickSearch);
    document.getElementById("quickSearchInput").addEventListener("keydown", (e) => {
      if (e.key === "Enter") runQuickSearch();
    });

    // Global Undo buttons
    const handleUndo = async () => {
      try {
        const res = await LibraryAPI.undoLast();
        showToast(res.message, "success");
        await renderCurrentPage();
      } catch (err) {
        showToast(err.message, "error");
      }
    };
    document.getElementById("dashUndoBtn").addEventListener("click", handleUndo);

    // Visual Library controls
    document.getElementById("visualRackFilter").addEventListener("change", (e) => {
      state.visualFilter = e.target.value;
      renderVisualLibrary();
    });
    document.getElementById("bookDisplayToggle").addEventListener("click", (e) => {
      const btn = e.target.closest(".seg-btn");
      if (!btn) return;
      document.querySelectorAll("#bookDisplayToggle .seg-btn").forEach((b) => b.classList.remove("active"));
      btn.classList.add("active");
      state.displayMode = btn.dataset.mode;
      renderVisualLibrary({ scroll: false });
    });
    document.getElementById("visualLocateForm").addEventListener("submit", async (e) => {
      e.preventDefault();
      try { await locateBookByQuery(document.getElementById("visualHighlightInput").value); }
      catch (err) { showToast(err.message, "error"); }
    });
    document.getElementById("visualClearHighlightBtn").addEventListener("click", () => {
      clearLocatedBook();
      renderVisualLibrary();
    });
    document.getElementById("studentSearchInput").addEventListener("input", (e) => {
      state.studentFilter = e.target.value;
      paintStudents();
    });

    // Rack Details controls
    document.getElementById("rackDetailSelect").addEventListener("change", (e) => {
      state.selectedRackDetail = e.target.value;
      renderRackDetails();
    });
    document.getElementById("rackDetailSortBy").addEventListener("change", renderRackDetails);
    document.getElementById("rackDetailAddBookBtn").addEventListener("click", () => {
      const rack = state.racks.find((r) => r.rackCode === state.selectedRackDetail);
      openAddBookModal(rack ? rack.subject : null);
    });

    // Book Management Form
    ["bmSubject", "bmShelf"].forEach((id) =>
      document.getElementById(id).addEventListener("change", () => updateCapacityHint("bmSubject", "bmShelf", "bmCapacityHint"))
    );
    ["mAddSubject", "mAddShelf"].forEach((id) =>
      document.getElementById(id).addEventListener("change", () => updateCapacityHint("mAddSubject", "mAddShelf", "mAddCapacityHint"))
    );

    document.getElementById("bmResetBtn").addEventListener("click", resetBookForm);
    document.getElementById("bmFilterSubject").addEventListener("change", renderBookManagement);
    document.getElementById("bmSortBy").addEventListener("change", renderBookManagement);
    document.getElementById("bmSortOrder").addEventListener("change", renderBookManagement);

    document.getElementById("bookManageForm").addEventListener("submit", async (e) => {
      e.preventDefault();
      const mode = document.getElementById("bmMode").value;
      const payload = {
        bookID: Number(document.getElementById("bmBookID").value),
        title: document.getElementById("bmTitle").value.trim(),
        author: document.getElementById("bmAuthor").value.trim(),
        subject: document.getElementById("bmSubject").value,
        shelfNumber: document.getElementById("bmShelf").value,
        spineColor: document.getElementById("bmColor").value
      };
      try {
        const res = mode === "edit"
          ? await LibraryAPI.updateBook(payload)
          : await LibraryAPI.addBook(payload);
        showToast(res.message, "success");
        resetBookForm();
        await renderCurrentPage();
      } catch (err) {
        showToast(err.message, "error");
      }
    });

    document.getElementById("modalAddBookForm").addEventListener("submit", async (e) => {
      e.preventDefault();
      const payload = {
        bookID: Number(document.getElementById("mAddBookID").value),
        title: document.getElementById("mAddTitle").value.trim(),
        author: document.getElementById("mAddAuthor").value.trim(),
        subject: document.getElementById("mAddSubject").value,
        shelfNumber: document.getElementById("mAddShelf").value,
        spineColor: document.getElementById("mAddColor").value
      };
      try {
        const res = await LibraryAPI.addBook(payload);
        showToast(res.message, "success");
        closeAddBookModal();
        await renderCurrentPage();
      } catch (err) {
        showToast(err.message, "error");
      }
    });

    // Search form
    document.getElementById("searchSubjectSelect").addEventListener("change", () => renderSearchPage());
    document.getElementById("searchBooksForm").addEventListener("submit", (e) => {
      e.preventDefault();
      renderSearchPage();
    });

    // Circulation forms
    document.getElementById("issueBookSelect").addEventListener("change", (e) => {
      if (e.target.value) document.getElementById("issueBookIdInput").value = e.target.value;
    });
    document.getElementById("returnBookSelect").addEventListener("change", (e) => {
      if (e.target.value) document.getElementById("returnBookIdInput").value = e.target.value;
    });

    document.getElementById("issueBookForm").addEventListener("submit", async (e) => {
      e.preventDefault();
      const bookID = Number(document.getElementById("issueBookIdInput").value);
      const borrower = document.getElementById("issueBorrowerInput").value.trim();
      try {
        const res = await LibraryAPI.issueBook(bookID, borrower);
        showToast(res.message, "success");
        e.target.reset();
        await renderCirculation();
      } catch (err) {
        showToast(err.message, "error");
      }
    });

    document.getElementById("returnBookForm").addEventListener("submit", async (e) => {
      e.preventDefault();
      const bookID = Number(document.getElementById("returnBookIdInput").value);
      try {
        const res = await LibraryAPI.returnBook(bookID);
        showToast(res.message, "success");
        e.target.reset();
        await renderCirculation();
      } catch (err) {
        showToast(err.message, "error");
      }
    });

    document.getElementById("recCategorySelect").addEventListener("change", (e) => {
      state.recCategory = e.target.value;
      renderMyBooksRecommendations().catch((err) => showToast(err.message, "error"));
    });

    document.getElementById("contentViewport").addEventListener("keydown", (e) => {
      if (e.key !== "Enter" && e.key !== " ") return;
      const target = e.target.closest(".book-slot-item, .empty-slot-item.is-clickable, .recommendation-item");
      if (target && target === e.target) { e.preventDefault(); target.click(); }
    });

    // Delegated click handlers across dynamically rendered shelves, tables, and cards
    document.getElementById("contentViewport").addEventListener("click", async (e) => {
      const gotoBtn = e.target.closest("[data-goto]");
      if (gotoBtn) return navigateTo(gotoBtn.dataset.goto);

      const filterBtn = e.target.closest("[data-request-filter]");
      if (filterBtn) { state.requestFilter = filterBtn.dataset.requestFilter; return renderRequests(); }

      if (e.target.closest("#locateBannerClear")) { clearLocatedBook(); return renderVisualLibrary(); }

      const openRackBtn = e.target.closest("[data-open-rack]");
      if (openRackBtn) {
        state.selectedRackDetail = openRackBtn.dataset.openRack;
        return navigateTo("rack-details");
      }

      const openVisualBtn = e.target.closest("[data-open-visual]");
      if (openVisualBtn) {
        return navigateTo("visual-library", { filterSubject: openVisualBtn.dataset.openVisual });
      }

      const bookEl = e.target.closest(".book-slot-item[data-book-id]");
      if (bookEl) {
        return openBookDetailModal(Number(bookEl.dataset.bookId));
      }

      const emptySlot = e.target.closest(".empty-slot-item[data-empty-rack]");
      if (emptySlot) {
        return openAddBookModal(emptySlot.dataset.emptyRack, emptySlot.dataset.emptyShelf);
      }

      const inspectBtn = e.target.closest("[data-inspect-book]");
      if (inspectBtn) {
        return openBookDetailModal(Number(inspectBtn.dataset.inspectBook));
      }

      const requestBookBtn = e.target.closest("[data-request-book]");
      if (requestBookBtn) {
        try { const result = await LibraryAPI.requestBook(Number(requestBookBtn.dataset.requestBook)); showToast(result.message, "success"); await navigateTo("requests"); }
        catch (err) { showToast(err.message, "error"); }
        return;
      }

      const requestAction = e.target.closest("[data-request-action]");
      if (requestAction) {
        try { const result = await LibraryAPI.resolveRequest(Number(requestAction.dataset.requestId), requestAction.dataset.requestAction); showToast(result.message, "success"); await renderRequests(); }
        catch (err) { showToast(err.message, "error"); }
        return;
      }

      const studentReturn = e.target.closest("[data-student-return]");
      if (studentReturn) {
        try { const result = await LibraryAPI.returnStudentBook(Number(studentReturn.dataset.studentReturn)); showToast(result.message, "success"); await renderMyBooks(); }
        catch (err) { showToast(err.message, "error"); }
        return;
      }

      const locateBtn = e.target.closest("[data-locate-book]");
      if (locateBtn) {
        if (!locateBtn.classList.contains("locate-match-chip")) state.located = null;
        try { await locateBookById(Number(locateBtn.dataset.locateBook), locateBtn.dataset.locateSubj || ""); }
        catch (err) { showToast(err.message, "error"); }
        return;
      }

      const deleteBtn = e.target.closest("[data-delete-book]");
      if (deleteBtn) {
        const id = Number(deleteBtn.dataset.deleteBook);
        if (!confirm(`Delete book #${id} from the catalogue?`)) return;
        try {
          const r = await LibraryAPI.deleteBook(id);
          showToast(r.message, "success");
          await renderCurrentPage();
        } catch (err) {
          showToast(err.message, "error");
        }
        return;
      }

      const editBtn = e.target.closest("[data-edit-book]");
      if (editBtn) {
        const id = Number(editBtn.dataset.editBook);
        const book = state.booksCache.find((b) => b.bookID === id);
        if (!book) return;
        document.getElementById("bmMode").value = "edit";
        document.getElementById("bookFormHeading").textContent = `Edit Book #${book.bookID}`;
        document.getElementById("bmSubmitBtn").textContent = "Update Book";
        document.getElementById("bmBookID").value = book.bookID;
        document.getElementById("bmBookID").disabled = true;
        document.getElementById("bmTitle").value = book.title;
        document.getElementById("bmAuthor").value = book.author;
        document.getElementById("bmSubject").value = book.subject;
        document.getElementById("bmShelf").value = book.shelfNumber;
        document.getElementById("bmColor").value = book.spineColor || "#1E3A5F";
        updateCapacityHint("bmSubject", "bmShelf", "bmCapacityHint");
        window.scrollTo({ top: 0, behavior: "smooth" });
        return;
      }

      const retBtn = e.target.closest("[data-quick-return]");
      if (retBtn) {
        try {
          const r = await LibraryAPI.returnBook(Number(retBtn.dataset.quickReturn));
          showToast(r.message, "success");
          await renderCirculation();
        } catch (err) {
          showToast(err.message, "error");
        }
        return;
      }

    });
  }

  async function applySession(session) {
    state.session = session;
    document.getElementById("loginPage").classList.add("hidden");
    document.body.classList.add("authenticated");
    const isStudent = session.role === "student";
    document.body.dataset.portal = session.role;
    document.querySelectorAll("[data-student-label]").forEach((item) => {
      const label = item.querySelector(".nav-label");
      if (label) label.textContent = isStudent ? item.dataset.studentLabel : "Search Books";
    });
    document.getElementById("topbarUserName").textContent = isStudent ? session.studentName : "Library Admin";
    document.getElementById("topbarUserRole").textContent = isStudent ? session.studentID : "Administrator";
    document.getElementById("topbarAvatar").textContent = (isStudent ? session.studentName : "A").charAt(0).toUpperCase();
    document.getElementById("openAddBookModalBtn").classList.toggle("hidden", isStudent);
    document.querySelectorAll(".nav-item").forEach((button) => {
      const allowed = isStudent
        ? STUDENT_PAGES.includes(button.dataset.page)
        : button.dataset.page !== "my-books";
      button.classList.toggle("hidden", !allowed);
    });
    document.querySelectorAll(".nav-group-label").forEach((label) => label.classList.toggle("hidden", isStudent && !label.classList.contains("portal-nav-label")));
    await navigateTo("dashboard");
  }

  async function init() {
    bindEvents();
    await checkBackendHealth();
    try {
      const session = await LibraryAPI.me();
      if (session.authenticated) await applySession(session);
    } catch { /* login screen remains available when the server is offline */ }
  }

  document.addEventListener("DOMContentLoaded", init);
})();
