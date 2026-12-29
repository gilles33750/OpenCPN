MISE À JOUR OPENCPN CUSTOM — WINDOWS x86
=========================================

Ce paquet met à jour exclusivement la version Custom indiquée dans
update-manifest.json. Il ne contient pas un nouvel installateur.
La branche officielle et les autres versions sont refusées par contrôle SHA256.

1. Fermez OpenCPN (y compris une éventuelle instance officielle).
2. Décompressez l'archive entière dans un dossier de votre choix.
3. Double-cliquez sur Mettre-a-jour.cmd.
4. Sélectionnez opencpn.exe dans le dossier de l'installation Custom.
   Si le chemin est inconnu, faites clic droit sur le raccourci habituel
   > Propriétés > Cible.
5. Vérifiez le chemin affiché et confirmez par OUI.
6. Relancez OpenCPN Custom avec le raccourci habituel.

Si le dossier est protégé par Windows, fermez la fenêtre, puis lancez
le fichier CMD par clic droit > Exécuter en tant qu'administrateur.
Le script ne modifie pas la politique PowerShell de l'ordinateur.

RETOUR EN ARRIÈRE
=================
Gardez cette archive et les fichiers .bak créés dans le dossier Custom.
Fermez OpenCPN puis double-cliquez sur Restaurer-version-precedente.cmd.
Sélectionnez le même exécutable. Seule une sauvegarde correspondant à
l'empreinte exacte de la version précédente peut être restaurée.

Le script ne modifie ni les données utilisateur, ni le raccourci, ni le
registre, ni les plugins, ni les cartes. Seul opencpn.exe est remplacé
(avec sauvegarde du fichier remplacé).
Pour une version autre que celle indiquée, utilisez le paquet adapté.
