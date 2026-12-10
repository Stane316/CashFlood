// S20 : adaptation native de l'interaction AnimatedList, sans dependance React.
#include "dialogue_accueil.h"
#include "ui_dialogue_accueil.h"
#include <QBoxLayout>
#include <QCheckBox>
#include <QGraphicsOpacityEffect>
#include <QLabel>
#include <QFrame>
#include <QPixmap>
#include <QPainter>
#include <QPainterPath>
#include <QListWidget>
#include <QPropertyAnimation>
#include <QPushButton>
#include <QResizeEvent>
#include <QShowEvent>
#include <QTimer>
#include <QSignalBlocker>
#include <QStackedWidget>
#include "ui/theme.h"

namespace {
// Motifs statiques et sobres inspirés des flux du logo, dessinés sous les enfants.
class FondAccueil : public QFrame {
public: explicit FondAccueil(QWidget *parent) : QFrame(parent) {}
protected:
    void paintEvent(QPaintEvent *event) override {
        QFrame::paintEvent(event);
        QPainter p(this); p.setRenderHint(QPainter::Antialiasing);
        p.setClipRect(rect().adjusted(2,2,-2,-2));
        for (int i=0;i<3;++i) {
            QPainterPath chemin; const qreal y=height()*(0.72+i*0.045);
            chemin.moveTo(width()*0.42,y);
            chemin.cubicTo(width()*0.61,y-height()*0.20,width()*0.83,y+height()*0.16,width()*1.08,y-height()*0.12);
            p.setPen(QPen(QColor(150,224,255,20),4+i*2)); p.drawPath(chemin);
        }
    }
};
}

DialogueAccueil::DialogueAccueil(ServiceParametres *parametres, QWidget *parent)
    : QDialog(parent), m_ui(new Ui::DialogueAccueil)
{
    m_ui->setupUi(this);
    if (parametres) {
        m_ui->compteur_jour->setValue(parametres->jour_debut_mois());
        const auto preference = parametres->preference_theme();
        m_ui->liste_deroulante_theme->setCurrentIndex(preference == ServiceParametres::PreferenceTheme::Sombre ? 1 :
                                    preference == ServiceParametres::PreferenceTheme::Systeme ? 2 : 0);
    }
    m_ui->liste_deroulante_profil->addItem(tr("Épargne intensive"));
    construire_parcours();
    connect(m_ui->bouton_creer, &QPushButton::clicked, this, [this]() { done(Creer); });
    connect(m_ui->bouton_exemple, &QPushButton::clicked, this, [this]() { done(Exemple); });
    connect(m_ui->bouton_passer, &QPushButton::clicked, this, &QDialog::reject);
    // Le combo historique reste synchronise pour les appelants et tests S09 existants.
    connect(m_ui->liste_deroulante_profil, QOverload<int>::of(&QComboBox::currentIndexChanged),
            this, [this](int i) { if (i >= 0) m_choix->setCurrentRow(i); });
    connect(Theme::notificateur(), &NotificateurTheme::theme_change, this, &DialogueAccueil::appliquer_theme);
    appliquer_theme();
}
DialogueAccueil::~DialogueAccueil() { delete m_ui; }

void DialogueAccueil::construire_parcours()
{
    setObjectName(QStringLiteral("dialogueAccueilS20"));
    resize(820, 510);
    m_ui->etiquette_titre->hide();
    m_ui->etiquette_introduction->hide();
    m_ui->verticalLayout->removeItem(m_ui->formLayout);
    m_ui->etiquette_profil->hide(); m_ui->liste_deroulante_profil->hide();
    // Ces boutons et objets S09 restent disponibles ; la nouvelle interface les commande.
    m_ui->bouton_creer->hide(); m_ui->bouton_exemple->hide();

    m_etapes = new QStackedWidget(this); m_etapes->setObjectName(QStringLiteral("etapesAccueil"));
    QWidget *choix = new QWidget(m_etapes);
    m_liste_et_detail = new QBoxLayout(QBoxLayout::LeftToRight, choix);
    m_liste_et_detail->setContentsMargins(0,0,0,0);
    m_choix = new QListWidget(choix); m_choix->setObjectName(QStringLiteral("listeChoixAccueil"));
    m_choix->setAccessibleName(tr("Choisissez un parcours de démarrage"));
    m_choix->setSelectionMode(QAbstractItemView::SingleSelection);
    m_choix->setMouseTracking(true);
    m_choix->setVerticalScrollMode(QAbstractItemView::ScrollPerPixel);
    m_choix->setHorizontalScrollBarPolicy(Qt::ScrollBarAlwaysOff);
    m_choix->setWordWrap(true);
    m_choix->setTextElideMode(Qt::ElideNone);
    m_choix->setMinimumHeight(190);
    const QStringList lignes = QStringList()
        << tr("Gestion équilibrée\nUn budget mensuel proche de l'équilibre")
        << tr("Dépenses élevées\nObserver des dépenses supérieures aux revenus")
        << tr("Épargne régulière\nDécouvrir une marge d'épargne")
        << tr("Épargne intensive\nConserver une très forte part des revenus")
        << tr("Créer mon propre profil\nCommencer avec mon premier compte");
    for (const QString &ligne : lignes) {
        auto *item = new QListWidgetItem(QString(), m_choix);
        item->setData(Qt::AccessibleTextRole, ligne);
        item->setSizeHint(QSize(200, 68));
        auto *tuile = new QWidget(m_choix);
        tuile->setAttribute(Qt::WA_TransparentForMouseEvents);
        auto *texte = new QVBoxLayout(tuile); texte->setContentsMargins(10, 3, 6, 3); texte->setSpacing(0);
        const QStringList parties = ligne.split(QLatin1Char('\n'));
        auto *titre = new QLabel(parties.value(0), tuile);
        QFont gras = titre->font(); gras.setBold(true); titre->setFont(gras);
        auto *description = new QLabel(parties.value(1), tuile); description->setWordWrap(true);
        texte->addWidget(titre); texte->addWidget(description);
        m_choix->setItemWidget(item, tuile);
    }
    // Présentation du produit et liste de profils : pas de panneau de description redondant.
    auto *presentation = new FondAccueil(choix);
    presentation->setObjectName(QStringLiteral("presentationCashFlood"));
    presentation->setStyleSheet(QStringLiteral("QFrame#presentationCashFlood { background:qlineargradient(x1:0,y1:0,x2:1,y2:1,stop:0 #0b3273,stop:0.58 #104b99,stop:1 #1476a5); border-radius:20px; } QLabel { color:#f1fbff; background:transparent; }"));
    auto *contenu_presentation = new QVBoxLayout(presentation);
    contenu_presentation->setContentsMargins(30, 28, 30, 28); contenu_presentation->setSpacing(14);
    auto *logo = new QLabel(presentation); logo->setObjectName(QStringLiteral("logoPresentationAccueil"));
    const QPixmap image(QStringLiteral(":/identite/cashflood.png"));
    if (!image.isNull()) logo->setPixmap(image.scaled(84,84,Qt::KeepAspectRatio,Qt::SmoothTransformation));
    logo->setAccessibleName(tr("Logo Cash Flood"));
    auto *marque = new QLabel(tr("CASH FLOOD"), presentation);
    QFont police_marque=marque->font(); police_marque.setBold(true); police_marque.setPointSize(16); marque->setFont(police_marque);
    auto *accroche = new QLabel(tr("Reprenez le contrôle\nde votre argent."), presentation);
    QFont police_accroche=accroche->font(); police_accroche.setBold(true); police_accroche.setPointSize(22); accroche->setFont(police_accroche); accroche->setWordWrap(true);
    auto *promesse = new QLabel(tr("Vos revenus, vos dépenses, vos budgets et votre épargne réunis dans un espace pensé pour mieux comprendre et gérer vos finances."), presentation); promesse->setWordWrap(true);
    auto *pont = new QLabel(tr("Une meilleure vision de vos finances commence ici. Choisissez votre point de départ. →"), presentation); pont->setWordWrap(true);
    contenu_presentation->addWidget(logo); contenu_presentation->addWidget(marque); contenu_presentation->addStretch(1);
    contenu_presentation->addWidget(accroche); contenu_presentation->addWidget(promesse); contenu_presentation->addSpacing(12); contenu_presentation->addWidget(pont); contenu_presentation->addStretch(1);
    auto *colonne_profils=new QWidget(choix); auto *contenu_profils=new QVBoxLayout(colonne_profils);
    contenu_profils->setContentsMargins(12,12,12,12); contenu_profils->setSpacing(8);
    auto *titre_profils=new QLabel(tr("Choisissez votre point de départ"),colonne_profils);
    QFont police_titre=titre_profils->font(); police_titre.setBold(true); police_titre.setPointSize(16); titre_profils->setFont(police_titre); titre_profils->setWordWrap(true);
    auto *explication=new QLabel(tr("Sélectionnez un profil. Aucun exemple n'est ajouté sans votre confirmation."),colonne_profils); explication->setWordWrap(true);
    contenu_profils->addStretch(1); contenu_profils->addWidget(titre_profils); contenu_profils->addWidget(explication); contenu_profils->addSpacing(8); contenu_profils->addWidget(m_choix, 1); contenu_profils->addStretch(1);
    m_liste_et_detail->addWidget(presentation, 11); m_liste_et_detail->addWidget(colonne_profils, 9);
    m_detail = new QLabel(choix); m_detail->hide(); // compatibilité objet, pas de panneau latéral
    QWidget *reglages = new QWidget(m_etapes); auto *contenu = new QVBoxLayout(reglages);
    contenu->setContentsMargins(0,0,0,0);
    m_resume = new QLabel(reglages); m_resume->setWordWrap(true); m_resume->setObjectName(QStringLiteral("resumeAccueil"));
    // L'effet de transition ne doit pas englober les effets des tuiles Qt : Qt 5.12
    // ne supporte pas de façon fiable les effets graphiques imbriqués sur le même painter.
    m_opacite = new QGraphicsOpacityEffect(m_resume); m_opacite->setOpacity(1.0); m_resume->setGraphicsEffect(m_opacite);
    m_animation = new QPropertyAnimation(m_opacite, "opacity", this); m_animation->setDuration(160);
    contenu->addWidget(m_resume); contenu->addLayout(m_ui->formLayout); contenu->addStretch(1);
    m_etapes->addWidget(choix); m_etapes->addWidget(reglages);
    m_ui->verticalLayout->insertWidget(2, m_etapes, 1);
    m_animation_active = new QCheckBox(tr("Réduire les mouvements"), this);
    m_animation_active->setObjectName(QStringLiteral("animationAccueil"));
    m_animation_active->setToolTip(tr("Désactive les apparitions et transitions animées."));
    m_ui->verticalLayout->insertWidget(3, m_animation_active);
    auto *navigation = new QHBoxLayout;
    m_retour = new QPushButton(tr("Retour"), this); m_retour->setObjectName(QStringLiteral("retourAccueil"));
    m_suivant = new QPushButton(tr("Continuer"), this); m_suivant->setObjectName(QStringLiteral("continuerAccueil"));
    m_retour->hide(); m_suivant->setEnabled(false);
    navigation->addWidget(m_retour); navigation->addStretch(1); navigation->addWidget(m_suivant);
    m_ui->verticalLayout->insertLayout(4, navigation);
    connect(m_choix, &QListWidget::currentRowChanged, this, &DialogueAccueil::choisir);
    // Le survol ne change jamais le choix : clic ou clavier seulement.
    connect(m_choix, &QListWidget::itemActivated, this, [this](QListWidgetItem *item) {
        if (item && m_etapes->currentIndex() == 0) aller_reglages();
    });
    connect(m_suivant, &QPushButton::clicked, this, [this]() {
        if (m_etapes->currentIndex() == 0) { aller_reglages(); return; }
        if (m_choix->currentRow() == 4) done(Creer);
        else if (m_choix->currentRow() >= 0) done(Exemple);
    });
    connect(m_retour, &QPushButton::clicked, this, &DialogueAccueil::revenir_choix);
    connect(m_animation_active, &QCheckBox::toggled, this, [this](bool reduire) {
        if (reduire) {
            m_animation->stop(); m_opacite->setOpacity(1.0);
            for (int i=0;i<m_choix->count();++i) {
                QWidget *tuile=m_choix->itemWidget(m_choix->item(i));
                if (!tuile) continue;
                for (QPropertyAnimation *a : tuile->findChildren<QPropertyAnimation *>()) a->stop();
                if (auto *effet=qobject_cast<QGraphicsOpacityEffect *>(tuile->graphicsEffect())) effet->setOpacity(1.0);
            }
        }
    });
}

void DialogueAccueil::choisir(int index)
{
    if (index < 0 || index > 4) { m_suivant->setEnabled(false); return; }
    const QStringList details = QStringList()
        << tr("Gestion équilibrée\n\nRevenus : 250 000 FCFA/période. Dépenses : 235 000 FCFA/période. Trois périodes pour découvrir l'application.")
        << tr("Dépenses élevées\n\nRevenus : 180 000 FCFA/période. Dépenses : 265 000 FCFA/période. Identifiez un budget sous pression.")
        << tr("Épargne régulière\n\nRevenus : 400 000 FCFA/période. Dépenses : 210 000 FCFA/période. Découvrez une marge positive.")
        << tr("Épargne intensive\n\nRevenus : 400 000 FCFA/période. Dépenses : 80 000 FCFA/période. Découvrez une marge très élevée.")
        << tr("Créer mon propre profil\n\nCréez votre premier compte. Aucun jeu d'exemple ne sera ajouté.");
    if (index < 4) { QSignalBlocker bloque(m_ui->liste_deroulante_profil); m_ui->liste_deroulante_profil->setCurrentIndex(index); }
    m_resume->setText(details[index]);
    m_suivant->setEnabled(true);
}
void DialogueAccueil::aller_reglages()
{
    if (m_choix->currentRow() < 0) return;
    m_etapes->setCurrentIndex(1); m_retour->show(); m_suivant->setText(tr("Confirmer"));
    if (!m_animation_active->isChecked()) { m_animation->stop(); m_animation->setStartValue(0.72); m_animation->setEndValue(1.0); m_animation->start(); }
    m_ui->compteur_jour->setFocus();
}
void DialogueAccueil::revenir_choix()
{
    m_etapes->setCurrentIndex(0); m_retour->hide(); m_suivant->setText(tr("Continuer")); m_choix->setFocus();
}
void DialogueAccueil::showEvent(QShowEvent *event)
{
    QDialog::showEvent(event);
    if (!m_premiere_apparition || m_animation_active->isChecked()) return;
    m_premiere_apparition=false;
    for (int i=0;i<m_choix->count();++i) {
        QWidget *tuile=m_choix->itemWidget(m_choix->item(i));
        if (!tuile) continue;
        auto *effet=new QGraphicsOpacityEffect(tuile); effet->setOpacity(0.55); tuile->setGraphicsEffect(effet);
        QTimer::singleShot(i*45,tuile,[this,tuile,effet]() {
            if (m_animation_active->isChecked()) { effet->setOpacity(1.0); return; }
            auto *apparition=new QPropertyAnimation(effet,"opacity",tuile);
            apparition->setDuration(180); apparition->setStartValue(effet->opacity()); apparition->setEndValue(1.0);
            apparition->start(QAbstractAnimation::DeleteWhenStopped);
        });
    }
}

void DialogueAccueil::resizeEvent(QResizeEvent *event)
{
    QDialog::resizeEvent(event);
    if (m_liste_et_detail) m_liste_et_detail->setDirection(event->size().width() < 500 ? QBoxLayout::TopToBottom : QBoxLayout::LeftToRight);
}
void DialogueAccueil::appliquer_theme()
{
    m_choix->setStyleSheet(QStringLiteral("QListWidget { background:%1; color:%2; border:1px solid %3; border-radius:16px; padding:8px; } QListWidget::item { padding:5px; margin:3px; border:1px solid %3; border-radius:10px; } QListWidget::item:hover { background:%4; } QListWidget::item:selected { background:%4; color:%2; border:2px solid %5; } QListWidget:focus { border:2px solid %5; }")
        .arg(Theme::fondSurface(), Theme::textePrincipal(), Theme::bordureInteraction(), Theme::selection(), Theme::accent()));
    m_detail->setStyleSheet(QStringLiteral("background:%1; color:%2; border:1px solid %3; border-radius:8px;")
        .arg(Theme::fondSurface(), Theme::textePrincipal(), Theme::bordureInteraction()));
}
int DialogueAccueil::jour() const { return m_ui->compteur_jour->value(); }
ServiceParametres::PreferenceTheme DialogueAccueil::preference() const
{
    switch (m_ui->liste_deroulante_theme->currentIndex()) {
    case 1: return ServiceParametres::PreferenceTheme::Sombre;
    case 2: return ServiceParametres::PreferenceTheme::Systeme;
    default: return ServiceParametres::PreferenceTheme::Clair;
    }
}
PlanDemo::Profil DialogueAccueil::profil() const
{
    switch (m_ui->liste_deroulante_profil->currentIndex()) {
    case 1: return PlanDemo::Profil::Depensier;
    case 2: return PlanDemo::Profil::Epargnant;
    case 3: return PlanDemo::Profil::EpargneIntensive;
    default: return PlanDemo::Profil::Equilibre;
    }
}
