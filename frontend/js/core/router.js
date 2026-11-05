import { $$ } from "./dom.js";
import { state } from "./state.js";
import { fail } from "../components/feedback.js";
import { loadOverview } from "../pages/overview.js";
import { loadCanteen } from "../pages/canteen.js";
import { loadNGO } from "../pages/ngo.js";
import { loadAdmin } from "../pages/admin.js";
const loaders = { overview: loadOverview, canteen: loadCanteen, ngo: loadNGO, admin: loadAdmin };

function show(view) {
  if (!loaders[view]) view = "overview";
  state.view = view;
  $$(".view").forEach(v => v.classList.toggle("active", v.id === `view-${view}`));
  $$(".tab").forEach(t => t.classList.toggle("active", t.dataset.nav === view));
  refresh();
  window.scrollTo({ top: 0 });
}
let refreshing = false;
let pending = false;
async function refresh() {
  if (refreshing) { pending = true; return; }
  refreshing = true;
  try { await loaders[state.view](); }
  catch (error) { fail(error); }
  finally {
    refreshing = false;
    if (pending) { pending = false; void refresh(); }
  }
}


export { show, refresh };
