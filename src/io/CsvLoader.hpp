#ifndef IO_CSV_LOADER_HPP
#define IO_CSV_LOADER_HPP

// Soubor: nacitani vstupnich CSV souboru (stanice a mereni).
// Oba soubory maji jednoradkovou hlavicku a pole oddelena strednikem.

#include <string>
#include <vector>
#include <unordered_map>

#include "../model/Station.hpp"

/**
 * Nacitani vstupnich dat z CSV. Trida je odolna vuci drobnym vadam vstupu -
 * poskozene radky preskoci (s upozornenim) misto pádu programu a odstrani
 * pripadny UTF-8 BOM.
 */
class CsvLoader {
public:
    /**
     * Nacte stanice ze souboru stanice.csv (id;nazev;sirka;delka).
     *
     * @param path      cesta k souboru se stanicemi.
     * @param idToIndex vystup: mapa id stanice -> poradi ve vracenem vektoru
     *                  (slouzi k rychlemu prirazovani mereni stanicim).
     * @return vektor nactenych stanic; prazdny, nelze-li soubor otevrit.
     */
    std::vector<Station> loadStations(const std::string& path,
                                      std::unordered_map<int, int>& idToIndex);

    /**
     * Nacte vsechny radky souboru s merenimi do pameti (bez hlavicky).
     *
     * V paralelnim rezimu se cteni rozdeli mezi vlakna: soubor se podle
     * velikosti rozkraji na souvisle useky a kazde vlakno nacte svuj usek
     * najednou (jednim read) do vlastniho bufferu a ten rozkraji na radky.
     * Radky presahujici hranici useku docte vlakno, v jehoz useku radek
     * zacina; nasledujici vlakno svuj prvni neuplny radek zahodi.
     *
     * @param path     cesta k souboru s merenimi.
     * @param parallel true = cteni rozdelene mezi vlakna, false = jednovlaknove.
     * @return vektor radku (v poradi souboru); prazdny, nelze-li soubor otevrit.
     */
    std::vector<std::string> readMeasurementLines(const std::string& path,
                                                  bool parallel);
};

#endif // IO_CSV_LOADER_HPP
