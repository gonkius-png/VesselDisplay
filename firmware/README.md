# VesselDisplay firmware

Senaste version: [VesselDisplay-Pelyr-0.3.6.zip](VesselDisplay-Pelyr-0.3.6.zip).

Gloucester används nu på fartygssidans tidsrad utan avslutande punkt. Layouten ger plats åt den högre texten. NTP vid varje väckning, RC-kalibrering och konfigurering behålls från 0.3.5.

Från 0.3.5 behöver du endast ersätta src/main.cpp och lägga till src/gloucester_clock.h. Behåll egna klockbilder, nycklar och lösenord. Se [installationsanvisningen](../README.md).

Paketet innehåller aktuella klockbilder från säkerhetskopian den 16 oktober och offentligt Pelyr-certifikat, men inga hemligheter och ingen original-TTF. Äldre versionspaket lämnas oförändrade.

Datortester är godkända. Fullständigt ESP32-bygge och prov på displayen återstår.
