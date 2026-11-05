import { $ } from "../core/dom.js";
function toast(msg, kind = "") {
  const el = document.createElement("div");
  el.className = `toast ${kind}`;
  el.textContent = msg;
  $("#toasts").appendChild(el);
  setTimeout(() => el.remove(), 4200);
}
const fail = e => toast(e.message, "error");

function setStatus(ok) {
  const s = $("#serverStatus");
  s.classList.toggle("ok", ok);
  s.classList.toggle("down", !ok);
  $(".status-text", s).textContent = ok ? "Engine online" : "Server offline";
}


export { toast, fail, setStatus };
