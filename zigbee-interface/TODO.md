# TODO — Améliorations à apporter (zigbee-interface)

- [x] **serial_management.h — délai minimum entre deux écritures sur Serial2** (fait : `serial2_write()`, `SERIAL2_MIN_DELAY_MS = 50 ms`)
  - Ajouter un délai minimum (ex. 50 ms) entre le début d'écriture d'un message et la fin de l'écriture précédente dans `serial_write()` (qui se termine par `Serial2.print(Texte); Serial2.flush();`).
  - But : éviter de saturer Serial2 avec une salve de messages (le contrôle de saturation actuel ne porte que sur la lecture, ligne ~49).
  - Piste : mémoriser `millis()` à la fin de chaque écriture (après le `flush()`, variable globale `last_write_end`) et, en début de `serial_write()`, attendre que `millis() - last_write_end >= 50 ms` avant d'écrire.

- [ ] **Déporter les fichiers .h dans domotic-common**
  - Déplacer les en-têtes du projet (`serial_management.h`, `named_devices.h`) dans le dépôt `Jack77-dev/domotic-common` (code commun `.h` pour dev Arduino) pour les partager avec les autres interfaces.
  - Adapter les `#include` de `zigbee-interface.ino` et `ZigbeeHandlers.cpp` en conséquence.

- [ ] **Migration core arduino-esp32 4.x (à faire plus tard)**
  - Le core 4.0.0 migre la librairie Zigbee vers ESP-Zigbee-SDK v2.x : `esp_zb_zcl_*` → `ezb_zcl_*`, `ESP_ZB_ZCL_*` → `EZB_ZCL_*`, `esp_zb_ieee_addr_t` → `ezb_ieee_addr_t`, et `Zigbee.begin(ZIGBEE_ROLE, true)` → `Zigbee.role(ZIGBEE_ROLE)` puis `Zigbee.begin()`.
  - Renommer les types dans `zigbee-interface.ino`, `ZigbeeHandlers.cpp`, `named_devices.h` et adapter les signatures de callbacks (`onGlobalDefaultResponse`, handlers ZCL).
  - En attendant : rester sur le core **3.3.x** (voir README « Prérequis »).
