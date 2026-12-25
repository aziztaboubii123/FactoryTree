#pragma once
#include "Iterateurs.h"

namespace factorytree {

inline std::vector<EquipementPtr>
rechercher(EquipementPtr racine,
           ParcoursFiltre::Predicat pred,
           TypeParcours parcours = TypeParcours::PROFONDEUR) {
    std::vector<EquipementPtr> resultat;
    ParcoursFiltre it(racine->createIterator(parcours), std::move(pred));
    while (it.hasNext()) resultat.push_back(it.next());
    return resultat;
}

inline std::vector<EquipementPtr>
rechercherParNom(EquipementPtr racine, const std::string& nom) {
    return rechercher(racine, [nom](const Equipement& e) {
        return e.getNom().find(nom) != std::string::npos;
    });
}

inline std::vector<EquipementPtr>
rechercherParType(EquipementPtr racine, TypeEquipement type) {
    return rechercher(racine,
        [type](const Equipement& e) { return e.getType() == type; });
}

inline std::vector<EquipementPtr>
rechercherParEtat(EquipementPtr racine, Etat etat) {
    return rechercher(racine,
        [etat](const Equipement& e) { return e.getEtat() == etat; });
}

inline EquipementPtr rechercherParId(EquipementPtr racine, int id) {
    auto r = rechercher(racine,
        [id](const Equipement& e) { return e.getId() == id; });
    return r.empty() ? nullptr : r.front();
}

} // namespace factorytree