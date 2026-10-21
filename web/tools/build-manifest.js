#!/usr/bin/env node
// Génère manifest.json pour une collection web, à partir du contenu réel de son
// dossier sons/ (scanné récursivement). Aucune dépendance (Node standard uniquement).
//
// Usage : node web/tools/build-manifest.js web/<collection-slug>
// À relancer après tout ajout/suppression de fichier son, avant de commit/push.

const fs = require('fs');
const path = require('path');

const AUDIO_EXTENSIONS = ['.wav', '.mp3', '.ogg', '.aiff', '.aif', '.flac', '.m4a'];

function isAudioFile(name) {
  return AUDIO_EXTENSIONS.includes(path.extname(name).toLowerCase());
}

// Un dossier "feuille" (sans sous-dossier) devient une entrée du manifeste, sous son
// chemin qualifié relatif à sons/ (ex: "A-SONS DE FEEDBACK/CLICK") — reproduit
// l'arborescence réelle plutôt que d'aplatir tout sous un seul niveau.
function collectLeafFolders(dirPath, relativePrefix, folders) {
  const entries = fs.readdirSync(dirPath, { withFileTypes: true });
  const subdirs = entries.filter((entry) => entry.isDirectory());

  if (subdirs.length === 0) {
    if (!relativePrefix) return; // sons/ lui-même sans sous-dossier : rien à indexer
    const files = entries
      .filter((entry) => entry.isFile() && isAudioFile(entry.name))
      .map((entry) => {
        const stat = fs.statSync(path.join(dirPath, entry.name));
        return { name: entry.name, size: stat.size, lastModified: stat.mtimeMs };
      })
      .sort((a, b) => a.name.localeCompare(b.name));
    folders[relativePrefix] = files;
    return;
  }

  subdirs.forEach((entry) => {
    const childRelative = relativePrefix ? relativePrefix + '/' + entry.name : entry.name;
    collectLeafFolders(path.join(dirPath, entry.name), childRelative, folders);
  });
}

function main() {
  const collectionDir = process.argv[2];
  if (!collectionDir) {
    console.error('Usage: node web/tools/build-manifest.js web/<collection-slug>');
    process.exit(1);
  }

  const sonsDir = path.join(collectionDir, 'sons');
  if (!fs.existsSync(sonsDir)) {
    console.error('Dossier introuvable : ' + sonsDir);
    process.exit(1);
  }

  const folders = {};
  collectLeafFolders(sonsDir, '', folders);

  const manifest = { generatedAt: new Date().toISOString(), folders };
  const outPath = path.join(collectionDir, 'manifest.json');
  fs.writeFileSync(outPath, JSON.stringify(manifest, null, 2) + '\n');

  const folderCount = Object.keys(folders).length;
  const totalFiles = Object.values(folders).reduce((sum, f) => sum + f.length, 0);
  console.log(`${outPath} écrit : ${folderCount} dossier(s), ${totalFiles} fichier(s) audio.`);
}

main();
