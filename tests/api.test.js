// Runs only against an isolated child server and temporary data, never the user's live server.
import assert from 'node:assert/strict';
import fs from 'node:fs';
import os from 'node:os';
import path from 'node:path';
import net from 'node:net';
import { spawn } from 'node:child_process';
import { once } from 'node:events';
import { fileURLToPath } from 'node:url';

const root = path.resolve(path.dirname(fileURLToPath(import.meta.url)), '..');
const binary = process.env.FOODBRIDGE_BINARY || path.join(root, 'build', process.platform === 'win32' ? 'foodbridge.exe' : 'foodbridge');
const data = fs.mkdtempSync(path.join(os.tmpdir(), 'foodbridge-api-'));
const socket = net.createServer();
await new Promise((resolve, reject) => { socket.once('error', reject); socket.listen(0, '127.0.0.1', resolve); });
const port = socket.address().port;
await new Promise(resolve => socket.close(resolve));
const base = `http://127.0.0.1:${port}`;
let child, log = '', checks = 0;
async function start() {
  child = spawn(binary, ['--port', String(port), '--data-dir', data], { cwd: root, windowsHide: true });
  child.stdout.on('data', x => { log += x; });
  child.stderr.on('data', x => { log += x; });
  let spawnError;
  child.on('error', error => { spawnError = error; });
  for (let i = 0; i < 100; i++) {
    if (spawnError) throw spawnError;
    if (child.exitCode !== null) throw new Error(`Server exited: ${log}`);
    try { if ((await fetch(base + '/api/stats')).ok) return; } catch {}
    await new Promise(r => setTimeout(r, 100));
  }
  throw new Error(`Server did not start: ${log}`);
}
async function stop() {
  if (child && child.exitCode === null) { const exit = once(child, 'exit'); child.kill(); await exit; }
}
async function request(url, method = 'GET', body, expected = 200) {
  const response = await fetch(base + url, { method, headers: { 'Content-Type': 'application/json' }, body: body === undefined ? undefined : JSON.stringify(body) });
  const result = await response.json();
  assert.equal(response.status, expected, `${method} ${url}: ${JSON.stringify(result)}`);
  checks++;
  return result;
}
try {
  await start();
  for (const endpoint of ['canteen', 'foods', 'foods/urgent?k=3', 'foods/F101', 'ngos', 'ngos/N101', 'queue', 'transactions?n=2', 'prediction?window=7', 'nearest', 'landmarks', 'stats', 'log'])
    await request('/api/' + endpoint);
  const walk = dir => fs.readdirSync(dir, { withFileTypes: true }).flatMap(e => e.isDirectory() ? walk(path.join(dir, e.name)) : [path.join(dir, e.name)]);
  for (const file of walk(path.join(root, 'frontend'))) {
    const url = '/' + path.relative(path.join(root, 'frontend'), file).split(path.sep).join('/');
    const response = await fetch(base + url);
    assert.equal(response.status, 200, url);
    if (file.endsWith('.js')) assert.match(response.headers.get('content-type'), /javascript/);
    assert.equal(await response.text(), fs.readFileSync(file, 'utf8'));
    checks++;
  }
  const food = (await request('/api/foods', 'POST', { type: 'RAW', name: 'Test rice', quantity: 3, price: 10, shelfLifeDays: 7 }, 201)).item;
  const prepared = (await request('/api/foods', 'POST', { type: 'PREPARED', name: 'Test dal', quantity: 2, price: 5, cookedHoursAgo: 1, consumeWithinHours: 6 }, 201)).item;
  assert.equal(prepared.type, 'PREPARED');
  const ngo = (await request('/api/ngos', 'POST', { name: 'Test charity', contactNumber: '9876543210', address: 'Test campus', capacityPerDay: 10, landmark: 'Gate-2', distanceKm: 1 }, 201)).ngo;
  const first = (await request('/api/order', 'POST', { ngoId: ngo.ngoId, foodItemId: food.id, quantity: 2 }, 201)).order;
  await request('/api/order', 'POST', { ngoId: ngo.ngoId, foodItemId: food.id, quantity: 2 }, 201);
  // Restart before processing: both queued requests and their order must survive.
  await stop(); await start();
  assert.equal((await request('/api/queue')).items[0].orderId, first.orderId);
  const processed = (await request('/api/queue/process', 'POST')).processed;
  assert.deepEqual(processed.map(o => o.status), ['CONFIRMED', 'REJECTED']);
  assert.match(processed[1].reason, /Insufficient stock/);
  assert.equal((await request('/api/foods/' + food.id)).item.quantity, 1);
  await request(`/api/transactions/${first.orderId}/status`, 'POST', { status: 'DISTRIBUTED' }, 400);
  await request(`/api/transactions/${first.orderId}/status`, 'POST', { status: 'PICKED_UP' });
  await request(`/api/transactions/${first.orderId}/status`, 'POST', { status: 'DISTRIBUTED' });
  const filtered = (await request('/api/foods?sort=price&type=RAW&maxPrice=10&includeExpired=0')).items;
  assert.ok(filtered.some(f => f.id === food.id));
  assert.ok(filtered.every(f => f.type === 'RAW' && f.price <= 10));
  for (const input of ['12abc', 'NaN', 'inf', '1e9999'])
    await request('/api/foods', 'POST', { type: 'RAW', name: 'Bad', quantity: input, price: 1, shelfLifeDays: 2 }, 400);
  await request('/api/foods', 'POST', [], 400);
  await request('/api/foods', 'POST', { name: 'Bad', quantity: -1, shelfLifeDays: 2 }, 400);
  await request('/api/foods', 'POST', { name: 'Bad', quantity: 1, shelfLifeDays: 1.5 }, 400);
  await request('/api/prediction?window=0', 'GET', undefined, 400);
  await request('/api/prediction?window=7abc', 'GET', undefined, 400);
  await request('/api/foods/unknown', 'GET', undefined, 404);
  await request('/api/ngos/unknown', 'GET', undefined, 404);
  await request('/api/foods/' + prepared.id, 'DELETE');
  await request('/api/foods/' + prepared.id, 'GET', undefined, 404);
  await stop(); await start();
  const profile = await request('/api/ngos/' + ngo.ngoId);
  assert.equal(profile.history.find(o => o.orderId === first.orderId).status, 'DISTRIBUTED');
  assert.equal((await request('/api/queue')).items.length, 0);
  assert.equal((await request('/api/foods/' + food.id)).item.quantity, 1);
  console.log(`Passed ${checks} API/static-asset checks, including FIFO, lifecycle and restart persistence.`);
} finally {
  await stop();
  fs.rmSync(data, { recursive: true, force: true });
}
