#ifndef IO_CSV_WRITER_HPP
#define IO_CSV_WRITER_HPP

// Soubor: zapis vystupniho souboru s vykyvy.

#include <string>
#include <vector>

#include "../model/Fluctuation.hpp"

/**
 * Zapis vystupnich CSV souboru.
 */
class CsvWriter {
public:
    /**
     * Zapise detekovane mezirocni vykyvy do CSV (stredník jako oddelovac).
     *
     * Vykyvy se pred zapisem seradi (podle id stanice, mesice a roku), aby
     * byl vystup deterministicky a nezavisly na poradi zpracovani vlaken.
     * Zapisuje se i hlavicka dle zadani.
     *
     * @param fluctuations vykyvy k zapsani (budou serazeny na miste).
     * @param path         cilova cesta vystupniho souboru (vychozi vykyvy.csv).
     */
    void writeFluctuations(std::vector<Fluctuation>& fluctuations,
                           const std::string& path = "vykyvy.csv");
};

#endif // IO_CSV_WRITER_HPP
