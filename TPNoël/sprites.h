/**
 * \file sprites.h
 * \brief Dessins "pixel art" (16 x 16) utilisés par la classe Rendu.
 *
 * Chaque caractère est un pixel :
 *  .  transparent        K  contour sombre
 *  R/r rouge / rouge foncé  W/w blanc / gris neige
 *  S/s peau / peau ombrée   G/g vert / vert foncé
 *  Y  or (brille)         B/b bois clair / foncé
 *  E  oeil rouge (brille)   L  lumière jaune (brille)
 *  I  glace bleue (brille)
 *  C/c couleur du cadeau / ombre (brille un peu)
 */

#ifndef SPRITES_H
#define SPRITES_H

namespace Sprites
{
    /** \brief Le Père Noël (regarde vers la droite). */
    static const char * const PERE_NOEL[16] = {
        "........RRWW....",
        "......RRRRRW....",
        ".....RRRRRRR....",
        "....WWWWWWWWW...",
        "....SSSSKSSKS...",
        "....SSSSSSSSs...",
        "...WWWSSSSSWWW..",
        "...WWWWWWWWWWW..",
        "..RRWWWWWWWWWRR.",
        ".RRRRRWWWWWRRRRR",
        ".SRRRRRWWWRRRRRS",
        "..KKKKKYYYKKKKK.",
        "..RRRRRRRRRRRRR.",
        "..RRRRR...RRRRR.",
        "..KKKKK...KKKKK.",
        ".KKKKKK...KKKKKK" };

    /** \brief Un lutin farceur (yeux rouges lumineux). */
    static const char * const LUTIN[16] = {
        ".......Y........",
        "......gG........",
        "......gGG.......",
        ".....gGGGG......",
        "....gGGGGGG.....",
        "...WWWWWWWWWW...",
        ".s.SSSSSSSSSS.s.",
        "..sSSESSSSESSs..",
        "...SSSSSSSSSS...",
        "....SSKKKKSS....",
        "...gGGGRRGGGg...",
        "..gGGGGYYGGGGg..",
        "..SgGGGGGGGGgS..",
        "...KKKKKKKKKK...",
        "...gGGg..gGGg...",
        "..KKKK....KKKK.." };

    /** \brief Un yéti (yeux de glace lumineux) : ennemi du mode infini. */
    static const char * const YETI[16] = {
        "....KKKKKKKK....",
        "...KWWWWWWWWK...",
        "..KWWWWWWWWWWK..",
        "..KWIIWWWWIIWK..",
        "..KWIIWWWWIIWK..",
        ".KWWWWWKKWWWWWK.",
        "KWWWWKWWWWKWWWWK",
        "KWwWWKKKKKKWWwWK",
        "KWwWWWWWWWWWWwWK",
        "KWwKWWWWWWWWKwWK",
        ".KKKWWWWWWWWKKK.",
        "...KWWWwwWWWK...",
        "...KWWwKKwWWK...",
        "...KWWK..KWWK...",
        "..KWWWK..KWWWK..",
        "..KKKKK..KKKKK.." };

    /** \brief Un cadeau (C et c sont remplacés par sa couleur). */
    static const char * const CADEAU[16] = {
        "................",
        "................",
        "....YY....YY....",
        "...Y..Y..Y..Y...",
        "....YYYYYYYY....",
        "..KKKKKYYKKKKK..",
        "..KCCCCYYCCCCK..",
        "..KYYYYYYYYYYK..",
        "..KCCCCYYCCCCK..",
        "..KCCCCYYCCCCK..",
        "..KcCCCYYCCCcK..",
        "..KccCCYYCCccK..",
        "..KccccYYccccK..",
        "..KKKKKKKKKKKK..",
        "................",
        "................" };

    /** \brief Un sapin enneigé (obstacle) avec son étoile. */
    static const char * const SAPIN[16] = {
        ".......L........",
        "......LLL.......",
        ".......g........",
        "......gWg.......",
        ".....gWGGg......",
        "....gGGGGGg.....",
        "......gGg.......",
        ".....gWWGGg.....",
        "....gGGGGGGg....",
        "...gGGGGGGGGg...",
        ".....gWWGGg.....",
        "....gGGGGGGg....",
        "...gGGGGGGGGg...",
        "..gggggggggggg..",
        ".......Bb.......",
        "......BBbb......" };

    /** \brief Coordonnées (x, y) des guirlandes du sapin, qui clignotent. */
    static const int GUIRLANDES[8][2] = {
        { 8, 4 }, { 6, 5 }, { 9, 8 }, { 4, 9 }, { 11, 9 }, { 7, 11 }, { 5, 12 }, { 10, 12 } };

    /** \brief Le traîneau et sa lanterne. */
    static const char * const TRAINEAU[16] = {
        "................",
        ".L..............",
        "LLL.............",
        ".b..............",
        ".b...........RR.",
        ".RRRRRRRRRRRRRR.",
        ".RYYYYYYYYYYYYR.",
        ".RRRRRRRRRRRRRR.",
        ".rRRRRRRRRRRRRr.",
        "..rRRRRRRRRRRr..",
        "...rrrrrrrrrr...",
        "....Y.....Y.....",
        "....Y.....Y....Y",
        ".YYYYYYYYYYYYYY.",
        "................",
        "................" };
}

#endif // SPRITES_H
