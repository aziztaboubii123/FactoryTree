#pragma once
#include <mutex>
#include "Composites.h"

namespace factorytree {

class Capteur : public Equipement {
public:
    Capteur(std::string nom, std::string typeMesure, double seuil, double conso = 0.01)
        : Equipement(std::move(nom), TypeEquipement::CAPTEUR),
          typeMesure_(std::move(typeMesure)), seuil_(seuil), conso_(conso) {}

    void mesurer(double valeur) {
        std::lock_guard<std::mutex> lock(mutex_);
        valeur_ = valeur;
        if (valeur_ > seuil_) { etat_ = Etat::ALARME; ++alarmes_; }
        else                  { etat_ = Etat::EN_MARCHE; }
    }

    double getValeur() const {
        std::lock_guard<std::mutex> lock(mutex_);
        return valeur_;
    }
    const std::string& getTypeMesure() const noexcept { return typeMesure_; }
    double getSeuil() const noexcept { return seuil_; }   // ⬅️ NOUVEAU

    double getConsommation() const override { return conso_; }
    Etat getEtat() const override {
        std::lock_guard<std::mutex> lock(mutex_);
        return etat_;
    }
    int getNombreAlarmes() const override {
        std::lock_guard<std::mutex> lock(mutex_);
        return alarmes_;
    }

private:
    std::string typeMesure_;
    double seuil_;
    double conso_;
    mutable std::mutex mutex_;
    double valeur_ = 0;
    Etat etat_ = Etat::EN_MARCHE;
    int alarmes_ = 0;
};

class Machine : public EquipementComposite {
public:
    Machine(std::string nom, double puissanceKw)
        : EquipementComposite(std::move(nom), TypeEquipement::MACHINE),
          puissance_(puissanceKw) {}

    void demarrer()        { etat_ = Etat::EN_MARCHE; }
    void arreter()         { etat_ = Etat::ARRET; }
    void declencherPanne() { etat_ = Etat::PANNE; }
    void declencherAlarme(){ etat_ = Etat::ALARME; ++alarmes_; }

    double getConsommation() const override {
        double propre = (etat_ == Etat::EN_MARCHE || etat_ == Etat::ALARME)
                        ? puissance_ : 0.0;
        return propre + sommeConsommation();
    }
    int getNombreAlarmes() const override { return alarmes_ + sommeAlarmes(); }

    Etat getEtat() const override {
        if (etat_ == Etat::ARRET || etat_ == Etat::PANNE) return etat_;
        Etat pire = etat_;
        for (const auto& e : enfants_)
            if (gravite(e->getEtat()) > gravite(pire)) pire = e->getEtat();
        return pire;
    }

protected:
    bool accepte(TypeEquipement t) const override {
        return t == TypeEquipement::CAPTEUR;
    }

private:
    double puissance_;
    Etat etat_ = Etat::ARRET;
    int alarmes_ = 0;
};

} // namespace factorytree