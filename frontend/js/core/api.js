import { setStatus } from "../components/feedback.js";
const API = ""; // The frontend and API are served together.
async function api(path, options = {}) {
  const opts = { headers: { "Content-Type": "application/json" }, ...options };
  if (opts.body && typeof opts.body !== "string") opts.body = JSON.stringify(opts.body);
  let res;
  try {
    res = await fetch(API + path, opts);
  } catch (e) {
    setStatus(false);
    throw new Error("Cannot reach the server. Is ./foodbridge running?");
  }
  setStatus(true);
  const data = await res.json().catch(() => ({}));
  if (!res.ok) throw new Error(data.error || `Request failed (${res.status})`);
  return data;
}


export { api };
