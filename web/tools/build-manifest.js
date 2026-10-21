#!/usr/bin/env node
// Génère manifest.json pour une collection web, à partir du contenu réel de son
// dossier de sons (scanné récursivement). Aucune dépendance (Node standard uniquement).
//
// Usage : node tools/build-manifest.js <collection-dir> [sous-dossier-sons] [fichier-sortie]
//   sous-dossier-sons : nom du sous-dossier à scanner, par défaut "sons". Permet de
//     générer un manifeste pointant vers une variante allégée (ex: "sons-mp3") sans
//     toucher au dossier "sons/" original — utile pour publier une version web plus
//     légère que la copie locale utilisée pour l'édition/écoute qualité.
//   fichier-sortie : nom du fichier manifeste écrit dans <collection-dir>, par défaut
//     "manifest.json". À changer si vous ne voulez pas écraser le manifeste par défaut
//     (ex: générer "manifest.mp3.json" à part, à renommer manifest.json seulement au
//     moment de l'envoi vers le serveur web).
// Le nom du sous-dossier scanné est embarqué dans le manifeste (champ "sonsFolder"),
// lu par engine/js/web-folder-access.js pour savoir où aller chercher les fichiers.
//
// À relancer après tout ajout/suppression/renommage de fichier son, avant publication.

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
  const sonsFolder = process.argv[3] || 'sons';
  const outputFilename = process.argv[4] || 'manifest.json';
  if (!collectionDir) {
    console.error('Usage: node tools/build-manifest.js <collection-dir> [sous-dossier-sons] [fichier-sortie]');
    process.exit(1);
  }

  const sonsDir = path.join(collectionDir, sonsFolder);
  if (!fs.existsSync(sonsDir)) {
    console.error('Dossier introuvable : ' + sonsDir);
    process.exit(1);
  }

  const folders = {};
  collectLeafFolders(sonsDir, '', folders);

  const manifest = { generatedAt: new Date().toISOString(), sonsFolder, folders };
  const outPath = path.join(collectionDir, outputFilename);
  fs.writeFileSync(outPath, JSON.stringify(manifest, null, 2) + '\n');

  const folderCount = Object.keys(folders).length;
  const totalFiles = Object.values(folders).reduce((sum, f) => sum + f.length, 0);
  console.log(`${outPath} écrit (sonsFolder: "${sonsFolder}") : ${folderCount} dossier(s), ${totalFiles} fichier(s) audio.`);
}

main();
