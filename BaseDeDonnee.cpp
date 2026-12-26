#include "BaseDeDonnee.h"
#include "Exceptions.h"
#include <QSqlError>
#include <QSqlQuery>
#include <QVariant>
#include <chrono>

namespace factorytree {

BaseDeDonnee::BaseDeDonnee() = default;
BaseDeDonnee::~BaseDeDonnee() { fermer(); }

bool BaseDeDonnee::ouvrir(const QString& chemin) {
    db_ = QSqlDatabase::addDatabase("QSQLITE", "factorytree");
    db_.setDatabaseName(chemin);
    if (!db_.open()) {
        derniereErreur_ = db_.lastError().text();
        return false;
    }
    return creerSchema();
}

void BaseDeDonnee::fermer() {
    if (db_.isOpen()) db_.close();
    db_ = QSqlDatabase();
    if (QSqlDatabase::contains("factorytree"))
        QSqlDatabase::removeDatabase("factorytree");
}

bool BaseDeDonnee::creerSchema() {
    QSqlQuery q(db_);
    if (!q.exec("CREATE TABLE IF NOT EXISTS evenements ("
                " id INTEGER PRIMARY KEY AUTOINCREMENT,"
                " horodatage INTEGER, source TEXT, niveau TEXT, message TEXT)")) {
        derniereErreur_ = q.lastError().text();
        return false;
    }
    if (!q.exec("CREATE TABLE IF NOT EXISTS mesures ("
                " id INTEGER PRIMARY KEY AUTOINCREMENT,"
                " horodatage INTEGER, capteur TEXT, valeur REAL, etat TEXT)")) {
        derniereErreur_ = q.lastError().text();
        return false;
    }
    return true;
}

bool BaseDeDonnee::enregistrerEvenement(const Evenement& e) {
    QSqlQuery q(db_);
    q.prepare("INSERT INTO evenements (horodatage, source, niveau, message) "
              "VALUES (?, ?, ?, ?)");
    auto t = std::chrono::duration_cast<std::chrono::seconds>(
        e.horodatage.time_since_epoch()).count();
    q.addBindValue(static_cast<qint64>(t));
    q.addBindValue(QString::fromStdString(e.source));
    q.addBindValue(QString::fromStdString(e.niveau));
    q.addBindValue(QString::fromStdString(e.message));
    if (!q.exec()) { derniereErreur_ = q.lastError().text(); return false; }
    return true;
}

bool BaseDeDonnee::enregistrerMesure(const std::string& capteur, double valeur,
                                     const std::string& etat) {
    QSqlQuery q(db_);
    q.prepare("INSERT INTO mesures (horodatage, capteur, valeur, etat) "
              "VALUES (?, ?, ?, ?)");
    auto t = std::chrono::duration_cast<std::chrono::seconds>(
        std::chrono::system_clock::now().time_since_epoch()).count();
    q.addBindValue(static_cast<qint64>(t));
    q.addBindValue(QString::fromStdString(capteur));
    q.addBindValue(valeur);
    q.addBindValue(QString::fromStdString(etat));
    if (!q.exec()) { derniereErreur_ = q.lastError().text(); return false; }
    return true;
}

std::vector<Evenement> BaseDeDonnee::lireEvenements(int limite) {
    std::vector<Evenement> res;
    QSqlQuery q(db_);
    q.prepare("SELECT horodatage, source, niveau, message FROM evenements "
              "ORDER BY id DESC LIMIT ?");
    q.addBindValue(limite);
    if (!q.exec()) { derniereErreur_ = q.lastError().text(); return res; }
    while (q.next()) {
        Evenement e;
        e.horodatage = std::chrono::system_clock::time_point(
            std::chrono::seconds(q.value(0).toLongLong()));
        e.source  = q.value(1).toString().toStdString();
        e.niveau  = q.value(2).toString().toStdString();
        e.message = q.value(3).toString().toStdString();
        res.push_back(e);
    }
    return res;
}

std::vector<std::tuple<QString, double, QString, qint64>>
BaseDeDonnee::lireMesures(int limite) {
    std::vector<std::tuple<QString, double, QString, qint64>> res;
    QSqlQuery q(db_);
    q.prepare("SELECT capteur, valeur, etat, horodatage FROM mesures "
              "ORDER BY id DESC LIMIT ?");
    q.addBindValue(limite);
    if (!q.exec()) { derniereErreur_ = q.lastError().text(); return res; }
    while (q.next()) {
        res.emplace_back(q.value(0).toString(), q.value(1).toDouble(),
                         q.value(2).toString(), q.value(3).toLongLong());
    }
    return res;
}

} // namespace factorytree