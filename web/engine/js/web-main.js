// Bootstrap de la version web : pas de sélection de dossier (le manifeste + les sons
// sont hébergés à côté de la page), menu de navigation identique à l'outil local.
(function () {
  const state = {
    manifest: null,
    currentController: null,
  };

  const menuEl = document.getElementById('page-menu');
  const pageRootEl = document.getElementById('page-root');
  const statusEl = document.getElementById('status-message');
  const profileNameInput = document.getElementById('profile-name-input');
  const saveProfileBtn = document.getElementById('save-profile-btn');
  const loadProfileBtn = document.getElementById('load-profile-btn');
  const stopAllBtn = document.getElementById('stop-all-btn');
  const soundsUpdatedAtEl = document.getElementById('sounds-updated-at');
  const LAST_PROFILE_NAME_KEY = window.StorageKeys.lastProfileNameKey();

  function showError(err) {
    console.error(err);
    statusEl.textContent = 'Erreur : ' + (err && err.message ? err.message : String(err));
  }

  function clearStatus() {
    statusEl.textContent = '';
  }

  function applyAppTitle() {
    if (!window.AppConfig || !window.AppConfig.title) return;
    document.getElementById('app-title').textContent = window.AppConfig.title;
    document.title = window.AppConfig.title;
  }

  // Date du fichier son le plus récent du manifeste (tous dossiers confondus) — repère
  // rapide pour savoir si la page a bien été republiée après un ajout/remplacement de
  // sons, sans avoir à comparer les dossiers à la main.
  function applySoundsUpdatedAt() {
    if (!soundsUpdatedAtEl) return;
    let latest = 0;
    Object.values((state.manifest && state.manifest.folders) || {}).forEach((files) => {
      files.forEach((f) => { if (f.lastModified > latest) latest = f.lastModified; });
    });
    soundsUpdatedAtEl.textContent = latest
      ? 'Sons à jour au ' + new Date(latest).toLocaleDateString('fr-FR')
      : '';
  }

  // Section d'une page = premier segment du chemin de son soundFolder (page ou, à
  // défaut, premier slot) — jamais un champ séparé, donc toujours en phase avec la
  // vraie arborescence de dossiers du manifeste.
  function pageSection(pageConfig) {
    const folder = pageConfig.soundFolder || (pageConfig.slots[0] && pageConfig.slots[0].soundFolder) || '';
    return folder.split('/')[0];
  }

  function buildMenu() {
    menuEl.innerHTML = '';
    let lastSection = null;
    window.PAGES.forEach((pageConfig, index) => {
      const section = pageSection(pageConfig);
      if (section && section !== lastSection) {
        const heading = document.createElement('div');
        heading.className = 'menu-section-title';
        heading.textContent = section;
        menuEl.appendChild(heading);
        lastSection = section;
      }
      const btn = document.createElement('button');
      btn.type = 'button';
      btn.className = 'menu-item';
      btn.textContent = pageConfig.title;
      btn.dataset.pageIndex = String(index);
      btn.addEventListener('click', () => selectPage(index));
      menuEl.appendChild(btn);
    });
  }

  async function selectPage(index) {
    Array.from(menuEl.querySelectorAll('.menu-item')).forEach((c) => {
      c.classList.toggle('active', Number(c.dataset.pageIndex) === index);
    });
    const pageConfig = window.PAGES[index];
    state.currentController = await window.PageRenderer.render(pageConfig, pageRootEl, state.manifest);
  }

  function activePageIndex() {
    const activeBtn = menuEl.querySelector('.menu-item.active');
    return activeBtn ? Number(activeBtn.dataset.pageIndex) : 0;
  }

  // Les fiches (js/profile-store.js) reposent sur showSaveFilePicker/showOpenFilePicker,
  // absents de Safari/Firefox : on désactive juste les boutons plutôt que de bloquer.
  function setupProfileButtons() {
    const supported = typeof window.showSaveFilePicker === 'function' && typeof window.showOpenFilePicker === 'function';
    if (!supported) {
      saveProfileBtn.disabled = true;
      loadProfileBtn.disabled = true;
      saveProfileBtn.title = 'Non disponible dans ce navigateur (nécessite Chrome ou Edge)';
      loadProfileBtn.title = saveProfileBtn.title;
      return;
    }

    profileNameInput.value = localStorage.getItem(LAST_PROFILE_NAME_KEY) || '';

    saveProfileBtn.addEventListener('click', async () => {
      clearStatus();
      try {
        const name = profileNameInput.value.trim();
        localStorage.setItem(LAST_PROFILE_NAME_KEY, name);
        const profile = window.ProfileStore.buildProfile(name, window.AppConfig && window.AppConfig.title);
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
        await selectPage(activePageIndex());
      } catch (err) {
        if (err.name !== 'AbortError') showError(err);
      }
    });
  }

  async function init() {
    try {
      applyAppTitle();
      stopAllBtn.addEventListener('click', () => window.AudioEngine.stopAll());
      setupProfileButtons();
      buildMenu();
      state.manifest = await window.FolderAccess.loadManifest('manifest.json');
      applySoundsUpdatedAt();
      await selectPage(0);
    } catch (err) {
      showError(err);
    }
  }

  init();
})();
