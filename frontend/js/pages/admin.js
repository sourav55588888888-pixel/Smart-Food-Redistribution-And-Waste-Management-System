import { $ } from "../core/dom.js";
import { api } from "../core/api.js";
import { state } from "../core/state.js";
import { esc, inr, qty } from "../core/format.js";
import { typePill, badge } from "../components/food.js";
import { kpi } from "../components/kpi.js";
import { lineChart } from "../components/charts.js";

async function loadAdmin() {
  const N = $("#windowSelect").value;
  const [stats, tx, pred, log] = await Promise.all([api("/api/stats"), api("/api/transactions"), api(`/api/prediction?window=${N}`), api("/api/log")]);
  $("#adKpis").innerHTML =
    kpi("Transactions", stats.transactions, `${stats.pendingOrders} still in queue`) +
    kpi("Confirmed hand-overs", stats.confirmed, `${stats.rejected} rejected`) +
    kpi("Distributed to people", stats.distributed, "final status recorded") +
    kpi("Food saved", qty(stats.foodSavedKg), `≈ ${stats.mealsEquivalent.toLocaleString("en-IN")} meals`, true) +
    kpi("Recovered from NGOs", inr(stats.revenue), "instead of ₹0 in the bin") +
    kpi("Forecast accuracy", `${stats.predictionAccuracy}%`, "7-day moving average");

  state.tx = tx.items;
  $("#stackMeta").textContent = `Stack · depth ${tx.stackDepth} · newest first`;
  renderTx();

  lineChart($("#btRaw"), pred.RAW.backtest);
  lineChart($("#btPrep"), pred.PREPARED.backtest);
  $("#accRaw").textContent = `${pred.RAW.accuracy}% accurate`;
  $("#accPrep").textContent = `${pred.PREPARED.accuracy}% accurate`;

  const s = stats.structures;
  const ds = [
    [s.linkedList, "Linked List", "food items in inventory"],
    [s.minHeap, "Min-Heap", "items ranked by urgency"],
    [s.queue, "Queue", "requests waiting (FIFO)"],
    [s.stack, "Stack", "logged transactions"],
    [s.hashTable, "Hash Table", `NGOs in ${s.hashBuckets} buckets`],
    [s.historyDays, "Dynamic Array", "daily waste records"],
    [s.graphNodes, "Graph", "nodes on the road map"],
  ];
  $("#dsGrid").innerHTML = ds.map(([n, l, u]) => `<div class="ds"><div class="n">${n}</div><div class="l">${l}</div><div class="u">${u}</div></div>`).join("");
  renderLog(log.items);
}

function renderTx() {
  const f = $("input[name=sf]:checked").value;
  const rows = (state.tx || []).filter(o => !f || o.status === f);
  $("#txTable tbody").innerHTML = rows.length ? rows.map(o => `
    <tr><td class="id">${o.orderId}</td><td>${esc(o.ngoName)}<span class="sub">${o.ngoId}</span></td>
      <td><span class="item-name">${esc(o.foodName)}</span> ${typePill(o.foodType)}${o.reason ? `<span class="reason">${esc(o.reason)}</span>` : ""}</td>
      <td class="num">${qty(o.quantity, o.unit)}</td><td class="num">${inr(o.amount)}</td>
      <td class="small">${o.timestamp}</td><td>${badge(o.status)}</td>
      <td>${o.status === "CONFIRMED" ? `<button class="btn tiny ghost" data-advance="${o.orderId}" data-to="PICKED_UP">Picked up</button>`
        : o.status === "PICKED_UP" ? `<button class="btn tiny ghost" data-advance="${o.orderId}" data-to="DISTRIBUTED">Distributed</button>` : ""}</td></tr>`).join("")
    : `<tr><td colspan="8" class="empty">No transactions with this status.</td></tr>`;
}

function renderLog(items) {
  $("#engineLog").innerHTML = items.length
    ? items.map(e => `<li><span class="t">${e.time}</span><span class="s">${esc(e.structure)}</span><span class="m">${esc(e.message)}</span></li>`).join("")
    : `<li><span class="m" style="grid-column:1/-1;color:var(--muted)">No activity since the server started. Add food or place a request to see the engine work.</span></li>`;
}


export { loadAdmin, renderTx, renderLog };
