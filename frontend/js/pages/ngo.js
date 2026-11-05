import { $, $$ } from "../core/dom.js";
import { api } from "../core/api.js";
import { state } from "../core/state.js";
import { esc, inr, qty, timeLeft } from "../core/format.js";
import { typePill, lifeBar, badge } from "../components/food.js";
import { toast, fail } from "../components/feedback.js";

async function loadNGO() {
  const ngos = await api("/api/ngos");
  state.ngos = ngos.items;
  if (!state.ngos.find(n => n.ngoId === state.ngoId)) state.ngoId = state.ngos[0]?.ngoId || "";
  $("#ngoSelect").innerHTML = state.ngos.map(n => `<option value="${n.ngoId}" ${n.ngoId === state.ngoId ? "selected" : ""}>${esc(n.name)} (${n.ngoId})</option>`).join("");
  await Promise.all([loadNgoProfile(), loadFoodsForNgo()]);
}

async function loadNgoProfile() {
  if (!state.ngoId) { $("#ngoProfile").innerHTML = `<p class="empty">Register an NGO to start.</p>`; return; }
  const data = await api(`/api/ngos/${state.ngoId}`);
  const n = data.ngo;
  state.currentNgo = n;
  const pct = Math.min(100, (n.usedToday / n.capacityPerDay) * 100);
  $("#ngoProfile").innerHTML = `
    <div><div class="name">${esc(n.name)}</div><div class="muted small">${esc(n.address)} · ${n.contactNumber}</div></div>
    <div class="stat"><div class="k">Daily capacity</div><div class="v">${qty(n.capacityPerDay)}</div></div>
    <div class="stat"><div class="k">Collected today</div><div class="v">${qty(n.usedToday)}</div><div class="cap-bar"><i style="width:${pct}%"></i></div></div>
    <div class="stat"><div class="k">Record lookup</div><div class="v" style="font-size:14px">Hash bucket #${n.bucket}</div><div class="muted small">O(1) by NGO ID</div></div>`;

  const rows = [...data.pending.map(o => ({ ...o, inQueue: true })), ...data.history];
  $("#myOrders tbody").innerHTML = rows.length ? rows.map(o => `
    <tr><td class="id">${o.orderId}</td>
      <td><span class="item-name">${esc(o.foodName)}</span>${o.reason ? `<span class="reason">${esc(o.reason)}</span>` : ""}</td>
      <td class="num">${qty(o.quantity, o.unit)}</td><td class="num">${inr(o.amount)}</td>
      <td class="small">${o.timestamp}</td>
      <td>${o.inQueue ? badge("PENDING", "In queue") : badge(o.status)}</td>
      <td>${o.status === "PICKED_UP" ? `<button class="btn tiny primary" data-advance="${o.orderId}" data-to="DISTRIBUTED">Mark distributed</button>`
        : o.status === "CONFIRMED" ? `<span class="muted small">Collect from canteen</span>` : ""}</td></tr>`).join("")
    : `<tr><td colspan="7" class="empty">No requests yet. Pick something from the list above.</td></tr>`;
}

async function loadFoodsForNgo() {
  const type = $("input[name=tf]:checked").value;
  const sort = $("#sortSelect").value;
  const maxPrice = $("#maxPrice").value;
  const qs = new URLSearchParams({ sort, includeExpired: "0" });
  if (type) qs.set("type", type);
  if (maxPrice !== "") qs.set("maxPrice", maxPrice);
  const data = await api(`/api/foods?${qs}`);
  const m = data.meta;
  $("#foodsMeta").textContent = `${data.items.length} of ${m.total} items · ${m.algorithm}, ${m.comparisons} comparisons` +
    (m.binarySearch ? ` · binary search for price ≤ ₹${m.binarySearch.maxPrice}: ${m.binarySearch.steps} steps` : "");

  $("#foodGrid").innerHTML = data.items.length ? data.items.map(f => `
    <article class="food-card">
      <div class="top">${typePill(f.type)}${badge(f.urgencyLevel)}</div>
      <h4>${esc(f.name)}</h4>
      <div class="facts">
        <div><span class="k">Available</span><b>${qty(f.quantity, f.unit)}</b></div>
        <div style="text-align:right"><span class="k">Price</span><b>${inr(f.price)}</b><span class="k">per ${esc(f.unit)}</span></div>
      </div>
      ${lifeBar(f)}
      <div class="detail">${f.type === "RAW" ? `${esc(f.storageType)} storage` : `Cooked ${esc(f.cookedTime)}`} · ${f.id}</div>
      <button class="btn primary" data-order="${f.id}" ${state.ngoId ? "" : "disabled"}>Request</button>
    </article>`).join("") : `<p class="empty" style="grid-column:1/-1">No food matches these filters right now.</p>`;
  state.foods = data.items;
}

function openOrder(id) {
  const f = state.foods.find(x => x.id === id);
  const n = state.currentNgo;
  if (!f || !n) return;
  state.orderItem = f;
  const left = Math.max(0, n.capacityPerDay - n.usedToday);
  const start = Math.max(0.1, Math.min(f.quantity, left || f.quantity));
  $("#odTitle").textContent = `Request ${f.name}`;
  $("#odSub").textContent = `${qty(f.quantity, f.unit)} available at ${inr(f.price)}/${f.unit} · ${timeLeft(f.urgencyHours)}`;
  $("#odUnit").textContent = f.unit;
  for (const el of [$("#odQty"), $("#odRange")]) { el.max = f.quantity; el.value = +start.toFixed(1); }
  $("#odCap").textContent = `${n.name} has ${qty(left)} of daily capacity left today. Requests above it are rejected by the matching engine.`;
  updateAmount();
  $("#orderDialog").returnValue = "";
  $("#orderDialog").showModal();
}
function updateAmount() {
  const q = Number($("#odQty").value || 0);
  $("#odAmount").textContent = inr(q * (state.orderItem?.price || 0));
}

async function submitOrder() {
  const quantity = Number($("#odQty").value);
  try {
    const res = await api("/api/order", { method: "POST", body: { ngoId: state.ngoId, foodItemId: state.orderItem.id, quantity } });
    toast(`Request ${res.order.orderId} queued at position ${res.queuePosition}. The canteen confirms it when it processes the queue.`, "success");
    await loadNGO();
  } catch (e) { fail(e); }
}

function setupNgo() {
  $("#ngoSelect").addEventListener("change", e => {
    state.ngoId = e.target.value;
    localStorage.setItem("fb_ngo", state.ngoId);
    loadNgoProfile().catch(fail);
  });
  $$("input[name=tf]").forEach(r => r.addEventListener("change", () => loadFoodsForNgo().catch(fail)));
  $("#sortSelect").addEventListener("change", () => loadFoodsForNgo().catch(fail));
  let t;
  $("#maxPrice").addEventListener("input", () => { clearTimeout(t); t = setTimeout(() => loadFoodsForNgo().catch(fail), 300); });

  $("#odQty").addEventListener("input", () => {
    const max = Number($("#odQty").max);
    if (Number($("#odQty").value) > max) $("#odQty").value = max;   // cannot ask for more than is available
    $("#odRange").value = $("#odQty").value;
    updateAmount();
  });
  $("#odRange").addEventListener("input", () => { $("#odQty").value = $("#odRange").value; updateAmount(); });
  $("#orderDialog").addEventListener("close", () => { if ($("#orderDialog").returnValue === "ok") submitOrder(); });

  $("#openRegister").addEventListener("click", async () => {
    try {
      const lm = await api("/api/landmarks");
      $("#landmarkSelect").innerHTML = `<option value="">— not mapped —</option>` + lm.items.map(l => `<option>${esc(l)}</option>`).join("");
    } catch (e) { fail(e); }
    $("#ngoForm").reset();
    $("#ngoDialog").returnValue = "";
    $("#ngoDialog").showModal();
  });
  $("#ngoDialog").addEventListener("close", async () => {
    if ($("#ngoDialog").returnValue !== "ok") return;
    const payload = Object.fromEntries(new FormData($("#ngoForm")).entries());
    payload.capacityPerDay = Number(payload.capacityPerDay);
    payload.distanceKm = payload.distanceKm === "" ? 0 : Number(payload.distanceKm);
    try {
      const res = await api("/api/ngos", { method: "POST", body: payload });
      state.ngoId = res.ngo.ngoId;
      localStorage.setItem("fb_ngo", state.ngoId);
      toast(`${res.ngo.name} registered as ${res.ngo.ngoId} (hash bucket #${res.bucket})`, "success");
      await loadNGO();
    } catch (e) { fail(e); $("#ngoDialog").showModal(); }
  });
}


export { loadNGO, setupNgo, openOrder };
