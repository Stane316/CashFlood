# ---------------------------------------------------------------------------
# icones_svg.pri — active le rendu SVG lorsqu’il est disponible.
#
# Cette règle commune à l’application et aux projets de tests garde leur rendu
# cohérent. Sans Qt Svg, les tracés QPainter intégrés à icones.cpp restent actifs.
# ---------------------------------------------------------------------------

qtHaveModule(svg) {
    QT += svg
    DEFINES += CASHFLOOD_AVEC_ICONES_SVG
    RESOURCES += $$PWD/icones.qrc
}
