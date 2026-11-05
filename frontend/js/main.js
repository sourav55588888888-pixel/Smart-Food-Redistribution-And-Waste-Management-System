import { $, $$ } from './core/dom.js';
import { api } from './core/api.js';
import { loadTemplates } from './core/templates.js';
import { setupActions } from './core/actions.js';
import { show, refresh } from './core/router.js';
import { setupFoodForm, processQueue } from './pages/canteen.js';
import { setupNgo } from './pages/ngo.js';
import { renderTx, renderLog } from './pages/admin.js';
import { fail } from './components/feedback.js';


async function start() {
  await loadTemplates();
  setupActions();
  window.addEventListener("hashchange", () => show(location.hash.slice(1)));
  setupFoodForm();
  setupNgo();
  $("#processQueueBtn").addEventListener("click", processQueue);
  $$("input[name=sf]").forEach(r => r.addEventListener("change", renderTx));
  $("#windowSelect").addEventListener("change", refresh);
  $("#refreshLog").addEventListener("click", async () => { try { renderLog((await api("/api/log")).items); } catch (e) { fail(e); } });
  show(location.hash.slice(1) || "overview");
  // urgency changes with time, so refresh the open page every 30 s (skip while a dialog is open)
  setInterval(() => { if (!document.querySelector("dialog[open]")) refresh(); }, 30000);
}
start().catch(fail);
