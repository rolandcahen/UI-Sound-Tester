<?php
// Outil temporaire : révèle le chemin absolu de ce dossier sur le serveur, pour
// compléter AuthUserFile dans .htaccess. Déposez ce fichier à côté de .htaccess,
// visitez son URL une fois, notez le chemin affiché, PUIS SUPPRIMEZ-LE du serveur.
echo "Chemin absolu de ce dossier :<br>" . __DIR__ . "<br><br>";
echo "Chemin complet de .htpasswd à utiliser dans AuthUserFile :<br>" . __DIR__ . "/.htpasswd";
