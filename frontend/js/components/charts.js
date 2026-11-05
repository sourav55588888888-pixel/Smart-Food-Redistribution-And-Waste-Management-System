function shortDate(iso) {
  const d = new Date(iso + "T00:00:00");
  return { day: d.getDate(), wk: d.toLocaleDateString("en-IN", { weekday: "short" }).slice(0, 2) };
}

function barChart(el, cat, today) {
  const hist = cat.history.filter(r => r.date !== today).slice(-10);
  const bars = hist.map(r => ({ v: r.qty, kind: "actual", label: shortDate(r.date) }));
  bars.push({ v: cat.todaySoFar, kind: "today", label: { day: "Today", wk: "" } });
  bars.push({ v: cat.predictedNextDay, kind: "pred", label: { day: "Tmrw", wk: "" } });

  const W = 520, H = 160, pad = { l: 28, r: 6, t: 18, b: 30 };
  const max = Math.max(5, ...bars.map(b => b.v)) * 1.12;
  const step = (W - pad.l - pad.r) / bars.length;
  const bw = Math.min(30, step * 0.62);
  const y = v => pad.t + (H - pad.t - pad.b) * (1 - v / max);
  const color = { actual: "var(--chart-actual)", today: "var(--chart-today)", pred: "var(--chart-pred)" };

  let grid = "";
  for (let i = 0; i <= 3; i++) {
    const v = (max / 3) * i;
    grid += `<line x1="${pad.l}" x2="${W - pad.r}" y1="${y(v)}" y2="${y(v)}" stroke="var(--line)" />
             <text x="${pad.l - 5}" y="${y(v) + 3}" text-anchor="end">${Math.round(v)}</text>`;
  }
  const rects = bars.map((b, i) => {
    const x = pad.l + step * i + (step - bw) / 2;
    const h = Math.max(1, H - pad.b - y(b.v));
    const dash = b.kind === "pred" ? `stroke="var(--chart-pred)" stroke-dasharray="3 2" fill-opacity=".85"` : "";
    const val = b.kind !== "actual" ? `<text class="val" x="${x + bw / 2}" y="${y(b.v) - 4}" text-anchor="middle">${b.v}</text>` : "";
    return `<rect x="${x}" y="${y(b.v)}" width="${bw}" height="${h}" rx="4" fill="${color[b.kind]}" ${dash}><title>${b.label.day} ${b.label.wk}: ${b.v} kg</title></rect>${val}
      <text x="${x + bw / 2}" y="${H - pad.b + 13}" text-anchor="middle">${b.label.day}</text>
      <text x="${x + bw / 2}" y="${H - pad.b + 24}" text-anchor="middle">${b.label.wk}</text>`;
  }).join("");
  el.innerHTML = `<svg viewBox="0 0 ${W} ${H}" role="img" aria-label="Leftover history and forecast">${grid}${rects}</svg>`;
}

function lineChart(el, rows) {
  if (!rows.length) { el.innerHTML = `<p class="empty">Not enough history for this window yet.</p>`; return; }
  const W = 520, H = 160, pad = { l: 28, r: 22, t: 12, b: 26 };
  const max = Math.max(5, ...rows.flatMap(r => [r.actual, r.predicted])) * 1.12;
  const x = i => pad.l + (rows.length === 1 ? 0 : (W - pad.l - pad.r) * i / (rows.length - 1));
  const y = v => pad.t + (H - pad.t - pad.b) * (1 - v / max);
  const path = key => rows.map((r, i) => `${i ? "L" : "M"}${x(i).toFixed(1)},${y(r[key]).toFixed(1)}`).join(" ");
  let grid = "";
  for (let i = 0; i <= 3; i++) {
    const v = (max / 3) * i;
    grid += `<line x1="${pad.l}" x2="${W - pad.r}" y1="${y(v)}" y2="${y(v)}" stroke="var(--line)"/><text x="${pad.l - 5}" y="${y(v) + 3}" text-anchor="end">${Math.round(v)}</text>`;
  }
  const labels = rows.map((r, i) => (i % Math.ceil(rows.length / 7) === 0 || i === rows.length - 1)
    ? `<text x="${x(i)}" y="${H - 8}" text-anchor="middle">${shortDate(r.date).day} ${shortDate(r.date).wk}</text>` : "").join("");
  const dots = rows.map((r, i) => `<circle cx="${x(i)}" cy="${y(r.actual)}" r="3.5" fill="var(--chart-actual)"><title>${r.date}: actual ${r.actual}, predicted ${r.predicted}</title></circle>`).join("");
  el.innerHTML = `<svg viewBox="0 0 ${W} ${H}" role="img" aria-label="Predicted vs actual">${grid}
    <path d="${path("actual")}" fill="none" stroke="var(--chart-actual)" stroke-width="2"/>
    <path d="${path("predicted")}" fill="none" stroke="var(--chart-pred)" stroke-width="2.5" stroke-dasharray="5 3"/>
    ${dots}${labels}</svg>`;
}


export { barChart, lineChart };
