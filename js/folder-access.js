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

  // Retourne le dossier enfant nommé `folderName`, ou null s'il n'existe pas
  // (les dossiers de sons pourront être créés/renommés après coup par l'utilisateur).
  async function getSubfolderHandle(rootHandle, folderName) {
    try {
      return await rootHandle.getDirectoryHandle(folderName, { create: false });
    } catch (err) {
      if (err.name === 'NotFoundError') return null;
      throw err;
    }
  }

  // Liste les fichiers audio d'un dossier, triés par nom.
  // Retourne [{ name, fileHandle, lastModified, size }]
  async function listAudioFiles(dirHandle) {
    const entries = [];
    for await (const [name, entryHandle] of dirHandle.entries()) {
      if (entryHandle.kind !== 'file' || !isAudioFile(name)) continue;
      const file = await entryHandle.getFile();
      entries.push({
        name,
        fileHandle: entryHandle,
        lastModified: file.lastModified,
        size: file.size,
      });
    }
    entries.sort((a, b) => a.name.localeCompare(b.name));
    return entries;
  }

  // Liste les sous-dossiers directs du dossier racine, triés par nom.
  // Sert à peupler le sélecteur "dossier de sons pour cette page" dans l'UI.
  async function listSubfolders(dirHandle) {
    const entries = [];
    for await (const [name, entryHandle] of dirHandle.entries()) {
      if (entryHandle.kind === 'directory') entries.push({ name });
    }
    entries.sort((a, b) => a.name.localeCompare(b.name));
    return entries;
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
