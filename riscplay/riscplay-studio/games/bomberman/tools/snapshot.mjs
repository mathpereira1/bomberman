// Roda o firmware no emulador do professor (dist/core.js) sem navegador,
// apertando botoes conforme um roteiro, e salva quadros em PPM.
// Uso: node snapshot.mjs <pacote.json> <saida_dir> "<roteiro>"
// Roteiro: "frames:botoes,..."  ex: "60:,5:X,200:,60:RIGHT,1:X,90:@shot"
//   botoes: UP DOWN LEFT RIGHT X CIRCLE SQUARE TRIANGLE (separados por +)
//   @nome  salva build/nome.ppm ao fim do trecho
import fs from 'node:fs';
import path from 'node:path';
import {pathToFileURL} from 'node:url';
const [pkgFile, outDir, script] = process.argv.slice(2);
const core = await import(pathToFileURL(path.resolve(path.dirname(new URL(import.meta.url).pathname.replace(/^\/(\w:)/, '$1')), '../../../dist/core.js')).href);
const {Riscplay, decodePackage, CPU_HZ} = core;
const data = JSON.parse(fs.readFileSync(pkgFile, 'utf8'));
const vm = new Riscplay(decodePackage(Array.isArray(data) ? data : data.package));
const BIT = {UP: 4, RIGHT: 5, DOWN: 6, LEFT: 7, TRIANGLE: 12, CIRCLE: 13, X: 14, SQUARE: 15};
function save(name) {
  const rgba = vm.framebuffer(), rgb = Buffer.alloc(320 * 180 * 3);
  for (let j = 0; j < 57600; j++) { rgb[j*3] = rgba[j*4]; rgb[j*3+1] = rgba[j*4+1]; rgb[j*3+2] = rgba[j*4+2]; }
  fs.writeFileSync(path.join(outDir, name + '.ppm'), Buffer.concat([Buffer.from('P6\n320 180\n255\n'), rgb]));
  console.log('quadro salvo:', name, '| tempo virtual', (vm.cycles / CPU_HZ).toFixed(2) + 's', '| quadros PPU', vm.frames);
}
for (const step of script.split(',')) {
  const [n, spec = ''] = step.split(':');
  let mask = 0, shot = null;
  for (const t of spec.split('+').filter(Boolean)) t.startsWith('@') ? (shot = t.slice(1)) : (mask |= 1 << BIT[t]);
  vm.buttons = mask;
  const end = vm.cycles + (+n) * CPU_HZ / 60;
  while (vm.cycles < end) vm.runUntil(Math.min(end, vm.cycles + CPU_HZ / 60));
  if (vm.fault) { console.error('FALHA', vm.fault); process.exit(1); }
  if (shot) save(shot);
}
