// ----------------------------------------------------------------------------
// calendrier_thermique.cpp
// Rôle : dessin d'un calendrier de douze mois et interactions accessibles.
// Module : S10 (N-3)   Auteur : équipe Ca$hfl00d
// ----------------------------------------------------------------------------
#include "calendrier_thermique.h"
#include <QAccessible>
#include <QHelpEvent>
#include <QKeyEvent>
#include <QLocale>
#include <QMouseEvent>
#include <QPainter>
#include <QResizeEvent>
#include <QToolTip>
#include "core/formatage_montant.h"
#include "core/services/service_analyses.h"
#include "ui/theme.h"

namespace {
const int MARGE_GAUCHE = 25;
const int HAUTEUR_ENTETE = 22;
const int ESPACE_CASE = 2;
QColor melanger(const QColor &fond, const QColor &accent, int part)
{
    const int inverse = 100 - part;
    return QColor((fond.red() * inverse + accent.red() * part) / 100,
                  (fond.green() * inverse + accent.green() * part) / 100,
                  (fond.blue() * inverse + accent.blue() * part) / 100);
}
}

CalendrierThermique::CalendrierThermique(QWidget *parent) : QWidget(parent)
{
    setObjectName(QStringLiteral("calendrier_thermique"));
    setFocusPolicy(Qt::StrongFocus);
    setMouseTracking(true);
    setAccessibleName(tr("Calendrier des dépenses"));
    setMinimumHeight(100);
    connect(Theme::notificateur(), &NotificateurTheme::theme_change, this,
            QOverload<>::of(&CalendrierThermique::update));
    definir_donnees(QDate::currentDate(), QList<DepenseJour>());
}

void CalendrierThermique::definir_donnees(const QDate &reference, const QList<DepenseJour> &jours)
{
    if (!reference.isValid()) {
        return;
    }
    m_fin = reference;
    m_decalage_mois = 0;
    m_debut = QDate(reference.year(), reference.month(), 1).addMonths(-11);
    m_selection = reference;
    m_jours.clear(); m_niveaux.clear();
    QList<DepenseJour> periode;
    for (const DepenseJour &j : jours) {
        if (j.date >= m_debut && j.date <= m_fin &&
            ((j.montant > 0 && j.nombre > 0) || (j.revenus > 0 && j.nombre_revenus > 0))) {
            m_jours.insert(j.date, j);
            if (j.montant > 0 && j.nombre > 0) periode.append(j);
        }
    }
    for (const DepenseJour &j : periode) {
        m_niveaux.insert(j.date, ServiceAnalyses::niveau(j.montant, periode));
    }
    setAccessibleDescription(synthese() + QStringLiteral(" ") + texte_jour(m_selection));
    update();
    emit periode_visible_modifiee();
}
QSize CalendrierThermique::sizeHint() const { return QSize(720, 128); }
int CalendrierThermique::mois_visibles() const { return width() < 1000 ? 6 : 12; }
QDate CalendrierThermique::debut_visible() const
{
    return QDate(m_fin.year(), m_fin.month(), 1).addMonths(-(mois_visibles() - 1) - m_decalage_mois);
}
QDate CalendrierThermique::fin_visible() const
{
    const QDate fin_mois = debut_visible().addMonths(mois_visibles()).addDays(-1);
    return qMin(fin_mois, m_fin);
}
void CalendrierThermique::periode_precedente()
{
    m_decalage_mois = qMin(12 - mois_visibles(), m_decalage_mois + mois_visibles());
    if (m_selection > fin_visible()) { selectionner(fin_visible()); }
    update(); emit periode_visible_modifiee();
}
void CalendrierThermique::periode_suivante()
{
    m_decalage_mois = qMax(0, m_decalage_mois - mois_visibles());
    if (m_selection < debut_visible()) { selectionner(debut_visible()); }
    update(); emit periode_visible_modifiee();
}
void CalendrierThermique::resizeEvent(QResizeEvent *event)
{
    m_decalage_mois = qMin(m_decalage_mois, 12 - mois_visibles());
    if (m_selection < debut_visible()) { selectionner(debut_visible()); }
    if (m_selection > fin_visible()) { selectionner(fin_visible()); }
    QWidget::resizeEvent(event);
    emit periode_visible_modifiee();
}
QDate CalendrierThermique::debut_grille() const { const QDate d = debut_visible(); return d.addDays(1 - d.dayOfWeek()); }
int CalendrierThermique::largeur_case() const
{
    const int colonnes = debut_grille().daysTo(fin_visible()) / 7 + 1;
    const int largeur = (width() - MARGE_GAUCHE - 4) / qMax(1, colonnes) - ESPACE_CASE;
    const int hauteur = (height() - HAUTEUR_ENTETE) / 7 - ESPACE_CASE;
    Q_UNUSED(hauteur);
    return qMax(1, largeur);
}
QRect CalendrierThermique::rectangle_jour(const QDate &date) const
{
    if (!date.isValid() || date < debut_visible() || date > fin_visible()) {
        return QRect();
    }
    const int pas = largeur_case() + ESPACE_CASE;
    const int hauteur = qMax(1, (height() - HAUTEUR_ENTETE) / 7 - ESPACE_CASE);
    const int offset = debut_grille().daysTo(date);
    return QRect(MARGE_GAUCHE + (offset / 7) * pas,
                 HAUTEUR_ENTETE + (date.dayOfWeek() - 1) * (hauteur + ESPACE_CASE),
                 largeur_case(), hauteur);
}
int CalendrierThermique::niveau_jour(const QDate &date) const { return m_niveaux.value(date, 0); }
QString CalendrierThermique::texte_jour(const QDate &date) const
{
    if (date < m_debut || date > m_fin || !date.isValid()) {
        return QString();
    }
    const DepenseJour jour = m_jours.value(date);
    const QString date_texte=QLocale(QLocale::French).toString(date, QLocale::LongFormat);
    if (jour.nombre == 0 && jour.nombre_revenus == 0)
        return tr("%1 — Aucune opération. Cliquez pour voir cette date dans Transactions.").arg(date_texte);
    const qint64 nombre=qint64(jour.nombre)+qint64(jour.nombre_revenus);
    // Les deux totaux sont non négatifs : leur différence est toujours représentable.
    const qint64 flux=jour.revenus-jour.montant;
    return tr("%1 — %2 opération(s) · Dépenses : %3 · Revenus : %4 · Flux net : %5 · intensité des dépenses %6 sur 4. Cliquez pour voir les transactions de cette date.")
        .arg(date_texte).arg(nombre).arg(formater_montant(jour.montant),formater_montant(jour.revenus),formater_montant(flux)).arg(niveau_jour(date));
}
QString CalendrierThermique::synthese() const
{
    bool une_depense_visible = false;
    for (auto it = m_jours.cbegin(); it != m_jours.cend(); ++it) {
        if (it.key() >= debut_visible() && it.key() <= fin_visible() && it.value().montant > 0) { une_depense_visible = true; break; }
    }
    if (!une_depense_visible) {
        return tr("Aucune dépense sur la période affichée.");
    }
    const QDate fin = fin_visible();
    const QDate premier(fin.year(), fin.month(), 1);
    int sans_depense = 0;
    for (QDate jour = premier; jour <= fin; jour = jour.addDays(1)) {
        if (m_jours.value(jour).montant <= 0) {
            ++sans_depense;
        }
    }
    return (sans_depense == 1 ? tr("%1 jour sans dépense depuis le début de %2.")
                              : tr("%1 jours sans dépense depuis le début de %2."))
        .arg(sans_depense).arg(QLocale(QLocale::French).standaloneMonthName(fin.month()));
}
QColor CalendrierThermique::couleur_niveau(int niveau)
{
    const QColor fond(Theme::fondSurface());
    if (niveau <= 0) {
        return fond;
    }
    const QColor accent(Theme::accent());
    const QColor cible(Theme::mode_courant() == Theme::Mode::Clair
                           ? Theme::textePrincipal() : Theme::texteSurFondPlein());
    return melanger(accent, cible, (qBound(1, niveau, 4) - 1) * 20);
}
void CalendrierThermique::paintEvent(QPaintEvent *)
{
    QPainter p(this);
    p.setPen(QColor(Theme::texteSecondaire()));
    const QLocale francais(QLocale::French);
    QFont police = p.font();
    police.setPixelSize(qMin(10, largeur_case()));
    p.setFont(police);
    const int hauteur = qMax(1, (height() - HAUTEUR_ENTETE) / 7 - ESPACE_CASE);
    const int pas = hauteur + ESPACE_CASE;
    for (int jour = 1; jour <= 7; ++jour) {
        p.drawText(0, HAUTEUR_ENTETE + (jour - 1) * pas + hauteur,
                   francais.standaloneDayName(jour, QLocale::ShortFormat).left(2));
    }
    QDate mois = debut_visible();
    while (mois <= fin_visible()) {
        const QRect case_mois = rectangle_jour(mois);
        p.drawText(case_mois.left(), 14, francais.standaloneMonthName(mois.month(), QLocale::ShortFormat));
        mois = mois.addMonths(1);
    }
    for (QDate date = debut_visible(); date <= fin_visible(); date = date.addDays(1)) {
        const QRect r = rectangle_jour(date);
        const int niveau = niveau_jour(date);
        p.fillRect(r, couleur_niveau(niveau));
        // Le niveau vide a un contour visible ; les autres portent un motif contrasté.
        if (niveau == 0) {
            p.setPen(QColor(Theme::bordureInteraction()));
            p.drawRect(r.adjusted(0, 0, -1, -1));
        }
        const QColor marque(Theme::mode_courant() == Theme::Mode::Clair
                                ? Theme::texteSurFondPlein() : Theme::fondSurface());
        p.setPen(marque);
        if (niveau == 1 || niveau == 3) {
            p.drawPoint(r.center());
        }
        if (niveau >= 2) {
            p.drawLine(r.left(), r.bottom(), r.right(), r.bottom());
        }
        if (niveau == 4) {
            p.drawLine(r.left(), r.top(), r.right(), r.top());
        }
        if (hasFocus() && date == m_selection) {
            p.setPen(QPen(QColor(Theme::textePrincipal()), 2));
            p.drawRect(r.adjusted(-1, -1, 1, 1));
        }
    }
}
QDate CalendrierThermique::date_en_position(const QPoint &point) const
{
    for (QDate date = debut_visible(); date <= fin_visible(); date = date.addDays(1)) {
        if (rectangle_jour(date).contains(point)) {
            return date;
        }
    }
    return QDate();
}
void CalendrierThermique::selectionner(const QDate &date)
{
    if (!date.isValid() || date < m_debut || date > m_fin) {
        return;
    }
    m_selection = date;
    setAccessibleDescription(synthese() + QStringLiteral(" ") + texte_jour(date));
    QAccessibleEvent annonce(this, QAccessible::DescriptionChanged);
    QAccessible::updateAccessibility(&annonce);
    update();
}
void CalendrierThermique::mouseMoveEvent(QMouseEvent *event)
{
    const QDate date = date_en_position(event->pos());
    if (date != m_jour_survole) {
        m_jour_survole = date;
        if (date.isValid()) QToolTip::showText(event->globalPos(), texte_jour(date), this, rectangle_jour(date));
        else QToolTip::hideText();
    }
    QWidget::mouseMoveEvent(event);
}
void CalendrierThermique::leaveEvent(QEvent *event)
{
    m_jour_survole = QDate();
    QToolTip::hideText();
    QWidget::leaveEvent(event);
}
void CalendrierThermique::mousePressEvent(QMouseEvent *event)
{
    const QDate date = date_en_position(event->pos());
    if (event->button() == Qt::LeftButton && date.isValid()) {
        setFocus(); selectionner(date); emit jour_choisi(date); event->accept(); return;
    }
    QWidget::mousePressEvent(event);
}
void CalendrierThermique::keyPressEvent(QKeyEvent *event)
{
    int decalage = 0;
    switch (event->key()) {
    case Qt::Key_Left: decalage = -7; break;
    case Qt::Key_Right: decalage = 7; break;
    case Qt::Key_Up: decalage = -1; break;
    case Qt::Key_Down: decalage = 1; break;
    case Qt::Key_Return: case Qt::Key_Enter: case Qt::Key_Space:
        emit jour_choisi(m_selection); event->accept(); return;
    default: QWidget::keyPressEvent(event); return;
    }
    const QDate nouvelle = m_selection.addDays(decalage);
    if (nouvelle >= m_debut && nouvelle <= m_fin) {
        if (nouvelle < debut_visible()) { periode_precedente(); }
        if (nouvelle > fin_visible()) { periode_suivante(); }
        selectionner(nouvelle);
    }
    event->accept();
}
bool CalendrierThermique::event(QEvent *event)
{
    if (event->type() == QEvent::ToolTip) {
        QHelpEvent *aide = static_cast<QHelpEvent *>(event);
        const QDate date = date_en_position(aide->pos());
        if (date.isValid()) {
            QToolTip::showText(aide->globalPos(), texte_jour(date), this); return true;
        }
        QToolTip::hideText(); event->ignore(); return true;
    }
    return QWidget::event(event);
}
