// Places du décor de l'archipel : node decor_places.mjs decor/places.json
// Mètres et degrés, X = est, Y = sud, comme dans Unreal. La hauteur des arbres est mesurée dans le niveau par poser_decor.py.
import fs from 'node:fs';
import { height, fbm } from './archipel_relief.mjs';

let seed = 5;
const random = () => (seed = seed * 16807 % 2147483647) / 2147483647;
const near = (x, y, list, distance) => list.some(p => Math.hypot(p[0] - x, p[1] - y) < distance);
const round = (v, k = 10) => Math.round(v * k) / k;

// Arches : est, nord, taille (1 = 200 m), cap.
const arches = [[-1350, -2750, 1.2, -29], [600, -2600, 1.4, 11], [1950, -2450, 1.15, -52], [-560, 120, 1.0, -69], [1500, 250, 1.25, -86]];
const wreck = [2350, -2950, -40];

const needles = [];
for (let i = 0; i < 4000 && needles.length < 50; ++i) {
	const a = random() * Math.PI * 2, q = Math.sqrt(random()), x = 350 + q * 1900 * Math.cos(a), y = -3150 + q * 1050 * Math.sin(a);
	if (height(x, y) > -25 || near(x, y, needles, 230) || near(x, y, arches, 260) || near(x, y, [wreck], 420)) continue;
	needles.push([x, y, 1.2 + random() * 1.7, 1.1 + random() * random() * 3.6, random() * 360, 1 + Math.floor(random() * 4)]);
}

const trees = { Palmier: [], Arbre_Rond: [], Sapin: [] };
const clear = [[-3380, -150], [-3150, 250], [-3600, -300]]; // pad, portail, départ
for (let i = 0; i < 600000; ++i) {
	const x = (random() - 0.5) * 9900, y = (random() - 0.5) * 9900, h = height(x, y);
	if (h < 4.5 || h > 420 || near(x, y, clear, 260)) continue;
	const slope = Math.hypot(height(x + 12, y) - h, height(x, y + 12) - h) / 12;
	const volcano = Math.hypot(x - 900, y - 3050) < 1500;
	if (slope > 0.5 || (volcano && h > 260)) continue;
	const forest = fbm(x / 420, y / 420, 3);
	const kind = h < 13 ? 'Palmier' : h < 130 ? 'Arbre_Rond' : 'Sapin';
	// Forêts serrées, quelques arbres isolés ailleurs ; palmiers en bosquets sur les plages.
	const chance = kind === 'Palmier' ? (fbm(x / 130, y / 130, 2) > 0.05 ? 0.5 : 0.05) : forest > 0.04 ? 0.24 : 0.012;
	if (random() > chance) continue;
	trees[kind].push([round(x), round(-y), round(kind === 'Palmier' ? 0.9 + random() * 0.6 : 0.7 + random() * 0.9, 100), Math.round(random() * 360)]);
}

fs.writeFileSync(process.argv[2], JSON.stringify({
	aiguilles: needles.map(([x, y, w, h, yaw, form]) => [round(x), round(-y), round(w, 100), round(h, 100), Math.round(yaw), form]),
	arches: arches.map(([x, y, size, yaw], i) => [x, -y, size, yaw, 1 + i % 2]),
	epave: [wreck[0], -wreck[1], wreck[2]],
	arbres: trees,
}));
console.log(needles.length, 'aiguilles', Object.entries(trees).map(([k, v]) => `${k} ${v.length}`).join(', '));
