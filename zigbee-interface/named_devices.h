/* named_devices.h
   Gestion des boundDevices associes a un nom logique utilisateur (ex: Salon).

   - full_device_array[] est la table de verite en RAM (rang = index du slot).
   - Persistance NVS : namespace "devices", cle "dev_%02d" (= rang), valeur named_device_t.
     Un slot vide a une ieee_addr nulle.
   - La synchro avec les boundDevices de la stack zigbee (syncBoundDevices) est ADDITIVE :
     un device temporairement absent de la stack conserve son entree NVS et son nom.
     Seul delDevice() (commande ZBDELDEV*) efface une entree NVS, sur action explicite.
   - Noms logiques : ASCII imprimable, 1..23 caracteres, sans ';' '*' ',' '_' (separateurs
     du protocole / crontab), non purement numerique (ambigu avec un rang).

   28/11/2026 : V1.0 creation
   28/11/2026 : V1.1 endpoint 255 (0xFF) de la table de binding ZDO -> endpoint effectif 1 par
                defaut (getCmdEndpoint) + commande ZBSETEP*<rang>,<ep> pour forcer l'endpoint ;
                matching isDevExists tolérant au endpoint 255
*/
#ifndef NAMED_DEVICES_H
#define NAMED_DEVICES_H

#define NAMED_DEV_MAX_NAME 24
#define NVS_NS_DEVICES "devices"

typedef struct {
  uint8_t  endpoint;
  uint8_t  ieee_addr[8];
  uint16_t short_addr;
  char     ihm_name[NAMED_DEV_MAX_NAME];
} named_device_t;

bool isEmptyIeee(const uint8_t *addr) {
  for (int i = 0; i < 8; i++) { if (addr[i] != 0) { return false; } }
  return true;
}

bool isSlotUsed(int rank) {
  return rank >= 0 && rank < Max_Device && !isEmptyIeee(full_device_array[rank].bound_device.ieee_addr);
}

int countNamedDevices() {
  int nb = 0;
  for (int r = 0; r < Max_Device; r++) { if (isSlotUsed(r)) { nb++; } }
  return nb;
}

// Ecrit le slot rank de full_device_array en NVS (namespace "devices", cle "dev_%02d")
void storeNamedDevice(int rank) {
  if (!isSlotUsed(rank)) { return; }
  named_device_t nd;
  memset(&nd, 0, sizeof(nd));
  nd.endpoint = full_device_array[rank].bound_device.endpoint;
  memcpy(nd.ieee_addr, full_device_array[rank].bound_device.ieee_addr, 8);
  nd.short_addr = full_device_array[rank].bound_device.short_addr;
  strlcpy(nd.ihm_name, full_device_array[rank].ihm_name.c_str(), sizeof(nd.ihm_name));
  Preferences p;
  p.begin(NVS_NS_DEVICES, false);
  char key[8];
  snprintf(key, sizeof(key), "dev_%02d", rank);
  p.putBytes(key, &nd, sizeof(nd));
  p.end();
}

// Efface le slot rank en NVS
void eraseNamedDevice(int rank) {
  Preferences p;
  p.begin(NVS_NS_DEVICES, false);
  char key[8];
  snprintf(key, sizeof(key), "dev_%02d", rank);
  p.remove(key);
  p.end();
}

// Charge toutes les entrees NVS dans full_device_array (appel au setup)
void loadNamedDevices() {
  Preferences p;
  p.begin(NVS_NS_DEVICES, true);
  for (int rank = 0; rank < Max_Device; rank++) {
    char key[8];
    snprintf(key, sizeof(key), "dev_%02d", rank);
    named_device_t nd;
    if (p.getBytes(key, &nd, sizeof(nd)) == sizeof(nd) && !isEmptyIeee(nd.ieee_addr)) {
      full_device_array[rank].bound_device.endpoint = nd.endpoint;
      memcpy(full_device_array[rank].bound_device.ieee_addr, nd.ieee_addr, 8);
      full_device_array[rank].bound_device.short_addr = nd.short_addr;
      full_device_array[rank].ihm_name = String(nd.ihm_name);
    } else {
      full_device_array[rank].bound_device.endpoint = 0;
      memset(full_device_array[rank].bound_device.ieee_addr, 0, 8);
      full_device_array[rank].bound_device.short_addr = 0;
      full_device_array[rank].ihm_name = "";
    }
  }
  p.end();
  nb_full_device_array = countNamedDevices();
  if (xTrace) { Serial.printf("loadNamedDevices: %d device(s) en NVS\n", nb_full_device_array); }
}

// return rank n if Device exists in full_device_array, else return -1
// matching sur l'ieee (cle stable) ; l'endpoint est tolérant a la valeur 255 (0xFF)
// renvoyee par la table de binding ZDO pour les bindings 64 bits.
int isDevExists(uint8_t endpoint, esp_zb_ieee_addr_t IeeeAdr) {
  for (int r = 0; r < Max_Device; r++) {
    if (isSlotUsed(r)
        && memcmp(full_device_array[r].bound_device.ieee_addr, IeeeAdr, 8) == 0
        && (endpoint == 0 || endpoint == 255
            || full_device_array[r].bound_device.endpoint == 255
            || full_device_array[r].bound_device.endpoint == endpoint)) {
      return r;
    }
  }
  return -1;
}

int isNameExists(String DevName) { // return rank n if DeviceName exists in full_device_array, else return -1
  for (int r = 0; r < Max_Device; r++) {
    if (isSlotUsed(r) && full_device_array[r].ihm_name == DevName) { return r; }
  }
  return -1;
}

String getDevName(uint8_t DevRank) { // return DevName of rank from full_device_array, else empty String
  if (isSlotUsed(DevRank)) { return full_device_array[DevRank].ihm_name; }
  return String("");
}

// add a new device in full_device_array, return Device_Rank in full_device_array (-1 si table pleine)
int addDevice(uint8_t endpoint, esp_zb_ieee_addr_t IeeeAdr, String DevName) {
  int rank = isDevExists(endpoint, IeeeAdr);
  if (rank != -1) { // device deja connu : simple mise a jour du nom si fourni
    if (DevName != "" && full_device_array[rank].ihm_name != DevName) {
      full_device_array[rank].ihm_name = DevName;
      storeNamedDevice(rank);
    }
    return rank;
  }
  for (int r = 0; r < Max_Device; r++) {
    if (!isSlotUsed(r)) {
      full_device_array[r].bound_device.endpoint = endpoint;
      memcpy(full_device_array[r].bound_device.ieee_addr, IeeeAdr, 8);
      full_device_array[r].bound_device.short_addr = 0;
      full_device_array[r].ihm_name = DevName;
      nb_full_device_array++;
      storeNamedDevice(r);
      if (xTrace) { Serial.printf("addDevice: rang=%d endpoint=%d\n", r, endpoint); }
      return r;
    }
  }
  return -1;
}

// remove a device from full_device_array (RAM + NVS), return Device_Rank removed (-1 si invalide)
int delDevice(uint8_t DevRank) {
  if (!isSlotUsed(DevRank)) { return -1; }
  memset(full_device_array[DevRank].bound_device.ieee_addr, 0, 8);
  full_device_array[DevRank].bound_device.endpoint = 0;
  full_device_array[DevRank].bound_device.short_addr = 0;
  full_device_array[DevRank].ihm_name = "";
  nb_full_device_array--;
  eraseNamedDevice(DevRank);
  return DevRank;
}

// validation d'un nom logique : printable, sans ';' '*' ',' '_', non vide, < 24 car, non purement numerique
bool isValidDevName(const String &name) {
  if (name.length() == 0 || name.length() >= NAMED_DEV_MAX_NAME) { return false; }
  bool allDigits = true;
  for (size_t i = 0; i < name.length(); i++) {
    char c = name[i];
    if (!isprint((uint8_t)c)) { return false; }
    if (c == ';' || c == '*' || c == ',' || c == '_') { return false; }
    if (!isdigit((uint8_t)c)) { allDigits = false; }
  }
  return !allDigits;
}

// resolution d'une cible de commande : nom logique d'abord, sinon rang si numerique
int resolveTarget(const String &cible) {
  int rank = isNameExists(cible);
  if (rank != -1) { return rank; }
  if (cible.length() > 0) {
    bool allDigits = true;
    for (size_t i = 0; i < cible.length(); i++) {
      if (!isdigit((uint8_t)cible[i])) { allDigits = false; break; }
    }
    if (allDigits) {
      int r = cible.toInt();
      if (isSlotUsed(r)) { return r; }
    }
  }
  return -1;
}

// endpoint effectif pour les commandes ZCL : 1 par defaut si l'entree vaut 0/255
// (la table de binding ZDO renvoie dst_endp=0xFF pour les bindings 64 bits)
uint8_t getCmdEndpoint(int rank) {
  uint8_t ep = full_device_array[rank].bound_device.endpoint;
  return (ep == 0 || ep == 255) ? 1 : ep;
}

// force l'endpoint d'un device (commande ZBSETEP), persiste en NVS
bool setDeviceEndpoint(int rank, uint8_t ep) {
  if (!isSlotUsed(rank) || ep == 0 || ep == 255) { return false; }
  full_device_array[rank].bound_device.endpoint = ep;
  storeNamedDevice(rank);
  return true;
}

// Synchro ADDITIVE des boundDevices de la stack zigbee vers full_device_array
void syncBoundDevices() {
  std::list<zb_device_params_t *> boundDevices = zbSwitch.getBoundDevices();
  for (auto it = boundDevices.begin(); it != boundDevices.end(); ++it) {
    zb_device_params_t *device = *it;
    int rank = isDevExists(device->endpoint, device->ieee_addr);
    if (rank == -1) {
      rank = addDevice(device->endpoint, device->ieee_addr, "");
    }
    if (rank != -1) {
      // n'ecrase jamais une valeur reelle (ou saisie via ZBSETEP) par le placeholder 255
      if (device->endpoint != 0 && device->endpoint != 255
          && (full_device_array[rank].bound_device.endpoint == 0 || full_device_array[rank].bound_device.endpoint == 255)) {
        full_device_array[rank].bound_device.endpoint = device->endpoint; // RAM seulement
      }
      if (device->short_addr != 0xFFFF) {
        full_device_array[rank].bound_device.short_addr = device->short_addr; // short_addr volatile, RAM seulement
      }
    }
  }
}

// true si le device du rang est actuellement present dans la stack zigbee (bound)
bool isDeviceBound(int rank) {
  if (!isSlotUsed(rank)) { return false; }
  std::list<zb_device_params_t *> boundDevices = zbSwitch.getBoundDevices();
  for (auto it = boundDevices.begin(); it != boundDevices.end(); ++it) {
    zb_device_params_t *device = *it;
    if (device->endpoint == full_device_array[rank].bound_device.endpoint
        && memcmp(device->ieee_addr, full_device_array[rank].bound_device.ieee_addr, 8) == 0) {
      return true;
    }
  }
  return false;
}

// format wire d'un device : SENDDEV*<rang>,<endpoint>,<ieee_hex_16>,<nom>,<present 0/1>
String formatDevLine(int rank) {
  char ieee_hex[17];
  for (int i = 7; i >= 0; i--) { snprintf(ieee_hex + (7 - i) * 2, 3, "%02x", full_device_array[rank].bound_device.ieee_addr[i]); }
  ieee_hex[16] = '\0';
  char buf[96];
  snprintf(buf, sizeof(buf), "SENDDEV*%d,%d,%s,%s,%d",
           rank,
           full_device_array[rank].bound_device.endpoint,
           ieee_hex,
           full_device_array[rank].ihm_name.c_str(),
           isDeviceBound(rank) ? 1 : 0);
  return String(buf);
}

#endif // NAMED_DEVICES_H
