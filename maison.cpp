#include "maison.h"

Maison::Maison(const QString &nom, int capacite)
    : Batiment(nom, COUT, 5.0, 8.0)   // consomme 5 m³ d'eau et 8 kWh par cycle
    , m_capacite(capacite)
{
}

QString Maison::getDescription() const
{
    return QString("%1 (niv. %2) - %3 habitants max - Eau: %4 m³ - Élec: %5 kWh")
        .arg(m_nom)
        .arg(m_niveau)
        .arg(m_capacite)
        .arg(m_consommationEau, 0, 'f', 1)
        .arg(m_consommationElectricite, 0, 'f', 1);
}

void Maison::ameliorer()
{
    Batiment::ameliorer();   // niveau + 1 et consommation en hausse
    m_capacite += 5;
}
