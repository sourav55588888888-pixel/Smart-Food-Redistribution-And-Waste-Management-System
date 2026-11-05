function kpi(label, value, sub = "", accent = false) {
  return `<div class="kpi${accent ? " accent" : ""}"><div class="k-label">${label}</div><div class="k-value">${value}</div>${sub ? `<div class="k-sub">${sub}</div>` : ""}</div>`;
}


export { kpi };
