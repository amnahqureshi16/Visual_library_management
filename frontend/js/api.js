/**
 * Pure REST API client communicating with the library server.
 * Every operation reads and updates the shared library data.
 */
const LibraryAPI = (() => {
  async function request(url, options = {}) {
    const res = await fetch(url, {
      headers: { "Content-Type": "application/json", ...(options.headers || {}) },
      ...options
    });
    const text = await res.text();
    let data = {};
    try {
      data = text ? JSON.parse(text) : {};
    } catch {
      data = { error: text || "Invalid response from the server" };
    }
    if (!res.ok) {
      const msg = data.message || data.error || `HTTP ${res.status}`;
      throw new Error(msg);
    }
    return data;
  }

  return {
    health: () => request("/api/health"),
    me: () => request("/api/me"),
    signupStudent: (studentID, name) => request("/api/signup/student", { method: "POST", body: JSON.stringify({ studentID, name }) }),
    loginStudent:(studentID, name) => request("/api/login/student", { method: "POST", body: JSON.stringify({ studentID, name }) }),
    loginAdmin: (password) => request("/api/login/admin", { method: "POST", body: JSON.stringify({ password }) }),
    logout: () => request("/api/logout", { method: "POST", body: "{}" }),
    getStudentDashboard: () => request("/api/student/dashboard"),
    getStudentLoans: () => request("/api/student/loans"),
    getStudentRequests: () => request("/api/student/requests"),
    getStudentHistory: () => request("/api/student/history"),
    getAdminStudents: () => request("/api/admin/students"),
    requestBook: (bookID) => request("/api/student/request", { method: "POST", body: JSON.stringify({ bookID }) }),
    returnStudentBook: (bookID) => request("/api/student/return", { method: "POST", body: JSON.stringify({ bookID }) }),
    getAdminRequests: () => request("/api/admin/requests"),
    resolveRequest: (requestID, action) => request(`/api/admin/requests/${encodeURIComponent(requestID)}/${action}`, { method: "POST", body: "{}" }),
    getDashboard: () => request("/api/dashboard"),
    getRacks: (includeNodes = true) => request(`/api/racks?includeNodes=${includeNodes ? "1" : "0"}`),
    getRack: (rackId, sortBy = "shelf", sortOrder = "asc") =>
      request(`/api/rack?id=${encodeURIComponent(rackId)}&sortBy=${encodeURIComponent(sortBy)}&sortOrder=${encodeURIComponent(sortOrder)}`),
    getBooks: (subject = "all", sortBy = "id", sortOrder = "asc") =>
      request(`/api/books?subject=${encodeURIComponent(subject)}&sortBy=${encodeURIComponent(sortBy)}&sortOrder=${encodeURIComponent(sortOrder)}`),
    addBook: (payload) =>
      request("/api/books", { method: "POST", body: JSON.stringify(payload) }),
    updateBook: (payload) =>
      request("/api/books", { method: "PUT", body: JSON.stringify(payload) }),
    deleteBook: (bookID) =>
      request(`/api/books?id=${encodeURIComponent(bookID)}`, { method: "DELETE" }),
    searchBooks: (q, mode = "all", subject = "all", sortBy = "title", sortOrder = "asc") =>
      request(`/api/search?q=${encodeURIComponent(q)}&mode=${encodeURIComponent(mode)}&subject=${encodeURIComponent(subject)}&sortBy=${encodeURIComponent(sortBy)}&sortOrder=${encodeURIComponent(sortOrder)}`),
    getCirculation: () => request("/api/circulation"),
    issueBook: (bookID, borrowerName) =>
      request("/api/issue", { method: "POST", body: JSON.stringify({ bookID, borrowerName }) }),
    returnBook: (bookID) =>
      request("/api/return", { method: "POST", body: JSON.stringify({ bookID }) }),
    enqueueRequest: (bookID, studentName, studentID) =>
      request("/api/queue/enqueue", { method: "POST", body: JSON.stringify({ bookID, studentName, studentID }) }),
    processNextRequest: () =>
      request("/api/queue/process", { method: "POST", body: "{}" }),
    undoLast: () =>
      request("/api/stack/undo", { method: "POST", body: "{}" }),
    getStatistics: () => request("/api/statistics"),
    getSettings: () => request("/api/settings"),
    saveSettings: (shelvesPerRack, shelfCapacity) =>
      request("/api/settings", { method: "POST", body: JSON.stringify({ shelvesPerRack, shelfCapacity }) }),
    resetSampleData: () =>
      request("/api/reset-sample", { method: "POST", body: "{}" })
  };
})();
