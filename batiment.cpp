#include "batiment.h"

int Batiment::s_prochainId = 1;

Batiment::Batiment(const QString &nom, int cout, double consommationEau, double consommationElectricite)
    : m_id(s_prochainId++)
    , m_nom(nom)
    , m_cout(cout)
    , m_niveau(1)
    , m_consommationEau(consommationEau)
    , m_consommationElectricite(consommationElectricite)
{
}

int Batiment::getCoutAmelioration() const
{
    // Chaque niveau coûte la moitié du prix de construction, multipliée par le niveau actuel
    return (m_cout / 2) * m_niveau;
}

void Batiment::ameliorer()
{
    m_niveau++;
    // Un bâtiment plus grand consomme un peu plus
    m_consommationEau *= 1.2;
    m_consommationElectricite *= 1.2;
}
