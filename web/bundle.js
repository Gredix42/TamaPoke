// Acceso a los sprites para index.html (instalador) y visor.html.
//
// Los sprites se sirven UNO A UNO desde tools/sdcard/mons/ (van en el
// repositorio). web/mons.json, que genera tools/pack_bundle.py, dice cuales
// hay y cuanto mide cada uno. Por eso el servidor tiene que servir la carpeta
// del PROYECTO (no solo web/): opcion 6 del menu, o GitHub Pages desde la raiz,
// abriendo /web/index.html.

let MONS_BASE = '../tools/sdcard/mons/';

// { files: [{name, size}], count, size } — lanza un error claro si no esta
async function loadMonsIndex() {
  const r = await fetch('mons.json', { cache: 'no-store' });
  if (!r.ok) throw new Error('web/mons.json not found (run: python tools/pack_bundle.py)');
  const idx = await r.json();
  if (idx.base) MONS_BASE = idx.base;
  return idx;
}

// un sprite como Uint8Array. no-store: sin esto el navegador puede devolver
// una version vieja de su cache tras regenerar los sprites
async function fetchMon(name) {
  const r = await fetch(MONS_BASE + name, { cache: 'no-store' });
  if (!r.ok) {
    throw new Error(`${name}: HTTP ${r.status}` +
      (r.status === 404 ? ' (is the server serving the whole project folder?)' : ''));
  }
  return new Uint8Array(await r.arrayBuffer());
}

// descarga muchos a la vez (varios en paralelo), avisando con onProgress(hechos, total)
async function fetchMons(names, onProgress = () => {}, parallel = 6) {
  const out = new Map();
  let next = 0, done = 0;
  async function worker() {
    while (next < names.length) {
      const name = names[next++];
      out.set(name, await fetchMon(name));
      onProgress(++done, names.length);
    }
  }
  await Promise.all(Array.from({ length: Math.min(parallel, names.length) }, worker));
  return out;
}
