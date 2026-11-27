'use strict';
const fs = require('fs');
const path = require('path');

const key = file => process.platform === 'win32' ? path.resolve(file).toLowerCase() : path.resolve(file);
function inspect(file, { allowHardlinks = false } = {}) {
  const absolute = path.resolve(file);
  if (process.platform === 'win32') {
    const components = absolute.slice(path.parse(absolute).root.length).split(path.sep);
    if (components.some(part => /[<>:"|?*\x00-\x1f]/.test(part) || /[. ]$/.test(part)
        || /^(con|prn|aux|nul|com[1-9]|lpt[1-9])(?:\.|$)/i.test(part))) {
      throw new Error(`ambiguous Windows path: ${absolute}`);
    }
  }
  let leaf = null;
  for (let current = absolute;; current = path.dirname(current)) {
    let stat;
    try { stat = fs.lstatSync(current); } catch (error) { if (error.code !== 'ENOENT') throw error; }
    if (stat) {
      if (stat.isSymbolicLink() || key(fs.realpathSync.native(current)) !== key(current)) throw new Error(`redirected path: ${current}`);
      if (current !== absolute && !stat.isDirectory()) throw new Error(`non-directory ancestor: ${current}`);
      if (current === absolute) leaf = stat;
      if (stat.isFile() && stat.nlink !== 1 && !allowHardlinks) throw new Error(`multiply linked file: ${current}`);
    }
    if (path.dirname(current) === current) break;
  }
  return leaf;
}
function disjoint(...files) {
  const names = files.map(key);
  for (let i = 0; i < names.length; i++) for (let j = i + 1; j < names.length; j++) {
    if (names[i] === names[j] || names[i].startsWith(names[j] + path.sep) || names[j].startsWith(names[i] + path.sep)) {
      throw new Error('input/output paths overlap');
    }
  }
}
function directory(file) {
  const stat = inspect(file);
  if (stat) { if (!stat.isDirectory()) throw new Error(`not a directory: ${file}`); return; }
  directory(path.dirname(path.resolve(file)));
  fs.mkdirSync(file); // Exclusive, never merge with a directory appearing after inspection.
}
function regular(file, options) {
  const stat = inspect(file, options);
  if (!stat || !stat.isFile()) throw new Error(`not a regular file: ${file}`);
  return stat;
}
module.exports = { inspect, disjoint, directory, regular };
