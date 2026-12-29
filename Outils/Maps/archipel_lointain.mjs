// Montagnes au-delà du bord de l'archipel : un décor qu'on voit sans pouvoir y aller (aucune collision, l'avion est arrêté avant).
// node archipel_lointain.mjs archipel.r16 decor/   écrit Lointain.glb et lointain.json (il faut : npm i three delaunator)
// Calcul en mètres, x = est, y = nord ; le maillage est en repère glTF, lointain.json comme dans Unreal (Y = sud).
import fs from 'node:fs';
import Delaunator from 'delaunator';
import * as THREE from 'three';
import { height, fbm, ss } from './archipel_relief.mjs';
import { toGlb } from './decor_formes.mjs';

const HALF = 5000, COUNT = 1009, STEP = 2 * HALF / (COUNT - 1), SCALE_Z = 500; // comme dans archipel_relief_exporter.mjs
const REACH = 9000;         // largeur du décor au-delà du bord
const DEEP = -45;           // plus bas, la mer cache tout
const TREES = 1300;         // les forêts continuent jusque-là
const SKIRT = [1, 60];      // rideau presque vertical sous le bord (largeur, profondeur) : cache les fentes quand le paysage se simplifie au loin, sans jamais ressortir

const relief = fs.readFileSync(process.argv[2]);
const outside = (x, y) => Math.hypot(Math.max(0, Math.abs(x) - HALF), Math.max(0, Math.abs(y) - HALF));

/** Relief de la map, prolongé : plus haut à quelques kilomètres, puis il redescend dans la mer. */
function farHeight(x, y) {
	const d = outside(x, y), h = height(x, y);
	const raised = h > 60 ? 60 + (h - 60) * (1 + 0.4 * ss(400, 3000, d)) : h;
	return -60 + (raised + 60) * (1 - ss(3200, 7800, d + 1500 * fbm(x / 1800, y / 1800, 3)));
}

/** Hauteur exacte d'un point du bord dans le relief importé : la couture ne se voit pas. */
function edgeHeight(x, y) {
	const column = Math.round((x + HALF) / STEP), row = Math.round((HALF - y) / STEP);
	return (relief.readUInt16LE((row * COUNT + column) * 2) - 32768) / 128 * SCALE_Z / 100;
}

let seed = 11;
const random = () => (seed = seed * 16807 % 2147483647) / 2147483647;
const points = []; // [x, y, hauteur, pas]
const add = (x, y, h, step) => points.push([x, y, h, step]);

// Le bord (ouest, nord, sud ; rien à l'est, c'est la mer) et la bande glissée dessous.
for (let i = 0; i < COUNT; ++i) {
	const t = -HALF + i * STEP, inner = Math.max(-HALF + SKIRT[0], t);
	const sides = [[t, HALF, inner, HALF - SKIRT[0]], [t, -HALF, inner, SKIRT[0] - HALF]];
	if (i > 0 && i < COUNT - 1) sides.push([-HALF, t, -HALF + SKIRT[0], Math.max(-HALF + SKIRT[0], Math.min(HALF - SKIRT[0], t))]);
	for (const [x, y, ix, iy] of sides) {
		add(x, y, edgeHeight(x, y), STEP);
		if (i % 3 === 0) add(ix, iy, height(ix, iy) - SKIRT[1], STEP);
	}
}
// Au-delà : points de plus en plus espacés en s'éloignant.
for (let d = 10, step = 10; d < REACH; d += step, step = Math.min(90, 10 + d * 0.06)) {
	const flat = 2 * HALF, corner = Math.PI / 2 * d;
	// Le long du bord sud d'est en ouest, puis l'ouest, puis le nord, avec deux coins arrondis.
	for (let s = 0; s < 3 * flat + 2 * corner; s += step) {
		const side = [[flat, a => [HALF - a, -HALF - d]], [corner, a => [-HALF - d * Math.sin(a / d), -HALF - d * Math.cos(a / d)]], [flat, a => [-HALF - d, -HALF + a]],
			[corner, a => [-HALF - d * Math.cos(a / d), HALF + d * Math.sin(a / d)]], [flat, a => [-HALF + a, HALF + d]]];
		let k = 0, a = s; while (a > side[k][0] && k < 4) a -= side[k++][0];
		let [x, y] = side[k][1](a);
		const shake = d < 25 ? 0 : step * 0.5;
		x += (random() - 0.5) * shake; y += (random() - 0.5) * shake;
		const h = farHeight(x, y);
		if (h > -58) add(x, y, h, step);
	}
}

const mesh = Delaunator.from(points), faces = [];
for (let i = 0; i < mesh.triangles.length; i += 3) {
	const t = [...mesh.triangles.subarray(i, i + 3)], p = t.map(k => points[k]);
	const cx = (p[0][0] + p[1][0] + p[2][0]) / 3, cy = (p[0][1] + p[1][1] + p[2][1]) / 3;
	const longest = Math.max(...[0, 1, 2].map(k => Math.hypot(p[k][0] - p[(k + 1) % 3][0], p[k][1] - p[(k + 1) % 3][1])));
	const inside = Math.max(Math.abs(cx), Math.abs(cy)) < HALF - SKIRT[0];
	if (inside || longest > 400 || Math.max(p[0][2], p[1][2], p[2][2]) < DEEP) continue;
	const turn = (p[1][0] - p[0][0]) * (p[2][1] - p[0][1]) - (p[1][1] - p[0][1]) * (p[2][0] - p[0][0]);
	faces.push(turn > 0 ? t : [t[0], t[2], t[1]]); // sens direct vu du ciel
}

// Normales prises sur le relief lui-même, à l'échelle du maillage : même éclairage que la map à la couture.
const normals = points.map(([x, y, , step]) => {
	const e = Math.max(STEP, step * 0.7), g = v => outside(...v) > 0 ? farHeight(...v) : height(...v);
	return new THREE.Vector3(g([x - e, y]) - g([x + e, y]), 2 * e, g([x, y + e]) - g([x, y - e])).normalize();
});
const used = new Map(), position = [], normal = [];
const index = faces.flat().map(k => {
	if (!used.has(k)) {
		used.set(k, used.size);
		position.push(points[k][0], points[k][2], -points[k][1]); normal.push(...normals[k].toArray());
	}
	return used.get(k);
});
const geometry = new THREE.BufferGeometry();
geometry.setAttribute('position', new THREE.Float32BufferAttribute(position, 3));
geometry.setAttribute('normal', new THREE.Float32BufferAttribute(normal, 3));
geometry.setIndex(index);
fs.writeFileSync(`${process.argv[3]}/Lointain.glb`, toGlb('Lointain', geometry));

// Hauteur sur le maillage (pas sur la formule), pour que les arbres touchent bien le sol.
const CELL = 100, cells = new Map(), cell = (x, y) => Math.floor(x / CELL) * 100003 + Math.floor(y / CELL);
for (const t of faces) {
	const xs = t.map(k => points[k][0]), ys = t.map(k => points[k][1]);
	if (outside(xs[0], ys[0]) > TREES + 300) continue;
	for (let x = Math.floor(Math.min(...xs) / CELL); x <= Math.floor(Math.max(...xs) / CELL); ++x)
		for (let y = Math.floor(Math.min(...ys) / CELL); y <= Math.floor(Math.max(...ys) / CELL); ++y) {
			const key = x * 100003 + y; cells.has(key) ? cells.get(key).push(t) : cells.set(key, [t]);
		}
}
function groundAt(x, y) {
	for (const t of cells.get(cell(x, y)) ?? []) {
		const [a, b, c] = t.map(k => points[k]), area = (b[0] - a[0]) * (c[1] - a[1]) - (b[1] - a[1]) * (c[0] - a[0]);
		const u = ((b[0] - x) * (c[1] - y) - (b[1] - y) * (c[0] - x)) / area, v = ((c[0] - x) * (a[1] - y) - (c[1] - y) * (a[0] - x)) / area;
		if (u >= 0 && v >= 0 && u + v <= 1) {
			const slope = Math.hypot((b[2] - a[2]) * (c[1] - a[1]) - (c[2] - a[2]) * (b[1] - a[1]), (c[2] - a[2]) * (b[0] - a[0]) - (b[2] - a[2]) * (c[0] - a[0])) / area;
			return { h: u * a[2] + v * b[2] + (1 - u - v) * c[2], slope };
		}
	}
	return null;
}
// Mêmes règles que decor_places.mjs, de plus en plus clairsemé vers le large.
const trees = { Palmier: [], Arbre_Rond: [], Sapin: [] }, round = (v, k = 10) => Math.round(v * k) / k;
const density = 600000 / 9900 ** 2, box = 2 * (HALF + TREES);
for (let i = 0; i < density * box * box; ++i) {
	const x = (random() - 0.5) * box, y = (random() - 0.5) * box, d = outside(x, y);
	if (x > 0 || d <= 0 || d > TREES || random() < ss(600, TREES, d)) continue;
	const ground = groundAt(x, y);
	if (!ground || ground.h < 4.5 || ground.h > 420 || ground.slope > 0.5) continue;
	const kind = ground.h < 13 ? 'Palmier' : ground.h < 130 ? 'Arbre_Rond' : 'Sapin';
	const chance = kind === 'Palmier' ? (fbm(x / 130, y / 130, 2) > 0.05 ? 0.5 : 0.05) : fbm(x / 420, y / 420, 3) > 0.04 ? 0.24 : 0.012;
	if (random() > chance) continue;
	trees[kind].push([round(x), round(-y), round(ground.h), round(kind === 'Palmier' ? 0.9 + random() * 0.6 : 0.7 + random() * 0.9, 100), Math.round(random() * 360)]);
}
fs.writeFileSync(`${process.argv[3]}/lointain.json`, JSON.stringify(trees));
console.log(position.length / 3, 'points', faces.length, 'triangles', Object.entries(trees).map(([k, v]) => `${k} ${v.length}`).join(', '));
