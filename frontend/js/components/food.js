import { esc, titleCase, levelColor, timeLeft } from "../core/format.js";
function lifeBar(item) {
  const total = item.type === "RAW" ? item.shelfLifeDays * 24 : item.consumeWithinHours;
  const pct = Math.max(0, Math.min(100, (item.urgencyHours / total) * 100));
  return `<div class="life"><span class="txt" style="color:${levelColor(item.urgencyLevel)}">${timeLeft(item.urgencyHours)}</span>
    <div class="bar"><i style="width:${pct}%;background:${levelColor(item.urgencyLevel)}"></i></div></div>`;
}
const badge = (status, label) => `<span class="badge b-${status}">${esc(label || titleCase(status))}</span>`;
const typePill = t => `<span class="type-pill t-${t}">${t === "RAW" ? "RAW" : "PREPARED"}</span>`;


export { lifeBar, badge, typePill };
