// Modèle de données déclaratif : une entrée = une page/situation d'interaction.
// Basé sur "Détails Sons d'interaction Août 2026". Chaque slot hérite du soundFolder de
// la page, sauf s'il précise le sien (nécessaire pour les pages qui combinent plusieurs
// dossiers réels, ex: WIN/FAIL).
//
// soundFolder est un chemin qualifié depuis le dossier racine unique choisi dans l'outil
// (le dossier complet du projet, contenant lui-même "A-SONS DE FEEDBACK" et
// "B-SONS D'IDENTITE ET CONTENU"). Le premier segment de ce chemin sert aussi à grouper
// le menu par section (voir main.js) — pas de champ séparé, toujours en phase avec la
// vraie arborescence de dossiers.
//
// Pour ajouter une modalité future : ajouter une entrée ici (+ un nouveau template
// dans js/templates/ seulement si la forme d'interaction est vraiment inédite).
window.PAGES = [
  {
    id: 'bouton-click',
    title: 'Bouton (CLICK)',
    description: "CLICK-ON — Click sur bouton ou touch : impulsion discrète de feedback, à lancer au mouse-on. CLICK-OFF — Relâchement du click sur bouton ou de touche : impulsion discrète de relâchement, à lancer au mouse-off. CLICK-ONOFF est utilisé seul quand CLICK-OFF n'est pas déclenché séparément.",
    template: 'click-pair',
    soundFolder: 'A-SONS DE FEEDBACK/CLICK',
    slots: [
      { id: 'click-on', label: 'CLICK-ON (au clic)', trigger: 'onclick', mode: 'oneshot' },
      { id: 'click-off', label: 'CLICK-OFF (au relâchement)', trigger: 'onmouseout', mode: 'oneshot' },
      { id: 'click-onoff', label: 'CLICK-ONOFF (bouton simple, un seul son)', trigger: 'onclick', mode: 'oneshot' },
    ],
  },
  {
    id: 'menu-deroulant',
    title: 'Menu déroulant (MENU)',
    description: "MENU-ON — Ouverture menu : clicks successifs d'ouverture. MENU-OFF — Fermeture menu : clicks successifs inversés de fermeture du menu précédemment ouvert, disparition du menu. Les sons MENU_TICK sont déclenchés au survol (hover) de chaque item du menu.",
    template: 'dropdown-menu',
    soundFolder: 'A-SONS DE FEEDBACK/MENU',
    slots: [
      { id: 'menu-on', label: 'MENU-ON (ouverture)', trigger: 'onclick', mode: 'oneshot' },
      { id: 'menu-off', label: 'MENU-OFF (fermeture)', trigger: 'onclick', mode: 'oneshot' },
      { id: 'menu-tick', label: "MENU_TICK (survol d'un item)", trigger: 'hover', mode: 'oneshot' },
    ],
  },
  {
    id: 'validation-yesno',
    title: 'Validation (YES / NO)',
    description: 'YES — Simple validation : "oui", son tonique bref de validation. NO — Non/refus de validation : "non", son tonique inverse ou plus grave.',
    template: 'binary-outcome',
    soundFolder: 'A-SONS DE FEEDBACK/YES-NO',
    slots: [
      { id: 'yes', label: 'YES (validation)', trigger: 'onclick', mode: 'oneshot' },
      { id: 'no', label: 'NO (refus)', trigger: 'onclick', mode: 'oneshot' },
    ],
  },
  {
    id: 'quiz-winfail',
    title: 'Quiz (WIN / FAIL)',
    description: "WIN — Réussite : bonne réponse au quiz multimédia, son joyeux de victoire. FAIL — Échec : mauvaise réponse au quiz multimédia, son dissonant d'échec.",
    template: 'binary-outcome',
    slots: [
      { id: 'win', label: 'WIN (bonne réponse)', trigger: 'onclick', mode: 'oneshot', soundFolder: 'A-SONS DE FEEDBACK/WIN' },
      { id: 'fail', label: 'FAIL (mauvaise réponse)', trigger: 'onclick', mode: 'oneshot', soundFolder: 'A-SONS DE FEEDBACK/FAIL' },
    ],
  },
  {
    id: 'annuler-cancel',
    title: 'Annuler (CANCEL)',
    description: "CANCEL — Bouton croix : impulsion discrète de feedback d'annulation ou de fermeture de fenêtre, ou son d'effacement.",
    template: 'single-trigger',
    soundFolder: 'A-SONS DE FEEDBACK/CANCEL',
    slots: [
      { id: 'cancel', label: 'CANCEL (croix, annulation, fermeture)', trigger: 'onclick', mode: 'oneshot' },
    ],
  },
  {
    id: 'attente-wait',
    title: 'Attente (WAIT)',
    description: "WAIT — Attente d'une action de la machine, time out : impulsions itératives.",
    template: 'single-trigger',
    soundFolder: 'A-SONS DE FEEDBACK/WAIT',
    slots: [
      { id: 'wait', label: 'WAIT (impulsions itératives, time out)', trigger: 'onclick', mode: 'loop' },
    ],
  },
  {
    id: 'appui-long-hold',
    title: 'Appui long (HOLD)',
    description: "HOLD — Appui long : maintien du clic sur un bouton, son entretenu/itératif/bouclé tant que le doigt reste appuyé (~30 sec environ, reprise possible). Précédé d'un CLICK-ON (lancement simultané) et terminé par un CLICK-OFF (au relâchement).",
    template: 'hold-button',
    soundFolder: 'A-SONS DE FEEDBACK/HOLD',
    slots: [
      { id: 'hold', label: 'HOLD (boucle tant que le bouton est maintenu)', trigger: 'whileclickon', mode: 'loop' },
      { id: 'click-on', label: "CLICK-ON (au début de l'appui)", trigger: 'onclick', mode: 'oneshot', soundFolder: 'A-SONS DE FEEDBACK/CLICK' },
      { id: 'click-off', label: 'CLICK-OFF (au relâchement)', trigger: 'onmouseout', mode: 'oneshot', soundFolder: 'A-SONS DE FEEDBACK/CLICK' },
    ],
  },
  {
    id: 'alerte-prompt',
    title: 'Alerte visiteur (PROMPT)',
    description: "PROMPT — Attire l'attention du visiteur : trait rapide.",
    template: 'single-trigger',
    soundFolder: 'A-SONS DE FEEDBACK/PROMPT',
    icon: '📢', // événement sans interaction utilisateur : bouton icône plutôt que texte
    slots: [
      { id: 'prompt', label: "PROMPT (attire l'attention, trait rapide)", trigger: 'onclick', mode: 'oneshot' },
    ],
  },
  {
    id: 'erreur-error',
    title: 'Erreur dispositif (ERROR)',
    description: "ERROR — Dispositif bloqué : signale aux utilisateurs et aux responsables de la maintenance que le dispositif ne fonctionne plus. Déclenché par le watchdog tant que l'application n'est pas activée.",
    template: 'single-trigger',
    soundFolder: 'A-SONS DE FEEDBACK/ERROR',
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
  // --- Partie B : Sons d'identité et de contenu (A/AV/MM) ---
  {
    id: 'contenu-open-close',
    title: 'Début / Fin de contenu (OPEN/CLOSE/NEW/END)',
    description: "OPEN — Démarrage du contenu choisi : passage de l'accroche au contenu (ouverture d'un popup, zoom, contenu dynamique), plutôt AV/MM. CLOSE — Fin de contenu demandée par l'utilisateur (fermeture, inversée d'OPEN). NEW — Nouvel écran/séquence, pour les murmurants qui n'ont pas d'autre son de contenu. END — Fin de contenu, pour les murmurants. Premier clic sur un bouton : son de début (OPEN/NEW). Clic suivant : son de fin (CLOSE/END).",
    template: 'toggle-pair',
    contentPlayer: true,
    slots: [
      { id: 'open', label: 'OPEN (démarrage du contenu)', trigger: 'onclick', mode: 'oneshot', soundFolder: "B-SONS D'IDENTITE ET CONTENU/OPEN" },
      { id: 'close', label: 'CLOSE (fin de contenu, demandée)', trigger: 'onclick', mode: 'oneshot', soundFolder: "B-SONS D'IDENTITE ET CONTENU/CLOSE" },
      { id: 'new', label: 'NEW (nouvel écran, murmurants)', trigger: 'onclick', mode: 'oneshot', soundFolder: "B-SONS D'IDENTITE ET CONTENU/NEW" },
      { id: 'end', label: 'END (fin de contenu, murmurants)', trigger: 'onclick', mode: 'oneshot', soundFolder: "B-SONS D'IDENTITE ET CONTENU/END" },
    ],
  },
  {
    id: 'virgules-sonores',
    title: 'Virgules sonores (VIRC/VIRM/VIRL)',
    description: 'Transitions entre deux séquences, ponctuation. VIRC — courte, 2 à 3 sec. VIRM — moyenne, 3 à 7 sec (partie active forte sans parole 3-4 sec). VIRL — longue, 5 à 12 sec, interlude (partie active forte sans parole 4-8 sec).',
    template: 'multi-trigger',
    soundFolder: "B-SONS D'IDENTITE ET CONTENU/VIRGULE",
    contentPlayer: true,
    slots: [
      { id: 'virc', label: 'VIRC (courte, 2-3 sec)', trigger: 'onclick', mode: 'oneshot' },
      { id: 'virm', label: 'VIRM (moyenne, 3-7 sec)', trigger: 'onclick', mode: 'oneshot' },
      { id: 'virl', label: 'VIRL (longue, 5-12 sec)', trigger: 'onclick', mode: 'oneshot' },
    ],
  },
  {
    id: 'tapis-sonore',
    title: 'Tapis sonore (TAPIS)',
    description: "Tapis sonore continu, peut-être utilisé en INTRO ou en FOND avec ducking.",
    template: 'single-trigger',
    soundFolder: "B-SONS D'IDENTITE ET CONTENU/TAPIS",
    contentPlayer: true,
    slots: [
      { id: 'tapis', label: 'TAPIS (continu, clic pour démarrer/arrêter)', trigger: 'onclick', mode: 'loop' },
    ],
  },
];
