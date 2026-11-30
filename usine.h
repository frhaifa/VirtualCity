#ifndef USINE_H
#define USINE_H

#include "batiment.h"

// Une usine produit de l'eau et de l'électricité, mais pollue.
class Usine : public Batiment
{
public:
    explicit Usine(const QString &nom = "Usine",
                   double productionEau = 60.0,
                   double productionElectricite = 100.0,
                   double pollution = 10.0);

    QString getType() const override { return "Usine"; }
    QString getDescription() const override;

    // Si l'usine est à l'arrêt (ex. tempête de neige), elle ne produit rien et ne pollue pas.
    double getProductionEau() const override { return m_enMarche ? m_productionEau : 0.0; }
    double getProductionElectricite() const override { return m_enMarche ? m_productionElectricite : 0.0; }
    double getPollution() const override { return m_enMarche ? m_pollution : 0.0; }

    bool estEnMarche() const { return m_enMarche; }
    void setEnMarche(bool enMarche) { m_enMarche = enMarche; }

    void ameliorer() override;   // + 30 % de production, + 10 % de pollution

    static const int COUT = 3000;

private:
    double m_productionEau;          // m³ par cycle
    double m_productionElectricite;  // kWh par cycle
    double m_pollution;              // points de pollution par cycle
    bool m_enMarche;
};

#endif // USINE_H
