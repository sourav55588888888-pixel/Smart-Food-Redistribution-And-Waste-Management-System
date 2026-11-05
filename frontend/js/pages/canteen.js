import { $, $$ } from "../core/dom.js";
import { api } from "../core/api.js";
import { esc, inr, qty, timeLeft } from "../core/format.js";
import { typePill, lifeBar } from "../components/food.js";
import { toast, fail } from "../components/feedback.js";
import { barChart } from "../components/charts.js";

async function loadCanteen() {
  const [canteen, foods, queue, tx, pred, nearest] = await Promise.all([
    api("/api/canteen"), api("/api/foods?sort=urgency"), api("/api/queue"),
    api("/api/transactions"), api("/api/prediction"), api("/api/nearest"),
  ]);
  $("#canteenName").textContent = `${canteen.name} · ${canteen.location}`;

  // inventory
  $("#invMeta").textContent = `Linked List · ${foods.items.length} nodes · ${foods.meta.algorithm}`;
  $("#invTable tbody").innerHTML = foods.items.length ? foods.items.map(f => `
    <tr class="${f.urgencyLevel === "EXPIRED" ? "expired" : ""}">
      <td class="id">${f.id}</td>
      <td><span class="item-name">${esc(f.name)}</span> ${typePill(f.type)}
        <span class="sub">${f.type === "RAW" ? esc(f.storageType) + " · added " + esc(f.dateAdded) : "cooked " + esc(f.cookedTime)}</span></td>
      <td class="num">${qty(f.quantity, f.unit)}</td>
      <td class="num">${inr(f.price)}</td>
      <td>${lifeBar(f)}</td>
      <td><button class="btn tiny danger" data-remove="${f.id}" title="Remove from inventory">Remove</button></td>
    </tr>`).join("") : `<tr><td colspan="6" class="empty">No surplus recorded yet. Add the first item on the left.</td></tr>`;

  // queue
  $("#queueList").innerHTML = queue.items.length ? queue.items.map(o => `
    <li><span class="pos">${o.position}</span>
      <div><div class="who">${esc(o.ngoName)}</div><div class="what">${o.orderId} · ${esc(o.foodName)} · ${qty(o.quantity, o.unit)} · ${o.timestamp}</div></div>
      <span class="num">${inr(o.amount)}</span></li>`).join("")
    : `<li class="empty" style="display:block;border:0">No requests waiting.</li>`;
  $("#processQueueBtn").disabled = !queue.items.length;

  // awaiting pickup
  const confirmed = tx.items.filter(o => o.status === "CONFIRMED");
  $("#pickupList").innerHTML = confirmed.length ? confirmed.map(o => `
    <div class="list-row"><div><div class="main">${esc(o.foodName)} · ${qty(o.quantity, o.unit)}</div>
      <div class="sub">${o.orderId} · ${esc(o.ngoName)} · ${inr(o.amount)}</div></div>
      <button class="btn tiny primary" data-advance="${o.orderId}" data-to="PICKED_UP">Mark picked up</button></div>`).join("")
    : `<p class="empty">No confirmed orders waiting for pick-up.</p>`;

  // forecast
  barChart($("#chartRaw"), pred.RAW, pred.today);
  barChart($("#chartPrep"), pred.PREPARED, pred.today);
  $("#fcRawLabel").textContent = `Tomorrow ≈ ${pred.RAW.predictedNextDay} kg`;
  $("#fcPrepLabel").textContent = `Tomorrow ≈ ${pred.PREPARED.predictedNextDay} kg`;

  // nearest NGOs
  $("#nearestList").innerHTML = nearest.items.map((n, i) => `
    <div class="list-row"><div style="display:flex;gap:10px;align-items:center">
      <span class="rank ${i === 0 && n.distanceKm != null ? "first" : ""}">${i + 1}</span>
      <div><div class="main">${esc(n.name)}</div>
      <div class="sub">${n.path.length ? n.path.map(p => p === "CANTEEN" ? "Canteen" : esc(p)).join(" → ") : "Not linked to the road map"}</div></div></div>
      <span class="dist">${n.distanceKm != null ? n.distanceKm + " km" : "—"}</span></div>`).join("");
}

function setupFoodForm() {
  const form = $("#foodForm");
  const sync = () => {
    const raw = form.elements.namedItem("type").value === "RAW";
    $(".raw-only", form).hidden = !raw;
    $(".prep-only", form).hidden = raw;
    $("#typeHint").textContent = raw ? "Unused ingredient stock — vegetables, grains, dairy." : "Cooked surplus left after serving hours.";
    $("#formula").textContent = raw ? "urgency = shelf life − time since added" : "urgency = safe window − hours since cooked";
    form.elements.namedItem("name").placeholder = raw ? "e.g. Tomatoes" : "e.g. Veg Biryani";
  };
  $$("input[name=type]", form).forEach(r => r.addEventListener("change", sync));
  sync();

  form.addEventListener("submit", async e => {
    e.preventDefault();
    const f = new FormData(form);
    const payload = Object.fromEntries(f.entries());
    ["quantity", "price", "shelfLifeDays", "cookedHoursAgo", "consumeWithinHours"].forEach(k => {
      if (payload[k] !== undefined && payload[k] !== "") payload[k] = Number(payload[k]);
    });
    try {
      const res = await api("/api/foods", { method: "POST", body: payload });
      toast(`${res.item.name} added as ${res.item.id} (${timeLeft(res.item.urgencyHours)})`, "success");
      form.elements.namedItem("name").value = ""; form.quantity.value = ""; form.price.value = "";
      await loadCanteen();
    } catch (err) { fail(err); }
  });
}

async function processQueue() {
  try {
    const res = await api("/api/queue/process", { method: "POST" });
    $("#processResults").innerHTML = res.processed.map(o => o.status === "CONFIRMED"
      ? `<div class="result ok"><b>${o.orderId}</b> confirmed — ${qty(o.quantity, o.unit)} ${esc(o.foodName)} to ${esc(o.ngoName)} (${inr(o.amount)})</div>`
      : `<div class="result no"><b>${o.orderId}</b> rejected — ${esc(o.reason)}</div>`).join("");
    const ok = res.processed.filter(o => o.status === "CONFIRMED").length;
    toast(`Processed ${res.processed.length} request(s): ${ok} confirmed, ${res.processed.length - ok} rejected`, "success");
    await loadCanteen();
  } catch (e) { fail(e); }
}


export { loadCanteen, setupFoodForm, processQueue };
