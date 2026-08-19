// Bootstrap : menu de navigation, choix/reconnexion du dossier racine, rafraîchissement.
(function () {
  const state = {
    rootHandle: null,
    currentController: null,
  };

  const menuEl = document.getElementById('page-menu');
  const pageRootEl = document.getElementById('page-root');
  const folderNameEl = document.getElementById('root-folder-name');
  const pickBtn = document.getElementById('pick-folder-btn');
  const refreshBtn = document.getElementById('refresh-btn');
  const permissionBtn = document.getElementById('permission-btn');
  const statusEl = document.getElementById('status-message');
  const profileNameInput = document.getElementById('profile-name-input');
  const saveProfileBtn = document.getElementById('save-profile-btn');
  const loadProfileBtn = document.getElementById('load-profile-btn');
  const LAST_PROFILE_NAME_KEY = 'ui-sound-tester:last-profile-name';

  function showError(err) {
    console.error(err);
    statusEl.textContent = 'Erreur : ' + (err && err.message ? err.message : String(err));
  }

  function clearStatus() {
    statusEl.textContent = '';
  }

  function buildMenu() {
    menuEl.innerHTML = '';
    window.PAGES.forEach((pageConfig, index) => {
      const btn = document.createElement('button');
      btn.type = 'button';
      btn.className = 'menu-item';
      btn.textContent = pageConfig.title;
      btn.addEventListener('click', () => selectPage(index));
      menuEl.appendChild(btn);
    });
  }

  async function selectPage(index) {
    Array.from(menuEl.children).forEach((c, i) => c.classList.toggle('active', i === index));
    const pageConfig = window.PAGES[index];
    state.currentController = await window.PageRenderer.render(pageConfig, pageRootEl, state.rootHandle);
  }

  function activePageIndex() {
    const idx = Array.from(menuEl.children).findIndex((c) => c.classList.contains('active'));
    return idx === -1 ? 0 : idx;
  }

  function updateFolderLabel() {
    folderNameEl.textContent = state.rootHandle ? state.rootHandle.name : 'Aucun dossier sélectionné';
  }

  async function connectRoot(handle) {
    state.rootHandle = handle;
    updateFolderLabel();
    permissionBtn.hidden = true;
    await selectPage(activePageIndex());
  }

  pickBtn.addEventListener('click', async () => {
    clearStatus();
    try {
      const handle = await window.FolderAccess.pickRoot();
      await connectRoot(handle);
    } catch (err) {
      if (err.name !== 'AbortError') showError(err);
    }
  });

  permissionBtn.addEventListener('click', async () => {
    clearStatus();
    try {
      const stored = await window.FolderAccess.restoreRoot();
      if (!stored) return;
      const status = await window.FolderAccess.requestPermission(stored);
      if (status === 'granted') await connectRoot(stored);
    } catch (err) {
      showError(err);
    }
  });

  refreshBtn.addEventListener('click', async () => {
    clearStatus();
    try {
      if (state.currentController) await state.currentController.refreshFiles();
    } catch (err) {
      showError(err);
    }
  });

  saveProfileBtn.addEventListener('click', async () => {
    clearStatus();
    try {
      const name = profileNameInput.value.trim();
      localStorage.setItem(LAST_PROFILE_NAME_KEY, name);
      const rootFolderName = state.rootHandle ? state.rootHandle.name : null;
      const profile = window.ProfileStore.buildProfile(name, rootFolderName);
      await window.ProfileStore.saveToFile(profile);
    } catch (err) {
      if (err.name !== 'AbortError') showError(err);
    }
  });

  loadProfileBtn.addEventListener('click', async () => {
    clearStatus();
    try {
      const profile = await window.ProfileStore.loadFromFile();
      window.ProfileStore.applyProfile(profile);
      profileNameInput.value = profile.profileName || '';
      localStorage.setItem(LAST_PROFILE_NAME_KEY, profile.profileName || '');
      // Recharge la page affichée avec un contrôleur neuf, pour relire les assignations
      // qui viennent d'être importées (le contrôleur en mémoire ne les verrait pas sinon).
      await selectPage(activePageIndex());
    } catch (err) {
      if (err.name !== 'AbortError') showError(err);
    }
  });

  function applyAppTitle() {
    if (!window.AppConfig || !window.AppConfig.title) return;
    document.getElementById('app-title').textContent = window.AppConfig.title;
    document.title = window.AppConfig.title;
  }

  async function init() {
    try {
      applyAppTitle();
      profileNameInput.value = localStorage.getItem(LAST_PROFILE_NAME_KEY) || '';
      buildMenu();
      await selectPage(0);

      const stored = await window.FolderAccess.restoreRoot();
      if (!stored) return;
      const status = await window.FolderAccess.queryPermission(stored);
      if (status === 'granted') {
        await connectRoot(stored);
      } else {
        permissionBtn.hidden = false;
        folderNameEl.textContent = `Dossier "${stored.name}" (cliquez sur Reconnecter)`;
      }
    } catch (err) {
      showError(err);
    }
  }

  init();
})();
