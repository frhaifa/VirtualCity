#include "carteville.h"

#include "maison.h"
#include "parc.h"
#include "simulation.h"
#include "usine.h"

#include <QFontMetrics>
#include <QLinearGradient>
#include <QMouseEvent>
#include <QPainter>
#include <QPainterPath>
#include <QRadialGradient>
#include <QRandomGenerator>
#include <QWheelEvent>
#include <QtMath>

#include <algorithm>
#include <functional>

namespace {

const double LARGEUR_CASE = 64.0;   // largeur d'un losange à l'écran (zoom 1)
const double HAUTEUR_CASE = 32.0;   // hauteur d'un losange
const int ROUTES[] = {3, 7, 11};    // lignes et colonnes de route

double aleatoire(double a, double b)
{
    return a + QRandomGenerator::global()->generateDouble() * (b - a);
}

// Nombre "aléatoire" mais toujours le même pour une case donnée (variations de couleur, décor)
quint32 hacher(int x, int y)
{
    quint32 h = quint32(x) * 73856093u ^ quint32(y) * 19349663u;
    h ^= h >> 13;
    h *= 0x5bd1e995u;
    h ^= h >> 15;
    return h;
}

QPolygonF polygone(std::initializer_list<QPointF> points)
{
    QPolygonF p;
    for (const QPointF &pt : points)
        p << pt;
    return p;
}

QColor melanger(const QColor &a, const QColor &b, double t)
{
    return QColor::fromRgbF(float(a.redF() * (1 - t) + b.redF() * t),
                            float(a.greenF() * (1 - t) + b.greenF() * t),
                            float(a.blueF() * (1 - t) + b.blueF() * t));
}

} // namespace

// ============================================================
//                       Construction
// ============================================================

CarteVille::CarteVille(QWidget *parent)
    : QWidget(parent)
{
    setMouseTracking(true);   // pour recevoir mouseMoveEvent même sans clic (survol)
    setMinimumSize(500, 350);
    connect(&m_minuteur, &QTimer::timeout, this, &CarteVille::animer);
    m_minuteur.start(33);     // environ 30 images par seconde
    m_horloge.start();
}

void CarteVille::setOutil(Outil outil)
{
    m_outil = outil;
    setCursor(outil == Outil::Selection ? Qt::ArrowCursor : Qt::CrossCursor);
}

void CarteVille::selectionner(int idBatiment)
{
    m_idSelectionne = idBatiment;
}

bool CarteVille::estRoute(const QPoint &c)
{
    return c.x() % 4 == 3 || c.y() % 4 == 3;
}

bool CarteVille::estDansLaCarte(const QPoint &c)
{
    return c.x() >= 0 && c.y() >= 0 && c.x() < TAILLE && c.y() < TAILLE;
}

void CarteVille::animerApparition(int idBatiment)
{
    m_apparitions[idBatiment] = m_temps;
}

void CarteVille::poussiere(const QPoint &c)
{
    for (int i = 0; i < 18; ++i) {
        Particule p;
        p.pos = versMonde(c.x() + 0.5 + aleatoire(-0.45, 0.45), c.y() + 0.5 + aleatoire(-0.45, 0.45));
        p.vitesse = QPointF(aleatoire(-18, 18), aleatoire(-30, -8));
        p.age = 0;
        p.vie = aleatoire(0.6, 1.1);
        p.taille = aleatoire(3, 5);
        p.couleur = QColor(185, 165, 135);
        m_particules.append(p);
    }
}

void CarteVille::texteFlottant(const QPoint &c, const QString &texte, const QColor &couleur)
{
    m_textes.append({versMonde(c.x() + 0.5, c.y() + 0.5) - QPointF(0, 34), texte, couleur, 0.0});
}

void CarteVille::annoncer(const QString &texte)
{
    m_annonce = texte;
    m_ageAnnonce = 0.0;
}

// ============================================================
//                   Conversions de coordonnées
// ============================================================

// Une case (gx, gy) de la grille -> un point du "monde" (avant zoom et déplacement).
// L'axe x de la grille part vers le bas à droite, l'axe y vers le bas à gauche.
QPointF CarteVille::versMonde(double gx, double gy)
{
    return QPointF((gx - gy) * LARGEUR_CASE / 2.0, (gx + gy) * HAUTEUR_CASE / 2.0);
}

QTransform CarteVille::transformation() const
{
    QTransform t;
    t.translate(m_decalage.x(), m_decalage.y());
    t.scale(m_zoom, m_zoom);
    return t;
}

QPoint CarteVille::caseSous(const QPointF &posEcran) const
{
    QPointF m = transformation().inverted().map(posEcran);
    double a = m.x() / (LARGEUR_CASE / 2.0);
    double b = m.y() / (HAUTEUR_CASE / 2.0);
    return QPoint(qFloor((a + b) / 2.0), qFloor((b - a) / 2.0));
}

Batiment *CarteVille::batimentSous(const QPointF &posEcran) const
{
    if (!m_simulation)
        return nullptr;
    QPointF m = transformation().inverted().map(posEcran);

    // On teste du plus proche (devant) au plus lointain, avec la silhouette en hauteur
    QList<Batiment *> liste = m_simulation->getVille().getBatiments();
    std::sort(liste.begin(), liste.end(), [](Batiment *a, Batiment *b) {
        return a->getPosition().x() + a->getPosition().y() > b->getPosition().x() + b->getPosition().y();
    });
    for (Batiment *b : liste) {
        QPoint c = b->getPosition();
        Coins k = coins(c.x() + 0.5, c.y() + 0.5, 0.45, 0.45);
        QPointF h(0, hauteurTotale(b));
        QPolygonF silhouette = polygone({k.gauche, k.bas, k.droite, k.droite - h, k.haut - h, k.gauche - h});
        if (silhouette.containsPoint(m, Qt::OddEvenFill))
            return b;
    }
    return nullptr;
}

CarteVille::Ambiance CarteVille::ambiance() const
{
    Ambiance a;
    if (!m_simulation)
        return a;
    const Ville &v = m_simulation->getVille();
    auto e = m_simulation->getEvenementEnCours();
    a.neige = (e == Simulation::Evenement::TempeteNeige);
    a.panneCourant = (e == Simulation::Evenement::PanneCourant);
    a.transportsBloques = (e == Simulation::Evenement::PanneTransports) || a.neige;
    a.fenetresEteintes = a.panneCourant || v.getConsommationElectricite() > v.getProductionElectricite();
    a.pollution = v.getPollution();
    return a;
}

double CarteVille::facteurApparition(int id) const
{
    auto it = m_apparitions.constFind(id);
    if (it == m_apparitions.constEnd())
        return 1.0;
    double t = (m_temps - it.value()) / 0.45;
    if (t >= 1.0)
        return 1.0;
    // Courbe "rebond" : monte un peu trop haut puis redescend
    double u = t - 1.0;
    return qMax(0.0, 1.0 + 2.70158 * u * u * u + 1.70158 * u * u);
}

double CarteVille::hauteurTotale(const Batiment *b) const
{
    double f = facteurApparition(b->getId());
    int n = b->getNiveau();
    if (b->getType() == "Maison")
        return (hauteurMaison(n) + 13.0) * f;
    if (b->getType() == "Usine")
        return (hauteurUsine(n) + hauteurCheminee(n)) * f;
    return 24.0 * f;   // parc : hauteur des arbres
}

QPointF CarteVille::sommetCheminee(const Batiment *usine) const
{
    QPoint c = usine->getPosition();
    double f = facteurApparition(usine->getId());
    int n = usine->getNiveau();
    return versMonde(c.x() + 0.7, c.y() + 0.3) - QPointF(0, (hauteurUsine(n) + hauteurCheminee(n)) * f);
}

// ============================================================
//                          Animation
// ============================================================

void CarteVille::animer()
{
    qint64 maintenant = m_horloge.elapsed();
    double dt = qMin(0.1, (maintenant - m_dernierTic) / 1000.0);
    m_dernierTic = maintenant;
    m_temps += dt;

    if (!m_simulation) {
        update();
        return;
    }
    Ville &v = m_simulation->getVille();
    Ambiance a = ambiance();

    // --- Fumée des usines en marche ---
    double gris = 215 - qMin(a.pollution, 60.0) * 1.8;   // plus la ville pollue, plus la fumée est sombre
    for (Batiment *b : v.getBatiments()) {
        Usine *u = dynamic_cast<Usine *>(b);
        if (!u || !u->estEnMarche())
            continue;
        double &enAttente = m_emission[u->getId()];
        enAttente += dt * (2.0 + u->getPollution() * 0.25);
        while (enAttente >= 1.0) {
            enAttente -= 1.0;
            Particule p;
            p.pos = sommetCheminee(u) + QPointF(aleatoire(-1, 1), 0);
            p.vitesse = QPointF(aleatoire(4, 11), aleatoire(-22, -14));
            p.age = 0;
            p.vie = aleatoire(2.2, 3.4);
            p.taille = aleatoire(3, 5);
            p.couleur = QColor(int(gris), int(gris), int(gris) + 5);
            m_particules.append(p);
        }
    }
    for (Particule &p : m_particules) {
        p.age += dt;
        p.pos += p.vitesse * dt;
    }
    m_particules.erase(std::remove_if(m_particules.begin(), m_particules.end(),
                                      [](const Particule &p) { return p.age >= p.vie; }),
                       m_particules.end());

    // --- Neige (coordonnées écran) ---
    if (a.neige) {
        while (m_flocons.size() < 260) {
            Particule f;
            f.pos = QPointF(aleatoire(0, width()), aleatoire(-height(), 0));
            f.vitesse = QPointF(aleatoire(-12, 12), aleatoire(40, 95));
            f.age = aleatoire(0, 6.28);
            f.vie = 0;
            f.taille = aleatoire(1.2, 3.2);
            f.couleur = Qt::white;
            m_flocons.append(f);
        }
    }
    for (Particule &f : m_flocons) {
        f.age += dt;
        f.pos += QPointF(f.vitesse.x() + qSin(f.age * 2.0) * 15.0, f.vitesse.y()) * dt;
        if (a.neige && f.pos.y() > height() + 5)
            f.pos = QPointF(aleatoire(0, width()), -5);
    }
    m_flocons.erase(std::remove_if(m_flocons.begin(), m_flocons.end(),
                                   [this](const Particule &f) { return f.pos.y() > height() + 5; }),
                    m_flocons.end());

    // --- Pigeons géants ---
    if (m_simulation->getEvenementEnCours() == Simulation::Evenement::InvasionPigeons) {
        while (m_pigeons.size() < 12)
            m_pigeons.append({QPointF(aleatoire(-560, 560), aleatoire(-20, 440)), aleatoire(45, 85), aleatoire(0, 6.28)});
    } else {
        m_pigeons.clear();
    }
    for (Pigeon &p : m_pigeons) {
        p.pos.rx() += p.vitesse * dt;
        p.pos.ry() += qSin(m_temps * 1.5 + p.phase) * 8.0 * dt;
        p.phase += dt * 10.0;
        if (p.pos.x() > 580)
            p.pos.rx() = -580;
    }

    // --- Voitures : plus il y a d'habitants, plus il y a de circulation ---
    int voulues = qBound(3, 3 + v.getPopulation() / 6, 30);
    static const QColor couleurs[] = {QColor(220, 60, 50), QColor(245, 200, 40), QColor(60, 120, 210),
                                      QColor(240, 240, 240), QColor(50, 160, 90), QColor(40, 45, 55)};
    while (m_voitures.size() < voulues) {
        Voiture vo;
        vo.axeX = QRandomGenerator::global()->bounded(2) == 0;
        vo.route = ROUTES[QRandomGenerator::global()->bounded(3)];
        vo.t = aleatoire(0, TAILLE);
        vo.sens = QRandomGenerator::global()->bounded(2) == 0 ? 1.0 : -1.0;
        vo.vitesse = aleatoire(0.9, 1.9);
        vo.couleur = couleurs[QRandomGenerator::global()->bounded(6)];
        m_voitures.append(vo);
    }
    while (m_voitures.size() > voulues)
        m_voitures.removeLast();
    if (!a.transportsBloques) {
        for (Voiture &vo : m_voitures) {
            vo.t += vo.sens * vo.vitesse * dt;
            if (vo.t > TAILLE + 0.5)
                vo.t = -0.5;
            if (vo.t < -0.5)
                vo.t = TAILLE + 0.5;
        }
    }

    // --- Textes flottants et annonce ---
    for (Texte &t : m_textes)
        t.age += dt;
    m_textes.erase(std::remove_if(m_textes.begin(), m_textes.end(),
                                  [](const Texte &t) { return t.age > 1.6; }),
                   m_textes.end());
    m_ageAnnonce += dt;

    // --- La fiche suit le bâtiment sélectionné ---
    if (m_fiche && m_fiche->isVisible()) {
        if (Batiment *b = v.trouverBatiment(m_idSelectionne)) {
            QPoint c = b->getPosition();
            QPointF sommet = transformation().map(versMonde(c.x() + 0.5, c.y() + 0.5) - QPointF(0, hauteurTotale(b)));
            int x = int(sommet.x()) + 45;
            if (x + m_fiche->width() > width() - 10)
                x = int(sommet.x()) - 45 - m_fiche->width();
            int y = int(sommet.y()) - 20;
            x = qBound(10, x, qMax(10, width() - m_fiche->width() - 10));
            y = qBound(70, y, qMax(70, height() - m_fiche->height() - 90));
            m_fiche->move(x, y);
        }
    }

    update();   // redemande un paintEvent
}

// ============================================================
//                       Souris et vue
// ============================================================

void CarteVille::mousePressEvent(QMouseEvent *event)
{
    m_posAppui = event->position().toPoint();
    m_decalageAppui = m_decalage;
    m_glisse = false;
    if (event->button() == Qt::RightButton)
        emit annulationOutil();
}

void CarteVille::mouseMoveEvent(QMouseEvent *event)
{
    QPointF pos = event->position();
    m_survol = caseSous(pos);

    // Glisser avec le bouton gauche (ou du milieu) déplace la carte
    if (event->buttons() & (Qt::LeftButton | Qt::MiddleButton)) {
        if (!m_glisse && (pos.toPoint() - m_posAppui).manhattanLength() > 6)
            m_glisse = true;
        if (m_glisse) {
            m_decalage = m_decalageAppui + (pos - QPointF(m_posAppui));
            m_vueManuelle = true;
        }
    }

    if (m_glisse)
        setCursor(Qt::ClosedHandCursor);
    else if (m_outil == Outil::Selection)
        setCursor(batimentSous(pos) ? Qt::PointingHandCursor : Qt::ArrowCursor);
    else
        setCursor(Qt::CrossCursor);
}

void CarteVille::mouseReleaseEvent(QMouseEvent *event)
{
    if (event->button() == Qt::LeftButton && !m_glisse && m_simulation) {
        QPoint c = caseSous(event->position());
        Batiment *b = (m_outil == Outil::Selection) ? batimentSous(event->position())
                                                    : m_simulation->getVille().batimentEn(c);
        if (b || estDansLaCarte(c) || m_outil == Outil::Selection)
            emit caseCliquee(c, b ? b->getId() : -1);
    }
    m_glisse = false;
}

void CarteVille::wheelEvent(QWheelEvent *event)
{
    // Zoom centré sur le curseur : le point sous la souris ne bouge pas
    QPointF pos = event->position();
    QPointF monde = transformation().inverted().map(pos);
    double facteur = event->angleDelta().y() > 0 ? 1.15 : 1.0 / 1.15;
    m_zoom = qBound(0.5, m_zoom * facteur, 3.0);
    m_decalage = pos - monde * m_zoom;
    m_vueManuelle = true;
}

void CarteVille::leaveEvent(QEvent *)
{
    m_survol = QPoint(-1, -1);
}

void CarteVille::resizeEvent(QResizeEvent *)
{
    // Tant que l'utilisateur n'a pas bougé la vue, on garde la carte centrée et à la bonne taille
    if (!m_vueManuelle) {
        m_zoom = qBound(0.6, qMin(width() / 1050.0, height() / 640.0), 2.0);
        QPointF centre = versMonde(TAILLE / 2.0, TAILLE / 2.0) - QPointF(0, 25);
        m_decalage = QPointF(width() / 2.0, height() / 2.0) - centre * m_zoom;
    }
}

// ============================================================
//                    Outils de dessin
// ============================================================

QPolygonF CarteVille::losangeCase(const QPoint &c, double marge) const
{
    double x = c.x(), y = c.y();
    return polygone({versMonde(x + marge, y + marge), versMonde(x + 1 - marge, y + marge),
                     versMonde(x + 1 - marge, y + 1 - marge), versMonde(x + marge, y + 1 - marge)});
}

CarteVille::Coins CarteVille::coins(double gx, double gy, double hx, double hy, double elevation) const
{
    QPointF e(0, elevation);
    return {versMonde(gx - hx, gy - hy) - e, versMonde(gx + hx, gy - hy) - e,
            versMonde(gx + hx, gy + hy) - e, versMonde(gx - hx, gy + hy) - e};
}

// Dessine un pavé : face gauche, face droite (plus sombre) et dessus (plus clair)
CarteVille::Coins CarteVille::dessinerBoite(QPainter &p, double gx, double gy, double hx, double hy,
                                            double h, const QColor &couleur, double elevation)
{
    Coins k = coins(gx, gy, hx, hy, elevation);
    QPointF up(0, h);
    p.setPen(QPen(couleur.darker(170), 0.7));
    p.setBrush(couleur.darker(112));
    p.drawPolygon(polygone({k.gauche, k.bas, k.bas - up, k.gauche - up}));
    p.setBrush(couleur.darker(140));
    p.drawPolygon(polygone({k.bas, k.droite, k.droite - up, k.bas - up}));
    p.setBrush(couleur.lighter(112));
    p.drawPolygon(polygone({k.haut - up, k.droite - up, k.bas - up, k.gauche - up}));
    return k;
}

// Ombre portée vers la droite (le soleil est en haut à gauche)
void CarteVille::dessinerOmbre(QPainter &p, double gx, double gy, double hx, double hy, double h)
{
    Coins k = coins(gx, gy, hx, hy);
    QPointF s(h * 0.75, h * 0.12);
    p.setPen(Qt::NoPen);
    p.setBrush(QColor(0, 0, 0, 45));
    p.drawPolygon(polygone({k.gauche, k.haut, k.haut + s, k.droite + s, k.bas + s, k.bas}));
}

// Un rectangle (fenêtre, porte...) posé sur une face verticale allant de a à b
void CarteVille::dessinerSurFace(QPainter &p, const QPointF &a, const QPointF &b,
                                 double u0, double u1, double bas, double haut, const QColor &couleur)
{
    auto point = [&](double u, double v) { return a + (b - a) * u - QPointF(0, v); };
    p.setPen(QPen(couleur.darker(150), 0.5));
    p.setBrush(couleur);
    p.drawPolygon(polygone({point(u0, bas), point(u1, bas), point(u1, haut), point(u0, haut)}));
}

void CarteVille::dessinerArbre(QPainter &p, double gx, double gy, double echelle, const QColor &couleur)
{
    if (echelle <= 0.05)
        return;
    QPointF base = versMonde(gx, gy);
    double r = 7.5 * echelle;
    double tronc = 6.0 * echelle;

    p.setPen(Qt::NoPen);
    p.setBrush(QColor(0, 0, 0, 45));
    p.drawEllipse(base + QPointF(4 * echelle, 1), r * 0.95, r * 0.45);

    p.setBrush(QColor(115, 80, 50));
    p.drawRect(QRectF(base.x() - 1.3 * echelle, base.y() - tronc, 2.6 * echelle, tronc));

    QPointF centre = base - QPointF(0, tronc + r * 0.8);
    QRadialGradient degrade(centre - QPointF(r * 0.35, r * 0.4), r * 1.4);
    degrade.setColorAt(0, couleur.lighter(140));
    degrade.setColorAt(1, couleur.darker(120));
    p.setBrush(degrade);
    p.setPen(QPen(couleur.darker(160), 0.6));
    p.drawEllipse(centre, r, r * 0.95);
}

// ============================================================
//                        Bâtiments
// ============================================================

void CarteVille::dessinerMaison(QPainter &p, const QPoint &c, int niveau, int variante, double f, bool eteint)
{
    static const QColor murs[] = {QColor(244, 232, 210), QColor(205, 120, 95), QColor(190, 212, 232), QColor(238, 214, 168)};
    static const QColor toits[] = {QColor(192, 72, 60), QColor(85, 95, 118), QColor(160, 95, 60), QColor(70, 122, 152)};
    int i = variante % 4;
    double gx = c.x() + 0.5, gy = c.y() + 0.5, hx = 0.32, hy = 0.32;
    double h = hauteurMaison(niveau) * f;
    if (h <= 0.5)
        return;

    dessinerOmbre(p, gx, gy, hx, hy, h + 8);
    Coins k = dessinerBoite(p, gx, gy, hx, hy, h, murs[i]);

    // Fenêtres : une rangée par étage, éteintes en cas de panne
    QColor vitre = eteint ? QColor(62, 68, 84) : QColor(172, 214, 240);
    for (int etage = 0; etage < niveau; ++etage) {
        double bas = 5 + 12.0 * etage, haut = bas + 6;
        if (haut > h - 2)
            break;
        for (double u : {0.15, 0.62}) {
            dessinerSurFace(p, k.gauche, k.bas, u, u + 0.22, bas, haut, vitre);
            dessinerSurFace(p, k.bas, k.droite, u, u + 0.22, bas, haut, vitre);
        }
    }
    if (f >= 0.99)
        dessinerSurFace(p, k.gauche, k.bas, 0.42, 0.58, 0, 8, QColor(115, 72, 45));   // porte

    // Toit en pyramide
    QPointF up(0, h);
    QPointF sommet = versMonde(gx, gy) - QPointF(0, h + 13 * f);
    QColor t = toits[i];
    p.setPen(QPen(t.darker(160), 0.7));
    p.setBrush(t.darker(108));
    p.drawPolygon(polygone({k.gauche - up, k.haut - up, sommet}));
    p.drawPolygon(polygone({k.haut - up, k.droite - up, sommet}));
    p.setBrush(t);
    p.drawPolygon(polygone({k.gauche - up, k.bas - up, sommet}));
    p.setBrush(t.darker(135));
    p.drawPolygon(polygone({k.bas - up, k.droite - up, sommet}));
}

void CarteVille::dessinerUsine(QPainter &p, const QPoint &c, int niveau, bool enMarche, double f, bool eteint, bool neige)
{
    double gx = c.x() + 0.5, gy = c.y() + 0.5;
    double h = hauteurUsine(niveau) * f;
    if (h <= 0.5)
        return;

    dessinerOmbre(p, gx, gy, 0.42, 0.42, h + 20);
    Coins k = dessinerBoite(p, gx, gy, 0.42, 0.42, h, QColor(168, 173, 183));

    // Bande de fenêtres et porte de garage
    QColor lumiere = (eteint || !enMarche) ? QColor(70, 75, 88) : QColor(252, 205, 95);
    dessinerSurFace(p, k.gauche, k.bas, 0.55, 0.95, h * 0.55, h * 0.78, lumiere);
    dessinerSurFace(p, k.bas, k.droite, 0.06, 0.94, h * 0.55, h * 0.78, lumiere);
    dessinerSurFace(p, k.gauche, k.bas, 0.1, 0.42, 0, h * 0.42, QColor(98, 104, 116));

    // Neige sur le toit
    if (neige) {
        Coins n = coins(gx, gy, 0.38, 0.38, h);
        p.setPen(Qt::NoPen);
        p.setBrush(QColor(248, 250, 255));
        p.drawPolygon(polygone({n.haut, n.droite, n.bas, n.gauche}));
    }

    // Cheminée rouge et blanche, posée sur le toit
    double hc = hauteurCheminee(niveau) * f;
    Coins ch = dessinerBoite(p, gx + 0.2, gy - 0.2, 0.075, 0.075, hc, QColor(190, 75, 62), h);
    dessinerSurFace(p, ch.gauche, ch.bas, 0, 1, hc - 14, hc - 8, QColor(245, 245, 245));
    dessinerSurFace(p, ch.bas, ch.droite, 0, 1, hc - 14, hc - 8, QColor(220, 220, 220));
    Q_UNUSED(k);
}

void CarteVille::dessinerParc(QPainter &p, const QPoint &c, int niveau, bool greve, double f, bool neige)
{
    double x = c.x(), y = c.y();
    QColor herbe = greve ? QColor(192, 182, 98) : QColor(92, 174, 84);
    QColor allee(228, 214, 178);
    if (neige) {
        herbe = melanger(herbe, QColor(242, 246, 252), 0.75);
        allee = melanger(allee, QColor(242, 246, 252), 0.6);
    }

    p.setPen(QPen(herbe.darker(125), 0.8));
    p.setBrush(herbe);
    p.drawPolygon(losangeCase(c, 0.04));

    p.setPen(Qt::NoPen);
    p.setBrush(allee);
    p.drawPolygon(polygone({versMonde(x + 0.06, y + 0.44), versMonde(x + 0.94, y + 0.44),
                            versMonde(x + 0.94, y + 0.56), versMonde(x + 0.06, y + 0.56)}));
    p.drawPolygon(polygone({versMonde(x + 0.44, y + 0.06), versMonde(x + 0.56, y + 0.06),
                            versMonde(x + 0.56, y + 0.94), versMonde(x + 0.44, y + 0.94)}));

    // Fontaine à partir du niveau 2
    if (niveau >= 2) {
        QPointF centre = versMonde(x + 0.5, y + 0.5);
        p.setBrush(QColor(170, 175, 180));
        p.drawEllipse(centre, 10, 5);
        p.setBrush(neige ? QColor(220, 235, 245) : QColor(90, 170, 225));
        p.drawEllipse(centre, 8, 4);
        if (!neige) {
            double jet = (7 + 2.5 * qSin(m_temps * 6)) * f;
            p.setPen(QPen(QColor(200, 230, 255), 2));
            p.drawLine(centre, centre - QPointF(0, jet));
            p.setPen(Qt::NoPen);
        }
    }

    // Arbres : plus nombreux quand le parc est amélioré
    static const QPointF places[] = {{0.22, 0.22}, {0.78, 0.22}, {0.22, 0.78}, {0.78, 0.78},
                                     {0.5, 0.2}, {0.2, 0.5}, {0.8, 0.5}};
    int nb = qMin(7, 3 + niveau);
    QList<QPointF> arbres;
    for (int i = 0; i < nb; ++i)
        arbres.append(places[i]);
    std::sort(arbres.begin(), arbres.end(), [](const QPointF &a, const QPointF &b) {
        return a.x() + a.y() < b.x() + b.y();   // du fond vers l'avant
    });
    QColor feuillage = greve ? QColor(178, 150, 72) : QColor(58, 142, 64);
    if (neige)
        feuillage = melanger(feuillage, QColor(235, 242, 248), 0.6);
    for (const QPointF &a : arbres)
        dessinerArbre(p, x + a.x(), y + a.y(), f, feuillage);

    // Pancarte de grève
    if (greve && f >= 0.99) {
        QPointF pied = versMonde(x + 0.62, y + 0.62);
        p.setPen(QPen(QColor(110, 80, 50), 1.5));
        p.drawLine(pied, pied - QPointF(0, 22));
        QRectF panneau(pied.x() - 15, pied.y() - 31, 30, 11);
        p.setPen(QPen(QColor(150, 30, 30), 0.8));
        p.setBrush(QColor(255, 245, 235));
        p.drawRect(panneau);
        QFont police = font();
        police.setPointSizeF(5.5);
        police.setBold(true);
        p.setFont(police);
        p.setPen(QColor(180, 30, 30));
        p.drawText(panneau, Qt::AlignCenter, "GRÈVE");
    }
}

void CarteVille::dessinerBatiment(QPainter &p, const Batiment *b, const Ambiance &a)
{
    QPoint c = b->getPosition();
    double f = facteurApparition(b->getId());
    bool viseDemolition = (m_outil == Outil::Demolir && c == m_survol);
    if (viseDemolition)
        p.setOpacity(0.55);

    if (dynamic_cast<const Maison *>(b))
        dessinerMaison(p, c, b->getNiveau(), int(hacher(b->getId(), 7) % 4), f, a.fenetresEteintes);
    else if (const Usine *u = dynamic_cast<const Usine *>(b))
        dessinerUsine(p, c, b->getNiveau(), u->estEnMarche(), f, a.fenetresEteintes, a.neige);
    else if (const Parc *pa = dynamic_cast<const Parc *>(b))
        dessinerParc(p, c, b->getNiveau(), pa->estEnGreve(), f, a.neige);

    p.setOpacity(1.0);

    // Contour vert autour du bâtiment sélectionné
    if (b->getId() == m_idSelectionne && b->getType() != "Parc") {
        Coins k = coins(c.x() + 0.5, c.y() + 0.5, 0.36, 0.36);
        QPointF h(0, b->getType() == "Maison" ? hauteurMaison(b->getNiveau()) * f : hauteurUsine(b->getNiveau()) * f);
        p.setPen(QPen(QColor(70, 230, 70), 2.5 / m_zoom + 1.0, Qt::SolidLine, Qt::RoundCap, Qt::RoundJoin));
        p.setBrush(Qt::NoBrush);
        p.drawPolygon(polygone({k.gauche, k.bas, k.droite, k.droite - h, k.haut - h, k.gauche - h}));
    }
}

void CarteVille::dessinerVoiture(QPainter &p, const Voiture &v, bool bloquee)
{
    double gx, gy;
    if (v.axeX) {
        gx = v.t;
        gy = v.route + 0.5 + v.sens * 0.2;
    } else {
        gx = v.route + 0.5 - v.sens * 0.2;
        gy = v.t;
    }
    double hx = v.axeX ? 0.2 : 0.1;
    double hy = v.axeX ? 0.1 : 0.2;
    dessinerBoite(p, gx, gy, hx, hy, 4, v.couleur);
    dessinerBoite(p, gx, gy, hx * 0.55, hy * 0.85, 3, QColor(195, 222, 240), 4);

    // Feux de détresse qui clignotent quand la circulation est bloquée
    if (bloquee && qSin(m_temps * 8 + v.t) > 0) {
        p.setPen(Qt::NoPen);
        p.setBrush(QColor(255, 150, 0));
        p.drawEllipse(versMonde(gx, gy) - QPointF(0, 8), 2, 2);
    }
}

// ============================================================
//                        Passes de dessin
// ============================================================

void CarteVille::paintEvent(QPaintEvent *)
{
    QPainter p(this);
    p.setRenderHint(QPainter::Antialiasing);

    QLinearGradient ciel(0, 0, 0, height());
    ciel.setColorAt(0, QColor(196, 226, 242));
    ciel.setColorAt(1, QColor(228, 240, 234));
    p.fillRect(rect(), ciel);

    if (!m_simulation)
        return;
    const Ville &v = m_simulation->getVille();
    Ambiance a = ambiance();

    p.save();
    p.setTransform(transformation());
    dessinerSocle(p, a);
    dessinerSol(p, v, a);
    dessinerObjets(p, v, a);
    dessinerEffetsMonde(p);
    p.restore();

    dessinerEffetsEcran(p, a);
}

// Les côtés en terre sous la carte, comme une maquette
void CarteVille::dessinerSocle(QPainter &p, const Ambiance &)
{
    QPointF gauche = versMonde(0, TAILLE), bas = versMonde(TAILLE, TAILLE), droite = versMonde(TAILLE, 0);
    QPointF epaisseur(0, 18);
    p.setPen(Qt::NoPen);
    p.setBrush(QColor(150, 118, 84));
    p.drawPolygon(polygone({gauche, bas, bas + epaisseur, gauche + epaisseur}));
    p.setBrush(QColor(122, 94, 66));
    p.drawPolygon(polygone({bas, droite, droite + epaisseur, bas + epaisseur}));
}

void CarteVille::dessinerSol(QPainter &p, const Ville &v, const Ambiance &a)
{
    const QColor blanc(242, 246, 252);

    for (int y = 0; y < TAILLE; ++y) {
        for (int x = 0; x < TAILLE; ++x) {
            QPoint c(x, y);
            bool route = estRoute(c);
            QColor couleur;
            if (route) {
                couleur = QColor(112, 117, 127);
            } else {
                int d = int(hacher(x, y) % 13) - 6;
                couleur = QColor(120 + d, 188 + d, 98 + d / 2);
            }
            if (a.neige)
                couleur = melanger(couleur, blanc, route ? 0.55 : 0.82);

            p.setPen(QPen(couleur.darker(108), 0.6));
            p.setBrush(couleur);
            p.drawPolygon(losangeCase(c));

            // Marquage au sol
            bool routeX = (y % 4 == 3), routeY = (x % 4 == 3);
            if (!a.neige) {
                p.setPen(QPen(QColor(238, 236, 210), 1.2, Qt::SolidLine, Qt::FlatCap));
                if (routeX && !routeY)
                    p.drawLine(versMonde(x + 0.3, y + 0.5), versMonde(x + 0.7, y + 0.5));
                if (routeY && !routeX)
                    p.drawLine(versMonde(x + 0.5, y + 0.3), versMonde(x + 0.5, y + 0.7));
            }
            // Barrages aux carrefours quand les transports sont en panne
            if (routeX && routeY && a.transportsBloques) {
                p.setPen(QPen(QColor(225, 45, 40), 3, Qt::SolidLine, Qt::FlatCap));
                p.drawLine(versMonde(x + 0.2, y + 0.8), versMonde(x + 0.8, y + 0.2));
                p.setPen(QPen(Qt::white, 3, Qt::CustomDashLine, Qt::FlatCap));
                QPen tirets = p.pen();
                tirets.setDashPattern({1.5, 1.5});
                p.setPen(tirets);
                p.drawLine(versMonde(x + 0.2, y + 0.8), versMonde(x + 0.8, y + 0.2));
            }
        }
    }

    // Déchets (pigeons...) éparpillés sur la carte
    int nbDechets = qMin(int(v.getDechets() / 3), 70);
    p.setPen(Qt::NoPen);
    for (int i = 0; i < nbDechets; ++i) {
        quint32 h = hacher(i * 7 + 1, 4242);
        double gx = (h % TAILLE) + 0.15 + 0.7 * ((h >> 8) % 100) / 100.0;
        double gy = ((h / TAILLE) % TAILLE) + 0.15 + 0.7 * ((h >> 16) % 100) / 100.0;
        QPointF pos = versMonde(gx, gy);
        p.setBrush(QColor(0, 0, 0, 50));
        p.drawEllipse(pos + QPointF(1.5, 0.5), 4, 2);
        p.setBrush((h & 1) ? QColor(45, 50, 45) : QColor(70, 95, 60));
        p.drawEllipse(pos - QPointF(0, 2.5), 3.5, 3);
    }

    // Case du bâtiment sélectionné
    if (Batiment *b = v.trouverBatiment(m_idSelectionne)) {
        double pulse = 0.5 + 0.5 * qSin(m_temps * 5);
        p.setPen(QPen(QColor(70, 230, 70), 2.0 + pulse));
        p.setBrush(QColor(70, 230, 70, 60));
        p.drawPolygon(losangeCase(b->getPosition()));
    }

    // Case survolée : blanche (sélection), verte ou rouge (construction possible ou non)
    if (estDansLaCarte(m_survol)) {
        Batiment *occupant = v.batimentEn(m_survol);
        QColor c;
        bool montrer = true;
        switch (m_outil) {
        case Outil::Selection:
            c = QColor(255, 255, 255);
            montrer = (occupant != nullptr);
            break;
        case Outil::Demolir:
            c = QColor(230, 50, 40);
            montrer = (occupant != nullptr);
            break;
        default: {
            int cout = m_outil == Outil::Maison ? Maison::COUT : (m_outil == Outil::Usine ? Usine::COUT : Parc::COUT);
            bool possible = !estRoute(m_survol) && !occupant && v.getBudget() >= cout;
            c = possible ? QColor(70, 230, 70) : QColor(230, 50, 40);
        }
        }
        if (montrer) {
            p.setPen(QPen(c, 2));
            p.setBrush(QColor(c.red(), c.green(), c.blue(), 70));
            p.drawPolygon(losangeCase(m_survol));
        }
    }
}

// Bâtiments, arbres et voitures, triés du fond vers l'avant pour se masquer correctement
void CarteVille::dessinerObjets(QPainter &p, const Ville &v, const Ambiance &a)
{
    struct Objet {
        double profondeur;
        std::function<void()> dessiner;
    };
    QList<Objet> objets;

    for (const Batiment *b : v.getBatiments()) {
        QPoint c = b->getPosition();
        if (estDansLaCarte(c))
            objets.append({c.x() + c.y() + 1.0, [&, b] { dessinerBatiment(p, b, a); }});
    }

    // Petits arbres décoratifs sur certaines cases vides
    QColor buisson = a.neige ? QColor(215, 228, 232) : QColor(70, 150, 70);
    for (int y = 0; y < TAILLE; ++y)
        for (int x = 0; x < TAILLE; ++x) {
            QPoint c(x, y);
            if (!estRoute(c) && hacher(x, y) % 6 == 0 && !v.batimentEn(c) && c != m_survol)
                objets.append({x + y + 1.0, [&, x, y] { dessinerArbre(p, x + 0.5, y + 0.5, 0.75, buisson); }});
        }

    // Aperçu transparent du bâtiment à construire
    if (estDansLaCarte(m_survol) && m_outil != Outil::Selection && m_outil != Outil::Demolir
        && !estRoute(m_survol) && !v.batimentEn(m_survol)) {
        QPoint c = m_survol;
        objets.append({c.x() + c.y() + 1.01, [&, c] {
                           p.setOpacity(0.55);
                           if (m_outil == Outil::Maison)
                               dessinerMaison(p, c, 1, 0, 1.0, false);
                           else if (m_outil == Outil::Usine)
                               dessinerUsine(p, c, 1, true, 1.0, false, false);
                           else
                               dessinerParc(p, c, 1, false, 1.0, false);
                           p.setOpacity(1.0);
                       }});
    }

    for (const Voiture &vo : m_voitures) {
        double prof = vo.axeX ? vo.t + vo.route + 0.5 : vo.route + 0.5 + vo.t;
        objets.append({prof, [&, vo] { dessinerVoiture(p, vo, a.transportsBloques); }});
    }

    std::stable_sort(objets.begin(), objets.end(),
                     [](const Objet &o1, const Objet &o2) { return o1.profondeur < o2.profondeur; });
    for (const Objet &o : objets)
        o.dessiner();
}

void CarteVille::dessinerEffetsMonde(QPainter &p)
{
    // Fumée et poussière
    p.setPen(Qt::NoPen);
    for (const Particule &pa : m_particules) {
        double vie = 1.0 - pa.age / pa.vie;
        QColor c = pa.couleur;
        c.setAlpha(int(160 * vie));
        p.setBrush(c);
        double r = pa.taille * (1.0 + pa.age * 0.9);
        p.drawEllipse(pa.pos, r, r);
    }

    // Pigeons géants : une ombre au sol et des ailes qui battent
    for (const Pigeon &pg : m_pigeons) {
        p.setPen(Qt::NoPen);
        p.setBrush(QColor(0, 0, 0, 40));
        p.drawEllipse(pg.pos, 8, 3);
        QPointF corps = pg.pos - QPointF(0, 55);
        double aile = qSin(pg.phase) * 9.0;
        p.setPen(QPen(QColor(85, 90, 102), 3, Qt::SolidLine, Qt::RoundCap, Qt::RoundJoin));
        p.drawLine(corps, corps + QPointF(-12, -aile));
        p.drawLine(corps, corps + QPointF(12, -aile));
        p.setPen(Qt::NoPen);
        p.setBrush(QColor(110, 115, 128));
        p.drawEllipse(corps, 5, 3.5);
        p.setBrush(QColor(240, 170, 40));
        p.drawEllipse(corps + QPointF(5, -1), 1.8, 1.2);
    }

    // Textes flottants (-1000, +500...) qui montent et disparaissent
    QFont police = font();
    police.setBold(true);
    police.setPointSizeF(11);
    for (const Texte &t : m_textes) {
        QPainterPath chemin;
        chemin.addText(0, 0, police, t.texte);
        QRectF r = chemin.boundingRect();
        QPointF pos = t.pos - QPointF(r.width() / 2.0, t.age * 24.0);
        chemin.translate(pos);
        p.setOpacity(qMax(0.0, 1.0 - t.age / 1.6));
        p.setPen(QPen(Qt::white, 3.5, Qt::SolidLine, Qt::RoundCap, Qt::RoundJoin));
        p.setBrush(Qt::NoBrush);
        p.drawPath(chemin);
        p.setPen(Qt::NoPen);
        p.setBrush(t.couleur);
        p.drawPath(chemin);
    }
    p.setOpacity(1.0);
}

void CarteVille::dessinerEffetsEcran(QPainter &p, const Ambiance &a)
{
    // Brume de pollution
    if (a.pollution > 0)
        p.fillRect(rect(), QColor(125, 105, 70, int(qMin(a.pollution * 2.5, 110.0))));

    // Panne de courant : la ville s'assombrit et "grésille"
    if (a.panneCourant) {
        int alpha = 85 + (qSin(m_temps * 17) > 0.92 ? 45 : 0);
        p.fillRect(rect(), QColor(15, 20, 45, alpha));
    }

    // Tempête : voile blanc et flocons
    if (a.neige)
        p.fillRect(rect(), QColor(235, 242, 250, 45));
    p.setPen(Qt::NoPen);
    p.setBrush(QColor(255, 255, 255, 220));
    for (const Particule &f : m_flocons)
        p.drawEllipse(f.pos, f.taille, f.taille);

    // Grand bandeau d'annonce (événements, bienvenue)
    if (!m_annonce.isEmpty() && m_ageAnnonce < 4.0) {
        double opacite = qMin(1.0, qMin(m_ageAnnonce / 0.25, (4.0 - m_ageAnnonce) / 0.8));
        QFont police = font();
        police.setPointSize(15);
        police.setBold(true);
        p.setFont(police);
        QFontMetrics fm = p.fontMetrics();
        QRect r(0, 0, fm.horizontalAdvance(m_annonce) + 70, fm.height() + 24);
        // En bas, au-dessus de la barre d'outils (la fiche peut occuper le haut de l'écran)
        r.moveCenter(QPoint(width() / 2, height() - 130 + int((1.0 - qMin(1.0, m_ageAnnonce / 0.25)) * 20)));
        p.setOpacity(opacite);
        p.setPen(QPen(QColor(230, 190, 90), 1.5));
        p.setBrush(QColor(255, 249, 225, 240));
        p.drawRoundedRect(r, 14, 14);
        p.setPen(QColor(110, 65, 0));
        p.drawText(r, Qt::AlignCenter, m_annonce);
        p.setOpacity(1.0);
    }
}
