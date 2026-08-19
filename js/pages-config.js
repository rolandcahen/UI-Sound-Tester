// Modèle de données déclaratif : une entrée = une page/situation d'interaction.
// Basé sur "Détails Sons d'interactions Août 2026" (section A - Sons de feedback).
// Chaque slot hérite du soundFolder de la page, sauf s'il précise le sien
// (nécessaire pour les pages qui combinent plusieurs dossiers réels, ex: WIN/FAIL).
// Pour ajouter une modalité future : ajouter une entrée ici (+ un nouveau template
// dans js/templates/ seulement si la forme d'interaction est vraiment inédite).
window.PAGES = [
  {
    id: 'bouton-click',
    title: 'Bouton (CLICK)',
    template: 'click-pair',
    soundFolder: 'CLICK',
    slots: [
      { id: 'click-on', label: 'CLICK-ON (au clic)', trigger: 'onclick', mode: 'oneshot' },
      { id: 'click-off', label: 'CLICK-OFF (au relâchement)', trigger: 'onmouseout', mode: 'oneshot' },
      { id: 'click-onoff', label: 'CLICK-ONOFF (bouton simple, un seul son)', trigger: 'onclick', mode: 'oneshot' },
    ],
  },
  {
    id: 'menu-deroulant',
    title: 'Menu déroulant (MENU)',
    template: 'dropdown-menu',
    soundFolder: 'MENU',
    slots: [
      { id: 'menu-on', label: 'MENU-ON (ouverture)', trigger: 'onclick', mode: 'oneshot' },
      { id: 'menu-off', label: 'MENU-OFF (fermeture)', trigger: 'onclick', mode: 'oneshot' },
      { id: 'menu-tick', label: "MENU_TICK (survol d'un item)", trigger: 'hover', mode: 'oneshot' },
    ],
  },
  {
    id: 'validation-yesno',
    title: 'Validation (YES / NO)',
    template: 'binary-outcome',
    soundFolder: 'YES-NO',
    slots: [
      { id: 'yes', label: 'YES (validation)', trigger: 'onclick', mode: 'oneshot' },
      { id: 'no', label: 'NO (refus)', trigger: 'onclick', mode: 'oneshot' },
    ],
  },
  {
    id: 'quiz-winfail',
    title: 'Quiz (WIN / FAIL)',
    template: 'binary-outcome',
    slots: [
      { id: 'win', label: 'WIN (bonne réponse)', trigger: 'onclick', mode: 'oneshot', soundFolder: 'WIN' },
      { id: 'fail', label: 'FAIL (mauvaise réponse)', trigger: 'onclick', mode: 'oneshot', soundFolder: 'FAIL' },
    ],
  },
  {
    id: 'annuler-cancel',
    title: 'Annuler (CANCEL)',
    template: 'single-trigger',
    soundFolder: 'CANCEL',
    slots: [
      { id: 'cancel', label: 'CANCEL (croix, annulation, fermeture)', trigger: 'onclick', mode: 'oneshot' },
    ],
  },
  {
    id: 'attente-wait',
    title: 'Attente (WAIT)',
    template: 'single-trigger',
    soundFolder: 'WAIT',
    slots: [
      { id: 'wait', label: 'WAIT (impulsions itératives, time out)', trigger: 'onclick', mode: 'loop' },
    ],
  },
  {
    id: 'appui-long-hold',
    title: 'Appui long (HOLD)',
    template: 'hold-button',
    soundFolder: 'HOLD',
    slots: [
      { id: 'hold', label: 'HOLD (boucle tant que le bouton est maintenu)', trigger: 'whileclickon', mode: 'loop' },
      { id: 'click-on', label: "CLICK-ON (au début de l'appui)", trigger: 'onclick', mode: 'oneshot', soundFolder: 'CLICK' },
      { id: 'click-off', label: 'CLICK-OFF (au relâchement)', trigger: 'onmouseout', mode: 'oneshot', soundFolder: 'CLICK' },
    ],
  },
  {
    id: 'alerte-prompt',
    title: 'Alerte visiteur (PROMPT)',
    template: 'single-trigger',
    soundFolder: 'PROMPT',
    icon: '📢', // événement sans interaction utilisateur : bouton icône plutôt que texte
    slots: [
      { id: 'prompt', label: "PROMPT (attire l'attention, trait rapide)", trigger: 'onclick', mode: 'oneshot' },
    ],
  },
  {
    id: 'erreur-error',
    title: 'Erreur dispositif (ERROR)',
    template: 'single-trigger',
    soundFolder: 'ERROR',
    icon: '⚠️', // événement sans interaction utilisateur : bouton icône plutôt que texte
    slots: [
      {
        id: 'error',
        label: 'ERROR (dispositif bloqué, watchdog)',
        trigger: 'onclick',
        mode: 'oneshot', // mode par défaut ; choix one-shot/bouclé exposé dans l'UI (allowModeChoice)
        allowModeChoice: true,
      },
    ],
  },
];
