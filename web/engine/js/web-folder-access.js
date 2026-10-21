// Équivalent web de js/folder-access.js : même nom global (window.FolderAccess) et même
// forme de retour pour que js/page-renderer.js soit partagé sans modification. Au lieu
// d'un FileSystemDirectoryHandle local, s'appuie sur un manifest.json récupéré par
// fetch() (généré par web/tools/build-manifest.js), et sur des URLs relatives pour lire
// les fichiers audio hébergés à côté de la page.
window.FolderAccess = (function () {
  // cache: 'no-store' — sans ça, un navigateur qui a déjà visité la page garde le
  // manifest.json d'une visite précédente (cache heuristique du navigateur, en l'absence
  // d'en-tête Cache-Control côté serveur) et ne revoit jamais les sons ajoutés/renommés
  // depuis, même après un rechargement normal de la page.
  async function loadManifest(manifestUrl) {
    const res = await fetch(manifestUrl, { cache: 'no-store' });
    if (!res.ok) throw new Error('Impossible de charger ' + manifestUrl + ' (' + res.status + ')');
    return res.json();
  }

  // "rootHandle" ici est directement l'objet manifeste { sonsFolder, folders: { cheminQualifié: [...] } }.
  // cheminQualifié reproduit l'arborescence réelle sous sonsFolder, ex: "A-SONS DE FEEDBACK/CLICK".
  async function getSubfolderHandle(manifest, folderName) {
    const files = manifest.folders && manifest.folders[folderName];
    if (!files) return null;
    return { folderName, files, sonsFolder: manifest.sonsFolder || 'sons' };
  }

  // folderRef = { folderName, files, sonsFolder } fourni par getSubfolderHandle ci-dessus.
  async function listAudioFiles(folderRef) {
    // Encode chaque segment du chemin séparément (pas le chemin qualifié entier d'un
    // coup) pour que les "/" restent des séparateurs de dossier dans l'URL.
    const folderPath = folderRef.folderName.split('/').map(encodeURIComponent).join('/');
    const sonsFolder = folderRef.sonsFolder || 'sons';
    const entries = (folderRef.files || []).map((f) => ({
      name: f.name,
      lastModified: f.lastModified || 0,
      size: f.size || 0,
      getFile: async () => {
        const url = sonsFolder + '/' + folderPath + '/' + encodeURIComponent(f.name);
        const res = await fetch(url);
        if (!res.ok) throw new Error('Impossible de charger ' + url + ' (' + res.status + ')');
        return res.blob();
      },
    }));
    entries.sort((a, b) => a.name.localeCompare(b.name));
    return entries;
  }

  async function listSubfolders(manifest) {
    const names = Object.keys(manifest.folders || {});
    names.sort((a, b) => a.localeCompare(b));
    return names.map((name) => ({ name }));
  }

  return { loadManifest, getSubfolderHandle, listAudioFiles, listSubfolders };
})();
