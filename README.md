# 🏭 FactoryTree — Gestion hiérarchique d'une usine intelligente

> **Projet 5** — Programmation C++ avancée (C++17 + Qt6 + SQLite)  
> Design Pattern principal : **Composite**  
> Design Pattern secondaire : **Iterator**

---

## 📖 Table des matières

1. [Contexte et objectif](#-contexte-et-objectif)
2. [Fonctionnalités](#-fonctionnalités)
3. [Architecture](#-architecture)
4. [Design Patterns](#-design-patterns)
5. [Exigences techniques couvertes](#-exigences-techniques-couvertes)
6. [Structure du projet](#-structure-du-projet)
7. [Prérequis](#-prérequis)
8. [Compilation](#-compilation)
9. [Exécution](#-exécution)
10. [Démonstration](#-démonstration)
11. [Base de données](#-base-de-données)
12. [Répartition du travail](#-répartition-du-travail)
13. [Principes SOLID appliqués](#-principes-solid-appliqués)
14. [Limites et perspectives](#-limites-et-perspectives)

---

## 🎯 Contexte et objectif

Une usine intelligente possède une **structure hiérarchique** composée de plusieurs niveaux :

```
Usine
 └── Atelier
      └── Ligne de production
           └── Machine
                └── Capteur
```

**Objectif** : développer une application C++ capable de :

- Représenter cette hiérarchie sous forme d'arbre ;
- Appliquer des **opérations uniformes** (consommation, état, alarmes) à un équipement individuel ou à un groupe d'équipements ;
- Parcourir et rechercher les équipements **sans exposer la structure interne** ;
- Superviser l'usine via une **interface graphique Qt** ;
- Persister événements et mesures dans une **base SQLite** ;
- Simuler périodiquement les capteurs en **multithreading**.

---

## ✨ Fonctionnalités

### Gestion de l'usine
- ✅ Création d'une usine (au démarrage)
- ✅ **Ajout dynamique** d'ateliers, lignes, machines et capteurs via boutons GUI
- ✅ **Suppression** d'équipements avec confirmation
- ✅ Contrôle de cohérence : la hiérarchie est **validée** (une usine n'accepte que des ateliers, etc.)

### Supervision
- ✅ Affichage de la **hiérarchie** sous forme d'arbre coloré (`QTreeWidget`)
- ✅ Calcul de la **consommation énergétique** récursive
- ✅ Consultation de l'**état global** (gravité maximale sur tout l'arbre)
- ✅ **Comptabilisation** des alarmes

### Recherche et parcours
- ✅ **Parcours en profondeur** (DFS) — père avant fils, gauche → droite
- ✅ **Parcours en largeur** (BFS) — niveau par niveau
- ✅ **Décorateur** de parcours filtré (par nom, type, état, id)
- ✅ Recherche interactive par nom depuis la GUI

### Simulation et persistance
- ✅ **Simulation périodique** des capteurs dans un thread séparé
- ✅ Mesure **asynchrone** via `std::async` / `std::future`
- ✅ **Journal** producteur/consommateur (queue + `condition_variable`)
- ✅ **Persistance SQLite** : événements et mesures

---

## 🏗️ Architecture

Le projet respecte une **séparation claire en 3 couches** :

```
┌──────────────────────────────────────────────┐
│        COUCHE PRÉSENTATION (Qt)              │
│  MainWindow.h / MainWindow.cpp               │
│  → Arbre, boutons, onglets, dialogue         │
└─────────────────────┬────────────────────────┘
                      │ (API publique)
┌─────────────────────▼────────────────────────┐
│        COUCHE MÉTIER (C++ pur)               │
│  Equipement, Composites, Feuilles            │
│  Iterateurs, Recherche, Journal, Simulation  │
│  → Logique métier, patterns, concurrence     │
└─────────────────────┬────────────────────────┘
                      │ (accès données)
┌─────────────────────▼────────────────────────┐
│        COUCHE DONNÉES (SQLite)               │
│  BaseDeDonnee.h / BaseDeDonnee.cpp           │
│  → QSqlDatabase, requêtes préparées          │
└──────────────────────────────────────────────┘
```

> ⚠️ **Règle d'architecture** : la couche métier **ne dépend pas** de Qt. Seuls `MainWindow` et `BaseDeDonnee` utilisent Qt. Le code métier est portable.

---

## 🎨 Design Patterns

### 1. Pattern Composite (principal)

```
                    ┌─────────────────────┐
                    │   <<abstract>>      │
                    │   Equipement        │
                    ├─────────────────────┤
                    │ + getConsommation() │
                    │ + getEtat()         │
                    │ + getNombreAlarmes()│
                    │ + ajouter(e)        │
                    │ + retirer(e)        │
                    │ + createIterator()  │
                    └──────────▲──────────┘
                               │
              ┌────────────────┼────────────────┐
              │                │                │
    ┌─────────┴──────────┐  ┌──┴───────────┐
    │ EquipementComposite│  │   Capteur    │
    │   (Composite)      │  │   (Feuille)  │
    ├────────────────────┤  ├──────────────┤
    │ - enfants_ : vec   │  │ - seuil_     │
    │ + ajouter()        │  │ + mesurer()  │
    │ + retirer()        │  └──────────────┘
    └────────▲───────────┘
             │
    ┌────────┼────────┬───────────┐
    │        │        │           │
┌───┴──┐ ┌───┴──┐ ┌───┴────┐ ┌────┴────┐
│Usine │ │Atelier│ │Ligne   │ │ Machine │
│      │ │       │ │Production│        │
└──────┘ └───────┘ └────────┘ └─────────┘
```

**Démonstration clé** : la **même méthode** `getConsommation()` fonctionne sur 4 niveaux :

```cpp
m1->getConsommation()       // 12.5 kW      (Machine individuelle)
ligne1->getConsommation()   // 42.5 kW      (Ligne = somme de ses machines)
atelier1->getConsommation() // 47.5 kW      (Atelier = somme de ses lignes)
usine->getConsommation()    // 65.5 kW      (Usine = somme de ses ateliers)
```

### 2. Pattern Iterator (secondaire)

```
┌───────────────────────────────┐
│ «interface»                   │
│ IterateurEquipement           │
├───────────────────────────────┤
│ + hasNext() : bool            │
│ + next() : EquipementPtr      │
└───────────────▲───────────────┘
                │
    ┌───────────┼─────────────────┐
    │           │                 │
┌───┴───────┐ ┌─┴──────────┐ ┌───┴──────────┐
│Parcours   │ │Parcours    │ │ParcoursFiltre│
│Profondeur │ │Largeur     │ │(décorateur)  │
├───────────┤ ├────────────┤ ├──────────────┤
│ stack     │ │ queue      │ │ + Predicat   │
└───────────┘ └────────────┘ └──────────────┘
```

**Avantages** :
- La structure interne de l'arbre reste **encapsulée** (`enfants()` est `protected`, accessible uniquement aux itérateurs amis).
- **Ajout** facile de nouveaux parcours sans modifier les équipements.

**Bonus** : `ParcoursFiltre` est un **décorateur** qui enveloppe un itérateur existant et ne renvoie que les équipements vérifiant un prédicat (`std::function`).

---

## ✅ Exigences techniques couvertes

| Exigence | Implémentation | Fichier |
|---|---|---|
| **6.1** Classe / fonction template | `Registre<T>`, `trouverPlusConsommateur<T>` | `Registre.h`, `main.cpp` |
| **6.1** Conteneurs séquentiels | `vector` (enfants), `deque` (via `queue`) | `Composites.h` |
| **6.1** Conteneurs associatifs | `unordered_map<string, shared_ptr<T>>` | `Registre.h` |
| **6.1** Conteneurs adaptatifs | `std::stack` (DFS), `std::queue` (BFS, Journal) | `Iterateurs.h`, `Journal.h` |
| **6.1** Algorithmes STL + lambdas | `find`, `count_if`, `sort`, `accumulate`, `max_element` | `Composites.h`, `main.cpp` |
| **6.2** Hiérarchie polymorphique | `Equipement` abstraite + 5 dérivées | `Equipement.h` |
| **6.2** Méthodes virtuelles + `override` | Partout | Tous les composites |
| **6.2** Destructeur virtuel | `virtual ~Equipement() = default` | `Equipement.h` |
| **6.2** Masquage de nom résolu | `factorytree::rechercherParNom(...)` vs `MainWindow::rechercherParNom()` | `MainWindow.cpp` |
| **6.2** `using` | `using Equipement::Equipement;` | `Composites.h` |
| **6.3** Exceptions personnalisées | `FactoryException` → `EquipementException` → 4 dérivées | `Exceptions.h` |
| **6.3** `try`/`catch`/`throw` | Dans `MainWindow`, `Simulation`, `Composites` | Multiple |
| **6.3** Capture par `const&` | `catch (const std::exception& ex)` | `main.cpp`, `MainWindow.cpp` |
| **6.3** `noexcept` | Destructeurs, getters | Partout |
| **6.3** Gestionnaire global | `std::set_terminate` | `main.cpp` |
| **6.3** Garantie forte d'exception | `remplacerEnfants()` par copy-and-swap | `Composites.h` |
| **6.4** RAII | `BaseDeDonnee`, `Simulation`, `Journal` (destructeurs fermants) | `BaseDeDonnee.cpp` |
| **6.4** `unique_ptr` | Itérateurs, `Simulation` | `MainWindow.h`, `Iterateurs.h` |
| **6.4** `shared_ptr` | Équipements | Partout |
| **6.4** `make_shared` / `make_unique` | Partout | Partout |
| **6.4** Règle de zéro | Aucun `new`/`delete` manuel | Tout le projet |
| **6.5** Thread distinct | `Simulation::thread_` | `Simulation.cpp` |
| **6.5** `mutex` + `lock_guard` | `Journal`, `Capteur` | `Journal.cpp`, `Feuilles.h` |
| **6.5** `unique_lock` | `Journal::boucleConsommateur` | `Journal.cpp` |
| **6.5** Producteur/consommateur | `Journal` (queue + `condition_variable`) | `Journal.cpp` |
| **6.5** `std::async` / `std::future` | `Simulation::mesurerAsync` | `Simulation.cpp` |
| **6.6** Composite + Iterator | Implémentés complètement | `Composites.h`, `Iterateurs.h` |
| **6.6** Diagramme UML | Voir ci-dessus + rapport | — |
| **6.6** 2 principes SOLID | S (responsabilité unique), O (ouvert/fermé) | Voir section dédiée |
| **6.7** Fenêtre principale | `MainWindow` | `MainWindow.cpp` |
| **6.7** Représentation équipements | Arbre coloré (6 colonnes) | `MainWindow.cpp` |
| **6.7** Affichage mesures | Colonne « Valeur » + onglet BDD | `MainWindow.cpp` |
| **6.7** Visualisation états | Couleurs (gris/vert/jaune/rouge) | `MainWindow.cpp` |
| **6.7** Gestion alertes | Journal + onglet Événements | `MainWindow.cpp` |
| **6.7** Commandes | 14 boutons (actions + création) | `MainWindow.cpp` |
| **6.8** `QSqlDatabase` | `BaseDeDonnee::ouvrir` | `BaseDeDonnee.cpp` |
| **6.8** `QSqlQuery` | Toutes les opérations | `BaseDeDonnee.cpp` |
| **6.8** Requêtes préparées | `prepare()` + `addBindValue()` | `BaseDeDonnee.cpp` |
| **6.8** Classe dédiée | `BaseDeDonnee` | `BaseDeDonnee.h` |
| **6.8** Historique | Tables `evenements` + `mesures` | `BaseDeDonnee.cpp` |
| **6.8** Consultation GUI | Onglets Événements + Mesures | `MainWindow.cpp` |
| **6.9** Encapsulation | Attributs `private`, API publique claire | Partout |
| **6.9** Surcharge opérateur | `operator<<` pour `Equipement` | `Equipement.h` |
| **6.9** `const`-correctness | Getters `const`, `noexcept` | Partout |
| **6.9** Namespace | `factorytree::` | Tout le projet |
| **6.9** Séparation `.h`/`.cpp` | 5 paires | Partout |
| **6.9** `-Wall -Wextra` | Aucun warning | `CMakeLists.txt` |
| **6.10** Séparation métier/GUI/BDD | 3 couches distinctes | Architecture |

---

## 📁 Structure du projet

```
FactoryTree/
│
├── README.md                 ← ce fichier
├── CMakeLists.txt            ← configuration du build
│
├── Exceptions.h              ← hiérarchie d'exceptions personnalisées
├── Equipement.h              ← interface commune (Composant)
├── Composites.h              ← Usine, Atelier, LigneProduction (Composite)
├── Feuilles.h                ← Machine, Capteur (Feuilles)
├── Iterateurs.h              ← DFS, BFS, Filtre (Iterator)
├── Recherche.h               ← recherche par nom / type / état / id
├── Registre.h                ← template Registre<T>
│
├── Journal.h                 ← journal producteur/consommateur
├── Journal.cpp
├── Simulation.h              ← simulation multi-thread + async
├── Simulation.cpp
├── BaseDeDonnee.h            ← persistance SQLite
├── BaseDeDonnee.cpp
├── MainWindow.h              ← interface Qt
├── MainWindow.cpp
└── main.cpp                  ← point d'entrée
```

---

## 🔧 Prérequis

### Outils obligatoires

| Outil | Version min | Rôle |
|---|---|---|
| **Compilateur C++** | C++17 | GCC (MinGW), MSVC, Clang |
| **Qt** | 6.5+ | `Qt6Core`, `Qt6Gui`, `Qt6Widgets`, `Qt6Sql` |
| **SQLite** | Fourni avec Qt | Driver `qsqlite` |
| **CMake** | 3.16+ | Configuration du build |

### Installation

#### Linux (Ubuntu / Debian)

```bash
sudo apt update
sudo apt install -y build-essential cmake \
    qt6-base-dev libqt6sql6-sqlite
```

#### Windows 11

1. Installer **Visual Studio 2022** avec « Développement Desktop en C++ »
2. Installer **Qt 6** via [Qt Online Installer](https://www.qt.io/download-qt-installer)
   → cocher **MSVC 2019 64-bit** (compatible avec VS2022)
3. Installer **CMake** : https://cmake.org/download/

#### macOS

```bash
brew install cmake qt@6
export PATH="/opt/homebrew/opt/qt@6/bin:$PATH"
```

---

## 🛠️ Compilation

### 🐧 Linux / macOS (CMake)

```bash
cmake -S . -B build -DCMAKE_BUILD_TYPE=Release
cmake --build build -j
```

### 🪟 Windows 11 (Visual Studio 2022)

Dans le **« x64 Native Tools Command Prompt for VS 2022 »** :

```bat
cmake -S . -B build -G "Visual Studio 17 2022" -A x64 ^
      -DCMAKE_PREFIX_PATH="C:\Qt\6.7.0\msvc2019_64"
cmake --build build --config Release

cd build\Release
C:\Qt\6.7.0\msvc2019_64\bin\windeployqt.exe factorytree.exe
```

### 🪟 Windows 11 (MinGW + g++)

Dans le terminal **Qt 6.x (MinGW)** :

```bat
:: 1) Générer le moc de MainWindow.h
C:\Qt\6.7.0\mingw_64\bin\moc.exe MainWindow.h -o moc_MainWindow.cpp

:: 2) Compiler tous les .cpp
g++ -std=c++17 -Wall -Wextra -fPIC ^
    -IC:/Qt/6.7.0/mingw_64/include ^
    -IC:/Qt/6.7.0/mingw_64/include/QtCore ^
    -IC:/Qt/6.7.0/mingw_64/include/QtGui ^
    -IC:/Qt/6.7.0/mingw_64/include/QtWidgets ^
    -IC:/Qt/6.7.0/mingw_64/include/QtSql ^
    main.cpp Journal.cpp Simulation.cpp BaseDeDonnee.cpp MainWindow.cpp moc_MainWindow.cpp ^
    -LC:/Qt/6.7.0/mingw_64/lib ^
    -lQt6Core -lQt6Gui -lQt6Widgets -lQt6Sql -lQt6EntryPoint ^
    -mwindows ^
    -o factorytree.exe

:: 3) Déployer les DLLs
C:\Qt\6.7.0\mingw_64\bin\windeployqt.exe factorytree.exe
```

> ⚠️ **`moc.exe` est obligatoire** car `MainWindow.h` contient `Q_OBJECT`. Sans lui, échec du linker (`undefined reference to vtable for MainWindow`).

---

## ▶️ Exécution

### Linux / macOS

```bash
./build/factorytree
```

### Windows (MSVC)

```bat
build\Release\factorytree.exe
```

### Windows (MinGW)

```bat
factorytree.exe
```

Un fichier **`factorytree.sqlite`** est créé automatiquement dans le dossier courant.

---

## 🎬 Démonstration

### Interface

L'application s'ouvre sur une fenêtre contenant :

```
┌──────────────────────────────────────────────────────────────────┐
│  Etat: EN_MARCHE  |  Conso: 65.52 kW  |  Alarmes: 2             │
├──────────────────────────────────────────────────────────────────┤
│ [Demarrer sim] [Arreter] [DFS] [BFS] [Rechercher] [Async] ...    │
│ [+ Atelier] [+ Ligne] [+ Machine] [+ Capteur] [- Retirer]        │
├───────────────────────────────┬──────────────────────────────────┤
│  Equipement    Type   Etat  Conso Alarmes Valeur │  Journal     │
│  ▼ Usine Tunis  Usine EN_M.. 65.52    2      -   │  [INFO] ...  │
│    ▼ Atelier 1  Atelier ...  47.5     1      -   │  [WARN] ...  │
│      ▼ Ligne A1  Ligne  ...  42.5     1      -   │              │
│        ▼ Robot  Machine ...  12.5     1      -   │  Événements  │
│          Temp-1  Capteur ALARME 0.01  1  95/80   │  (BDD)       │
│        ▼ Presse  Machine ...  30.0    0      -   │              │
│          Vib-1   Capteur EN_... 0.01  0  3.2/5   │  Mesures     │
└───────────────────────────────┴──────────────────┴──────────────┘
```

### Scénario de démonstration (5 minutes)

1. **Affichage de la hiérarchie** → cliquer sur chaque branche de l'arbre pour la déplier
2. **Consommation récursive** → observer `Conso:` en haut, puis cliquer sur une machine → sa conso apparaît dans la colonne
3. **Parcours DFS vs BFS** → cliquer sur **DFS** puis **BFS** → comparer les deux ordres dans le Journal
4. **Simulation** → cliquer sur **Demarrer sim** → les capteurs reçoivent des valeurs aléatoires toutes les 0.8 s
5. **Alarmes** → observer `Alarmes:` augmenter, capteurs passer en jaune
6. **Panne** → cliquer sur **Panne** → la machine passe en rouge, l'usine aussi (état global = pire)
7. **Création dynamique** → cliquer **+ Atelier** → nommer → sélectionner → **+ Ligne** → **+ Machine** → **+ Capteur** → vérifier l'intégration à la simulation
8. **Suppression** → sélectionner un élément → **- Retirer** → confirmer
9. **Persistance** → onglet **Événements (BDD)** et **Mesures (BDD)** → vérifier l'enregistrement
10. **Recherche** → cliquer **Rechercher** → taper « Robot » → résultat dans le Journal

### Sortie console attendue

```
[INFO] Systeme : Demarrage FactoryTree
[INFO] BDD : Connecte a C:/.../factorytree.sqlite
[INFO] Simulation : Simulation demarree
[WARN] Temp-1 : Alarme : 95.32 (seuil 80.0)
[INFO] GUI : Atelier cree : Atelier Test
[INFO] GUI : Machine creee : M1
[INFO] GUI : Retire : M1
[INFO] Simulation : Simulation arretee
```

---

## 🗄️ Base de données

Le fichier **`factorytree.sqlite`** contient deux tables :

### Table `evenements`

| Colonne | Type | Description |
|---|---|---|
| `id` | INTEGER PK AI | Identifiant |
| `horodatage` | INTEGER | Timestamp Unix (secondes) |
| `source` | TEXT | Équipement ou module émetteur |
| `niveau` | TEXT | `INFO`, `WARN`, `ERROR` |
| `message` | TEXT | Description de l'événement |

### Table `mesures`

| Colonne | Type | Description |
|---|---|---|
| `id` | INTEGER PK AI | Identifiant |
| `horodatage` | INTEGER | Timestamp Unix |
| `capteur` | TEXT | Nom du capteur |
| `valeur` | REAL | Valeur mesurée |
| `etat` | TEXT | État au moment de la mesure (`EN_MARCHE` / `ALARME`) |

### Visualisation

Vous pouvez ouvrir `factorytree.sqlite` avec [DB Browser for SQLite](https://sqlitebrowser.org/) pour inspecter les données.

---

## 👥 Répartition du travail

| Tâche | Personne A | Personne B |
|---|---|---|
| **Pattern Composite** (`Equipement.h`, `Composites.h`) | ✅ | |
| **Exceptions** (`Exceptions.h`) | ✅ | |
| **Template + STL** (`Registre.h`) | ✅ | |
| **Interface Qt** (`MainWindow.h/.cpp`) | ✅ | |
| **CMakeLists.txt** | ✅ | |
| **Pattern Iterator** (`Iterateurs.h`, `Recherche.h`) | | ✅ |
| **Feuilles** (`Feuilles.h`) | | ✅ |
| **Concurrence** (`Journal.h/.cpp`, `Simulation.h/.cpp`) | | ✅ |
| **SQLite** (`BaseDeDonnee.h/.cpp`) | | ✅ |
| **`main.cpp`** | ✅ 50 % | ✅ 50 % |
| **Diagramme UML** | ✅ 60 % | ✅ 40 % |
| **Support de présentation** | ✅ 50 % | ✅ 50 % |
| **Débogage croisé** | ✅ 50 % | ✅ 50 % |
| **TOTAL** | **≈ 50 %** | **≈ 50 %** |

---

## 🧩 Principes SOLID appliqués

### S — Single Responsibility Principle

Chaque classe a **une seule responsabilité** :

| Classe | Responsabilité |
|---|---|
| `Equipement` | Contrat commun |
| `Composites.h` | Structure hiérarchique |
| `Feuilles.h` | Comportement des machines et capteurs |
| `Iterateurs.h` | Parcours de l'arbre |
| `Journal` | Journalisation thread-safe |
| `Simulation` | Simulation périodique |
| `BaseDeDonnee` | Persistance SQLite |
| `MainWindow` | Interface graphique |

### O — Open / Closed Principle

Le système est **ouvert à l'extension** mais **fermé à la modification** :

- Ajouter un **nouveau type** de feuille (ex. `Actionneur`) → il suffit d'hériter de `Equipement` et d'implémenter `getConsommation`, `getEtat`, `getNombreAlarmes`. Aucune modification des composites.
- Ajouter un **nouveau parcours** (ex. `ParcoursAleatoire`) → il suffit d'implémenter `IterateurEquipement`. Aucune modification des équipements.

### L — Liskov Substitution Principle

Toutes les feuilles et composites sont **substituables** à `Equipement` :
```cpp
void traiter(EquipementPtr e) {
    e->getConsommation();  // fonctionne pour Capteur, Machine, Usine...
}
```

### I — Interface Segregation Principle

L'interface `Equipement` est **minimale** : elle ne contient que les opérations réellement utilisées par tous les équipements. Les méthodes spécifiques (`mesurer`, `demarrer`, `declencherPanne`) sont sur les sous-classes.

### D — Dependency Inversion Principle

`MainWindow` dépend de l'**abstraction** `EquipementPtr` (pas des classes concrètes). `BaseDeDonnee` est injectée par pointeur dans `MainWindow` (dépendance externe).

---

## 🚀 Limites et perspectives

### Limites actuelles

- **Création d'usine** : une seule usine à la fois (la racine). Pour gérer plusieurs usines, il faudrait un conteneur `vector<Usine>`.
- **Simulation figée** : si un capteur est ajouté pendant que la simulation tourne, il ne sera pris en compte qu'après **Arrêter + Démarrer**.
- **Persistance** : aucune reprise de l'état de l'usine au démarrage (les équipements sont recréés par `construireUsine()`).
- **Threads** : la GUI interroge périodiquement le `Journal` (polling 1 s) au lieu de recevoir des notifications en temps réel.

### Perspectives d'amélioration

1. **Pattern Observer** : notifier la GUI en temps réel quand un événement est publié dans `Journal` (via signal Qt ou `std::function`).
2. **Pattern Visitor** : ajouter des statistiques transverses (ex. consommation moyenne par atelier) sans modifier les classes.
3. **Persistance complète** : sauvegarder/recharger l'arbre entier depuis SQLite.
4. **Multi-usines** : `vector<Usine>` + onglets multiples.
5. **Historique graphique** : courbes de mesures avec `QChart`.
6. **Export** : rapports CSV/PDF de l'état de l'usine.

---

## 📚 Références

- [Refactoring Guru — Composite](https://refactoring.guru/design-patterns/composite)
- [Refactoring Guru — Iterator](https://refactoring.guru/design-patterns/iterator)
- [cppreference — Smart pointers](https://en.cppreference.com/w/cpp/memory)
- [Qt Documentation — QSqlDatabase](https://doc.qt.io/qt-6/qsqldatabase.html)
- [Qt Documentation — QTreeWidget](https://doc.qt.io/qt-6/qtreewidget.html)

---

## 📝 Licence

Projet académique — **usage pédagogique uniquement**.

---

## ✍️ Auteurs

| | Nom | Contact |
|---|---|---|
| **Personne A** | *[Votre nom]* | *[email]* |
| **Personne B** | *[Nom du binôme]* | *[email]* |

---

*Dernière mise à jour : [date]*