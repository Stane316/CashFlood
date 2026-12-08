# ---------------------------------------------------------------------------
# icones_svg.pri — les icones Lucide en SVG (Lot 1, sprint 02)
#
# La regle est ecrite ICI, une seule fois, et incluse par l'application (ui.pri)
# et par les trois projets de tests qui compilent icones.cpp : sans cela, un test
# dessinerait les icones de repli pendant que l'application dessine les SVG, et
# un test qui n'affirme pas la meme chose que le produit ne sert a rien.
#
# Qt SVG fait partie de qtbase, contrairement a Qt Charts : il est la sur toute
# installation normale de 5.12.12 (verifie : PREUVES_ET_CAPTURES/
# modules_qt_5.12.12.txt). On garde quand meme la garde, pour la meme raison que
# graphiques.pri : ecrire QT += svg sur une installation qui ne l'a pas casse la
# configuration du projet, et le produit ne se compile plus du tout.
#
#   - le module est la   -> QT += svg, CASHFLOOD_AVEC_ICONES_SVG pose, les SVG de
#                           icones.qrc sont embarques et rendus par QSvgRenderer ;
#   - il n'est pas la    -> aucun SVG n'est embarque, icones.cpp garde les tracés
#                           QPainter du lot U-3 (les 16 noms d'origine).
# ---------------------------------------------------------------------------

qtHaveModule(svg) {
    QT += svg
    DEFINES += CASHFLOOD_AVEC_ICONES_SVG
    RESOURCES += $$PWD/icones.qrc
}
