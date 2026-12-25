#pragma once
#include <QComboBox>
#include <QLabel>
#include <QMainWindow>
#include <QPushButton>
#include <QTableWidget>
#include <QTextEdit>
#include <QTimer>
#include <QTreeWidget>
#include <memory>
#include <vector>
#include "BaseDeDonnee.h"
#include "Composites.h"
#include "Simulation.h"

namespace factorytree {

class MainWindow : public QMainWindow {
    Q_OBJECT
public:
    explicit MainWindow(BaseDeDonnee* db, QWidget* parent = nullptr);
    void setUsine(EquipementPtr usine);
    ~MainWindow() override;

private slots:
    void rafraichir();
    void lancerSimulation();
    void arreterSimulation();
    void parcourirDFS();
    void parcourirBFS();
    void rechercherParNom();
    void testerGarantieForte();
    void mesurerAsync();
    void marquerPanne();
    void reinitialiserEtats();

    // ⬇️ NOUVEAUX SLOTS (creation / suppression dynamique)
    void ajouterAtelier();
    void ajouterLigne();
    void ajouterMachine();
    void ajouterCapteur();
    void retirerSelectionne();

private:
    void construireUI();
    void remplirArbre(QTreeWidgetItem* parent, const EquipementPtr& e);
    void collecterCapteurs();
    EquipementPtr selectionne();
    EquipementPtr trouverParent(EquipementPtr racine, EquipementPtr cible) const;

    BaseDeDonnee* db_ = nullptr;
    EquipementPtr usine_;
    std::unique_ptr<Simulation> simulation_;
    std::vector<std::shared_ptr<Capteur>> capteurs_;

    size_t dernierCompteurJournal_ = 0;
    double derniereValeurCapteur_[100] = {};
    bool   premiereMesure_ = true;

    QTreeWidget*   arbre_      = nullptr;
    QTextEdit*     console_    = nullptr;
    QTableWidget*  tableEvts_  = nullptr;
    QTableWidget*  tableMes_   = nullptr;
    QLabel*        lblEtat_    = nullptr;
    QLabel*        lblConso_   = nullptr;
    QLabel*        lblAlarmes_ = nullptr;

    // Boutons existants
    QPushButton*   btnStart_   = nullptr;
    QPushButton*   btnStop_    = nullptr;
    QPushButton*   btnDFS_     = nullptr;
    QPushButton*   btnBFS_     = nullptr;
    QPushButton*   btnSearch_  = nullptr;
    QPushButton*   btnAsync_   = nullptr;
    QPushButton*   btnPanne_   = nullptr;
    QPushButton*   btnReset_   = nullptr;
    QPushButton*   btnFort_    = nullptr;

    // ⬇️ NOUVEAUX BOUTONS (creation / suppression)
    QPushButton*   btnAddAtelier_  = nullptr;
    QPushButton*   btnAddLigne_    = nullptr;
    QPushButton*   btnAddMachine_  = nullptr;
    QPushButton*   btnAddCapteur_  = nullptr;
    QPushButton*   btnRetirer_     = nullptr;

    QTimer*        timer_      = nullptr;
};

} // namespace factorytree