// Registre de templates + contrôleur générique liant une page à ses dossiers de sons.
// Chaque slot peut avoir son propre dossier (ex: page Quiz = slot "win" -> dossier WIN,
// slot "fail" -> dossier FAIL), avec le dossier de la page comme valeur par défaut.
// Le dossier choisi ET le fichier assigné par slot sont persistés en localStorage
// (via window.StorageKeys), donc ils survivent à la navigation entre pages et aux
// rechargements de l'application — et peuvent être exportés/importés par profile-store.js.
window.PageRenderer = (function () {
  const templateRegistry = {};

  function registerTemplate(name, renderFn) {
    templateRegistry[name] = renderFn;
  }

  function resolveFolderName(pageConfig, slot) {
    return localStorage.getItem(window.StorageKeys.folderKey(pageConfig.id, slot.id)) || slot.soundFolder || pageConfig.soundFolder;
  }

  function createSlotController(pageConfig) {
    let currentRootHandle = null;
    let subfolderNames = []; // sous-dossiers du dossier racine, pour peupler les sélecteurs
    const slotContainers = {}; // slotId -> conteneur DOM
    const slotState = {}; // slotId -> { files, assignedName, assignedBuffer }

    pageConfig.slots.forEach((slot) => {
      const assignedName = localStorage.getItem(window.StorageKeys.assignKey(pageConfig.id, slot.id)) || null;
      slotState[slot.id] = { files: [], assignedName, assignedBuffer: null };
    });

    function cacheKeyFor(slot, fileEntry) {
      return resolveFolderName(pageConfig, slot) + '/' + fileEntry.name;
    }

    async function loadFolder(rootHandle) {
      currentRootHandle = rootHandle;
      subfolderNames = rootHandle
        ? (await window.FolderAccess.listSubfolders(rootHandle)).map((s) => s.name)
        : [];
      await refreshFiles();
    }

    async function refreshFiles() {
      for (const slot of pageConfig.slots) {
        await refreshSlotFiles(slot);
      }
    }

    async function refreshSlotFiles(slot) {
      const state = slotState[slot.id];
      const folderName = resolveFolderName(pageConfig, slot);
      const dirHandle = currentRootHandle
        ? await window.FolderAccess.getSubfolderHandle(currentRootHandle, folderName)
        : null;
      state.files = dirHandle ? await window.FolderAccess.listAudioFiles(dirHandle) : [];

      if (state.assignedName && !state.files.some((f) => f.name === state.assignedName)) {
        state.assignedName = null;
        state.assignedBuffer = null;
        localStorage.removeItem(window.StorageKeys.assignKey(pageConfig.id, slot.id));
      }
      if (state.assignedName) {
        const fileEntry = state.files.find((f) => f.name === state.assignedName);
        state.assignedBuffer = await window.AudioEngine.loadBuffer(cacheKeyFor(slot, fileEntry), fileEntry);
      }
      renderSlotList(slot);
    }

    // Change le dossier utilisé par un slot précis (choisi dans l'UI), persiste le choix.
    async function setFolder(slotId, name) {
      const slot = pageConfig.slots.find((s) => s.id === slotId);
      localStorage.setItem(window.StorageKeys.folderKey(pageConfig.id, slot.id), name);
      await refreshSlotFiles(slot);
    }

    function renderSlotList(slot) {
      const container = slotContainers[slot.id];
      if (!container) return;
      const state = slotState[slot.id];
      window.SoundSlotList.render(container, {
        slot,
        files: state.files,
        folderName: resolveFolderName(pageConfig, slot),
        folderOptions: subfolderNames,
        assignedName: state.assignedName,
        onFolderChange: async (name) => {
          await setFolder(slot.id, name);
        },
        onPreview: async (fileEntry) => {
          const buffer = await window.AudioEngine.loadBuffer(cacheKeyFor(slot, fileEntry), fileEntry);
          window.AudioEngine.preview(buffer);
        },
        onAssign: async (fileEntry) => {
          const buffer = await window.AudioEngine.loadBuffer(cacheKeyFor(slot, fileEntry), fileEntry);
          state.assignedName = fileEntry.name;
          state.assignedBuffer = buffer;
          localStorage.setItem(window.StorageKeys.assignKey(pageConfig.id, slot.id), fileEntry.name);
          renderSlotList(slot);
        },
      });
    }

    function mountSlotList(slotId, container) {
      slotContainers[slotId] = container;
      const slot = pageConfig.slots.find((s) => s.id === slotId);
      renderSlotList(slot);
    }

    function getBufferFn(slotId) {
      return () => (slotState[slotId] && slotState[slotId].assignedBuffer) || null;
    }

    return { loadFolder, refreshFiles, mountSlotList, getBufferFn, setFolder };
  }

  async function render(pageConfig, rootEl, rootFolderHandle) {
    rootEl.innerHTML = '';
    const templateFn = templateRegistry[pageConfig.template];
    if (!templateFn) {
      rootEl.textContent = 'Template inconnu : ' + pageConfig.template;
      return null;
    }
    const controller = createSlotController(pageConfig);
    templateFn(rootEl, pageConfig, controller);
    await controller.loadFolder(rootFolderHandle);
    return controller;
  }

  return { registerTemplate, render };
})();
