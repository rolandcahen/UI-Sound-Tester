// Format des clés localStorage, partagé entre page-renderer.js (lecture/écriture au fil
// de la session) et profile-store.js (export/import en masse vers un fichier de fiche).
//
// window.AppConfig.storageNamespace (optionnel) isole les choix d'une collection de ceux
// d'une autre : sans lui, deux collections servies depuis le même site (ou l'outil local
// rebasculé d'une collection à l'autre) partageraient les mêmes clés, et un dossier ou un
// fichier mémorisé pour l'une écraserait la config de l'autre. Lu à chaque appel, car
// ce fichier est chargé avant app-config.js.
window.StorageKeys = (function () {
  const FOLDER_PREFIX = 'folder:';
  const ASSIGN_PREFIX = 'assign:';
  const MODE_PREFIX = 'mode:';
  const DESCRIPTION_PREFIX = 'description:';

  function base() {
    const ns = window.AppConfig && window.AppConfig.storageNamespace;
    return ns ? 'ui-sound-tester:' + ns + ':' : 'ui-sound-tester:';
  }

  function folderKey(pageId, slotId) {
    return base() + FOLDER_PREFIX + pageId + ':' + slotId;
  }

  function assignKey(pageId, slotId) {
    return base() + ASSIGN_PREFIX + pageId + ':' + slotId;
  }

  function modeKey(pageId, slotId) {
    return base() + MODE_PREFIX + pageId + ':' + slotId;
  }

  function descriptionKey(pageId) {
    return base() + DESCRIPTION_PREFIX + pageId;
  }

  function lastProfileNameKey() {
    return base() + 'last-profile-name';
  }

  return { folderKey, assignKey, modeKey, descriptionKey, lastProfileNameKey };
})();
