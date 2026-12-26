#pragma once
#include <QSqlDatabase>
#include <QString>
#include <tuple>
#include <vector>
#include "Journal.h"

namespace factorytree {

class BaseDeDonnee {
public:
    BaseDeDonnee();
    ~BaseDeDonnee();
    BaseDeDonnee(const BaseDeDonnee&) = delete;
    BaseDeDonnee& operator=(const BaseDeDonnee&) = delete;

    bool ouvrir(const QString& chemin);
    void fermer();

    bool enregistrerEvenement(const Evenement& e);
    bool enregistrerMesure(const std::string& capteur, double valeur,
                           const std::string& etat);

    std::vector<Evenement> lireEvenements(int limite = 100);
    std::vector<std::tuple<QString, double, QString, qint64>>
    lireMesures(int limite = 100);

    QString derniereErreur() const noexcept { return derniereErreur_; }

private:
    bool creerSchema();
    QSqlDatabase db_;
    QString derniereErreur_;
};

} // namespace factorytree