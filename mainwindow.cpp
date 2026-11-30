#include "mainwindow.h"
#include "ui_mainwindow.h"

#include "carteville.h"
#include "fichebatiment.h"
#include "maison.h"
#include "parc.h"
#include "usine.h"

#include <QButtonGroup>
#include <QGraphicsDropShadowEffect>
#include <QInputDialog>
#include <QLocale>
#include <QMenu>
#include <QMessageBox>
#include <QShortcut>
#include <QToolButton>

MainWindow::MainWindow(QWidget *parent)
    : QMainWindow(parent)
    , ui(new Ui::MainWindow)
{
    ui->setupUi(this);
    installerStyle();

    // ----- La carte et la fiche d'information -----
    ui->carte->setSimulation(&m_simulation);
    m_fiche = new FicheBatiment(ui->carte);   // enfant de la carte : elle flotte par-dessus
    ui->carte->setFiche(m_fiche);
    ui->panneauJournal->hide();

    connect(ui->carte, &CarteVille::caseCliquee, this, &MainWindow::caseCliquee);
    connect(ui->carte, &CarteVille::annulationOutil, this, &MainWindow::annulerOutil);
    connect(m_fiche, &FicheBatiment::ameliorer, this, &MainWindow::ameliorer);
    connect(m_fiche, &FicheBatiment::renommer, this, &MainWindow::renommer);
    connect(m_fiche, &FicheBatiment::demolir, this, &MainWindow::demolirAvecConfirmation);
    connect(m_fiche, &FicheBatiment::fermer, this, [this] { selectionner(-1); });

    // ----- Outils : un seul actif à la fois (les id suivent l'enum CarteVille::Outil) -----
    m_outils = new QButtonGroup(this);
    m_outils->addButton(ui->btnSelection, int(CarteVille::Outil::Selection));
    m_outils->addButton(ui->btnMaison, int(CarteVille::Outil::Maison));
    m_outils->addButton(ui->btnUsine, int(CarteVille::Outil::Usine));
    m_outils->addButton(ui->btnParc, int(CarteVille::Outil::Parc));
    m_outils->addButton(ui->btnDemolir, int(CarteVille::Outil::Demolir));
    connect(m_outils, &QButtonGroup::idClicked, this, [this](int id) {
        ui->carte->setOutil(static_cast<CarteVille::Outil>(id));
    });

    ui->btnMaison->setToolTip(QString("Maison : %1\n10 habitants. Raccourci : 1").arg(Maison::COUT));
    ui->btnUsine->setToolTip(QString("Usine : %1\nProduit eau et électricité, mais pollue. Raccourci : 2").arg(Usine::COUT));
    ui->btnParc->setToolTip(QString("Parc : %1\nRend les habitants heureux. Raccourci : 3").arg(Parc::COUT));
    ui->btnDemolir->setToolTip("Démolir un bâtiment (remboursé à 50 %). Raccourci : 4");
    ui->btnSelection->setToolTip("Sélectionner un bâtiment. Raccourci : Échap");
    ui->btnNettoyer->setToolTip(QString("Service de nettoyage : %1").arg(Ville::COUT_NETTOYAGE));

    // ----- Vitesse de la simulation -----
    m_vitesses = new QButtonGroup(this);
    m_vitesses->addButton(ui->btnPause, 0);
    m_vitesses->addButton(ui->btnLecture, 1);
    m_vitesses->addButton(ui->btnRapide, 2);
    m_vitesses->addButton(ui->btnTresRapide, 3);
    connect(m_vitesses, &QButtonGroup::idClicked, this, &MainWindow::changerVitesse);
    ui->btnPause->setToolTip("Pause (Espace)");
    ui->btnLecture->setToolTip("Vitesse normale");
    ui->btnRapide->setToolTip("Rapide");
    ui->btnTresRapide->setToolTip("Très rapide");
    ui->btnTourSuivant->setToolTip("Avancer d'un seul cycle");

    // ----- Autres boutons -----
    connect(ui->btnTourSuivant, &QToolButton::clicked, &m_simulation, &Simulation::cycleSuivant);
    connect(ui->btnAjouterHabitants, &QToolButton::clicked, this, &MainWindow::ajouterHabitants);
    connect(ui->btnRetirerHabitants, &QToolButton::clicked, this, &MainWindow::retirerHabitants);
    connect(ui->btnNettoyer, &QToolButton::clicked, this, &MainWindow::nettoyer);
    connect(ui->btnJournal, &QToolButton::toggled, ui->panneauJournal, &QWidget::setVisible);

    // Menu des événements à déclencher à la main (pratique pour une démonstration)
    auto *menu = new QMenu(this);
    for (int i = 1; i <= 5; ++i) {
        auto e = static_cast<Simulation::Evenement>(i);
        menu->addAction(Simulation::nomEvenement(e), this, [this, e] { m_simulation.declencherEvenement(e); });
    }
    ui->btnEvenements->setMenu(menu);
    ui->btnEvenements->setPopupMode(QToolButton::InstantPopup);

    // Les boutons ne prennent pas le focus : la barre d'espace reste disponible pour la pause
    for (QToolButton *b : findChildren<QToolButton *>())
        b->setFocusPolicy(Qt::NoFocus);

    // ----- Raccourcis clavier -----
    connect(new QShortcut(Qt::Key_Escape, this), &QShortcut::activated, this, &MainWindow::annulerOutil);
    connect(new QShortcut(Qt::Key_Space, this), &QShortcut::activated, this, [this] {
        int vitesse = (m_vitesses->checkedId() == 0) ? 1 : 0;
        m_vitesses->button(vitesse)->setChecked(true);
        changerVitesse(vitesse);
    });
    const QList<QAbstractButton *> raccourcis = {ui->btnMaison, ui->btnUsine, ui->btnParc, ui->btnDemolir};
    for (int i = 0; i < raccourcis.size(); ++i) {
        QAbstractButton *bouton = raccourcis[i];
        connect(new QShortcut(QKeySequence(Qt::Key_1 + i), this), &QShortcut::activated, bouton, &QAbstractButton::click);
    }

    // ----- Simulation -> interface -----
    connect(&m_simulation, &Simulation::cycleTermine, this, &MainWindow::rafraichir);
    connect(&m_simulation, &Simulation::message, this, &MainWindow::ajouterAuJournal);
    connect(&m_simulation, &Simulation::evenementDebute, this, &MainWindow::evenementDebute);
    connect(&m_simulation, &Simulation::evenementTermine, this, [this](const QString &texte) {
        ui->carte->annoncer(texte);
        rafraichir();
    });
    connect(&m_simulation, &Simulation::partieTerminee, this, &MainWindow::finDePartie);

    ajouterAuJournal("Bienvenue, Monsieur/Madame le Maire !");
    ui->carte->annoncer("Bienvenue ! Choisissez 🏠 Maison puis cliquez sur la carte");
    rafraichir();
}

MainWindow::~MainWindow()
{
    delete ui;
}

void MainWindow::installerStyle()
{
    setStyleSheet(R"(
        QFrame#barreHaut, QFrame#barreBas, QFrame#panneauJournal {
            background: rgba(255, 255, 255, 238);
            border: 1px solid #d5dde6;
            border-radius: 14px;
        }
        QFrame#barreHaut QLabel, QFrame#barreBas QLabel, QFrame#panneauJournal QLabel {
            background: transparent; color: #2b3440;
        }
        QLabel#labelCycle { padding: 0 8px; color: #4a5563; }
        QLabel#labelBudget, QLabel#labelPopulation { font-weight: bold; padding: 0 6px; font-size: 13px; }
        QLabel#labelHumeur { font-size: 18px; }
        QLabel#titreJournal { font-weight: bold; }
        QFrame#separateur1, QFrame#separateur2, QFrame#separateur3 { color: #d5dde6; }
        QToolButton {
            background: transparent; border: none; border-radius: 10px;
            padding: 4px 8px; color: #2b3440; font-size: 12px;
        }
        QToolButton:hover { background: #eef3f8; }
        QToolButton:checked { background: #d9f2d0; color: #1b5e20; font-weight: bold; }
        QToolButton:disabled { color: #a0a8b0; }
        QToolButton::menu-indicator { image: none; width: 0; }
        QToolButton#btnPause, QToolButton#btnLecture, QToolButton#btnRapide,
        QToolButton#btnTresRapide, QToolButton#btnTourSuivant { font-size: 16px; padding: 4px 6px; }
        QProgressBar {
            background: #e8edf2; border: none; border-radius: 6px;
            min-height: 14px; max-height: 14px; text-align: center; font-size: 10px; font-weight: bold;
        }
        QPlainTextEdit { background: transparent; border: none; font-size: 12px; }
    )");

    // Ombres douces sous les barres flottantes
    for (QWidget *w : {static_cast<QWidget *>(ui->barreHaut), static_cast<QWidget *>(ui->barreBas),
                       static_cast<QWidget *>(ui->panneauJournal)}) {
        auto *ombre = new QGraphicsDropShadowEffect(w);
        ombre->setBlurRadius(20);
        ombre->setOffset(0, 3);
        ombre->setColor(QColor(0, 0, 0, 60));
        w->setGraphicsEffect(ombre);
    }
}

// ============================================================
//                     Clics sur la carte
// ============================================================

void MainWindow::caseCliquee(const QPoint &c, int idBatiment)
{
    switch (ui->carte->getOutil()) {
    case CarteVille::Outil::Selection:
        selectionner(idBatiment);
        break;
    case CarteVille::Outil::Demolir:
        if (idBatiment >= 0)
            demolir(idBatiment);
        break;
    default:
        construireSur(c);
        break;
    }
}

void MainWindow::annulerOutil()
{
    ui->btnSelection->setChecked(true);
    ui->carte->setOutil(CarteVille::Outil::Selection);
    selectionner(-1);
}

void MainWindow::construireSur(const QPoint &c)
{
    Ville &v = m_simulation.getVille();
    const QColor rouge(198, 40, 40);

    if (CarteVille::estRoute(c)) {
        ui->carte->texteFlottant(c, "Route !", rouge);
        return;
    }
    if (v.batimentEn(c)) {
        ui->carte->texteFlottant(c, "Case occupée", rouge);
        return;
    }

    Batiment *b = nullptr;
    int cout = 0;
    switch (ui->carte->getOutil()) {
    case CarteVille::Outil::Maison:
        cout = Maison::COUT;
        b = v.construireMaison(QString("Maison %1").arg(v.compterBatiments("Maison") + 1));
        break;
    case CarteVille::Outil::Usine:
        cout = Usine::COUT;
        b = v.construireUsine(QString("Usine %1").arg(v.compterBatiments("Usine") + 1));
        break;
    case CarteVille::Outil::Parc:
        cout = Parc::COUT;
        b = v.construireParc(QString("Parc %1").arg(v.compterBatiments("Parc") + 1));
        break;
    default:
        return;
    }

    if (!b) {
        ui->carte->texteFlottant(c, "Budget insuffisant", rouge);
        statusBar()->showMessage(QString("Il faut %1 pour construire ce bâtiment.").arg(cout), 3000);
        return;
    }

    b->setPosition(c);
    ui->carte->animerApparition(b->getId());
    ui->carte->poussiere(c);
    ui->carte->texteFlottant(c, QString("-%1").arg(cout), rouge);
    ajouterAuJournal(QString("🏗 Construction : %1 (-%2)").arg(b->getNom()).arg(cout));
    rafraichir();
}

void MainWindow::selectionner(int id)
{
    ui->carte->selectionner(id);
    Batiment *b = m_simulation.getVille().trouverBatiment(id);
    if (b)
        m_fiche->afficher(b, m_simulation.getVille());
    else
        m_fiche->hide();
}

// ============================================================
//                    Actions sur un bâtiment
// ============================================================

void MainWindow::ameliorer(int id)
{
    Ville &v = m_simulation.getVille();
    Batiment *b = v.trouverBatiment(id);
    if (!b)
        return;

    int cout = b->getCoutAmelioration();
    if (!v.ameliorerBatiment(id)) {
        ui->carte->texteFlottant(b->getPosition(), "Budget insuffisant", QColor(198, 40, 40));
        return;
    }
    ui->carte->poussiere(b->getPosition());
    ui->carte->texteFlottant(b->getPosition(), QString("Niveau %1 !").arg(b->getNiveau()), QColor(30, 120, 200));
    ajouterAuJournal(QString("⬆ %1 passe au niveau %2 (-%3)").arg(b->getNom()).arg(b->getNiveau()).arg(cout));
    rafraichir();
}

void MainWindow::renommer(int id)
{
    Ville &v = m_simulation.getVille();
    Batiment *b = v.trouverBatiment(id);
    if (!b)
        return;

    bool ok = false;
    QString nom = QInputDialog::getText(this, "Renommer", "Nouveau nom :", QLineEdit::Normal, b->getNom(), &ok);
    if (ok && v.renommerBatiment(id, nom))
        rafraichir();
}

void MainWindow::demolirAvecConfirmation(int id)
{
    Batiment *b = m_simulation.getVille().trouverBatiment(id);
    if (!b)
        return;
    auto reponse = QMessageBox::question(this, "Démolir",
        QString("Démolir « %1 » ? Vous serez remboursé de %2.").arg(b->getNom()).arg(b->getCout() / 2));
    if (reponse == QMessageBox::Yes)
        demolir(id);
}

void MainWindow::demolir(int id)
{
    Ville &v = m_simulation.getVille();
    Batiment *b = v.trouverBatiment(id);
    if (!b)
        return;

    // On copie ce dont on a besoin : après supprimerBatiment, b n'existe plus
    QString nom = b->getNom();
    QPoint c = b->getPosition();
    int remboursement = b->getCout() / 2;

    v.supprimerBatiment(id);
    ui->carte->poussiere(c);
    ui->carte->texteFlottant(c, QString("+%1").arg(remboursement), QColor(46, 125, 50));
    ajouterAuJournal(QString("🚜 Démolition : %1 (+%2)").arg(nom).arg(remboursement));
    if (ui->carte->getIdSelectionne() == id)
        selectionner(-1);
    rafraichir();
}

// ============================================================
//                       Barre du bas
// ============================================================

void MainWindow::ajouterHabitants()
{
    int ajoutes = m_simulation.getVille().ajouterHabitants(10);
    if (ajoutes > 0)
        ajouterAuJournal(QString("👥 %1 habitants emménagent.").arg(ajoutes));
    if (ajoutes < 10)
        ui->carte->annoncer("Plus de place : construisez des maisons !");
    rafraichir();
}

void MainWindow::retirerHabitants()
{
    int retires = m_simulation.getVille().retirerHabitants(10);
    if (retires > 0)
        ajouterAuJournal(QString("👥 %1 habitants quittent la ville.").arg(retires));
    rafraichir();
}

void MainWindow::changerVitesse(int vitesse)
{
    static const int intervalles[] = {0, 1500, 700, 250};   // millisecondes par cycle
    if (vitesse <= 0)
        m_simulation.arreter();
    else
        m_simulation.demarrer(intervalles[vitesse]);
}

void MainWindow::nettoyer()
{
    if (m_simulation.getVille().nettoyer()) {
        ajouterAuJournal(QString("🧹 Le service de nettoyage a tout ramassé (-%1).").arg(Ville::COUT_NETTOYAGE));
        ui->carte->annoncer("🧹 La ville est propre !");
    } else {
        ui->carte->annoncer(QString("Il faut %1 pour le nettoyage").arg(Ville::COUT_NETTOYAGE));
    }
    rafraichir();
}

// ============================================================
//                    Simulation -> interface
// ============================================================

void MainWindow::ajouterAuJournal(const QString &texte)
{
    ui->journal->appendPlainText(texte);
}

void MainWindow::evenementDebute()
{
    ui->carte->annoncer("⚠ " + Simulation::nomEvenement(m_simulation.getEvenementEnCours()));
    rafraichir();
}

void MainWindow::finDePartie(const QString &raison)
{
    ui->btnPause->setChecked(true);
    ui->barreBas->setEnabled(false);
    m_fiche->hide();
    ajouterAuJournal("💀 " + raison);
    ui->carte->annoncer("💀 Faillite !");
    QMessageBox::critical(this, "Fin de partie",
                          raison + QString("\nVous avez tenu %1 cycles.").arg(m_simulation.getCycle()));
}

void MainWindow::styliserPastille(QLabel *label, const QString &texte, bool alerte)
{
    label->setText(texte);
    label->setStyleSheet(alerte
        ? "background: #fde2e1; color: #b71c1c; border-radius: 9px; padding: 4px 10px; font-weight: bold;"
        : "background: #eef3f7; color: #2b3440; border-radius: 9px; padding: 4px 10px;");
}

void MainWindow::rafraichir()
{
    const Ville &v = m_simulation.getVille();
    QLocale fr(QLocale::French);

    // --- Barre du bas ---
    ui->labelCycle->setText(QString("Cycle %1").arg(m_simulation.getCycle()));

    int bilan = v.getImpotsParCycle() - v.getEntretienParCycle();
    ui->labelBudget->setText(QString("💰 %1 <span style='color:%2'>(%3%4)</span>")
                                 .arg(fr.toString(v.getBudget()), bilan >= 0 ? "#2e7d32" : "#c62828",
                                      bilan >= 0 ? "+" : "", fr.toString(bilan)));
    ui->labelBudget->setToolTip(QString("Impôts : +%1 / cycle\nEntretien : -%2 / cycle")
                                    .arg(v.getImpotsParCycle()).arg(v.getEntretienParCycle()));
    ui->labelPopulation->setText(QString("👥 %1 / %2").arg(v.getPopulation()).arg(v.getCapaciteTotale()));

    int satisfaction = int(v.calculerSatisfaction());
    ui->progressSatisfaction->setValue(satisfaction);
    QString couleur = satisfaction >= 60 ? "#43a047" : (satisfaction >= 30 ? "#fb8c00" : "#e53935");
    ui->progressSatisfaction->setStyleSheet(
        QString("QProgressBar::chunk { background: %1; border-radius: 6px; }").arg(couleur));
    ui->labelHumeur->setText(satisfaction >= 60 ? "😄" : (satisfaction >= 30 ? "😐" : "😠"));

    // --- Barre du haut : ressources ---
    styliserPastille(ui->labelEau,
                     QString("💧 %1 / %2 m³").arg(v.getConsommationEau(), 0, 'f', 0).arg(v.getProductionEau(), 0, 'f', 0),
                     v.getConsommationEau() > v.getProductionEau());
    styliserPastille(ui->labelElectricite,
                     QString("⚡ %1 / %2 kWh").arg(v.getConsommationElectricite(), 0, 'f', 0)
                         .arg(v.getProductionElectricite(), 0, 'f', 0),
                     v.getConsommationElectricite() > v.getProductionElectricite());
    styliserPastille(ui->labelPollution, QString("🏭 Pollution %1").arg(v.getPollution(), 0, 'f', 0),
                     v.getPollution() >= 30);
    styliserPastille(ui->labelDechets, QString("🗑 Déchets %1").arg(v.getDechets(), 0, 'f', 0), v.getDechets() > 0);
    ui->labelEau->setToolTip("Consommation / production d'eau");
    ui->labelElectricite->setToolTip("Consommation / production d'électricité");

    // --- Événement en cours ---
    Simulation::Evenement e = m_simulation.getEvenementEnCours();
    if (e == Simulation::Evenement::Aucun) {
        ui->labelEvenement->setText(QString("✅ Tout va bien à %1").arg(v.getNom()));
        ui->labelEvenement->setToolTip(QString());
        ui->labelEvenement->setStyleSheet(
            "background: #e3f4df; color: #1b5e20; border-radius: 9px; padding: 4px 12px; font-weight: bold;");
    } else {
        ui->labelEvenement->setText(QString("⚠ %1 — encore %2 cycle(s)")
                                        .arg(Simulation::nomEvenement(e)).arg(m_simulation.getCyclesRestants()));
        ui->labelEvenement->setToolTip(Simulation::descriptionEvenement(e));
        ui->labelEvenement->setStyleSheet(
            "background: #fff3cd; color: #8a4b00; border-radius: 9px; padding: 4px 12px; font-weight: bold;");
    }

    ui->btnNettoyer->setEnabled(v.getDechets() > 0);

    // --- Fiche du bâtiment sélectionné ---
    if (Batiment *b = v.trouverBatiment(ui->carte->getIdSelectionne()))
        m_fiche->afficher(b, v);
    else
        selectionner(-1);
}
