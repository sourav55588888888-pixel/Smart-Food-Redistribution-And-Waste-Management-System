import { $ } from "../core/dom.js";
import { api } from "../core/api.js";
import { esc, inr, qty } from "../core/format.js";
import { badge, typePill, lifeBar } from "../components/food.js";
import { kpi } from "../components/kpi.js";

async function loadOverview() {
  const [stats, urgent, pred] = await Promise.all([api("/api/stats"), api("/api/foods/urgent?k=3"), api("/api/prediction")]);
  $("#ovKpis").innerHTML =
    kpi("Surplus available now", qty(stats.availableQty), `${stats.availableItems} items · ${inr(stats.availableValue)}`, true) +
    kpi("Needs claiming soon", stats.urgentItems, "within 24 hours") +
    kpi("Food saved so far", qty(stats.foodSavedKg), `≈ ${stats.mealsEquivalent.toLocaleString("en-IN")} meals (est. 400 g each)`) +
    kpi("Requests in queue", stats.pendingOrders, `${stats.ngoCount} registered NGOs`);

  $("#ovUrgent").innerHTML = urgent.items.length ? urgent.items.map(f => `
    <div class="urgent-item">
      <div><h4>${esc(f.name)} ${typePill(f.type)}</h4>
        <div class="meta-line">${qty(f.quantity, f.unit)} · ${inr(f.price)}/${esc(f.unit)}</div></div>
      ${badge(f.urgencyLevel)}
      <div style="grid-column:1/-1">${lifeBar(f)}</div>
    </div>`).join("") : `<p class="empty">Nothing waiting — the inventory is empty.</p>`;

  $("#ovPredRaw").innerHTML = `${pred.RAW.predictedNextDay} <small>kg</small>`;
  $("#ovPredPrep").innerHTML = `${pred.PREPARED.predictedNextDay} <small>kg</small>`;
  $("#ovPredNote").textContent = `Back-tested accuracy: raw ${pred.RAW.accuracy}%, prepared ${pred.PREPARED.accuracy}%. Cooking about this much less tomorrow avoids the waste altogether.`;
}


export { loadOverview };
