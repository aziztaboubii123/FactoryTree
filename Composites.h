#pragma once
#include <algorithm>
#include "Equipement.h"

namespace factorytree {

class EquipementComposite : public Equipement {
public:
    using Equipement::Equipement;

    void ajouter(EquipementPtr e) override {
        if (!e) throw EquipementNulException();
        if (!accepte(e->getType()))
            throw TypeInvalideException(typeToString(getType()),
                                        typeToString(e->getType()));
        enfants_.push_back(std::move(e));
    }

    void retirer(EquipementPtr e) override {
        auto it = std::find(enfants_.begin(), enfants_.end(), e);
        if (it == enfants_.end())
            throw EnfantIntrouvableException(e ? e->getNom() : "?");
        enfants_.erase(it);
    }

    void remplacerEnfants(std::vector<EquipementPtr> nouveaux) {
        for (const auto& e : nouveaux) {
            if (!e) throw EquipementNulException();
            if (!accepte(e->getType()))
                throw TypeInvalideException(typeToString(getType()),
                                            typeToString(e->getType()));
        }
        enfants_.swap(nouveaux);
    }

    double getConsommation() const override { return sommeConsommation(); }
    int getNombreAlarmes() const override { return sommeAlarmes(); }

    Etat getEtat() const override {
        Etat pire = Etat::ARRET;
        for (const auto& e : enfants_)
            if (gravite(e->getEtat()) > gravite(pire)) pire = e->getEtat();
        return pire;
    }

    void afficher(int niveau = 0) const override {
        Equipement::afficher(niveau);
        for (const auto& e : enfants_) e->afficher(niveau + 1);
    }

protected:
    virtual bool accepte(TypeEquipement type) const = 0;
    const std::vector<EquipementPtr>& enfants() const override { return enfants_; }

    double sommeConsommation() const {
        double total = 0;
        for (const auto& e : enfants_) total += e->getConsommation();
        return total;
    }
    int sommeAlarmes() const {
        int total = 0;
        for (const auto& e : enfants_) total += e->getNombreAlarmes();
        return total;
    }

    std::vector<EquipementPtr> enfants_;
};

class LigneProduction : public EquipementComposite {
public:
    explicit LigneProduction(std::string nom)
        : EquipementComposite(std::move(nom), TypeEquipement::LIGNE) {}
protected:
    bool accepte(TypeEquipement t) const override { return t == TypeEquipement::MACHINE; }
};

class Atelier : public EquipementComposite {
public:
    explicit Atelier(std::string nom)
        : EquipementComposite(std::move(nom), TypeEquipement::ATELIER) {}
protected:
    bool accepte(TypeEquipement t) const override { return t == TypeEquipement::LIGNE; }
};

class Usine : public EquipementComposite {
public:
    explicit Usine(std::string nom)
        : EquipementComposite(std::move(nom), TypeEquipement::USINE) {}
protected:
    bool accepte(TypeEquipement t) const override { return t == TypeEquipement::ATELIER; }
};

} // namespace factorytree