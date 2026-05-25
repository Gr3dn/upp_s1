# Semestralni prace 1 - Analyza prumernych teplot (KIV/UPP)

Program zpracuje meteorologicka data (stanice + mereni), vyradi nevyhovujici
stanice, detekuje mezirocni vykyvy teplot, spocita mesicni prumery a vykresli
12 SVG map CR. Obsahuje seriovou i paralelni variantu (std::thread).

## Preklad

    make

## Spusteni

Format: ./upp_sp1 <stanice.csv> <mereni.csv> <--serial|--parallel>

    ./upp_sp1 stanice.csv mereni.csv --serial
    ./upp_sp1 stanice.csv mereni.csv --parallel

Priklad na Windows:

    upp_sp1.exe C:\Data\stanice.csv ..\mereni.csv --parallel

## Vystupy

- vykyvy.csv                   - detekovane mezirocni vykyvy (CSV se strednikem)
- leden.svg .. prosinec.svg    - mapy CR pro jednotlive mesice

## Poznamky

- Soubor czmap.svg (slepa mapa) musi byt ve stejnem adresari, odkud program
  spoustite (program ho hleda v aktualnim, pripadne v nadrazenem adresari).
- Treti parametr (--serial / --parallel) je povinny.
- Seriova i paralelni varianta davaji shodny (deterministicky) vystup.
