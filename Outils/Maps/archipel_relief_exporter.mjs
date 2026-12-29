// Écrit le relief de l'archipel en 16 bits (1009 x 1009, X = est, Y = sud) : node archipel_relief_exporter.mjs archipel.r16
// Seulement pour repartir de zéro : ensuite, le relief se sculpte dans le niveau Unreal, qui fait foi.
import fs from 'node:fs';
import { height } from './archipel_relief.mjs';

const COUNT = 1009, SIDE = 10000; // points par côté, mètres
const SCALE_Z = 500;              // la même que dans creer_archipel.py : 65536 niveaux sur 2560 m
const data = Buffer.alloc(COUNT * COUNT * 2);
for (let row = 0; row < COUNT; ++row) {
	for (let column = 0; column < COUNT; ++column) {
		const east = -SIDE / 2 + column * SIDE / (COUNT - 1);
		const north = SIDE / 2 - row * SIDE / (COUNT - 1);
		const level = Math.round(32768 + height(east, north) * 100 / SCALE_Z * 128);
		data.writeUInt16LE(Math.max(0, Math.min(65535, level)), (row * COUNT + column) * 2);
	}
}
fs.writeFileSync(process.argv[2], data);
