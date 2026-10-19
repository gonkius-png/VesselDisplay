# VesselDisplay firmware

Senast: [VesselDisplay-Pelyr-0.3.9.zip](VesselDisplay-Pelyr-0.3.9.zip).

Klockläget använder Gloucester-text i två rader med 242-pixlars storlek och minst 15 pixlars marginal. Startbilden visar konfigurationsnätverkets lösenord, namn och webbadress.

Från 0.3.8: ersätt src/main.cpp och src/clock_text.h, lägg till src/clock_face.h. Behåll lokala secrets.h och config_password.h samt övriga projektfiler. Se [installationsanvisningen](../README.md).

Alla 144 tidsuttryck och lösenordsradbrytning har datortestats. ESP32-bygge och prov på displayen återstår.
