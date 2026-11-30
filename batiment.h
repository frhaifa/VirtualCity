#ifndef BATIMENT_H
#define BATIMENT_H

#include <QPoint>
#include <QString>

// Classe mère abstraite de tous les bâtiments de la ville.
// Elle contient les informations communes (nom, coût, consommations, niveau)
// et des méthodes virtuelles que Maison, Usine et Parc redéfinissent.
class Batiment
{
public:
    Batiment(const QString &nom, int cout, double consommationEau, double consommationElectricite);
    virtual ~Batiment() = default;   // indispensable pour supprimer via un Batiment*

    // --- Accesseurs ---
    int getId() const { return m_id; }
    QString getNom() const { return m_nom; }
    int getCout() const { return m_cout; }
    int getNiveau() const { return m_niveau; }
    double getConsommationEau() const { return m_consommationEau; }
    double getConsommationElectricite() const { return m_consommationElectricite; }

    // Case occupée sur la carte (colonne x, ligne y). (-1, -1) = pas encore placé.
    QPoint getPosition() const { return m_position; }

    // --- Modificateurs ---
    void setNom(const QString &nom) { m_nom = nom; }
    void setPosition(const QPoint &position) { m_position = position; }

    // --- Méthodes purement virtuelles : chaque sous-classe DOIT les définir ---
    virtual QString getType() const = 0;        // "Maison", "Usine", "Parc"
    virtual QString getDescription() const = 0; // texte affiché dans l'interface

    // --- Effets du bâtiment sur la ville (0 par défaut, redéfinis si besoin) ---
    virtual int getCapaciteHabitants() const { return 0; }        // Maison
    virtual double getProductionEau() const { return 0.0; }       // Usine
    virtual double getProductionElectricite() const { return 0.0; } // Usine
    virtual double getPollution() const { return 0.0; }           // Usine
    virtual double getBonusSatisfaction() const { return 0.0; }   // Parc

    // --- Modification : améliorer le bâtiment ---
    int getCoutAmelioration() const;   // prix pour passer au niveau suivant
    virtual void ameliorer();          // niveau + 1 (les sous-classes ajoutent leurs effets)

protected:
    int m_id;
    QString m_nom;
    int m_cout;
    int m_niveau;
    QPoint m_position{-1, -1};
    double m_consommationEau;         // m³ par cycle
    double m_consommationElectricite;  // kWh par cycle

private:
    static int s_prochainId;           // compteur partagé pour donner un id unique
};

#endif // BATIMENT_H
