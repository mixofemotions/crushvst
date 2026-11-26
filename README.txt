CRUSHSTUDIO - plugin VST3 pour FL Studio (Windows)
===================================================
3 modules dans un seul plugin : CRUSH (crusher de voix), TUNE (correcteur de pitch), HEXD (bitcrush + glitch).

OBTENIR LE PLUGIN (sans rien installer)
1. Cree un compte gratuit sur github.com
2. Cree un nouveau repository (bouton "New"), nom : CrushStudio
3. "uploading an existing file" -> glisse TOUT le contenu du dossier dezippe
   (CMakeLists.txt, le dossier Source, ET le dossier .github - il est cache, voir plus bas)
4. Onglet "Actions" -> attends ~10 min que "Build VST3" devienne vert
5. Clique sur le build -> "Artifacts" -> telecharge CrushStudio-VST3
6. Dezippe et copie le dossier CrushStudio.vst3 dans :
   C:\Program Files\Common Files\VST3
7. FL Studio -> Options > Manage plugins > "Find installed plugins" (Verify plugins)
8. Mets-le sur une piste Mixer (slot effet)

SI CA ECHOUE a l'etape 4 : copie-colle-moi le message d'erreur rouge, je corrige.

TES PERSONNAGES
Mets des PNG dans Documents\CrushStudio\ nommes : crush.png, yuri.png, sayori.png, natsuki.png
(fonds transparents). Sans fichier, le plugin affiche des persos originaux de remplacement.
Usage perso uniquement : ces personnages appartiennent a Team Salvato.

REGLAGES CONSEILLES
- Son Che : CRUSH 60-80%, Mix 100%.
- Autotune : Key/Scale de ta prod, Retune Speed 0 = effet robot, Amount 100%.
- HexD : HEX 50-80%, Pitch Up 3-7, Detune, Reverb.
