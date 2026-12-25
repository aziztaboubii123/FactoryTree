#include "MainWindow.h"
#include "Iterateurs.h"
#include "Journal.h"
#include "Recherche.h"
#include <QColor>
#include <QHBoxLayout>
#include <QHeaderView>
#include <QInputDialog>
#include <QMessageBox>
#include <QTabWidget>
#include <QTreeWidgetItemIterator>
#include <QVBoxLayout>
#include <QWidget>

namespace factorytree {

MainWindow::MainWindow(BaseDeDonnee* db, QWidget* parent)
    : QMainWindow(parent), db_(db) {
    construireUI();
    simulation_ = std::make_unique<Simulation>();
}

MainWindow::~MainWindow() {
    if (simulation_) simulation_->arreter();
}

void MainWindow::construireUI() {
    setWindowTitle("FactoryTree - Supervision Usine");
    resize(1300, 850);

    auto* central = new QWidget(this);
    auto* vbox    = new QVBoxLayout(central);

    // ---- Barre d'etat ----
    auto* barre = new QHBoxLayout();
    lblEtat_    = new QLabel("Etat: -");
    lblConso_   = new QLabel("Conso: - kW");
    lblAlarmes_ = new QLabel("Alarmes: 0");
    for (auto* l : {lblEtat_, lblConso_, lblAlarmes_})
        l->setStyleSheet("font-weight: bold; padding: 4px;");
    barre->addWidget(lblEtat_);
    barre->addWidget(lblConso_);
    barre->addWidget(lblAlarmes_);
    barre->addStretch();
    vbox->addLayout(barre);

    // ---- Ligne 1 : commandes existantes ----
    auto* boutons1 = new QHBoxLayout();
    btnStart_  = new QPushButton("Demarrer sim");
    btnStop_   = new QPushButton("Arreter");
    btnDFS_    = new QPushButton("DFS");
    btnBFS_    = new QPushButton("BFS");
    btnSearch_ = new QPushButton("Rechercher");
    btnAsync_  = new QPushButton("Async mesure");
    btnPanne_  = new QPushButton("Panne");
    btnReset_  = new QPushButton("Reset");
    btnFort_   = new QPushButton("Test forte");
    for (auto* b : {btnStart_, btnStop_, btnDFS_, btnBFS_, btnSearch_,
                    btnAsync_, btnPanne_, btnReset_, btnFort_})
        boutons1->addWidget(b);
    boutons1->addStretch();
    vbox->addLayout(boutons1);

    // ---- Ligne 2 : creation / suppression dynamique ----
    auto* boutons2 = new QHBoxLayout();
    btnAddAtelier_ = new QPushButton("+ Atelier");
    btnAddLigne_   = new QPushButton("+ Ligne");
    btnAddMachine_ = new QPushButton("+ Machine");
    btnAddCapteur_ = new QPushButton("+ Capteur");
    btnRetirer_    = new QPushButton("- Retirer");
    btnAddAtelier_->setStyleSheet("background-color: #d0e8ff;");
    btnAddLigne_->setStyleSheet("background-color: #d0e8ff;");
    btnAddMachine_->setStyleSheet("background-color: #d0e8ff;");
    btnAddCapteur_->setStyleSheet("background-color: #d0e8ff;");
    btnRetirer_->setStyleSheet("background-color: #ffd0d0;");
    for (auto* b : {btnAddAtelier_, btnAddLigne_, btnAddMachine_,
                    btnAddCapteur_, btnRetirer_})
        boutons2->addWidget(b);
    boutons2->addStretch();
    vbox->addLayout(boutons2);

    // ---- Corps : arbre + onglets ----
    auto* splitH = new QHBoxLayout();

    arbre_ = new QTreeWidget(this);
    arbre_->setHeaderLabels(
        {"Equipement", "Type", "Etat", "Conso (kW)", "Alarmes", "Valeur"});
    arbre_->header()->setSectionResizeMode(QHeaderView::ResizeToContents);
    arbre_->setMinimumWidth(650);
    arbre_->setSelectionMode(QAbstractItemView::SingleSelection);
    splitH->addWidget(arbre_, 3);

    auto* onglets = new QTabWidget(this);
    console_ = new QTextEdit();
    console_->setReadOnly(true);
    onglets->addTab(console_, "Journal");

    tableEvts_ = new QTableWidget(0, 4);
    tableEvts_->setHorizontalHeaderLabels({"Horodatage", "Niveau", "Source", "Message"});
    tableEvts_->horizontalHeader()->setStretchLastSection(true);
    onglets->addTab(tableEvts_, "Evenements (BDD)");

    tableMes_ = new QTableWidget(0, 4);
    tableMes_->setHorizontalHeaderLabels({"Horodatage", "Capteur", "Valeur", "Etat"});
    tableMes_->horizontalHeader()->setStretchLastSection(true);
    onglets->addTab(tableMes_, "Mesures (BDD)");

    splitH->addWidget(onglets, 2);
    vbox->addLayout(splitH, 1);

    setCentralWidget(central);

    // ---- Connexions ----
    connect(btnStart_,  &QPushButton::clicked, this, &MainWindow::lancerSimulation);
    connect(btnStop_,   &QPushButton::clicked, this, &MainWindow::arreterSimulation);
    connect(btnDFS_,    &QPushButton::clicked, this, &MainWindow::parcourirDFS);
    connect(btnBFS_,    &QPushButton::clicked, this, &MainWindow::parcourirBFS);
    connect(btnSearch_, &QPushButton::clicked, this, &MainWindow::rechercherParNom);
    connect(btnAsync_,  &QPushButton::clicked, this, &MainWindow::mesurerAsync);
    connect(btnPanne_,  &QPushButton::clicked, this, &MainWindow::marquerPanne);
    connect(btnReset_,  &QPushButton::clicked, this, &MainWindow::reinitialiserEtats);
    connect(btnFort_,   &QPushButton::clicked, this, &MainWindow::testerGarantieForte);

    connect(btnAddAtelier_, &QPushButton::clicked, this, &MainWindow::ajouterAtelier);
    connect(btnAddLigne_,   &QPushButton::clicked, this, &MainWindow::ajouterLigne);
    connect(btnAddMachine_, &QPushButton::clicked, this, &MainWindow::ajouterMachine);
    connect(btnAddCapteur_, &QPushButton::clicked, this, &MainWindow::ajouterCapteur);
    connect(btnRetirer_,    &QPushButton::clicked, this, &MainWindow::retirerSelectionne);

    timer_ = new QTimer(this);
    connect(timer_, &QTimer::timeout, this, &MainWindow::rafraichir);
    timer_->start(1000);
}

void MainWindow::setUsine(EquipementPtr usine) {
    usine_ = std::move(usine);
    collecterCapteurs();
    rafraichir();
}

void MainWindow::collecterCapteurs() {
    capteurs_.clear();
    if (!usine_) return;
    auto it = usine_->createIterator(TypeParcours::PROFONDEUR);
    while (it->hasNext()) {
        auto e = it->next();
        if (auto c = std::dynamic_pointer_cast<Capteur>(e))
            capteurs_.push_back(c);
    }
}

// ⬇️ Retourne l'equipement actuellement selectionne dans l'arbre
EquipementPtr MainWindow::selectionne() {
    if (!usine_) return nullptr;
    auto* item = arbre_->currentItem();
    if (!item) return nullptr;
    int id = item->data(0, Qt::UserRole).toInt();
    return rechercherParId(usine_, id);
}

// ⬇️ Cherche le parent d'un equipement (pour retirer)
EquipementPtr MainWindow::trouverParent(EquipementPtr racine,
                                        EquipementPtr cible) const {
    if (!racine || !cible) return nullptr;
    for (const auto& enfant : racine->getEnfants()) {
        if (enfant == cible) return racine;
        if (auto p = trouverParent(enfant, cible)) return p;
    }
    return nullptr;
}

void MainWindow::remplirArbre(QTreeWidgetItem* parent, const EquipementPtr& e) {
    auto* item = parent ? new QTreeWidgetItem(parent) : new QTreeWidgetItem(arbre_);
    item->setText(0, QString::fromStdString(e->getNom()));
    item->setText(1, QString::fromStdString(typeToString(e->getType())));
    item->setText(2, QString::fromStdString(etatToString(e->getEtat())));
    item->setText(3, QString::number(e->getConsommation(), 'f', 2));
    item->setText(4, QString::number(e->getNombreAlarmes()));

    // ⬇️ Stocke l'ID dans UserRole pour retrouver l'equipement apres selection
    item->setData(0, Qt::UserRole, e->getId());

    QString valeurStr = "-";
    if (auto cap = std::dynamic_pointer_cast<Capteur>(e)) {
        valeurStr = QString::number(cap->getValeur(), 'f', 2)
                    + " / " + QString::number(cap->getSeuil(), 'f', 1);
    }
    item->setText(5, valeurStr);

    QColor c;
    switch (e->getEtat()) {
        case Etat::ARRET:     c = QColor(200,200,200); break;
        case Etat::EN_MARCHE: c = QColor(200,255,200); break;
        case Etat::ALARME:    c = QColor(255,240,160); break;
        case Etat::PANNE:     c = QColor(255,180,180); break;
    }
    for (int i = 0; i < 6; ++i) item->setBackground(i, c);

    for (const auto& enfant : e->getEnfants())
        remplirArbre(item, enfant);
}

void MainWindow::rafraichir() {
    if (!usine_) return;

    // ⬇️ Sauvegarde la selection avant de reconstruire l'arbre
    int selId = -1;
    if (auto* item = arbre_->currentItem())
        selId = item->data(0, Qt::UserRole).toInt();

    arbre_->clear();
    remplirArbre(nullptr, usine_);
    arbre_->expandAll();

    // ⬇️ Restaure la selection
    if (selId >= 0) {
        QTreeWidgetItemIterator it(arbre_);
        while (*it) {
            if ((*it)->data(0, Qt::UserRole).toInt() == selId) {
                arbre_->setCurrentItem(*it);
                break;
            }
            ++it;
        }
    }

    // ---- Labels ----
    lblEtat_->setText(QString("Etat: %1")
        .arg(QString::fromStdString(etatToString(usine_->getEtat()))));
    lblConso_->setText(QString("Conso: %1 kW")
        .arg(usine_->getConsommation(), 0, 'f', 2));
    lblAlarmes_->setText(QString("Alarmes: %1").arg(usine_->getNombreAlarmes()));

    // ---- Journal -> console + BDD ----
    auto evts = Journal::instance().extraire();
    for (size_t i = dernierCompteurJournal_; i < evts.size(); ++i) {
        const auto& e = evts[i];
        console_->append(QString("[%1] %2 : %3")
            .arg(QString::fromStdString(e.niveau))
            .arg(QString::fromStdString(e.source))
            .arg(QString::fromStdString(e.message)));
        if (db_) db_->enregistrerEvenement(e);
    }
    dernierCompteurJournal_ = evts.size();

    // ---- Mesures + tables BDD ----
    if (db_) {
        for (size_t i = 0; i < capteurs_.size() && i < 100; ++i) {
            double v = capteurs_[i]->getValeur();
            if (premiereMesure_ || v != derniereValeurCapteur_[i]) {
                db_->enregistrerMesure(capteurs_[i]->getNom(), v,
                    etatToString(capteurs_[i]->getEtat()));
                derniereValeurCapteur_[i] = v;
            }
        }
        premiereMesure_ = false;

        auto evDB = db_->lireEvenements(50);
        tableEvts_->setRowCount(static_cast<int>(evDB.size()));
        for (size_t i = 0; i < evDB.size(); ++i) {
            auto t = std::chrono::duration_cast<std::chrono::seconds>(
                evDB[i].horodatage.time_since_epoch()).count();
            tableEvts_->setItem(static_cast<int>(i), 0,
                new QTableWidgetItem(QString::number(static_cast<qint64>(t))));
            tableEvts_->setItem(static_cast<int>(i), 1,
                new QTableWidgetItem(QString::fromStdString(evDB[i].niveau)));
            tableEvts_->setItem(static_cast<int>(i), 2,
                new QTableWidgetItem(QString::fromStdString(evDB[i].source)));
            tableEvts_->setItem(static_cast<int>(i), 3,
                new QTableWidgetItem(QString::fromStdString(evDB[i].message)));
        }

        auto mesDB = db_->lireMesures(50);
        tableMes_->setRowCount(static_cast<int>(mesDB.size()));
        for (size_t i = 0; i < mesDB.size(); ++i) {
            tableMes_->setItem(static_cast<int>(i), 0,
                new QTableWidgetItem(QString::number(std::get<3>(mesDB[i]))));
            tableMes_->setItem(static_cast<int>(i), 1,
                new QTableWidgetItem(std::get<0>(mesDB[i])));
            tableMes_->setItem(static_cast<int>(i), 2,
                new QTableWidgetItem(QString::number(std::get<1>(mesDB[i]), 'f', 2)));
            tableMes_->setItem(static_cast<int>(i), 3,
                new QTableWidgetItem(std::get<2>(mesDB[i])));
        }
    }
}

// ============================================================
//  SLOTS EXISTANTS
// ============================================================

void MainWindow::lancerSimulation() {
    if (capteurs_.empty()) {
        QMessageBox::information(this, "Simulation", "Aucun capteur detecte.");
        return;
    }
    simulation_->demarrer(capteurs_, 800);
    console_->append("Simulation lancee.");
}

void MainWindow::arreterSimulation() {
    simulation_->arreter();
    console_->append("Simulation arretee.");
}

void MainWindow::parcourirDFS() {
    if (!usine_) return;
    auto it = usine_->createIterator(TypeParcours::PROFONDEUR);
    QStringList noms;
    while (it->hasNext()) noms << QString::fromStdString(it->next()->getNom());
    console_->append("DFS : " + noms.join(" -> "));
}

void MainWindow::parcourirBFS() {
    if (!usine_) return;
    auto it = usine_->createIterator(TypeParcours::LARGEUR);
    QStringList noms;
    while (it->hasNext()) noms << QString::fromStdString(it->next()->getNom());
    console_->append("BFS : " + noms.join(" -> "));
}

void MainWindow::rechercherParNom() {
    if (!usine_) return;
    bool ok = false;
    QString nom = QInputDialog::getText(this, "Recherche",
        "Nom (ou partie) :", QLineEdit::Normal, "", &ok);
    if (!ok || nom.isEmpty()) return;

    auto res = factorytree::rechercherParNom(usine_, nom.toStdString());

    if (res.empty()) {
        console_->append("Aucun resultat pour : " + nom);
    } else {
        QStringList l;
        for (const auto& e : res) l << QString::fromStdString(e->getNom());
        console_->append("Trouves : " + l.join(", "));
    }
}

void MainWindow::mesurerAsync() {
    if (capteurs_.empty()) return;
    auto c = capteurs_.front();
    auto fut = simulation_->mesurerAsync(c, 120.0);
    double v = fut.get();
    console_->append(QString("Mesure async sur %1 = %2")
        .arg(QString::fromStdString(c->getNom()))
        .arg(v, 0, 'f', 2));
}

void MainWindow::marquerPanne() {
    if (!usine_) return;
    auto machines = rechercherParType(usine_, TypeEquipement::MACHINE);
    if (machines.empty()) return;
    if (auto m = std::dynamic_pointer_cast<Machine>(machines.front())) {
        m->declencherPanne();
        Journal::instance().publier(m->getNom(), "Panne declenchee", "ERROR");
    }
}

void MainWindow::reinitialiserEtats() {
    if (!usine_) return;
    auto machines = rechercherParType(usine_, TypeEquipement::MACHINE);
    for (auto& m : machines)
        if (auto mm = std::dynamic_pointer_cast<Machine>(m)) mm->demarrer();
    console_->append("Etats reinitialises.");
}

void MainWindow::testerGarantieForte() {
    if (!usine_) return;
    try {
        auto atelier = std::dynamic_pointer_cast<Atelier>(usine_->getEnfants().front());
        if (!atelier) return;
        std::vector<EquipementPtr> faux = {std::make_shared<Machine>("Intruse", 1.0)};
        atelier->remplacerEnfants(faux);
        console_->append("ERREUR : aucune exception levee !");
    } catch (const EquipementException& ex) {
        console_->append(QString("Garantie forte OK : %1")
            .arg(QString::fromUtf8(ex.what())));
    }
}

// ============================================================
//  NOUVEAUX SLOTS : CREATION / SUPPRESSION DYNAMIQUE
// ============================================================

void MainWindow::ajouterAtelier() {
    if (!usine_) return;
    bool ok = false;
    QString nom = QInputDialog::getText(this, "Nouvel atelier",
        "Nom de l'atelier :", QLineEdit::Normal, "Atelier X", &ok);
    if (!ok || nom.isEmpty()) return;

    try {
        usine_->ajouter(std::make_shared<Atelier>(nom.toStdString()));
        Journal::instance().publier("GUI", "Atelier cree : " + nom.toStdString());
        console_->append("Atelier ajoute : " + nom);
        rafraichir();
    } catch (const EquipementException& ex) {
        QMessageBox::warning(this, "Erreur", QString::fromUtf8(ex.what()));
    }
}

void MainWindow::ajouterLigne() {
    auto sel = selectionne();
    auto atelier = std::dynamic_pointer_cast<Atelier>(sel);
    if (!atelier) {
        QMessageBox::information(this, "Ajouter une ligne",
            "Selectionnez d'abord un atelier dans l'arbre.");
        return;
    }

    bool ok = false;
    QString nom = QInputDialog::getText(this, "Nouvelle ligne",
        "Nom de la ligne :", QLineEdit::Normal, "Ligne X", &ok);
    if (!ok || nom.isEmpty()) return;

    try {
        atelier->ajouter(std::make_shared<LigneProduction>(nom.toStdString()));
        Journal::instance().publier("GUI",
            "Ligne creee : " + nom.toStdString() + " dans " + atelier->getNom());
        console_->append("Ligne ajoutee : " + nom);
        rafraichir();
    } catch (const EquipementException& ex) {
        QMessageBox::warning(this, "Erreur", QString::fromUtf8(ex.what()));
    }
}

void MainWindow::ajouterMachine() {
    auto sel = selectionne();
    auto ligne = std::dynamic_pointer_cast<LigneProduction>(sel);
    if (!ligne) {
        QMessageBox::information(this, "Ajouter une machine",
            "Selectionnez d'abord une ligne dans l'arbre.");
        return;
    }

    bool ok = false;
    QString nom = QInputDialog::getText(this, "Nouvelle machine",
        "Nom de la machine :", QLineEdit::Normal, "Machine X", &ok);
    if (!ok || nom.isEmpty()) return;

    double puissance = QInputDialog::getDouble(this, "Nouvelle machine",
        "Puissance (kW) :", 10.0, 0.0, 1000.0, 1, &ok);
    if (!ok) return;

    try {
        ligne->ajouter(std::make_shared<Machine>(nom.toStdString(), puissance));
        Journal::instance().publier("GUI", "Machine creee : " + nom.toStdString());
        console_->append("Machine ajoutee : " + nom);
        rafraichir();
    } catch (const EquipementException& ex) {
        QMessageBox::warning(this, "Erreur", QString::fromUtf8(ex.what()));
    }
}

void MainWindow::ajouterCapteur() {
    auto sel = selectionne();
    auto machine = std::dynamic_pointer_cast<Machine>(sel);
    if (!machine) {
        QMessageBox::information(this, "Ajouter un capteur",
            "Selectionnez d'abord une machine dans l'arbre.");
        return;
    }

    bool ok = false;
    QString nom = QInputDialog::getText(this, "Nouveau capteur",
        "Nom du capteur :", QLineEdit::Normal, "Cap X", &ok);
    if (!ok || nom.isEmpty()) return;

    QString typeMesure = QInputDialog::getText(this, "Nouveau capteur",
        "Type de mesure (temperature, vibration, pression...) :",
        QLineEdit::Normal, "temperature", &ok);
    if (!ok || typeMesure.isEmpty()) return;

    double seuil = QInputDialog::getDouble(this, "Nouveau capteur",
        "Seuil d'alarme :", 50.0, 0.0, 1000.0, 1, &ok);
    if (!ok) return;

    try {
        machine->ajouter(std::make_shared<Capteur>(
            nom.toStdString(), typeMesure.toStdString(), seuil));
        Journal::instance().publier("GUI", "Capteur cree : " + nom.toStdString());
        console_->append("Capteur ajoute : " + nom);
        collecterCapteurs();   // ⬅️ la simulation detecte le nouveau capteur
        rafraichir();
    } catch (const EquipementException& ex) {
        QMessageBox::warning(this, "Erreur", QString::fromUtf8(ex.what()));
    }
}

void MainWindow::retirerSelectionne() {
    if (!usine_) return;
    auto sel = selectionne();
    if (!sel) {
        QMessageBox::information(this, "Retirer",
            "Selectionnez d'abord un equipement dans l'arbre.");
        return;
    }
    if (sel == usine_) {
        QMessageBox::warning(this, "Retirer",
            "Impossible de retirer la racine (usine).");
        return;
    }

    auto parent = trouverParent(usine_, sel);
    if (!parent) {
        QMessageBox::warning(this, "Retirer", "Parent introuvable.");
        return;
    }

    auto rep = QMessageBox::question(this, "Confirmer",
        QString("Retirer '%1' ?").arg(QString::fromStdString(sel->getNom())),
        QMessageBox::Yes | QMessageBox::No);
    if (rep != QMessageBox::Yes) return;

    try {
        std::string nom = sel->getNom();
        parent->retirer(sel);
        Journal::instance().publier("GUI", "Retire : " + nom);
        console_->append("Retire : " + QString::fromStdString(nom));
        collecterCapteurs();   // ⬅️ au cas ou un capteur a ete retire
        rafraichir();
    } catch (const EquipementException& ex) {
        QMessageBox::warning(this, "Erreur", QString::fromUtf8(ex.what()));
    }
}

} // namespace factorytree