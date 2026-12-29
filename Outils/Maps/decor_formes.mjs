// Formes du décor de l'archipel, créées pour le jeu (aucun modèle tiers). Mètres ; X = est, Y = haut, Z = sud (repère glTF).
// node decor_formes.mjs decor/   écrit un .glb par forme (il faut : npm i three)
import fs from 'node:fs';
import { pathToFileURL } from 'node:url';
import * as THREE from 'three';
import { mergeGeometries, mergeVertices } from 'three/addons/utils/BufferGeometryUtils.js';
import { noise } from './archipel_relief.mjs';

const TAU = Math.PI * 2;
const lerp = (a, b, t) => a + (b - a) * t;
const smooth = (a, b, v) => { const t = Math.min(1, Math.max(0, (v - a) / (b - a))); return t * t * (3 - 2 * t); };

/** Soude les points de même place, puis recalcule des normales douces. */
function finish(geometry) {
	for (const name of ['uv', 'normal']) geometry.deleteAttribute(name);
	const welded = mergeVertices(geometry, 0.01);
	welded.computeVertexNormals();
	return welded;
}

/** Aiguille : rocher dressé de 100 m de haut et environ 40 m de large, usé par la mer au pied, sommet bombé. Pied enfoui de 40 m. */
export function needle(seed) {
	const rings = 46, sides = 40, points = [], faces = [];
	const top = 100, foot = -40;
	for (let ring = 0; ring <= rings; ++ring) {
		const t = ring / rings, y = lerp(foot, top, t);
		let radius = 20 * (1 + 0.22 * noise(seed * 3.1, y / 26) + 0.10 * noise(seed * 5.7, y / 9));
		radius *= 1 - 0.20 * Math.exp(-(((y - 5) / 7) ** 2));                 // entaille des vagues
		radius *= 1 + 0.35 * smooth(0, -30, y);                              // socle
		const cap = Math.max(0, (t - 0.88) / 0.12); radius *= Math.sqrt(Math.max(0, 1 - cap ** 4 * 0.97)); // sommet presque plat
		const leanX = 7 * noise(seed * 9.3, y / 60), leanZ = 7 * noise(y / 60, seed * 4.1);
		for (let side = 0; side < sides; ++side) {
			const a = side / sides * TAU, c = Math.cos(a), s = Math.sin(a);
			let bump = 1 + 0.42 * noise(c * 1.3 + seed * 7, s * 1.3 + y / 70) + 0.14 * noise(c * 4 + seed, s * 4 + y / 16);
			bump += 0.035 * Math.sin(y / 2.6 + 3 * noise(c * 2, s * 2 + seed)); // couches
			points.push(c * radius * bump + leanX, y + 2.5 * noise(c * 2 + seed, s * 2) * cap, s * radius * bump + leanZ);
		}
	}
	for (let ring = 0; ring < rings; ++ring) for (let side = 0; side < sides; ++side) {
		const a = ring * sides + side, b = ring * sides + (side + 1) % sides, c = a + sides, d = b + sides;
		faces.push(a, c, b, b, c, d);
	}
	const last = points.length / 3; const y = top + 0.4;
	points.push(7 * noise(seed * 9.3, top / 60), y, 7 * noise(top / 60, seed * 4.1));
	for (let side = 0; side < sides; ++side) faces.push(rings * sides + side, last, rings * sides + (side + 1) % sides);
	const g = new THREE.BufferGeometry();
	g.setAttribute('position', new THREE.Float32BufferAttribute(points, 3)); g.setIndex(faces);
	return finish(g);
}

/** Arche naturelle : 200 m de large, passage d'environ 110 m de large et 100 m de haut. L'avion passe selon Z. */
export function arch(seed) {
	const along = 90, around = 28, points = [], faces = [];
	for (let i = 0; i <= along; ++i) {
		const t = i / along, a = Math.PI * lerp(-0.09, 1.09, t);
		const flat = Math.sign(Math.sin(a)) * Math.abs(Math.sin(a)) ** 0.8;
		const cx = -Math.cos(a) * 78 + 6 * noise(t * 4 + seed, 2), cy = flat * 118 - 2;
		const foot = 1 - smooth(-10, 75, cy), tangent = new THREE.Vector2(Math.sin(a) * 78, Math.cos(a) * 118).normalize();
		const size = lerp(17, 29, foot) * (1 + 0.25 * noise(t * 7 + seed * 3, 5));
		for (let j = 0; j < around; ++j) {
			const b = j / around * TAU, u = Math.cos(b), w = Math.sin(b);
			const bump = 1 + 0.30 * noise(u * 1.6 + seed + t * 9, w * 1.6 + t * 5) + 0.12 * noise(u * 4 + t * 26, w * 4 + seed);
			const radial = u * size * bump, depth = w * size * lerp(1.15, 1.5, foot) * bump;
			points.push(cx - tangent.y * radial, cy + tangent.x * radial + 0.9 * Math.sin(cy / 2.7), depth);
		}
	}
	for (let i = 0; i < along; ++i) for (let j = 0; j < around; ++j) {
		const a = i * around + j, b = i * around + (j + 1) % around, c = a + around, d = b + around;
		faces.push(a, b, c, b, d, c);
	}
	const g = new THREE.BufferGeometry();
	g.setAttribute('position', new THREE.Float32BufferAttribute(points, 3)); g.setIndex(faces);
	return finish(g);
}

/** Boule de feuillage irrégulière. */
function leaves(radius, x, y, z, seed) {
	const g = new THREE.IcosahedronGeometry(radius, 1), p = g.attributes.position;
	for (let i = 0; i < p.count; ++i) {
		const v = new THREE.Vector3().fromBufferAttribute(p, i), k = 1 + 0.22 * noise(v.x / radius * 2 + seed, (v.y + v.z) / radius * 2);
		p.setXYZ(i, v.x * k + x, v.y * k * 0.82 + y, v.z * k + z);
	}
	return finish(g);
}

/** Donne une couleur (linéaire) à tous les points d'une forme. */
function paint(geometry, r, g, b) {
	const plain = geometry.index ? geometry.toNonIndexed() : geometry, count = plain.attributes.position.count;
	plain.setAttribute('color', new THREE.Float32BufferAttribute(Array.from({ length: count * 3 }, (_, i) => [r, g, b][i % 3]), 3));
	return plain;
}
const TRUNK = [0.10, 0.055, 0.03];
const trunk = (radius, height) => paint(finish(new THREE.CylinderGeometry(radius * 0.7, radius, height, 6, 1, true).translate(0, height / 2 - 1, 0)), ...TRUNK);

export const roundTree = () => mergeGeometries([trunk(0.7, 7), ...[[5.4, 0, 9, 0, 1], [3.8, 3.6, 7, 1.4, 4], [3.6, -2.8, 6.6, -2.4, 7]].map(a => paint(leaves(...a), 0.075, 0.27, 0.045))]);
export const pine = () => mergeGeometries([trunk(0.6, 5), ...[[5.2, 9, 6.5], [4.1, 8, 11.5], [2.8, 7, 16.5]].map(([r, h, y]) => paint(finish(new THREE.ConeGeometry(r, h, 8, 1, false).translate(0, y, 0)), 0.035, 0.16, 0.05))]);

/** Palmier : tronc courbé et neuf palmes à deux faces. */
export function palm() {
	const parts = [];
	const curve = new THREE.CatmullRomCurve3([[0, -1, 0], [0.8, 5, 0], [2.4, 10, 0], [4.6, 14, 0]].map(p => new THREE.Vector3(...p)));
	parts.push(paint(finish(new THREE.TubeGeometry(curve, 6, 0.42, 6)), 0.22, 0.14, 0.08));
	for (let k = 0; k < 9; ++k) {
		const a = k / 9 * TAU + 0.2, points = [], faces = [];
		for (let i = 0; i <= 5; ++i) {
			const t = i / 5, out = 7.2 * t, y = 14 + 2.2 * t - 6.2 * t * t, half = 1.15 * Math.sin(Math.PI * Math.min(1, 0.12 + t * 0.88));
			for (const [side, drop] of [[-1, 0.5], [0, 0], [1, 0.5]]) {
				points.push(4.6 + Math.cos(a) * out - Math.sin(a) * half * side, y - drop * half, Math.sin(a) * out + Math.cos(a) * half * side);
			}
		}
		for (let i = 0; i < 5; ++i) for (const s of [0, 1]) {
			const q = i * 3 + s; faces.push(q, q + 3, q + 1, q + 1, q + 3, q + 4, q, q + 1, q + 3, q + 1, q + 4, q + 3);
		}
		const g = new THREE.BufferGeometry();
		g.setAttribute('position', new THREE.Float32BufferAttribute(points, 3)); g.setIndex(faces); g.computeVertexNormals();
		// Deux faces : normales vers le haut des deux côtés, sinon le dessous serait noir.
		const n = g.attributes.normal; for (let i = 0; i < n.count; ++i) n.setXYZ(i, 0, 1, 0);
		parts.push(paint(g, 0.11, 0.32, 0.05));
	}
	return mergeGeometries(parts);
}

/** Épave d'un porte-avions : coque effilée le long de X, pont, tour, couples nus à la poupe cassée. Environ 460 m. */
export function wreck() {
	const parts = [], box = (w, h, d, x, y, z, rx = 0, ry = 0, rz = 0) => {
		const g = new THREE.BoxGeometry(w, h, d); g.deleteAttribute('uv');
		parts.push(g.applyMatrix4(new THREE.Matrix4().compose(new THREE.Vector3(x, y, z), new THREE.Quaternion().setFromEuler(new THREE.Euler(rx, ry, rz)), new THREE.Vector3(1, 1, 1))));
	};
	// Coque : profil en U qui se resserre vers la proue (X négatif).
	const width = t => 40 * Math.min(1, 0.04 + 1.25 * Math.sqrt(Math.max(0, t) * 1.3)), points = [], faces = [], rows = 40, cols = 12;
	for (let i = 0; i <= rows; ++i) for (let j = 0; j <= cols; ++j) {
		const t = i / rows, a = lerp(-1, 1, j / cols), w = width(t), rise = 14 * (1 - t) ** 3;
		const x = -230 + 330 * t - (1 - t) ** 4 * 26 * (1 - Math.abs(a)) * -1;
		points.push(x, 34 + rise - 62 * Math.sqrt(Math.max(0, 1 - Math.abs(a) ** 3.2)), w * a);
	}
	for (let i = 0; i < rows; ++i) for (let j = 0; j < cols; ++j) {
		const a = i * (cols + 1) + j, b = a + 1, c = a + cols + 1, d = c + 1;
		if (noise(i / 3.1, j / 2.3 + 9) > 0.62) continue;                      // trous dans la tôle
		faces.push(a, b, c, b, d, c, a, c, b, b, c, d);
	}
	const hull = new THREE.BufferGeometry(); hull.setAttribute('position', new THREE.Float32BufferAttribute(points, 3)); hull.setIndex(faces);
	parts.push(hull.toNonIndexed()); parts.at(-1).computeVertexNormals();
	// Pont d'envol en plaques, un peu décalées.
	for (let i = 0; i < 9; ++i) if (i !== 6) box(34, 4, i < 1 ? 48 : 92, -190 + i * 35, 39 + 1.6 * noise(i, 3), i < 1 ? 0 : 4, 0.03 * noise(i, 7), 0, 0.03 * noise(i, 1));
	box(120, 4, 40, 40, 38, -48, 0.12, 0.13);
	// Tour, passerelle, cheminée, mâts, radar.
	box(70, 30, 20, 0, 56, 34); box(48, 16, 24, -4, 79, 34); box(26, 14, 18, -8, 94, 34, 0, 0, 0.05); box(14, 34, 14, 26, 84, 34, 0, 0, -0.14);
	box(3, 46, 3, -10, 122, 34, 0, 0, 0.1); box(26, 2, 2, -12, 132, 34, 0.2, 0.4, 0.1); box(2, 30, 2, 14, 108, 34, 0, 0, -0.2); box(18, 10, 2, 0, 112, 34, 0, 0.6, 0.1);
	// Poupe cassée : les couples de la coque, de plus en plus bas.
	for (let i = 0; i < 8; ++i) {
		const x = 118 + i * 19, drop = i * 5.5, half = 38 - i * 1.6;
		for (const side of [-1, 1]) { box(5, 62, 4, x, 4 - drop, side * half, side * 0.12, 0, 0.05 * i); box(4, 4, 22, x, 35 - drop, side * (half - 8), side * 0.5); }
	}
	for (const side of [-1, 1]) box(150, 4, 4, 180, 6, side * 35, 0, side * 0.04, -0.28);
	return mergeGeometries(parts.map(g => { const h = g.index ? g.toNonIndexed() : g; h.deleteAttribute('uv'); return h; }));
}

/** Toutes les formes, par nom de fichier. */
export const SHAPES = {
	Aiguille_1: () => needle(1.3), Aiguille_2: () => needle(4.7), Aiguille_3: () => needle(8.2), Aiguille_4: () => needle(12.9),
	Arche_1: () => arch(2.4), Arche_2: () => arch(6.1),
	Arbre_Rond: roundTree, Sapin: pine, Palmier: palm, Epave: wreck,
};

/** Un seul maillage dans un fichier glTF binaire. */
export function toGlb(name, geometry) {
	const position = geometry.attributes.position.array, normal = geometry.attributes.normal.array;
	const index = geometry.index ? Uint32Array.from(geometry.index.array) : Uint32Array.from({ length: position.length / 3 }, (_, i) => i);
	geometry.computeBoundingBox();
	const color = geometry.attributes.color?.array;
	const buffers = [Buffer.from(new Float32Array(position).buffer), Buffer.from(new Float32Array(normal).buffer), Buffer.from(index.buffer)];
	if (color) buffers.push(Buffer.from(new Float32Array(color).buffer));
	let offset = 0;
	const views = buffers.map((b, i) => { const v = { buffer: 0, byteOffset: offset, byteLength: b.length, target: i === 2 ? 34963 : 34962 }; offset += b.length; return v; });
	let json = JSON.stringify({
		asset: { version: '2.0' }, scene: 0, scenes: [{ nodes: [0] }], nodes: [{ name, mesh: 0 }],
		materials: [{ name: 'Provisoire', doubleSided: false }],
		meshes: [{ name, primitives: [{ attributes: { POSITION: 0, NORMAL: 1, ...(color && { COLOR_0: 3 }) }, indices: 2, material: 0 }] }], buffers: [{ byteLength: offset }], bufferViews: views,
		accessors: [
			{ bufferView: 0, componentType: 5126, count: position.length / 3, type: 'VEC3', min: geometry.boundingBox.min.toArray(), max: geometry.boundingBox.max.toArray() },
			{ bufferView: 1, componentType: 5126, count: normal.length / 3, type: 'VEC3' },
			{ bufferView: 2, componentType: 5125, count: index.length, type: 'SCALAR' },
			...(color ? [{ bufferView: 3, componentType: 5126, count: color.length / 3, type: 'VEC3' }] : [])],
	});
	json = json.padEnd(Math.ceil(json.length / 4) * 4);
	const head = (length, type) => { const b = Buffer.alloc(8); b.writeUInt32LE(length, 0); b.writeUInt32LE(type, 4); return b; };
	const body = Buffer.concat([head(json.length, 0x4E4F534A), Buffer.from(json), head(offset, 0x004E4942), ...buffers]);
	const file = Buffer.alloc(12); file.writeUInt32LE(0x46546C67, 0); file.writeUInt32LE(2, 4); file.writeUInt32LE(12 + body.length, 8);
	return Buffer.concat([file, body]);
}

if (typeof process !== 'undefined' && process.argv[2] && import.meta.url === pathToFileURL(process.argv[1]).href) {
	for (const [name, make] of Object.entries(SHAPES)) {
		const geometry = make();
		fs.writeFileSync(`${process.argv[2]}/${name}.glb`, toGlb(name, geometry));
		console.log(name, (geometry.index ? geometry.index.count : geometry.attributes.position.count) / 3, 'triangles', geometry.boundingBox.min.toArray().map(Math.round), geometry.boundingBox.max.toArray().map(Math.round));
	}
}
