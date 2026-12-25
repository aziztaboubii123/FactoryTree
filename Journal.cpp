#include "Journal.h"

namespace factorytree {

Journal::~Journal() { arreter(); }
Journal& Journal::instance() { static Journal j; return j; }

void Journal::demarrer() {
    bool attendu = false;
    if (!actif_.compare_exchange_strong(attendu, true)) return;
    stop_ = false;
    worker_ = std::thread(&Journal::boucleConsommateur, this);
}

void Journal::arreter() {
    if (!actif_.load()) return;
    stop_ = true;
    cv_.notify_all();
    if (worker_.joinable()) worker_.join();
    actif_ = false;
}

void Journal::publier(const std::string& source, const std::string& message,
                      const std::string& niveau) {
    Evenement e{std::chrono::system_clock::now(), source, message, niveau};
    { std::lock_guard<std::mutex> lock(mutex_); file_.push(e); }
    cv_.notify_one();
}

std::vector<Evenement> Journal::extraire() const {
    std::lock_guard<std::mutex> lock(mutex_);
    return historique_;
}

size_t Journal::compteur() const {
    std::lock_guard<std::mutex> lock(mutex_);
    return historique_.size();
}

void Journal::boucleConsommateur() {
    while (true) {
        Evenement e;
        {
            std::unique_lock<std::mutex> lock(mutex_);
            cv_.wait(lock, [this] { return stop_.load() || !file_.empty(); });
            if (stop_.load() && file_.empty()) break;
            e = file_.front();
            file_.pop();
            historique_.push_back(e);
            if (historique_.size() > 50000)
                historique_.erase(historique_.begin());
        }
    }
}

} // namespace factorytree