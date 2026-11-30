#ifndef VILLE_H
#define VILLE_H

#include <QList>
#include <QString>
#include "batiment.h"

class Maison;
class Usine;
class Parc;

// La ville possède tous les bâtiments et gère population, budget et ressources.
class Ville
{
public:
    explicit Ville(const QString &nom = "VirtualCity", int budgetInitial = 10000);
    ~Ville();   // supprime tous les bâtiments

    // Une ville possède ses bâtiments (pointeurs) : on interdit la copie
    // pour éviter qu'un même bâtiment soit supprimé deux fois.
    Ville(const Ville &) = delete;
    Ville &operator=(const Ville &) = delete;

    // ===================== Gestion des bâtiments =====================
    // Renvoient le bâtiment créé, ou nullptr si le budget est insuffisant.
    Maison *construireMaison(const QString &nom = "Maison");
    Usine *construireUsine(const QString &nom = "Usine");
    Parc *construireParc(const QString &nom = "Parc");

    bool supprimerBatiment(int id);            // rembourse 50 % du prix
    bool ameliorerBatiment(int id);            // payant : voir getCoutAmelioration()
    bool renommerBatiment(int id, const QString &nouveauNom);

    Batiment *trouverBatiment(int id) const;
    Batiment *batimentEn(const QPoint &caseCarte) const;   // nullptr si la case est libre
    const QList<Batiment *> &getBatiments() const { return m_batiments; }
    int compterBatiments(const QString &type) const;   // "Maison", "Usine" ou "Parc"

    // ===================== Gestion des habitants =====================
    int ajouterHabitants(int nombre);   // renvoie le nombre réellement ajouté (limité par la capacité)
    int retirerHabitants(int nombre);   // renvoie le nombre réellement retiré
    int getPopulation() const { return m_population; }
    int getCapaciteTotale() const;

    // ===================== Ressources =====================
    double getProductionEau() const;
    double getProductionElectricite() const;
    double getConsommationEau() const;
    double getConsommationElectricite() const;
    double getPollution() const;
    double getBonusParcs() const;

    int getBudget() const { return m_budget; }
    double getSatisfaction() const { return m_satisfaction; }
    double getDechets() const { return m_dechets; }
    QString getNom() const { return m_nom; }

    // Calcule la satisfaction (0 à 100) à partir de l'état actuel de la ville.
    double calculerSatisfaction() const;

    // Revenus et dépenses d'un cycle (affichables dans l'interface).
    int getImpotsParCycle() const;
    int getEntretienParCycle() const;

    // Avance la ville d'un cycle : budget, satisfaction, évolution de la population.
    void finDeCycle();

    // ===================== Effets des événements =====================
    // Ces méthodes sont appelées par la classe Simulation.
    void setMultiplicateurElectricite(double m) { m_multiplicateurElectricite = m; }
    void setMalusSatisfaction(double malus) { m_malusSatisfaction = malus; }
    void setUsinesEnMarche(bool enMarche);
    void setGreveJardiniers(bool greve);
    void ajouterDechets(double quantite) { m_dechets += quantite; }
    bool nettoyer();   // service de nettoyage : coûte COUT_NETTOYAGE, supprime les déchets

    static const int COUT_NETTOYAGE = 800;

private:
    bool payer(int montant);   // retire l'argent si le budget suffit
    void ajusterPopulationACapacite();

    QString m_nom;
    QList<Batiment *> m_batiments;
    int m_budget;
    int m_population;
    double m_satisfaction;
    double m_dechets;

    // État modifié par les événements
    double m_multiplicateurElectricite;
    double m_malusSatisfaction;
    bool m_usinesEnMarche;
    bool m_greveJardiniers;
};

#endif // VILLE_H
