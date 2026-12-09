// Rôle : palette clavier sans logique métier ; émet l'identifiant choisi.
// Module : S11   Auteur : équipe Ca$hfl00d
#include "palette_commandes.h"
#include <QKeyEvent>
#include <QLabel>
#include <QLineEdit>
#include <QListWidget>
#include <QVBoxLayout>
#include "ui/icones.h"
#include "ui/theme.h"
PaletteCommandes::PaletteCommandes(QWidget *parent) : QDialog(parent, Qt::Dialog | Qt::FramelessWindowHint)
{
    setObjectName(QStringLiteral("palette_commandes"));
    setAccessibleName(tr("Palette de commandes"));
    setWindowModality(Qt::WindowModal);
    QVBoxLayout *layout = new QVBoxLayout(this);
    m_recherche = new QLineEdit(this); m_recherche->setObjectName(QStringLiteral("recherche_commandes"));
    m_recherche->setPlaceholderText(tr("Rechercher une commande…"));
    m_recherche->setAccessibleName(tr("Rechercher une commande"));
    m_recherche->installEventFilter(this); layout->addWidget(m_recherche);
    m_liste = new QListWidget(this); m_liste->setObjectName(QStringLiteral("liste_commandes"));
    m_liste->setAccessibleName(tr("Résultats des commandes"));
    m_liste->setWordWrap(true);
    m_liste->setHorizontalScrollBarPolicy(Qt::ScrollBarAlwaysOff);
    layout->addWidget(m_liste);
    m_vide = new QLabel(this); m_vide->setObjectName(QStringLiteral("commandes_vides"));
    m_vide->setWordWrap(true); layout->addWidget(m_vide);
    connect(m_recherche, &QLineEdit::textChanged, this, [this]() { filtrer(); });
    connect(m_liste, &QListWidget::itemActivated, this, [this]() { executer(); });
    connect(m_liste, &QListWidget::itemClicked, this, [this]() { executer(); });
    connect(Theme::notificateur(), &NotificateurTheme::theme_change, this, [this]() { filtrer(); });
}
void PaletteCommandes::definir_commandes(const QList<CommandePalette> &commandes) { m_commandes = commandes; filtrer(); }
void PaletteCommandes::ouvrir()
{
    m_recherche->clear(); filtrer();
    const QRect surface = parentWidget() ? parentWidget()->rect() : QRect(0, 0, 960, 600);
    resize(qMin(600, qMax(300, surface.width() - 40)), qMin(400, qMax(220, surface.height() - 80)));
    if (parentWidget()) { move(parentWidget()->mapToGlobal(QPoint((surface.width() - width()) / 2, 40))); }
    open(); m_recherche->setFocus(Qt::ShortcutFocusReason);
}
void PaletteCommandes::filtrer()
{
    m_liste->clear();
    const auto resultats = CatalogueCommandes::filtrer(m_commandes, m_recherche->text());
    for (const CommandePalette &c : resultats) {
        const QString texte = c.disponible ? c.libelle : c.libelle + QStringLiteral("\n") + c.raison;
        QListWidgetItem *item = new QListWidgetItem(texte, m_liste);
        item->setData(Qt::UserRole, c.id);
        if (c.icone != Icones::Nom::Aucune) { item->setIcon(Icones::deux_etats(c.icone, 16, Theme::textePrincipal(), Theme::textePrincipal())); }
        if (!c.disponible) {
            item->setFlags(item->flags() & ~Qt::ItemIsEnabled);
            item->setToolTip(c.raison);
            item->setForeground(QColor(Theme::texteSecondaire()));
        }
    }
    m_vide->setVisible(resultats.isEmpty());
    m_vide->setText(tr("Aucune commande ne correspond à « %1 »").arg(m_recherche->text()));
    m_liste->setVisible(!resultats.isEmpty());
    deplacer(1);
}
void PaletteCommandes::deplacer(int sens)
{
    const int count = m_liste->count();
    if (!count) { return; }
    int i = m_liste->currentRow();
    if (i < 0) { i = sens > 0 ? -1 : count; }
    for (int n = 0; n < count; ++n) {
        i = (i + sens + count) % count;
        if (m_liste->item(i)->flags() & Qt::ItemIsEnabled) { m_liste->setCurrentRow(i); return; }
    }
}
void PaletteCommandes::executer()
{
    QListWidgetItem *item = m_liste->currentItem();
    if (!item || !(item->flags() & Qt::ItemIsEnabled)) { return; }
    const QString id = item->data(Qt::UserRole).toString();
    accept(); emit commande_choisie(id);
}
bool PaletteCommandes::eventFilter(QObject *objet, QEvent *evenement)
{
    if (objet == m_recherche && evenement->type() == QEvent::KeyPress) {
        QKeyEvent *touche = static_cast<QKeyEvent *>(evenement);
        if (touche->key() == Qt::Key_Down) { deplacer(1); return true; }
        if (touche->key() == Qt::Key_Up) { deplacer(-1); return true; }
        if (touche->key() == Qt::Key_Return || touche->key() == Qt::Key_Enter) { executer(); return true; }
    }
    return QDialog::eventFilter(objet, evenement);
}
