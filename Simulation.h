#pragma once
#include <atomic>
#include <future>
#include <memory>
#include <thread>
#include <vector>
#include "Feuilles.h"

namespace factorytree {

class Simulation {
public:
    Simulation() = default;
    ~Simulation();
    Simulation(const Simulation&) = delete;
    Simulation& operator=(const Simulation&) = delete;

    void demarrer(std::vector<std::shared_ptr<Capteur>> capteurs,
                  int intervalleMs = 1000);
    void arreter();
    std::future<double> mesurerAsync(std::shared_ptr<Capteur> capteur,
                                     double valeur);

private:
    void boucle(std::vector<std::shared_ptr<Capteur>> capteurs, int intervalleMs);

    std::atomic<bool> actif_{false};
    std::thread thread_;
};

} // namespace factorytree