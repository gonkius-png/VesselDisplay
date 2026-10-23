# Datortester

Tester körs med en lokal C++17-kompilator. De ändrar inte firmware eller enhetens inställningar.

| Fil | Område |
| --- | --- |
| `tracker_test.cpp` | Fartygsurval, radie, vistelsetid, namn- och ankringsfilter. |
| `settings_test.cpp` | Inställningsgränser, schema och konfigurationsfönster. |
| `rc_clock_test.cpp` | Timerkorrektion, kalibreringsintervall och ogiltiga prover. |
| `voyage_test.cpp` | ETA, tidszon, hamnregister och tolkning av destination/färdväg. |
| `portal_test.cpp` | Formulär, validering och sparande med simulerade webb-/radio-/NVS-anrop. |

Exempel, från projektets huvudmapp med g++ installerat:

```sh
g++ -std=c++17 tests/tracker_test.cpp -o /tmp/vesseldisplay-tracker-test
/tmp/vesseldisplay-tracker-test
```

Övriga testfiler byggs på samma sätt, med `-Itests/stubs` när ett test behöver simulerade Arduino-huvudfiler. Filerna i `stubs/` används bara för datortester. Simuleringen verifierar inte fysisk radio, flashlagring, ArduinoJson, verklig energiförbrukning eller displayens optiska återgivning.
