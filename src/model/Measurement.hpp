#ifndef MODEL_MEASUREMENT_HPP
#define MODEL_MEASUREMENT_HPP

// Soubor: datovy typ jednoho mereni.

/**
 * Jedno agregovane denni mereni teploty patrici konkretni stanici.
 *
 * Z puvodniho CSV (station_id;ordinal;year;month;day;value) si uchovavame
 * pouze rok, mesic a hodnotu; ordinal a den se pro pozadovane vypocty
 * nepouzivaji, proto se zahazuji.
 */
struct Measurement {
    int year;     // rok mereni
    int month;    // mesic mereni (1..12)
    float value;  // namerena prumerna denni teplota
};

#endif // MODEL_MEASUREMENT_HPP
