import test from 'node:test';
import assert from 'node:assert/strict';
import fs from 'node:fs';
import path from 'node:path';
import { fileURLToPath } from 'node:url';
import { esc, timeLeft, qty, titleCase } from '../frontend/js/core/format.js';
import { badge, lifeBar } from '../frontend/js/components/food.js';

test('User-provided HTML is escaped', () => {
  assert.equal(esc('<script>"&\''), '&lt;script&gt;&quot;&amp;&#39;');
  assert.equal(esc(null), '');
  assert.ok(badge('PENDING', '<unsafe>').includes('&lt;unsafe&gt;'));
});
test('Urgency and quantity presentation remains compatible', () => {
  assert.equal(timeLeft(-1), 'Expired');
  assert.equal(timeLeft(0.5), '30 min left');
  assert.equal(timeLeft(2.5), '2h 30m left');
  assert.equal(timeLeft(49), '2d 1h left');
  assert.equal(qty(2.5, 'litre'), '2.5 litre');
  assert.equal(titleCase('PICKED_UP'), 'Picked Up');
  assert.ok(lifeBar({ type: 'RAW', shelfLifeDays: 1, urgencyHours: -2, urgencyLevel: 'EXPIRED' }).includes('width:0%'));
});
test('Page templates retain unique DOM IDs and every literal selector target', () => {
  const root = path.resolve(path.dirname(fileURLToPath(import.meta.url)), '../frontend');
  const templates = ['index.html', 'components/dialogs.html', ...['overview', 'canteen', 'ngo', 'admin'].map(n => `pages/${n}.html`)];
  const ids = templates.flatMap(file => [...fs.readFileSync(path.join(root, file), 'utf8').matchAll(/\bid="([^"]+)"/g)].map(m => m[1]));
  assert.equal(new Set(ids).size, ids.length, 'Duplicate IDs across templates');
  const visit = dir => fs.readdirSync(dir, { withFileTypes: true }).flatMap(e => e.isDirectory() ? visit(path.join(dir, e.name)) : [path.join(dir, e.name)]);
  for (const file of visit(path.join(root, 'js'))) {
    for (const match of fs.readFileSync(file, 'utf8').matchAll(/\$\("#([\w-]+)/g))
      assert.ok(ids.includes(match[1]), `${match[1]} missing for ${file}`);
  }
});
test('All page modules link successfully without implicit shared globals', async () => {
  globalThis.localStorage = { getItem: () => null };
  for (const page of ['overview', 'canteen', 'ngo', 'admin'])
    await import(`../frontend/js/pages/${page}.js`);
  await import('../frontend/js/core/router.js');
  await import('../frontend/js/core/actions.js');
});
