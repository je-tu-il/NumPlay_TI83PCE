# Hollow Knight - Demake TI-83 Premium CE / TI-84 Plus CE

Ce projet est un **demake complet et jouable** de *Hollow Knight*, spécialement conçu pour les contraintes de la calculatrice **TI-83 Premium CE** (et **TI-84 Plus CE**), intégrant la progression complète depuis Dirtmouth jusqu'au combat de boss d'anthologie contre **Hornet** dans Greenpath.

Le projet inclut également un **simulateur PC natif** permettant de jouer et tester immédiatement le jeu sous Windows.

---

## 🗺️ Progression et Salles du Jeu

Le jeu est composé de 6 salles connectées fidèles à l'ambiance et à la topographie originale :

1. **Dirtmouth** : Le village de surface désolé sous le vent frais, avec les silhouettes des maisons d'insectes, le lampadaire solitaire, le banc de repos en fer forgé et l'arche du puits avec sa poulie et sa chaîne.
2. **Forgotten Crossroads (Puits de Descente)** : Chute libre depuis le puits, la chaîne descendant le long des premières plateformes de pierre, puits de piquants au fond et premiers rampants (*Crawlids*).
3. **Caverns of Fate** : Cavernes aériennes où volent les mouches infectées (*Vengeflies*), menant vers l'ouest à l'arche de transition où la roche commence à se couvrir de mousse.
4. **Greenpath Entrance** : Changement radical d'atmosphère avec une végétation luxuriante, des lianes suspendues et de vastes lacs d'acide mortels. **Cameo authentique :** Hornet est aperçue sur la corniche supérieure avant de s'enfuir à toute vitesse vers la gauche en laissant un sillage de soie !
5. **Verdant Ascent** : Ascension verticale à travers les lianes et piquants, mettant à l'épreuve les sauts de précision et le **pogo**.
6. **Hornet's Sanctuary (Arène de Boss)** : Arène solennelle encadrée de colonnes antiques sculptées. Les grilles d'acier se referment dès votre arrivée pour le duel.

---

## ⚔️ Le Combat de Boss : Hornet

Le combat reproduit rigoureusement l'expérience sans concession du jeu original :
* **AUCUNE barre de vie pour les ennemis ni pour Hornet** : Exactement comme dans le vrai *Hollow Knight*, seule votre vie (masques) et votre orbe d'âme s'affichent à l'écran. Vous évaluez l'avancement du combat grâce aux étincelles d'impact et aux célèbres **staggers** de Hornet.
* **Système d'étourdissement (*Stagger*)** : Tous les 7 coups reçus, Hornet s'effondre au sol à genoux, essoufflée et vulnérable pendant 3 secondes. C'est le moment crucial pour canaliser votre âme (*Focus*) et régénérer vos masques !
* **Attaques de Hornet** :
  1. **Ruée à l'aiguille (*Lunge / "Shaw!"*)** : Hornet arme son aiguille et traverse l'arène à pleine vitesse.
  2. **Lancer d'aiguille (*Needle Throw / "Hegale!"*)** : L'aiguille est projetée horizontalement avec son fil de soie avant de revenir vers elle. Vous pouvez sauter par-dessus ou **effectuer un pogo sur l'aiguille** !
  3. **Tempête de soie (*Gossamer Storm / "Garama!"*)** : Hornet s'élève dans les airs et tisse une sphère tranchante de fils tourbillonnants.
  4. **Piqué aérien (*Aerial Dive*)** : Elle bondit haut dans l'arène et plonge en diagonale vers le Chevalier, provoquant une onde de choc au sol.
* **Phase 2 (Moins de 12 PV)** : Ses attaques s'enchaînent plus rapidement et ses temps de récupération sont réduits.
* **Dialogue & Victoire** : 
  * Entrée : *"I know what you are... I cannot allow you to go further."*
  * En battant Hornet, elle se replie sur les hauteurs, les portes s'ouvrent et vous obtenez la **Cape d'Aile de Papillon** (*Mothwing Cloak*).

---

## 🎮 Commandes

| Action | TI-83 Premium CE / TI-84+ CE | Simulateur PC (Windows) |
| :--- | :--- | :--- |
| **Se déplacer** | `[Gauche]` / `[Droite]` | `[Flèche Gauche]` / `[Flèche Droite]` |
| **Viser / Sauter** | `[2nd]` | `[Espace]` ou `[Z]` |
| **Attaque Aiguillon** | `[Alpha]` | `[X]` |
| **Pogo (Attaque basse)** | `[Bas]` + `[Alpha]` en l'air | `[Flèche Bas]` + `[X]` en l'air |
| **Attaque haute** | `[Haut]` + `[Alpha]` | `[Flèche Haut]` + `[X]` |
| **Dash (Ruée)** | `[Mode]` | `[C]` ou `[Shift]` |
| **Focus (Soin de masque)** | `[Enter]` (immobile au sol) | `[Entrée]` ou `[A]` (immobile) |
| **Quitter** | `[Clear]` | `[Echap]` |

---

## 🛠️ Compilation et Exécution

### 1. Sur PC (Immédiatement jouable)
Un exécutable précompilé `hollow_knight_pc.exe` est déjà généré dans le dossier !
Pour le recompiler manuellement avec MinGW / GCC :
```bash
mingw32-make -f Makefile.pc
# Ou directement :
gcc -O2 src/*.c simulator/*.c -lgdi32 -o hollow_knight_pc.exe
```
Puis lancez :
```bash
.\hollow_knight_pc.exe
```

### 2. Pour la TI-83 Premium CE / TI-84 Plus CE
1. Installez le toolchain officiel [CE-C-Dev (CE Programming)](https://ce-programming.github.io/toolchain).
2. Ouvrez un terminal dans ce dossier et exécutez :
   ```bash
   make
   ```
   Cela générera le binaire `bin/HOLLOW.8xp` (ou `bin/HOLLOW.8xv`).
3. Connectez votre calculatrice à votre ordinateur par câble USB.
4. Ouvrez **TI Connect CE** et glissez-déposez le fichier `HOLLOW.8xp` dans la mémoire **Archive** de la calculatrice.
5. Sur la calculatrice :
   * Appuyez sur `[prgm]`, sélectionnez `HOLLOW` et appuyez sur `[enter]`.
   * *(Note : sous les OS TI récents 5.5+, assurez-vous d'avoir installé arTIfiCE ou asmhook si l'exécution ASM directe est bloquée).*
