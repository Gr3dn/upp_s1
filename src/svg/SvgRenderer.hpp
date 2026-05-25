#ifndef SVG_SVG_RENDERER_HPP
#define SVG_SVG_RENDERER_HPP

// Soubor: generovani SVG map CR s vykreslenymi stanicemi.

#include <string>
#include <vector>

#include "../model/Station.hpp"

/**
 * Generovani SVG map CR s vykreslenymi stanicemi.
 *
 * Stanice se vykresluji jako vyplnena kolecka obarvena na skale
 * modra -> zluta (stred rozsahu) -> cervena, linearne interpolovana mezi
 * globalnim minimem a maximem teplot. Souradnice se mapuji linearne
 * (zanedbava se zakriveni Zeme) dle rohu slepe mapy.
 */
class SvgRenderer {
public:
    /**
     * Nacte sablonu slepe mapy a odstrani z ni uzaviraci znacku </svg>,
     * aby do ni bylo mozne pripojit body. Zkousi i nadrazeny adresar.
     * Pokud soubor neexistuje, pouzije se prazdne sede pozadi.
     *
     * @param path cesta k souboru se slepou mapou (vychozi "czmap.svg").
     * @return true, pokud byla sablona nactena ze souboru.
     */
    bool loadTemplate(const std::string& path = "czmap.svg");

    /**
     * Vykresli SVG mapu pro jeden mesic do souboru (leden.svg .. prosinec.svg).
     * Vykresluji se pouze validni stanice. Metoda pouze cte sdilenou sablonu,
     * lze ji tedy volat soubezne pro ruzne mesice.
     *
     * @param month     cislo mesice 1..12.
     * @param stations  vsechny stanice.
     * @param globalMin globalni minimum teplot (zacatek skaly - modra).
     * @param globalMax globalni maximum teplot (konec skaly - cervena).
     */
    void renderMonth(int month, const std::vector<Station>& stations,
                     double globalMin, double globalMax) const;

private:
    std::string templateContent; // obsah slepe mapy bez uzaviraci znacky </svg>
};

#endif // SVG_SVG_RENDERER_HPP
