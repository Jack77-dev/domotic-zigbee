# TODO — Améliorations à apporter (zigbee-interface)

- [ ] **serial_management.h — délai minimum entre deux écritures sur Serial2**
  - Ajouter un délai minimum (ex. 50 ms) entre le début d'écriture d'un message et la fin de l'écriture précédente dans `serial_write()` (qui se termine par `Serial2.print(Texte); Serial2.flush();`).
  - But : éviter de saturer Serial2 avec une salve de messages (le contrôle de saturation actuel ne porte que sur la lecture, ligne ~49).
  - Piste : mémoriser `millis()` à la fin de chaque écriture (après le `flush()`, variable globale `last_write_end`) et, en début de `serial_write()`, attendre que `millis() - last_write_end >= 50 ms` avant d'écrire.

- [ ] **Déporter les fichiers .h dans domotic-common**
  - Déplacer les en-têtes du projet (`serial_management.h`, `named_devices.h`) dans le dépôt `Jack77-dev/domotic-common` (code commun `.h` pour dev Arduino) pour les partager avec les autres interfaces.
  - Adapter les `#include` de `zigbee-interface.ino` et `ZigbeeHandlers.cpp` en conséquence.
