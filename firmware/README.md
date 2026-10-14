# VesselDisplay firmware

Senaste prototypen är [VesselDisplay-Pelyr-0.3.0.zip](VesselDisplay-Pelyr-0.3.0.zip). Den visar en direkt startpresentation med SVEA tillåten och öppnar därefter en tillfällig lösenordsskyddad konfigurationssida. Vid nästa klockuppdatering stängs sidan och SVEA döljs igen.

Läs [projektets installationsanvisning](../README.md). Behåll dina egna klockfiler, secrets.h och pelyr_ca.h. Kopiera de fyra src-filerna och skapa include/config_password.h lokalt från exempelfilen.

Äldre paket lämnas kvar för återgång: [0.2.1](VesselDisplay-Pelyr-0.2.1.zip), [0.2.0](VesselDisplay-Pelyr-0.2.0.zip).

Datortester är godkända. Fullständigt ESP32-bygge och test på displayen återstår för 0.3.0.
