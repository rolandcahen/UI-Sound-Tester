// Modèle de données déclaratif : une entrée = une page/situation d'interaction.
// Collection "Sélection livraison Octobre 2026" (feedback-sounds-10-2026) : seules les
// pages dont les sons existent dans cette sélection. La config d'août (toutes les pages
// de la nomenclature) est archivée dans configs/feedback-sounds-2026/.
// Chaque slot hérite du soundFolder de la page, sauf s'il précise le sien.
//
// soundFolder est un chemin qualifié depuis le dossier racine unique choisi dans l'outil
// (ici __SELECTION_LIVRAISON_OCTOBRE, contenant "A-SONS DE FEEDBACK",
// "B-SONS D'IDENTITE ET CONTENU" et "DV_FONCTIONS"). Le premier segment de ce chemin sert
// aussi à grouper le menu par section (voir main.js).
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
    id: 'quiz-winfail',
    title: 'Quiz (WIN / FAIL)',
    description: "WIN — Réussite : bonne réponse au quiz multimédia, son joyeux de victoire. FAIL — Échec : mauvaise réponse au quiz multimédia, son dissonant d'échec.",
    template: 'binary-outcome',
    soundFolder: 'A-SONS DE FEEDBACK/WIN-FAIL', // WIN et FAIL réunis dans un seul dossier
    slots: [
      { id: 'win', label: 'WIN (bonne réponse)', trigger: 'onclick', mode: 'oneshot' },
      { id: 'fail', label: 'FAIL (mauvaise réponse)', trigger: 'onclick', mode: 'oneshot' },
    ],
  },
  {
    id: 'appui-long-hold',
    title: 'Appui long (HOLD)',
    description: "HOLD — Appui long : maintien du clic sur un bouton, son entretenu/itératif/bouclé tant que le doigt reste appuyé (~30 sec environ, reprise possible). START_HOLD au début de l'appui, END_HOLD au relâchement (des CLICK peuvent aussi être choisis via le sélecteur de dossier).",
    template: 'hold-button',
    soundFolder: 'A-SONS DE FEEDBACK/HOLD',
    slots: [
      { id: 'hold', label: 'HOLD (boucle tant que le bouton est maintenu)', trigger: 'whileclickon', mode: 'loop' },
      // ids click-on/click-off attendus par le template hold-button.js
      { id: 'click-on', label: "START_HOLD (au début de l'appui)", trigger: 'onclick', mode: 'oneshot' },
      { id: 'click-off', label: 'END_HOLD (au relâchement)', trigger: 'onmouseout', mode: 'oneshot' },
    ],
  },
  // --- Partie B : Sons d'identité et de contenu (A/AV/MM) ---
  {
    id: 'contenu-open-close',
    title: 'Début / Fin de contenu (OPEN/CLOSE)',
    description: "OPEN — Démarrage du contenu choisi : passage de l'accroche au contenu (ouverture d'un popup, zoom, contenu dynamique), plutôt AV/MM. CLOSE — Fin de contenu demandée par l'utilisateur (fermeture, inversée d'OPEN). Premier clic sur le bouton : OPEN. Clic suivant : CLOSE.",
    template: 'toggle-pair',
    contentPlayer: true,
    slots: [
      { id: 'open', label: 'OPEN (démarrage du contenu)', trigger: 'onclick', mode: 'oneshot', soundFolder: "B-SONS D'IDENTITE ET CONTENU/OPEN" },
      { id: 'close', label: 'CLOSE (fin de contenu, demandée)', trigger: 'onclick', mode: 'oneshot', soundFolder: "B-SONS D'IDENTITE ET CONTENU/CLOSE" },
    ],
  },
  {
    id: 'virgules-sonores',
    title: 'Virgules sonores (VIRG_C / VIRG_L)',
    description: 'Transitions entre deux séquences, ponctuation. VIRG_C — courte, 2 à 3 sec. VIRG_L — longue, 5 à 12 sec, interlude (partie active forte sans parole 4-8 sec).',
    template: 'multi-trigger',
    soundFolder: "B-SONS D'IDENTITE ET CONTENU/VIRGULE",
    contentPlayer: true,
    slots: [
      { id: 'virc', label: 'VIRG_C (courte, 2-3 sec)', trigger: 'onclick', mode: 'oneshot' },
      { id: 'virl', label: 'VIRG_L (longue, 5-12 sec)', trigger: 'onclick', mode: 'oneshot' },
    ],
  },
  // --- Fonctions du dispositif ---
  {
    id: 'fonctions-plus-moins-egal',
    title: 'Fonctions (PLUS / MOINS / EGAL)',
    description: 'PLUS, MOINS, EGAL — sons de fonction du dispositif. (Commentaire à compléter : contexte d\'usage.)',
    template: 'multi-trigger',
    soundFolder: 'DV_FONCTIONS',
    slots: [
      { id: 'plus', label: 'PLUS', trigger: 'onclick', mode: 'oneshot' },
      { id: 'moins', label: 'MOINS', trigger: 'onclick', mode: 'oneshot' },
      { id: 'egal', label: 'EGAL', trigger: 'onclick', mode: 'oneshot' },
    ],
  },
];
