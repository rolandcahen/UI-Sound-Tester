// Identité du projet actif (celui chargé par défaut, sans étape de sélection).
// Les configs des autres collections sont archivées dans configs/<collection>/ : pour
// rebasculer l'outil local sur l'une d'elles, copier ses 2 fichiers ici (js/).
// Voir la section "Adapter ce testeur à un nouveau projet" du README.
window.AppConfig = {
  title: "Testeur de sons d'interaction — Roland Cahen PDL 2026-27",
  subtitle: 'Sélection livraison Octobre 2026',
  // Isole les choix mémorisés (dossiers, fichiers assignés, commentaires) de ceux des
  // autres collections — voir js/storage-keys.js.
  storageNamespace: 'feedback-sounds-10-2026',
};

// Exemples de contenu proposés dans le lecteur de la partie B (sons d'identité/contenu),
// en plus du glisser-déposer. Vide pour l'instant — ajoutez des entrées du type
// { label: "Nom affiché", url: "chemin/ou/URL/du/fichier", type: "audio" | "video" }
// sans avoir à toucher au reste du code.
window.ContentPlayerExamples = [];
