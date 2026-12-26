#include "Simulation.h"
#include "Journal.h"
#include <chrono>
#include <random>

namespace factorytree {

Simulation::~Simulation() { arreter(); }

void Simulation::demarrer(std::vector<std::shared_ptr<Capteur>> capteurs,
                          int intervalleMs) {
    if (actif_.exchange(true)) return;
    thread_ = std::thread(&Simulation::boucle, this,
                          std::move(capteurs), intervalleMs);
    Journal::instance().publier("Simulation", "Simulation demarree");
}

void Simulation::arreter() {
    if (!actif_.exchange(false)) return;
    if (thread_.joinable()) thread_.join();
    Journal::instance().publier("Simulation", "Simulation arretee");
}

std::future<double> Simulation::mesurerAsync(std::shared_ptr<Capteur> capteur,
                                             double valeur) {
    return std::async(std::launch::async, [capteur, valeur]() {
        if (!capteur) throw EquipementNulException();
        capteur->mesurer(valeur);
        return capteur->getValeur();
    });
}

void Simulation::boucle(std::vector<std::shared_ptr<Capteur>> capteurs,
                        int intervalleMs) {
    std::mt19937 rng(std::random_device{}());
    while (actif_.load()) {
        for (auto& c : capteurs) {
            if (!actif_.load()) break;

            // ⬇️ Distribution adaptee au seuil de CHAQUE capteur :
            //    - plage [0, 1.5 x seuil] -> parfois > seuil (ALARME),
            //      parfois < seuil (EN_MARCHE)
            std::uniform_real_distribution<double> dist(0.0, c->getSeuil() * 1.5);
            double v = dist(rng);
            c->mesurer(v);

            if (c->getEtat() == Etat::ALARME)
                Journal::instance().publier(c->getNom(),
                    "Alarme : " + std::to_string(v) + " (seuil "
                    + std::to_string(c->getSeuil()) + ")", "WARN");
        }
        std::this_thread::sleep_for(std::chrono::milliseconds(intervalleMs));
    }
}

} // namespace factorytree