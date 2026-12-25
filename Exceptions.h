#pragma once
#include <exception>
#include <string>

namespace factorytree {

class FactoryException : public std::exception {
public:
    explicit FactoryException(std::string msg) : msg_(std::move(msg)) {}
    const char* what() const noexcept override { return msg_.c_str(); }
protected:
    std::string msg_;
};

class EquipementException : public FactoryException {
public:
    using FactoryException::FactoryException;
};

class EquipementNulException : public EquipementException {
public:
    EquipementNulException() noexcept : EquipementException("Equipement nul") {}
};

class TypeInvalideException : public EquipementException {
public:
    TypeInvalideException(const std::string& parent, const std::string& enfant)
        : EquipementException(parent + " n'accepte pas un(e) " + enfant) {}
};

class EnfantIntrouvableException : public EquipementException {
public:
    explicit EnfantIntrouvableException(const std::string& nom)
        : EquipementException("Enfant introuvable : " + nom) {}
};

class BaseDeDonneeException : public FactoryException {
public:
    using FactoryException::FactoryException;
};

} // namespace factorytree