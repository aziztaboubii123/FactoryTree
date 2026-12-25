#pragma once
#include <atomic>
#include <chrono>
#include <condition_variable>
#include <mutex>
#include <queue>
#include <string>
#include <thread>
#include <vector>

namespace factorytree {

struct Evenement {
    std::chrono::system_clock::time_point horodatage;
    std::string source;
    std::string message;
    std::string niveau;
};

class Journal {
public:
    static Journal& instance();
    void demarrer();
    void arreter();
    void publier(const std::string& source, const std::string& message,
                 const std::string& niveau = "INFO");
    std::vector<Evenement> extraire() const;
    size_t compteur() const;

private:
    Journal() = default;
    ~Journal();
    Journal(const Journal&) = delete;
    Journal& operator=(const Journal&) = delete;
    void boucleConsommateur();

    std::queue<Evenement> file_;
    mutable std::mutex mutex_;
    std::condition_variable cv_;
    std::vector<Evenement> historique_;
    std::thread worker_;
    std::atomic<bool> actif_{false};
    std::atomic<bool> stop_{false};
};

} // namespace factorytree