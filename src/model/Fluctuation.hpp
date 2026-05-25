#ifndef MODEL_FLUCTUATION_HPP
#define MODEL_FLUCTUATION_HPP

// Soubor: datovy typ jednoho detekovaneho vykyvu.

/**
 * Detekovany mezirocni vykyv teploty pro jednu stanici a jeden mesic.
 *
 * Polozka year oznacuje druhy (pozdejsi) z dvojice po sobe jdoucich let,
 * mezi nimiz byl vykyv detekovan (tj. pri vykyvu mezi roky 2000 a 2001
 * je zde ulozeno 2001 - viz zadani).
 */
struct Fluctuation {
    int station_id; // id stanice, na ktere byl vykyv detekovan
    int month;      // mesic detekce (1..12)
    int year;       // druhy (pozdejsi) z dvojice let
    double diff;    // velikost rozdilu prumernych teplot
};

#endif // MODEL_FLUCTUATION_HPP
