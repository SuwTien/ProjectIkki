// Images d'une map avant de la mettre dans Unreal : relief .r16, matières (ikki_sol.py) et nuages (ikki_nuages.py). Pas les arbres ni le décor.
// node apercu.cjs archipel.r16 vues.json dossier_images [Lointain.glb]   (il faut : npm i three playwright, et python3)
// vues.json : { "nom": [[x, y, hauteur], [x, y, hauteur visée]] } en mètres, x = est, y = nord.
const { chromium } = require('playwright');
const { execFileSync } = require('child_process');
const fs = require('fs'), http = require('http'), os = require('os'), path = require('path');

const [relief, views, out, far] = process.argv.slice(2).map(p => path.resolve(p));
const glsl = path.join(fs.mkdtempSync(path.join(os.tmpdir(), 'apercu-')), 'glsl.json');
execFileSync('python3', [path.join(__dirname, 'materiaux_en_glsl.py'), glsl]);
const modules = path.dirname(path.dirname(path.dirname(require.resolve('three'))));
const files = { '/': path.join(__dirname, 'apercu.html'), '/glsl.json': glsl, '/relief.r16': relief, '/lointain.glb': far ?? '' };
const find = url => files[url] ?? (url.startsWith('/textures/') ? path.join(__dirname, '..', url) : path.join(modules, url.replace('/node_modules/', '')));

const server = http.createServer((request, response) => fs.readFile(find(request.url.split('?')[0]), (error, data) => {
	const type = /\.m?js$/.test(request.url) ? 'text/javascript' : request.url === '/' ? 'text/html' : 'application/octet-stream';
	response.writeHead(error ? 404 : 200, { 'content-type': type }); response.end(data);
}));

server.listen(0, async () => {
	const browser = await chromium.launch({ args: ['--use-gl=angle', '--use-angle=swiftshader', '--enable-unsafe-swiftshader'] });
	try {
		const page = await browser.newPage({ viewport: { width: 1200, height: 640 } });
		page.on('pageerror', e => console.log(e.message));
		page.on('console', m => m.type() === 'error' && console.log(m.text().slice(0, 1500)));
		await page.goto(`http://localhost:${server.address().port}/`);
		await page.waitForFunction('window.ready', null, { timeout: 60000 });
		fs.mkdirSync(out, { recursive: true });
		for (const [name, view] of Object.entries(JSON.parse(fs.readFileSync(views)))) {
			await page.evaluate(v => shot(...v), view);
			await page.screenshot({ path: path.join(out, name + '.png') });
			console.log(name);
		}
	} finally { await browser.close(); server.close(); }
});
