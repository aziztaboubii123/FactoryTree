#pragma once
#include <memory>
#include <string>
#include <unordered_map>
#include <vector>

namespace factorytree {

template <typename T>
class Registre {
public:
    void enregistrer(const std::string& cle, std::shared_ptr<T> obj) {
        elements_[cle] = std::move(obj);
    }
    std::shared_ptr<T> trouver(const std::string& cle) const {
        auto it = elements_.find(cle);
        return it == elements_.end() ? nullptr : it->second;
    }
    std::vector<std::shared_ptr<T>> tous() const {
        std::vector<std::shared_ptr<T>> v;
        v.reserve(elements_.size());
        for (const auto& kv : elements_) v.push_back(kv.second);
        return v;
    }
    size_t taille() const noexcept { return elements_.size(); }

private:
    std::unordered_map<std::string, std::shared_ptr<T>> elements_;
};

} // namespace factorytree