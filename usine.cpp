#include "usine.h"

Usine::Usine(const QString &nom, double productionEau, double productionElectricite, double pollution)
    : Batiment(nom, COUT, 10.0, 20.0)   // une usine consomme aussi un peu
    , m_productionEau(productionEau)
    , m_productionElectricite(productionElectricite)
    , m_pollution(pollution)
    , m_enMarche(true)
{
}

QString Usine::getDescription() const
{
    return QString("%1 (niv. %2) - Produit: %3 m³ / %4 kWh - Pollution: %5%6")
        .arg(m_nom)
        .arg(m_niveau)
        .arg(m_productionEau, 0, 'f', 1)
        .arg(m_productionElectricite, 0, 'f', 1)
        .arg(m_pollution, 0, 'f', 1)
        .arg(m_enMarche ? "" : " [À L'ARRÊT]");
}

void Usine::ameliorer()
{
    Batiment::ameliorer();
    m_productionEau *= 1.3;
    m_productionElectricite *= 1.3;
    m_pollution *= 1.1;
}
