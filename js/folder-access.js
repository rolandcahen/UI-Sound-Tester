// Accès au système de fichiers local via File System Access API.
// Picker, permission, listing des sous-dossiers de sons, tout en file://.
window.FolderAccess = (function () {
  const ROOT_KEY = 'root';
  const AUDIO_EXTENSIONS = ['.wav', '.mp3', '.ogg', '.aiff', '.aif', '.flac', '.m4a'];

  function isAudioFile(name) {
    const lower = name.toLowerCase();
    return AUDIO_EXTENSIONS.some((ext) => lower.endsWith(ext));
  }

  async function pickRoot() {
    const handle = await window.showDirectoryPicker();
    await window.IdbStore.saveHandle(ROOT_KEY, handle);
    return handle;
  }

  async function restoreRoot() {
    return window.IdbStore.loadHandle(ROOT_KEY);
  }

  async function queryPermission(handle) {
    return handle.queryPermission({ mode: 'read' });
  }

  async function requestPermission(handle) {
    return handle.requestPermission({ mode: 'read' });
  }

  // Retourne le dossier désigné par `folderPath` (chemin qualifié depuis la racine,
  // ex: "A-SONS DE FEEDBACK/CLICK"), en enchaînant un niveau à la fois, ou null si un
  // niveau du chemin n'existe pas (les dossiers de sons pourront être créés/renommés
  // après coup par l'utilisateur).
  async function getSubfolderHandle(rootHandle, folderPath) {
    const segments = folderPath.split('/').filter(Boolean);
    let current = rootHandle;
    for (const segment of segments) {
      try {
        current = await current.getDirectoryHandle(segment, { create: false });
      } catch (err) {
        if (err.name === 'NotFoundError') return null;
        throw err;
      }
    }
    return current;
  }

  // Liste les fichiers audio d'un dossier, triés par nom.
  // Retourne [{ name, lastModified, size, getFile }] — getFile() est l'interface commune
  // avec la version web (js/web-folder-access.js), utilisée par audio-engine.js.
  async function listAudioFiles(dirHandle) {
    const entries = [];
    for await (const [name, entryHandle] of dirHandle.entries()) {
      if (entryHandle.kind !== 'file' || !isAudioFile(name)) continue;
      const file = await entryHandle.getFile();
      entries.push({
        name,
        lastModified: file.lastModified,
        size: file.size,
        getFile: () => entryHandle.getFile(),
      });
    }
    entries.sort((a, b) => a.name.localeCompare(b.name));
    return entries;
  }

  // Parcourt tout l'arbre sous `dirHandle` et ajoute à `results` le chemin qualifié de
  // chaque dossier "feuille" (sans sous-dossier — donc un vrai dossier de sons, pas un
  // niveau d'organisation intermédiaire comme "A-SONS DE FEEDBACK").
  async function collectLeafFolders(dirHandle, pathPrefix, results) {
    const subdirs = [];
    for await (const [name, entryHandle] of dirHandle.entries()) {
      if (entryHandle.kind === 'directory') subdirs.push([name, entryHandle]);
    }
    if (subdirs.length === 0) {
      if (pathPrefix) results.push(pathPrefix);
      return;
    }
    for (const [name, entryHandle] of subdirs) {
      const childPath = pathPrefix ? pathPrefix + '/' + name : name;
      await collectLeafFolders(entryHandle, childPath, results);
    }
  }

  // Liste tous les dossiers "feuilles" sous le dossier racine (chemins qualifiés,
  // ex: "A-SONS DE FEEDBACK/CLICK"), quel que soit leur niveau de profondeur — sert à
  // peupler le sélecteur "Dossier :" par slot dans l'UI.
  async function listSubfolders(rootHandle) {
    const results = [];
    await collectLeafFolders(rootHandle, '', results);
    results.sort((a, b) => a.localeCompare(b));
    return results.map((name) => ({ name }));
  }

  return {
    pickRoot,
    restoreRoot,
    queryPermission,
    requestPermission,
    getSubfolderHandle,
    listAudioFiles,
    listSubfolders,
  };
})();
