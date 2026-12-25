#pragma once
#include <functional>
#include <queue>
#include <stack>
#include "Equipement.h"

namespace factorytree {

class IterateurEquipement {
public:
    virtual ~IterateurEquipement() = default;
    virtual bool hasNext() const = 0;
    virtual EquipementPtr next() = 0;
};

class ParcoursProfondeur : public IterateurEquipement {
public:
    explicit ParcoursProfondeur(EquipementPtr racine) {
        if (racine) pile_.push(std::move(racine));
    }
    bool hasNext() const override { return !pile_.empty(); }
    EquipementPtr next() override {
        EquipementPtr courant = pile_.top();
        pile_.pop();
        const auto& enf = courant->enfants();
        for (auto it = enf.rbegin(); it != enf.rend(); ++it) pile_.push(*it);
        return courant;
    }
private:
    std::stack<EquipementPtr> pile_;
};

class ParcoursLargeur : public IterateurEquipement {
public:
    explicit ParcoursLargeur(EquipementPtr racine) {
        if (racine) file_.push(std::move(racine));
    }
    bool hasNext() const override { return !file_.empty(); }
    EquipementPtr next() override {
        EquipementPtr courant = file_.front();
        file_.pop();
        for (const auto& e : courant->enfants()) file_.push(e);
        return courant;
    }
private:
    std::queue<EquipementPtr> file_;
};

class ParcoursFiltre : public IterateurEquipement {
public:
    using Predicat = std::function<bool(const Equipement&)>;

    ParcoursFiltre(std::unique_ptr<IterateurEquipement> base, Predicat pred)
        : base_(std::move(base)), pred_(std::move(pred)) { avancer(); }

    bool hasNext() const override { return prochain_ != nullptr; }
    EquipementPtr next() override {
        EquipementPtr res = prochain_;
        avancer();
        return res;
    }
private:
    void avancer() {
        prochain_ = nullptr;
        while (base_->hasNext()) {
            EquipementPtr e = base_->next();
            if (pred_(*e)) { prochain_ = e; return; }
        }
    }
    std::unique_ptr<IterateurEquipement> base_;
    Predicat pred_;
    EquipementPtr prochain_;
};

inline std::unique_ptr<IterateurEquipement>
Equipement::createIterator(TypeParcours type) {
    if (type == TypeParcours::LARGEUR)
        return std::make_unique<ParcoursLargeur>(shared_from_this());
    return std::make_unique<ParcoursProfondeur>(shared_from_this());
}

} // namespace factorytree