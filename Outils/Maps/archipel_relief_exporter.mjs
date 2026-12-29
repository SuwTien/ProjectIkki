// Écrit le relief de l'archipel en 16 bits (1009 x 1009, X = est, Y = sud) : node archipel_relief_exporter.mjs archipel.r16
// Seulement pour repartir de zéro : ensuite, le relief se sculpte dans le niveau Unreal, qui fait foi.
import fs from 'node:fs';
import { height, VOLCAN } from './archipel_relief.mjs';

const COUNT = 1009, SIDE = 10000; // points par côté, mètres
const SCALE_Z = 500;              // la même que dans creer_archipel.py : 65536 niveaux sur 2560 m
const STEP = SIDE / (COUNT - 1);

/** Hauteur, adoucie sur trois points dans le haut du volcan : sinon les arêtes de la brèche font des dents de scie. */
function softHeight(east, north) {
	const distance = Math.hypot(east - VOLCAN.x, north - VOLCAN.y), amount = Math.min(1, Math.max(0, (1100 - distance) / 200));
	if (amount === 0) return height(east, north);
	let sum = 0, total = 0;
	for (let i = -3; i <= 3; ++i) for (let j = -3; j <= 3; ++j) {
		const weight = Math.exp(-(i * i + j * j) / 4.5);
		sum += weight * height(east + i * STEP, north + j * STEP); total += weight;
	}
	return height(east, north) * (1 - amount) + sum / total * amount;
}

const data = Buffer.alloc(COUNT * COUNT * 2);
for (let row = 0; row < COUNT; ++row) {
	for (let column = 0; column < COUNT; ++column) {
		const east = -SIDE / 2 + column * STEP;
		const north = SIDE / 2 - row * STEP;
		const level = Math.round(32768 + softHeight(east, north) * 100 / SCALE_Z * 128);
		data.writeUInt16LE(Math.max(0, Math.min(65535, level)), (row * COUNT + column) * 2);
	}
}
fs.writeFileSync(process.argv[2], data);
