import { api } from "./api.js";
import { refresh } from "./router.js";
import { titleCase } from "./format.js";
import { toast, fail } from "../components/feedback.js";
import { openOrder } from "../pages/ngo.js";

export function setupActions() {
document.addEventListener("click", async e => {
  const nav = e.target.closest("[data-nav]");
  if (nav) { e.preventDefault(); location.hash = nav.dataset.nav; return; }

  const rm = e.target.closest("[data-remove]");
  if (rm) {
    if (!confirm(`Remove ${rm.dataset.remove} from the inventory?`)) return;
    try { await api(`/api/foods/${rm.dataset.remove}`, { method: "DELETE" }); toast(`${rm.dataset.remove} removed`); refresh(); }
    catch (err) { fail(err); }
    return;
  }

  const adv = e.target.closest("[data-advance]");
  if (adv) {
    try {
      const o = await api(`/api/transactions/${adv.dataset.advance}/status`, { method: "POST", body: { status: adv.dataset.to } });
      toast(`${o.orderId} marked ${titleCase(o.status).toLowerCase()}`, "success");
      refresh();
    } catch (err) { fail(err); }
    return;
  }

  const ord = e.target.closest("[data-order]");
  if (ord) openOrder(ord.dataset.order);
});


}
