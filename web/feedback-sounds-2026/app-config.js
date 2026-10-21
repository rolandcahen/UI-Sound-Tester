// Identité du projet actif (celui chargé par défaut, sans étape de sélection).
// Pour démarrer un nouveau projet : dupliquer tout le dossier et éditer ce fichier
// + js/pages-config.js. Voir la section "Adapter ce testeur à un nouveau projet" du README.
window.AppConfig = {
  title: "Testeur de sons d'interaction — Roland Cahen PDL 2026-27",
  subtitle: 'Détails Sons d\'interactions Août 2026',
  storageNamespace: '',  // vide = clés d'origine, pour garder les choix déjà faits en août
};

// Exemples de contenu proposés dans le lecteur de la partie B (sons d'identité/contenu),
// en plus du glisser-déposer. Vide pour l'instant — ajoutez des entrées du type
// { label: "Nom affiché", url: "chemin/ou/URL/du/fichier", type: "audio" | "video" }
// sans avoir à toucher au reste du code.
window.ContentPlayerExamples = [];
