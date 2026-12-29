# Gesten-Fernbedienung – LOLIN S3 Mini Pro

IR-Fernbedienung per Handbewegung für Fernseher von Samsung, LG, Sony und Philips (RC5). ESP32-S3 mit 0.85" TFT, QMI8658C und IR-LED an IO9. Kein WLAN, keine Zugangsdaten.

- **Oberkante anheben / senken**: lauter / leiser (halten wiederholt)
- **Nach rechts / links neigen**: Kanal + / Kanal −
- **Schütteln**: stumm
- **IO47**: Ein/Aus
- **IO48**: Pause / weiter (setzt die Ruhelage neu)
- **IO0** kurz: Marke wechseln, lang (2 s): Achsen drehen

Flashen: `Gesten-Fernbedienung.ino.bin` ab Offset `0x0`.
