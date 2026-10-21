// Petits utilitaires visuels partagés par les templates de démonstration.
window.UiUtils = (function () {
  // Flash bref (200ms par défaut) pour donner un retour visuel sur une action one-shot.
  function flashButton(el, duration) {
    el.classList.add('flash');
    setTimeout(() => el.classList.remove('flash'), duration || 200);
  }

  return { flashButton };
})();
