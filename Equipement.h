#pragma once
#include <iostream>
#include <memory>
#include <ostream>
#include <stdexcept>
#include <string>
#include <vector>
#include "Exceptions.h"

namespace factorytree {

enum class Etat { ARRET, EN_MARCHE, ALARME, PANNE };
enum class TypeEquipement { USINE, ATELIER, LIGNE, MACHINE, CAPTEUR };
enum class TypeParcours { PROFONDEUR, LARGEUR };

inline std::string etatToString(Etat e) {
    switch (e) {
        case Etat::ARRET:     return "ARRET";
        case Etat::EN_MARCHE: return "EN_MARCHE";
        case Etat::ALARME:    return "ALARME";
        case Etat::PANNE:     return "PANNE";
    }
    return "?";
}

inline std::string typeToString(TypeEquipement t) {
    switch (t) {
        case TypeEquipement::USINE:   return "Usine";
        case TypeEquipement::ATELIER: return "Atelier";
        case TypeEquipement::LIGNE:   return "Ligne";
        case TypeEquipement::MACHINE: return "Machine";
        case TypeEquipement::CAPTEUR: return "Capteur";
    }
    return "?";
}

inline int gravite(Etat e) {
    switch (e) {
        case Etat::ARRET:     return 0;
        case Etat::EN_MARCHE: return 1;
        case Etat::ALARME:    return 2;
        case Etat::PANNE:     return 3;
    }
    return 0;
}

class Equipement;
class IterateurEquipement;
using EquipementPtr = std::shared_ptr<Equipement>;

class Equipement : public std::enable_shared_from_this<Equipement> {
public:
    Equipement(std::string nom, TypeEquipement type)
        : nom_(std::move(nom)), type_(type), id_(prochainId_++) {}
    virtual ~Equipement() = default;

    int getId() const noexcept { return id_; }
    const std::string& getNom() const noexcept { return nom_; }
    TypeEquipement getType() const noexcept { return type_; }

    virtual double getConsommation() const = 0;
    virtual Etat getEtat() const = 0;
    virtual int getNombreAlarmes() const = 0;

    virtual void afficher(int niveau = 0) const {
        std::cout << std::string(niveau * 4, ' ') << "+-- " << nom_
                  << " [" << typeToString(type_) << "]"
                  << " | " << getConsommation() << " kW"
                  << " | " << etatToString(getEtat())
                  << " | alarmes: " << getNombreAlarmes() << "\n";
    }

    std::vector<EquipementPtr> getEnfants() const {
        const auto& e = enfants();
        return {e.begin(), e.end()};
    }

    virtual void ajouter(EquipementPtr) {
        throw std::logic_error(nom_ + " est une feuille : ajout impossible");
    }
    virtual void retirer(EquipementPtr) {
        throw std::logic_error(nom_ + " est une feuille : retrait impossible");
    }

    std::unique_ptr<IterateurEquipement> createIterator(TypeParcours type);

protected:
    virtual const std::vector<EquipementPtr>& enfants() const {
        static const std::vector<EquipementPtr> vide;
        return vide;
    }
    friend class ParcoursProfondeur;
    friend class ParcoursLargeur;

private:
    std::string nom_;
    TypeEquipement type_;
    int id_;
    inline static int prochainId_ = 1;
};

inline std::ostream& operator<<(std::ostream& os, const Equipement& e) {
    return os << e.getNom() << " [" << typeToString(e.getType()) << "]";
}

} // namespace factorytree