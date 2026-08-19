// Format des clés localStorage, partagé entre page-renderer.js (lecture/écriture au fil
// de la session) et profile-store.js (export/import en masse vers un fichier de fiche).
window.StorageKeys = (function () {
  const FOLDER_PREFIX = 'ui-sound-tester:folder:';
  const ASSIGN_PREFIX = 'ui-sound-tester:assign:';
  const MODE_PREFIX = 'ui-sound-tester:mode:';
  const DESCRIPTION_PREFIX = 'ui-sound-tester:description:';

  function folderKey(pageId, slotId) {
    return FOLDER_PREFIX + pageId + ':' + slotId;
  }

  function assignKey(pageId, slotId) {
    return ASSIGN_PREFIX + pageId + ':' + slotId;
  }

  function modeKey(pageId, slotId) {
    return MODE_PREFIX + pageId + ':' + slotId;
  }

  function descriptionKey(pageId) {
    return DESCRIPTION_PREFIX + pageId;
  }

  return { folderKey, assignKey, modeKey, descriptionKey };
})();
