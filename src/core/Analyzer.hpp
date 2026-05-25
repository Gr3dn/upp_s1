#ifndef CORE_ANALYZER_HPP
#define CORE_ANALYZER_HPP

// Soubor: vypocetni jadro analyzy nad jednou stanici.
// Radky se parsuji prochazenim znaku, mesicni soucty se drzi v polich
// indexovanych podle roku a mesice.

#include <string>
#include <vector>

#include "../model/Station.hpp"
#include "../model/Fluctuation.hpp"

/**
 * Staticka trida sdruzujici cisto vypocetni operace analyzy.
 *
 * Vsechny metody jsou bezstavove a staticke, takze je lze bez obav volat
 * soubezne z vice vlaken (kazde pracuje nad jinou stanici, resp. radkem).
 */
class Analyzer {
public:
    /**
     * Rozparsuje jeden radek mereni ve tvaru
     * "station_id;ordinal;year;month;day;value".
     * Ctou se jen potrebna pole (id, rok, mesic, hodnota); ordinal a den
     * se preskoci. Radek je zaroven validovan - pri jakemkoliv chybejicim
     * poli nebo nesmyslne hodnote je oznacen jako vadny.
     *
     * @param line      vstupni radek (bez ukoncovaciho znaku konce radku).
     * @param stationId vystup: id stanice.
     * @param year      vystup: rok.
     * @param month     vystup: mesic (1..12).
     * @param value     vystup: namerena hodnota.
     * @return true, pokud byl radek uspesne rozparsovan a je platny;
     *         false, pokud je radek poskozeny (pak se ma preskocit).
     */
    static bool parseMeasurementLine(const std::string& line, int& stationId,
                                     int& year, int& month, float& value);

    /**
     * Vyhodnoti validitu stanice a pro validni stanici dopocita mesicni
     * prumery (do station.monthlyAverage[1..12]) a vrati nalezene
     * mezirocni vykyvy.
     *
     * Stanice je validni, ma-li alespon 5 po sobe jdoucich let s daty a
     * soucasne v prumeru alespon 100 hodnot na rok s daty. Vykyv je
     * detekovan, lisi-li se prumerna teplota daneho mesice ve dvou po sobe
     * jdoucich letech o vice nez 75 % rozdilu mezi nejnizsim a nejvyssim
     * rocnim prumerem tohoto mesice.
     *
     * @param station stanice ke zpracovani (nastavi se valid a monthlyAverage).
     * @return seznam detekovanych vykyvu; pro nevalidni stanici prazdny.
     */
    static std::vector<Fluctuation> analyzeStation(Station& station);
};

#endif // CORE_ANALYZER_HPP
