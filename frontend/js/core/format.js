function esc(s) {
  return String(s ?? "").replace(/[&<>"']/g, c => ({ "&": "&amp;", "<": "&lt;", ">": "&gt;", '"': "&quot;", "'": "&#39;" }[c]));
}
const inr = n => "₹" + Number(n || 0).toLocaleString("en-IN", { maximumFractionDigits: 2 });
const qty = (n, unit = "kg") => `${Number(n || 0).toLocaleString("en-IN", { maximumFractionDigits: 2 })} ${unit}`;
const titleCase = s => String(s).replace(/_/g, " ").toLowerCase().replace(/\b\w/g, c => c.toUpperCase());

function timeLeft(h) {
  if (h <= 0) return "Expired";
  if (h < 1) return `${Math.max(1, Math.round(h * 60))} min left`;
  const mins = Math.floor(h * 60);
  if (h < 48) return `${Math.floor(mins / 60)}h ${mins % 60}m left`;
  return `${Math.floor(mins / 1440)}d ${Math.floor((mins % 1440) / 60)}h left`;
}
const levelColor = l => ({ CRITICAL: "var(--critical)", HIGH: "var(--high)", MEDIUM: "var(--medium)", LOW: "var(--low)" }[l] || "var(--expired)");


export { esc, inr, qty, titleCase, timeLeft, levelColor };
