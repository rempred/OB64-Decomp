'use strict';

const os = require('os');
const path = require('path');

function codexHome() {
  return path.resolve(process.env.CODEX_HOME || path.join(os.homedir(), '.codex'));
}

function projectsRoot() {
  return path.resolve(process.env.OB64_PROJECTS_ROOT || path.join(os.homedir(), 'Projects'));
}

function resolveLocalPath(value) {
  if (typeof value !== 'string') return value;
  const resolved = value
    .replace(/<CODEX_HOME>/g, codexHome())
    .replace(/<PROJECTS_ROOT>/g, projectsRoot());
  return resolved === value ? value : path.normalize(resolved);
}

function toPortablePath(value) {
  if (typeof value !== 'string') return value;
  const norm = (s) => path.resolve(s).replace(/\\/g, '/');
  const pairs = [
    [codexHome(), '<CODEX_HOME>'],
    [projectsRoot(), '<PROJECTS_ROOT>'],
  ];
  let out = value;
  for (const [root, token] of pairs) {
    const winRoot = path.resolve(root);
    const posixRoot = norm(root);
    const escapedWin = winRoot.replace(/[.*+?^${}()|[\]\\]/g, '\\$&');
    const escapedPosix = posixRoot.replace(/[.*+?^${}()|[\]\\]/g, '\\$&');
    out = out.replace(new RegExp(escapedWin, 'gi'), token);
    out = out.replace(new RegExp(escapedPosix, 'gi'), token);
  }
  return out;
}

module.exports = {
  codexHome,
  projectsRoot,
  resolveLocalPath,
  toPortablePath,
};
