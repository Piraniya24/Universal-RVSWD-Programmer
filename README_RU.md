# Universal RVSWD Programmer

**V1.20-dev — аппаратный этап 01.01.2027**

Максимум функциональности. Минимум оборудования.
Бесплатно для энтузиастов. Справедливо по отношению к авторам.

Проверены ESP32-C3 (V1.18), RP2040 (V1.19-dev), STM32F103 и ESP32-S3 (V1.20-dev). Цель CH32V203F8P6: связь, CPU, RAM, чтение Flash, полное стирание 64 КиБ, запись 84 байт и автономный Blink.

Опубликован [предварительный релиз V1.20-dev](https://github.com/Piraniya24/Universal-RVSWD-Programmer/releases/tag/v1.20-dev). [Скачать ZIP](https://github.com/Piraniya24/Universal-RVSWD-Programmer/releases/download/v1.20-dev/Universal_RVSWD_Programmer_v1.20-dev.zip) или открыть [исходники](firmware). Для Arduino IDE распакуйте архив в папку с именем скетча. Предыдущие исходники сохранены в firmware/esp32-c3.

[Подключение и загрузка](hardware/MULTIPLATFORM.md) · [Испытания](hardware/VALIDATION-2027-01-01.md) · [План](ROADMAP.md) · [История](CHANGELOG.md)

Команды стирания и записи уничтожают данные цели. Произвольная загрузка BIN/HEX пока не реализована.

Лицензии без изменений: MIT для стороннего кода, PolyForm Noncommercial для охраняемых собственных доработок, коммерческое разрешение отдельно.
