/**
 * Pure SVG Charts for Library Statistics
 */
const LibraryCharts = (() => {
  const esc = (s) => VisualShelf.escHtml(s);

  function renderRackStackedBarChart(racks) {
    if (!racks || !racks.length) return "";
    const rowH = 34;
    const width = 620;
    const height = racks.length * rowH + 36;
    const labelW = 175;
    const barMaxW = 365;

    let svg = `<svg viewBox="0 0 ${width} ${height}" width="100%" xmlns="http://www.w3.org/2000/svg">`;
    racks.forEach((r, idx) => {
      const y = 14 + idx * rowH;
      const cap = Math.max(1, r.totalCapacity);
      const occW = Math.round((r.occupiedSpaces / cap) * barMaxW);
      const remW = Math.max(0, barMaxW - occW);

      svg += `
        <text x="4" y="${y + 16}" font-size="12" font-weight="600" fill="#1B2A4A">${esc(r.rackCode)} (${esc(r.subject.split(" ")[0])})</text>
        <rect x="${labelW}" y="${y + 3}" width="${occW}" height="18" rx="4" fill="#4F7D5A" />
        <rect x="${labelW + occW}" y="${y + 3}" width="${remW}" height="18" rx="4" fill="#FBEAA8" stroke="#E5BE42" stroke-width="0.8" />
        <text x="${labelW + barMaxW + 10}" y="${y + 16}" font-size="11.5" font-weight="700" fill="#1B2A4A">${r.occupiedSpaces}/${r.totalCapacity} (${r.occupancyPercent}%)</text>
      `;
    });
    svg += "</svg>";
    return svg;
  }

  function renderAvailabilityDonut(stats) {
    const totalCap = Math.max(1, stats.totalCapacity || 500);
    const availBooks = stats.availableBooks || 0;
    const issuedBooks = stats.issuedBooks || 0;
    const emptySpaces = stats.remainingSpaces || 0;

    const r = 68;
    const c = 2 * Math.PI * r;
    const pAvail = (availBooks / totalCap) * c;
    const pIssued = (issuedBooks / totalCap) * c;
    const pEmpty = (emptySpaces / totalCap) * c;

    return `
      <div style="display:flex; align-items:center; gap:24px; flex-wrap:wrap;">
        <svg width="190" height="190" viewBox="0 0 190 190">
          <g transform="rotate(-90 95 95)">
            <circle cx="95" cy="95" r="${r}" fill="none" stroke="#F4D35E" stroke-width="26"
                    stroke-dasharray="${pEmpty} ${c}" stroke-dashoffset="0" />
            <circle cx="95" cy="95" r="${r}" fill="none" stroke="#4F7D5A" stroke-width="26"
                    stroke-dasharray="${pAvail} ${c}" stroke-dashoffset="${-pEmpty}" />
            <circle cx="95" cy="95" r="${r}" fill="none" stroke="#C0392B" stroke-width="26"
                    stroke-dasharray="${pIssued} ${c}" stroke-dashoffset="${-(pEmpty + pAvail)}" />
          </g>
          <text x="95" y="90" text-anchor="middle" font-size="22" font-weight="700" fill="#1B2A4A">${stats.occupancyPercent}%</text>
          <text x="95" y="109" text-anchor="middle" font-size="11" fill="#5F6B7D">Occupied</text>
        </svg>
        <div style="display:flex; flex-direction:column; gap:9px; font-size:0.88rem;">
          <div><i class="swatch-green"></i> <strong>Available Books:</strong> ${availBooks}</div>
          <div><i class="swatch-issued"></i> <strong>Issued Books:</strong> ${issuedBooks}</div>
          <div><i class="swatch-yellow"></i> <strong>Empty Shelf Spaces:</strong> ${emptySpaces}</div>
          <div style="padding-top:4px; border-top:1px solid #E5DEC9;"><strong>Total Library Capacity:</strong> ${totalCap} slots</div>
        </div>
      </div>
    `;
  }


  return {
    renderRackStackedBarChart,
    renderAvailabilityDonut
  };
})();
