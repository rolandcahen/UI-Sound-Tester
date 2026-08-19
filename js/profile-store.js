// Fiche de configuration : capture l'ensemble des assignations son/dossier par page et
// par slot, ainsi que les commentaires personnalisés par page (tout ce que
// page-renderer.js persiste déjà en localStorage) dans un fichier JSON nommé, pour
// pouvoir sauvegarder/partager/recharger un jeu de choix précis (ex: comparer plusieurs
// propositions envoyées à un commanditaire).
window.ProfileStore = (function () {
  function buildProfile(profileName, rootFolderName) {
    const assignments = [];
    window.PAGES.forEach((pageConfig) => {
      pageConfig.slots.forEach((slot) => {
        const file = localStorage.getItem(window.StorageKeys.assignKey(pageConfig.id, slot.id));
        if (!file) return;
        const folder = localStorage.getItem(window.StorageKeys.folderKey(pageConfig.id, slot.id))
          || slot.soundFolder
          || pageConfig.soundFolder;
        assignments.push({ pageId: pageConfig.id, slotId: slot.id, folder, file });
      });
    });

    const descriptions = [];
    window.PAGES.forEach((pageConfig) => {
      const text = localStorage.getItem(window.StorageKeys.descriptionKey(pageConfig.id));
      if (text !== null) descriptions.push({ pageId: pageConfig.id, text });
    });

    return {
      profileName: profileName || '',
      savedAt: new Date().toISOString(),
      rootFolderName: rootFolderName || null,
      assignments,
      descriptions,
    };
  }

  // Écrit les assignations et commentaires d'une fiche dans localStorage (pages/slots
  // inconnus ignorés, ex: fiche plus ancienne référençant une page renommée depuis).
  function applyProfile(profile) {
    (profile.assignments || []).forEach((entry) => {
      const pageConfig = window.PAGES.find((p) => p.id === entry.pageId);
      if (!pageConfig) return;
      const slot = pageConfig.slots.find((s) => s.id === entry.slotId);
      if (!slot) return;
      if (entry.folder) localStorage.setItem(window.StorageKeys.folderKey(pageConfig.id, slot.id), entry.folder);
      if (entry.file) localStorage.setItem(window.StorageKeys.assignKey(pageConfig.id, slot.id), entry.file);
    });
    (profile.descriptions || []).forEach((entry) => {
      const pageConfig = window.PAGES.find((p) => p.id === entry.pageId);
      if (!pageConfig) return;
      localStorage.setItem(window.StorageKeys.descriptionKey(pageConfig.id), entry.text);
    });
  }

  async function saveToFile(profile) {
    const suggestedName = (profile.profileName || 'fiche-sons').trim().replace(/[^\w\-]+/g, '_') + '.json';
    const handle = await window.showSaveFilePicker({
      suggestedName,
      types: [{ description: 'Fiche de configuration JSON', accept: { 'application/json': ['.json'] } }],
    });
    const writable = await handle.createWritable();
    await writable.write(JSON.stringify(profile, null, 2));
    await writable.close();
    return handle;
  }

  async function loadFromFile() {
    const [handle] = await window.showOpenFilePicker({
      types: [{ description: 'Fiche de configuration JSON', accept: { 'application/json': ['.json'] } }],
      multiple: false,
    });
    const file = await handle.getFile();
    const text = await file.text();
    return JSON.parse(text);
  }

  return { buildProfile, applyProfile, saveToFile, loadFromFile };
})();
