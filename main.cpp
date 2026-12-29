#include <algorithm>
#include <iostream>
#include <memory>
#include <stdexcept>
#include <string>
#include <utility>
#include <vector>

class Enseignant {
public:
    explicit Enseignant(std::string nom) : nom_(std::move(nom)) {}
    [[nodiscard]] const std::string& nom() const { return nom_; }
private:
    std::string nom_;
};

class Departement;

class Filiere {
public:
    Filiere(std::string nom,
            std::weak_ptr<Departement> departement,
            std::weak_ptr<Enseignant> responsable = {})
        : nom_(std::move(nom)),
          departement_(std::move(departement)),
          responsable_(std::move(responsable)) {}

    void designerResponsable(std::weak_ptr<Enseignant> responsable) {
        responsable_ = std::move(responsable);
    }

    [[nodiscard]] std::string description() const;

private:
    std::string nom_;
    std::weak_ptr<Departement> departement_;   // lien montant : observe
    std::weak_ptr<Enseignant> responsable_;     // observe, ne possède pas
};

class Departement : public std::enable_shared_from_this<Departement> {
public:
    [[nodiscard]] static std::shared_ptr<Departement> creer(std::string nom) {
        return std::shared_ptr<Departement>(new Departement(std::move(nom)));
    }

    Departement(const Departement&) = delete;
    Departement& operator=(const Departement&) = delete;

    std::shared_ptr<Enseignant> recruter(std::string nom) {
        enseignants_.push_back(std::make_shared<Enseignant>(std::move(nom)));
        return enseignants_.back();
    }

    void depart(const std::shared_ptr<Enseignant>& e) {
        enseignants_.erase(
            std::remove(enseignants_.begin(), enseignants_.end(), e),
            enseignants_.end());
    }

    Filiere& ajouterFiliere(std::string nom) {
        filieres_.emplace_back(std::move(nom), weak_from_this());
        return filieres_.back();
    }

    [[nodiscard]] const std::string& nom() const { return nom_; }

private:
        explicit Departement(std::string nom) : nom_(std::move(nom)) {
        filieres_.reserve(16);
    }
    std::string nom_;
    std::vector<std::shared_ptr<Enseignant>> enseignants_; // propriété partagée
    std::vector<Filiere> filieres_;                        // composition
};

std::string Filiere::description() const {
    std::string texte = nom_;
    if (auto d = departement_.lock()) {
        texte += " (" + d->nom() + ")";
    }
    if (auto r = responsable_.lock()) {
        texte += " - responsable : " + r->nom();
    } else {
        texte += " - poste vacant";
    }
    return texte;
}

int main() {
    auto info = Departement::creer("Informatique");

    auto aicha = info->recruter("Aicha");
    auto moussa = info->recruter("Moussa");

    Filiere& licence = info->ajouterFiliere("Licence Informatique");
    licence.designerResponsable(aicha);
    std::cout << licence.description() << "\n";

    Filiere& master = info->ajouterFiliere("Master Informatique");
    std::cout << master.description() << "\n";

    // Aicha quitte le département, et on lâche notre référence
    info->depart(aicha);
    aicha.reset();

    // Le weak_ptr détecte la disparition, sans que la filière soit prévenue
    std::cout << licence.description() << "\n";
    std::cout << "Moussa est toujours la : " << moussa->nom() << "\n";
}