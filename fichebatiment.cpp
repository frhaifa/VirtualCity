#include "fichebatiment.h"

#include "maison.h"
#include "parc.h"
#include "usine.h"
#include "ville.h"

#include <QGraphicsDropShadowEffect>
#include <QGridLayout>
#include <QHBoxLayout>
#include <QLabel>
#include <QProgressBar>
#include <QPushButton>
#include <QVBoxLayout>

FicheBatiment::FicheBatiment(QWidget *parent)
    : QFrame(parent)
{
    setObjectName("fiche");
    setFixedWidth(300);
    setStyleSheet(R"(
        QFrame#fiche { background: white; border: 1px solid #d5dde6; border-radius: 14px; }
        QLabel { background: transparent; color: #2b3440; }
        QLabel#titre { font-size: 15px; font-weight: bold; color: #1f5f2f; }
        QLabel#sousTitre { color: #6b7785; }
        QLabel#info { color: #4a5563; font-style: italic; }
        QProgressBar { background: #e8edf2; border: none; border-radius: 4px; min-height: 8px; max-height: 8px; }
        QPushButton { background: #f1f5f9; border: 1px solid #d5dde6; border-radius: 8px; padding: 5px 8px; }
        QPushButton:hover { background: #e3ebf3; }
        QPushButton:disabled { color: #a0a8b0; }
        QPushButton#demolir { color: #b71c1c; }
        QPushButton#fermer { border: none; background: transparent; font-weight: bold; padding: 0 4px; }
    )");

    auto *ombre = new QGraphicsDropShadowEffect(this);
    ombre->setBlurRadius(24);
    ombre->setOffset(0, 4);
    ombre->setColor(QColor(0, 0, 0, 70));
    setGraphicsEffect(ombre);

    auto *layout = new QVBoxLayout(this);
    layout->setContentsMargins(14, 10, 14, 12);
    layout->setSpacing(6);

    // En-tête : nom + bouton fermer
    auto *entete = new QHBoxLayout;
    m_titre = new QLabel;
    m_titre->setObjectName("titre");
    auto *btnFermer = new QPushButton("✕");
    btnFermer->setObjectName("fermer");
    btnFermer->setCursor(Qt::PointingHandCursor);
    entete->addWidget(m_titre, 1);
    entete->addWidget(btnFermer);
    layout->addLayout(entete);

    m_sousTitre = new QLabel;
    m_sousTitre->setObjectName("sousTitre");
    layout->addWidget(m_sousTitre);

    // Lignes "nom ......... valeur" + barre
    auto *grille = new QGridLayout;
    grille->setVerticalSpacing(2);
    for (int i = 0; i < NB_LIGNES; ++i) {
        m_noms[i] = new QLabel;
        m_valeurs[i] = new QLabel;
        m_valeurs[i]->setAlignment(Qt::AlignRight | Qt::AlignVCenter);
        m_barres[i] = new QProgressBar;
        m_barres[i]->setRange(0, 100);
        m_barres[i]->setTextVisible(false);
        grille->addWidget(m_noms[i], 2 * i, 0);
        grille->addWidget(m_valeurs[i], 2 * i, 1);
        grille->addWidget(m_barres[i], 2 * i + 1, 0, 1, 2);
    }
    layout->addLayout(grille);

    m_info = new QLabel;
    m_info->setObjectName("info");
    m_info->setWordWrap(true);
    layout->addWidget(m_info);

    // Actions
    auto *actions = new QHBoxLayout;
    m_btnAmeliorer = new QPushButton;
    m_btnRenommer = new QPushButton("✏");
    m_btnRenommer->setToolTip("Renommer");
    m_btnDemolir = new QPushButton("🚜 Démolir");
    m_btnDemolir->setObjectName("demolir");
    actions->addWidget(m_btnAmeliorer, 1);
    actions->addWidget(m_btnRenommer);
    actions->addWidget(m_btnDemolir);
    layout->addLayout(actions);

    for (QPushButton *b : {m_btnAmeliorer, m_btnRenommer, m_btnDemolir, btnFermer})
        b->setFocusPolicy(Qt::NoFocus);

    connect(m_btnAmeliorer, &QPushButton::clicked, this, [this] { emit ameliorer(m_id); });
    connect(m_btnRenommer, &QPushButton::clicked, this, [this] { emit renommer(m_id); });
    connect(m_btnDemolir, &QPushButton::clicked, this, [this] { emit demolir(m_id); });
    connect(btnFermer, &QPushButton::clicked, this, &FicheBatiment::fermer);

    hide();
}

void FicheBatiment::ligne(int i, const QString &nom, double qualite, const QString &valeur)
{
    qualite = qBound(0.0, qualite, 1.0);
    m_noms[i]->setText(nom);
    m_valeurs[i]->setText(valeur);
    m_barres[i]->setValue(qRound(qualite * 100));
    QString couleur = qualite >= 0.6 ? "#43a047" : (qualite >= 0.3 ? "#fb8c00" : "#e53935");
    m_barres[i]->setStyleSheet(QString("QProgressBar::chunk { background: %1; border-radius: 4px; }").arg(couleur));
    m_noms[i]->show();
    m_valeurs[i]->show();
    m_barres[i]->show();
}

void FicheBatiment::masquerLigne(int i)
{
    m_noms[i]->hide();
    m_valeurs[i]->hide();
    m_barres[i]->hide();
}

// Part des besoins couverts (1 = tout va bien)
static double couverture(double production, double consommation)
{
    return consommation <= 0 ? 1.0 : qMin(1.0, production / consommation);
}

void FicheBatiment::afficher(const Batiment *b, const Ville &ville)
{
    m_id = b->getId();
    m_titre->setText(b->getNom());
    m_sousTitre->setText(QString("%1 · niveau %2").arg(b->getType()).arg(b->getNiveau()));

    int coutAmelioration = b->getCoutAmelioration();
    m_btnAmeliorer->setText(QString("⬆ Améliorer (%1)").arg(coutAmelioration));
    m_btnAmeliorer->setEnabled(ville.getBudget() >= coutAmelioration);

    if (const Maison *m = dynamic_cast<const Maison *>(b)) {
        // La population totale est répartie entre les maisons selon leur capacité
        int capacite = m->getCapaciteHabitants();
        int capaciteTotale = ville.getCapaciteTotale();
        int residents = capaciteTotale > 0 ? qRound(double(ville.getPopulation()) * capacite / capaciteTotale) : 0;
        double eau = couverture(ville.getProductionEau(), ville.getConsommationEau());
        double elec = couverture(ville.getProductionElectricite(), ville.getConsommationElectricite());
        double pollution = ville.getPollution();

        ligne(0, "👥 Résidents", double(residents) / capacite, QString("%1 / %2").arg(residents).arg(capacite));
        ligne(1, "💧 Eau", eau, eau >= 1.0 ? "Suffisante" : "Pénurie !");
        ligne(2, "⚡ Électricité", elec, elec >= 1.0 ? "Suffisante" : "Pénurie !");
        ligne(3, "🌿 Environnement", 1.0 - pollution / 60.0, QString("pollution %1").arg(pollution, 0, 'f', 0));
        m_info->setText(QString("Bonheur des habitants : %1 %").arg(int(ville.calculerSatisfaction())));
    } else if (const Usine *u = dynamic_cast<const Usine *>(b)) {
        bool marche = u->estEnMarche();
        ligne(0, "💧 Production d'eau", u->getProductionEau() / 150.0,
              QString("%1 m³").arg(u->getProductionEau(), 0, 'f', 0));
        ligne(1, "⚡ Production élec.", u->getProductionElectricite() / 250.0,
              QString("%1 kWh").arg(u->getProductionElectricite(), 0, 'f', 0));
        ligne(2, "🏭 Pollution", 1.0 - u->getPollution() / 30.0, QString("+%1").arg(u->getPollution(), 0, 'f', 1));
        ligne(3, "⚙ État", marche ? 1.0 : 0.05, marche ? "En marche" : "À l'arrêt");
        m_info->setText(QString("Consomme %1 m³ d'eau et %2 kWh par cycle.")
                            .arg(u->getConsommationEau(), 0, 'f', 0)
                            .arg(u->getConsommationElectricite(), 0, 'f', 0));
    } else if (const Parc *p = dynamic_cast<const Parc *>(b)) {
        bool greve = p->estEnGreve();
        ligne(0, "😊 Bien-être", p->getBonusSatisfaction() / 15.0,
              QString("+%1").arg(p->getBonusSatisfaction(), 0, 'f', 1));
        ligne(1, "🌿 Absorbe la pollution", -p->getPollution() / 10.0, QString("%1").arg(p->getPollution(), 0, 'f', 0));
        ligne(2, "🌱 Jardiniers", greve ? 0.15 : 1.0, greve ? "En grève !" : "Au travail");
        masquerLigne(3);
        m_info->setText(QString("Arrosage : %1 m³ d'eau par cycle.").arg(p->getConsommationEau(), 0, 'f', 0));
    }

    adjustSize();
    show();
    raise();
}
