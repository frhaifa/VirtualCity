# 🏙️ VirtualCity

Application de gestion d'une ville virtuelle, développée en **C++** avec **Qt 6 (Qt Widgets)**.

Vous êtes le maire : construisez des maisons, des usines et des parcs, gérez l'eau, l'électricité, le budget et la pollution, gardez les habitants heureux… et survivez aux événements imprévus !

![Aperçu de VirtualCity](docs/apercu.png)

## Fonctionnalités

- **Bâtiments** : construire une maison, une usine ou un parc directement sur la carte, les améliorer, les renommer, les démolir.
- **Ressources** : consommation et production d'eau et d'électricité, pollution, budget (impôts et entretien).
- **Habitants** : ajout et départ d'habitants, satisfaction calculée selon les parcs, la pollution, les déchets et les pénuries.
- **Simulation** : cycles tour par tour ou automatiques (pause, normal, rapide, très rapide).
- **Événements aléatoires**, chacun avec son effet visuel sur la carte :

| Événement | Effet |
|---|---|
| 🐦 Invasion de pigeons géants | Satisfaction -15 %, déchets qui s'accumulent : il faut appeler le service de nettoyage |
| ⚡ Panne de courant | Consommation d'électricité +50 % |
| 🌱 Grève des jardiniers | Satisfaction -20 %, effet des parcs divisé par deux |
| 🚧 Panne des transports publics | Forte baisse de la satisfaction, circulation bloquée |
| ❄️ Tempête de neige | Usines à l'arrêt, routes bloquées, satisfaction en baisse |

## Architecture

```
Batiment (classe abstraite)
├── Maison   accueille des habitants
├── Usine    produit eau et électricité, pollue
└── Parc     améliore le bien-être, absorbe la pollution

Ville        possède les bâtiments, gère population, budget et ressources
Simulation   (QObject) fait avancer les cycles et déclenche les événements

Interface
├── MainWindow     fenêtre principale (mainwindow.ui)
├── CarteVille     carte isométrique animée, dessinée avec QPainter
└── FicheBatiment  fiche d'information du bâtiment sélectionné
```

Notions utilisées : héritage, classes abstraites, polymorphisme (`virtual` / `override`), `dynamic_cast`, gestion de la mémoire, signaux et slots Qt, `QTimer`, `QPainter`.

## Compiler et lancer

Prérequis : Qt 6.5 ou plus récent, CMake, un compilateur C++17 (par exemple MinGW, fourni avec Qt).

1. Ouvrir `CMakeLists.txt` dans **Qt Creator**.
2. Choisir un kit (par exemple *Desktop Qt 6 MinGW 64-bit*).
3. Lancer avec ▶ (Ctrl+R).

## Commandes

| Action | Comment |
|---|---|
| Construire | Choisir 🏠 / 🏭 / 🌳 (touches 1, 2, 3) puis cliquer sur une case d'herbe |
| Sélectionner | Outil 🖐, clic sur un bâtiment |
| Démolir | Outil 🚜 (touche 4), clic sur un bâtiment |
| Annuler l'outil | Clic droit ou Échap |
| Déplacer / zoomer | Glisser la carte / molette |
| Pause / lecture | Barre d'espace |
