/**
 * VisualShelf Renderer
 * Renders the wooden subject racks, the physical books standing on their shelves,
 * and the capacity bars shared by every page.
 *
 * Colour language (kept identical on every page):
 *   green  = an available book standing on the shelf
 *   red    = an issued (checked-out) book that is still catalogued on its shelf
 *   yellow = an empty shelf space
 */
const VisualShelf = (() => {
  // Cloth colours. A book's colour family always follows its status; the individual
  // shade only varies so that a row of books does not look like a row of clones.
  const AVAILABLE_COLOURS = [
    "#2F5D43", "#35573F", "#2C4F3A", "#3E6B4A", "#4A6B3C", "#27493A", "#456B55", "#3A5A34"
  ];
  const ISSUED_COLOURS = [
    "#7A2E35", "#8B3A2F", "#6B2630", "#8A2F3C", "#722B2B", "#7F3340"
  ];

  // Spine width as a share of one shelf slot. Short titles get a slim volume and long
  // titles a thick one, but never more than a slot, so a shelf can never overflow.
  const MIN_WIDTH_RATIO = 0.56;
  const MAX_WIDTH_RATIO = 0.86;
  const SHORT_TITLE = 5;
  const LONG_TITLE = 40;

  function escHtml(str) {
    return String(str ?? "")
      .replace(/&/g, "&amp;")
      .replace(/</g, "&lt;")
      .replace(/>/g, "&gt;")
      .replace(/"/g, "&quot;");
  }

  function hashString(value) {
    let hash = 2166136261;
    for (const char of String(value ?? "").trim().toLowerCase()) {
      hash ^= char.codePointAt(0);
      hash = Math.imul(hash, 16777619);
    }
    return hash >>> 0;
  }

  /**
   * Stacked capacity bar. `issued` is the part of `occupied` that is currently checked out.
   * Segments: available books (green) | issued books (red) | empty space (yellow).
   */
  function renderCapacityBar(occupied, capacity, small = false, issued = 0) {
    const total = capacity > 0 ? capacity : 0;
    const issuedCount = Math.min(Math.max(Number(issued) || 0, 0), occupied);
    const availableCount = Math.max(0, occupied - issuedCount);
    const pct = (n) => (total > 0 ? Math.min(100, Math.round((n / total) * 1000) / 10) : 0);
    const free = Math.max(0, total - occupied);
    return `
      <div class="capacity-bar-track ${small ? "sm" : ""}" role="img"
           aria-label="${availableCount} available books, ${issuedCount} issued books, ${free} empty spaces"
           title="Available books: ${availableCount} | Issued books: ${issuedCount} | Empty space: ${free}">
        <div class="capacity-bar-occupied" style="width:${pct(availableCount)}%"></div>
        <div class="capacity-bar-issued" style="width:${pct(issuedCount)}%"></div>
        <div class="capacity-bar-available"></div>
      </div>
    `;
  }

  function widthRatioForTitle(title) {
    const length = String(title ?? "").trim().length;
    const t = Math.min(1, Math.max(0, (length - SHORT_TITLE) / (LONG_TITLE - SHORT_TITLE)));
    return +(MIN_WIDTH_RATIO + t * (MAX_WIDTH_RATIO - MIN_WIDTH_RATIO)).toFixed(3);
  }

  function colourForBook(book) {
    const palette = book.isAvailable ? AVAILABLE_COLOURS : ISSUED_COLOURS;
    return palette[hashString(`${book.title}#${book.bookID}`) % palette.length];
  }

  function statusLabel(book) {
    return book.isAvailable ? "Available" : "Issued";
  }

  function renderBook(book, rack, shelf, options) {
    const { highlightBookId, highlightQuery } = options;
    const title = String(book.title ?? "");
    const author = String(book.author ?? "");
    const qLower = (highlightQuery || "").trim().toLowerCase();
    const isLocated =
      (highlightBookId !== null && highlightBookId !== undefined && Number(book.bookID) === Number(highlightBookId)) ||
      (qLower && (title.toLowerCase().includes(qLower) || author.toLowerCase().includes(qLower) || String(book.bookID) === qLower));

    const ratio = widthRatioForTitle(title);
    const classes = ["book-slot-item", book.isAvailable ? "is-available" : "is-issued"];
    if (ratio >= 0.74) classes.push("has-author");
    if (isLocated) classes.push("book-located");

    const where = `${rack.rackCode} · ${shelf.shelfNumber}`;
    const borrower = !book.isAvailable && book.issuedTo ? ` to ${book.issuedTo}` : "";
    const tooltip = `#${book.bookID} — ${title} by ${author} (${statusLabel(book)}${borrower}) · ${where}`;

    return `
      <div class="${classes.join(" ")}"
           data-book-id="${book.bookID}"
           data-rack-code="${escHtml(rack.rackCode)}"
           data-shelf="${escHtml(shelf.shelfNumber)}"
           role="button" tabindex="0"
           aria-label="${escHtml(tooltip)}"
           style="--r:${ratio};--book-color:${colourForBook(book)}"
           title="${escHtml(tooltip)}">
        <span class="book-shadow" aria-hidden="true"></span>
        <span class="book-body" aria-hidden="true">
          <span class="book-top"></span>
          <span class="book-side"></span>
          <span class="book-face">
            ${!book.isAvailable ? `<span class="book-issued-ribbon"></span>` : ""}
            <span class="book-spine-text">
              <span class="book-spine-title">${escHtml(title)}</span>
              <span class="book-spine-author">${escHtml(author)}</span>
            </span>
            <span class="book-cover-text">
              <span class="book-cover-title">${escHtml(title)}</span>
              <span class="book-cover-author">${escHtml(author)}</span>
              ${!book.isAvailable ? `<span class="book-cover-status">Issued</span>` : ""}
            </span>
            <span class="book-id-chip">#${book.bookID}</span>
          </span>
        </span>
      </div>
    `;
  }

  function renderEmptySlot(rack, shelf, canAddBook) {
    const label = canAddBook
      ? `Empty space on ${shelf.shelfNumber} — click to add a book`
      : `Empty space on ${shelf.shelfNumber}`;
    return `
      <div class="empty-slot-item ${canAddBook ? "is-clickable" : ""}"
           ${canAddBook ? `data-empty-rack="${escHtml(rack.subject)}" data-empty-shelf="${escHtml(shelf.shelfNumber)}" role="button" tabindex="0"` : ""}
           title="${escHtml(label)}" aria-label="${escHtml(label)}">
        <span class="empty-slot-plus" aria-hidden="true">+</span>
      </div>
    `;
  }

  function renderWoodenRack(rack, options = {}) {
    const {
      displayMode = "spine",     // "spine" | "cover"
      highlightBookId = null,
      highlightQuery = "",
      onInspectRack = true,
      canAddBook = false,
      enhancedVisuals = true
    } = options;

    const cols = Math.max(1, Number(rack.shelfCapacity) || 10);
    const rackClass = enhancedVisuals ? "wooden-rack visual-library-rack" : "wooden-rack";

    let shelvesHtml = "";
    for (const shelf of rack.shelves || []) {
      const books = shelf.books || [];
      const emptyCount = Math.max(0, (shelf.capacity || cols) - books.length);
      const hasLocated = highlightBookId !== null && highlightBookId !== undefined &&
        books.some((b) => Number(b.bookID) === Number(highlightBookId));

      let slotsHtml = "";
      for (const book of books) slotsHtml += renderBook(book, rack, shelf, { highlightBookId, highlightQuery });
      for (let e = 0; e < emptyCount; e++) slotsHtml += renderEmptySlot(rack, shelf, canAddBook);

      shelvesHtml += `
        <div class="shelf-unit ${hasLocated ? "shelf-has-located" : ""}" data-shelf="${escHtml(shelf.shelfNumber)}" style="--cols:${cols}">
          <div class="shelf-row-header">
            <span class="shelf-label-tag">${escHtml(shelf.shelfNumber)}</span>
            <span class="shelf-count-tag">Occupied: ${shelf.occupied}/${shelf.capacity} • Free: ${shelf.remaining}</span>
          </div>
          <div class="shelf-slots-row ${displayMode === "cover" ? "cover-mode" : ""}">
            ${slotsHtml}
          </div>
          <div class="shelf-plank"></div>
        </div>
      `;
    }

    return `
      <article class="${rackClass}" id="visual-rack-${escHtml(rack.rackCode.replace(/\s+/g, "-"))}" data-rack-code="${escHtml(rack.rackCode)}">
        <div class="rack-pediment">
          <div class="rack-pediment-title">
            <h3>${escHtml(rack.rackCode)} – ${escHtml(rack.subject)}</h3>
            <span class="rack-cpp-meta">${rack.totalShelves} shelves · ${rack.shelfCapacity} spaces per shelf</span>
          </div>
          <div class="rack-pediment-metrics">
            <span class="rack-metric-chip">Shelves: ${rack.totalShelves} × ${rack.shelfCapacity}</span>
            <span class="rack-metric-chip green">Available books: ${rack.availableBooks}</span>
            <span class="rack-metric-chip red">Issued: ${rack.issuedBooks}</span>
            <span class="rack-metric-chip yellow">Empty: ${rack.availableSpaces}</span>
            ${onInspectRack ? `<button class="btn btn-secondary btn-sm" data-open-rack="${escHtml(rack.rackCode)}">View rack</button>` : ""}
          </div>
        </div>

        <div class="rack-capacity-strip">
          <div class="rack-capacity-numbers">
            <span>Capacity: <strong>${rack.totalCapacity}</strong></span>
            <span>Occupied: <strong>${rack.occupiedSpaces}</strong></span>
            <span>Empty spaces: <strong>${rack.availableSpaces}</strong></span>
            <span>Occupancy: <strong>${rack.occupancyPercent}%</strong></span>
            <span>Available: <strong>${rack.availableBooks}</strong> | Issued: <strong>${rack.issuedBooks}</strong></span>
          </div>
          ${renderCapacityBar(rack.occupiedSpaces, rack.totalCapacity, false, rack.issuedBooks)}
        </div>

        <div class="rack-cabinet">
          ${shelvesHtml}
        </div>
      </article>
    `;
  }

  return {
    escHtml,
    renderCapacityBar,
    renderWoodenRack,
    widthRatioForTitle,
    colourForBook
  };
})();
