#include "relais_zendure.h"
#include "page.h"

#include <cinttypes>
#include <ctime>
#include <esp_http_client.h>
#include <esp_mac.h>
#include <esp_netif.h>
#include <esp_netif_net_stack.h>
#include <esp_system.h>
#include <esp_timer.h>
#include <esp_wifi.h>
#include <lwip/etharp.h>
#include <lwip/netif.h>
#include <lwip/sockets.h>

#include "esphome/components/network/util.h"
#include "esphome/core/application.h"
#include "esphome/core/hal.h"
#include "esphome/core/log.h"

namespace esphome::relais_zendure {

static const char *const TAG = "relais_zendure";
static const int CHARGE_MAX_W = 4000, MAISON_MIN_W = 1000, MAISON_MAX_W = 9000;
static const uint32_t ESSAI_MS = 900000;         // relais demande pour un essai : 15 min
static const int32_t SANS_MESURE = INT32_MIN;
static const size_t REPONSE_MAX = 24576;

static int borner(int v, int mini, int maxi) { return std::min(std::max(v, mini), maxi); }
static const char *vrai(bool v) { return v ? "true" : "false"; }
static bool commence(const std::string &s, const char *debut) { return s.compare(0, strlen(debut), debut) == 0; }

// ---------- Client HTTP ----------
// Renvoie le code HTTP, ou -1 si l'appareil n'a pas repondu (ou pas entierement).
static int demander(const std::string &url, int delai_ms, std::string &reponse, const std::string *corps = nullptr) {
  esp_http_client_config_t cfg = {};
  cfg.url = url.c_str();
  cfg.timeout_ms = delai_ms;
  cfg.method = corps ? HTTP_METHOD_POST : HTTP_METHOD_GET;
  cfg.disable_auto_redirect = true;
  esp_http_client_handle_t c = esp_http_client_init(&cfg);
  if (c == nullptr) return -1;
  reponse.clear();
  int code = -1;
  esp_http_client_set_header(c, "Connection", "close");
  if (corps) esp_http_client_set_header(c, "Content-Type", "application/json");
  const int taille = corps ? corps->size() : 0;
  if (esp_http_client_open(c, taille) == ESP_OK &&
      (taille == 0 || esp_http_client_write(c, corps->data(), taille) == taille) &&
      esp_http_client_fetch_headers(c) >= 0) {
    char b[512];
    int n;
    while ((n = esp_http_client_read(c, b, sizeof(b))) > 0 && reponse.size() <= REPONSE_MAX) reponse.append(b, n);
    if (n == 0 && esp_http_client_is_complete_data_received(c)) code = esp_http_client_get_status_code(c);
  }
  esp_http_client_cleanup(c);
  return code;
}

// ---------- Demarrage ----------
void RelaisZendure::setup() {
  for (int i = 0; i < HISTO_MAX; i++) this->histo_reel_[i] = this->histo_vu_[i] = SANS_MESURE;
  this->pref_charge_ = global_preferences->make_preference<MemoireCharge>(0x5A454E31UL, true);
  this->pref_permanent_ = global_preferences->make_preference<bool>(0x5A454E32UL, true);
  bool permanent = true;  // premiere mise en route : le relais est permanent
  this->pref_permanent_.load(&permanent);
  this->permanent_ = permanent;
  if (permanent) this->demande_ = 1;
  this->noter_("-", "démarrage : " + this->cause_demarrage(), 0, "");

  if (!this->demarrer_serveur_()) {
    ESP_LOGE(TAG, "Serveur web impossible à démarrer");
    this->mark_failed();
    return;
  }
  xTaskCreate(tache_shelly_, "shelly", 8192, this, 1, nullptr);
  xTaskCreate(tache_batterie_, "batterie", 8192, this, 1, nullptr);
  xTaskCreate(tache_adresse_, "adresse", 4096, this, 1, nullptr);
  this->set_interval("histo", HISTO_PAS_S * 1000, [this]() { this->noter_historique_(); });
  this->set_interval("memoire", 1000, [this]() { this->gerer_memoire_(); });
}

void RelaisZendure::dump_config() {
  ESP_LOGCONFIG(TAG, "Relais Zendure :\n  Adresse prise : %s\n  Shelly : %s, voie %d\n  Batterie : %s\n  Démarrage : %s",
                this->relais_ip_.c_str(), this->shelly_.c_str(), this->canal_, this->batterie_.c_str(),
                this->cause_demarrage().c_str());
}

void RelaisZendure::loop() {
  this->connecte_ = network::is_connected();
  const uint32_t t = this->t_redemarrage_;
  if (t != 0 && millis() - t > 800) App.safe_reboot();  // la reponse web est partie
}

std::string RelaisZendure::cause_demarrage() {
  switch (esp_reset_reason()) {
    case ESP_RST_POWERON: return "mise sous tension";
    case ESP_RST_EXT: return "bouton de la carte";
    case ESP_RST_SW: return "redémarrage demandé par le programme";
    case ESP_RST_PANIC: return "plantage du programme";
    case ESP_RST_INT_WDT:
    case ESP_RST_TASK_WDT:
    case ESP_RST_WDT: return "programme bloqué";
    case ESP_RST_BROWNOUT: return "alimentation trop faible";
    case ESP_RST_USB: return "port USB";
    default: return "cause inconnue";
  }
}

// ---------- Etat partage ----------
Mesures RelaisZendure::copier_mesures_() {
  LockGuard g(this->verrou_);
  return this->mesures_;
}

Charge RelaisZendure::copier_charge_() {
  LockGuard g(this->verrou_);
  if (this->charge_.active && millis() - this->charge_.debut >= this->charge_.duree) this->charge_.active = false;
  return this->charge_;
}

Situation RelaisZendure::situation_() {
  Situation s;
  s.charge = this->copier_charge_();
  s.sur_secours = this->sur_secours_;
  s.batterie_fraiche = this->batterie_fraiche_();
  s.soc_atteint = this->soc_atteint_;
  s.bat_puissance = this->bat_puissance_;
  return s;
}

float RelaisZendure::puissance_reelle() {
  Mesures m = this->copier_mesures_();
  return this->fraiche_(m) ? m.puissance : NAN;
}
float RelaisZendure::decalage() {
  Mesures m = this->copier_mesures_();
  return this->fraiche_(m) ? decalage_pour(m.puissance, this->situation_()) : NAN;
}
float RelaisZendure::puissance_vue() {
  Mesures m = this->copier_mesures_();
  return this->fraiche_(m) ? m.puissance + decalage_pour(m.puissance, this->situation_()) : NAN;
}
float RelaisZendure::tension() {
  Mesures m = this->copier_mesures_();
  return this->fraiche_(m) ? m.tension : NAN;
}
float RelaisZendure::energie_prise() {
  Mesures m = this->copier_mesures_();
  return m.energie_lue ? m.import_kwh : NAN;
}
float RelaisZendure::energie_rendue() {
  Mesures m = this->copier_mesures_();
  return m.energie_lue ? m.export_kwh : NAN;
}
float RelaisZendure::intervalle_zendure() {
  float moyenne, maxi;
  this->rythme_(moyenne, maxi);
  return moyenne > 0 ? moyenne : NAN;
}
float RelaisZendure::derniere_lecture() {
  LockGuard g(this->verrou_);
  return this->nb_zendure_ ? (millis() - this->t_zendure_) / 1000.0f : NAN;
}
float RelaisZendure::minutes_restantes() {
  Charge c = this->copier_charge_();
  return c.active ? (c.duree - (millis() - c.debut)) / 60000.0f : 0;
}
bool RelaisZendure::charge_bridee() {
  Charge c = this->copier_charge_();
  return c.active && !this->sur_secours_ && !this->soc_atteint_ &&
         this->copier_mesures_().puissance - c.maxi > this->bat_puissance_ - c.w;
}
std::string RelaisZendure::diagnostic() {
  if (!this->actif_) return "relais arrêté";
  if (!this->fraiche_(this->copier_mesures_())) return "Shelly muet";
  const float t = this->derniere_lecture();
  if ((std::isnan(t) ? millis() / 1000.0f : t) > 90) return "Zendure ne lit plus";
  if (!this->batterie_fraiche_()) return "batterie muette";
  return "ok";
}

// ---------- Commandes ----------
void RelaisZendure::fixer_charge_(int w, int maxi, int soc, uint32_t ms) {
  this->soc_atteint_ = this->bat_lue_ && this->bat_soc_ >= soc;
  LockGuard g(this->verrou_);
  this->charge_ = Charge{true, w, maxi, soc, millis(), ms};
}

void RelaisZendure::lancer_charge(int w, int maxi, int soc, int minutes) {
  w = borner(w, 0, CHARGE_MAX_W);
  maxi = borner(maxi, MAISON_MIN_W, MAISON_MAX_W);
  soc = borner(soc, 10, 100);
  minutes = borner(minutes, 1, 480);
  this->fixer_charge_(w, maxi, soc, minutes * 60000UL);
  this->charge_a_garder_ = true;
  ESP_LOGI(TAG, "Charge : %d W, maison %d W maxi, jusqu'à %d %%, %d min", w, maxi, soc, minutes);
}

void RelaisZendure::arreter_charge() {
  {
    LockGuard g(this->verrou_);
    this->charge_.active = false;
  }
  this->charge_a_garder_ = true;
  ESP_LOGI(TAG, "Charge arrêtée");
}

void RelaisZendure::demander_relais(bool permanent) {
  this->permanent_ = permanent;
  this->permanent_a_garder_ = true;
  this->demande_ = 1;
}

void RelaisZendure::arreter_relais() {
  this->permanent_ = false;
  this->permanent_a_garder_ = true;
  this->demande_ = -1;
}

// L'ordre de charge est garde avec son heure de fin, pour reprendre apres un redemarrage.
// Appele chaque seconde par la boucle principale, seule a ecrire en memoire.
void RelaisZendure::gerer_memoire_() {
  if (this->permanent_a_garder_.exchange(false)) {
    bool p = this->permanent_;
    this->pref_permanent_.save(&p);
    global_preferences->sync();
  }
  const time_t h = ::time(nullptr);
  if (h < 1700000000) return;  // heure pas encore recue
  if (!this->charge_relue_) {
    this->charge_relue_ = true;
    MemoireCharge m;
    if (!this->charge_a_garder_ && this->pref_charge_.load(&m)) {
      const int64_t reste = m.fin - (int64_t) h;
      if (reste > 0 && reste <= 28800) {
        this->fixer_charge_(m.w, m.maxi, m.soc, (uint32_t) reste * 1000UL);
        ESP_LOGI(TAG, "Charge reprise après redémarrage, encore %d min", (int) (reste / 60));
      }
    }
  }
  if (!this->charge_a_garder_.exchange(false)) return;
  const Charge c = this->copier_charge_();
  MemoireCharge m{c.w, c.maxi, c.soc, c.active ? (int64_t) h + (c.duree - (millis() - c.debut)) / 1000 : 0};
  this->pref_charge_.save(&m);
  global_preferences->sync();
}

// ---------- Lecture du Shelly et de la batterie ----------
void RelaisZendure::lire_mesure_() {
  std::string s;
  double p, u = 0, i;
  if (demander("http://" + this->shelly_ + "/rpc/EM1.GetStatus?id=" + std::to_string(this->canal_), 800, s) != 200 ||
      !extraire(s, "act_power", p)) return;
  if (extraire(s, "current", i) && this->detecteur_.lire(i)) {
    if (this->detecteur_.sur_secours) this->t_secours_ = millis();
    this->sur_secours_ = this->detecteur_.sur_secours;
    this->noter_("-", this->detecteur_.sur_secours ? "réseau coupé, maison sur batterie" : "réseau revenu", 0, "");
  }
  extraire(s, "voltage", u);
  LockGuard g(this->verrou_);
  this->mesures_.puissance = p;
  if (u > 0) this->mesures_.tension = u;
  this->mesures_.t = millis();
  this->mesures_.ok = true;
}

void RelaisZendure::lire_energie_() {
  std::string s;
  double a, r;
  if (demander("http://" + this->shelly_ + "/rpc/EM1Data.GetStatus?id=" + std::to_string(this->canal_), 800, s) != 200 ||
      !extraire(s, "total_act_energy", a) || !extraire(s, "total_act_ret_energy", r)) return;
  LockGuard g(this->verrou_);
  this->mesures_.import_kwh = a / 1000.0;
  this->mesures_.export_kwh = r / 1000.0;
  this->mesures_.energie_lue = true;
}

void RelaisZendure::tache_shelly_(void *self) {
  auto *x = (RelaisZendure *) self;
  uint32_t t_energie = 0;
  for (;;) {
    const uint32_t debut = millis();
    if (x->connecte_) {
      x->lire_mesure_();
      if (t_energie == 0 || millis() - t_energie >= (x->copier_mesures_().energie_lue ? 60000UL : 3000UL)) {
        t_energie = millis();
        x->lire_energie_();
      }
    }
    const uint32_t duree = millis() - debut;
    vTaskDelay(pdMS_TO_TICKS(duree < 950 ? 1000 - duree : 50));
  }
}

void RelaisZendure::lire_batterie_() {
  std::string s;
  double e, o, n;
  if (demander("http://" + this->batterie_ + "/properties/report", 1500, s) != 200 || !extraire(s, "gridInputPower", e) ||
      !extraire(s, "outputHomePower", o) || !extraire(s, "electricLevel", n)) return;
  this->bat_puissance_ = (int) (e - o);
  this->bat_soc_ = (int) n;
  this->t_batterie_ = millis();
  this->bat_lue_ = true;
  const int cible = this->copier_charge_().soc;
  if ((int) n >= cible) this->soc_atteint_ = true;
  else if ((int) n <= cible - 3) this->soc_atteint_ = false;
}

void RelaisZendure::tache_batterie_(void *self) {
  auto *x = (RelaisZendure *) self;
  for (;;) {
    if (x->connecte_) x->lire_batterie_();
    vTaskDelay(pdMS_TO_TICKS(x->copier_charge_().active ? 1500 : 5000));
  }
}

// ---------- Adresse du relais ----------
static esp_netif_t *interface_wifi() {
  esp_netif_t *n = esp_netif_get_handle_from_ifkey("WIFI_STA_DEF");
  return n ? n : esp_netif_get_default_netif();
}

std::string RelaisZendure::ip_actuelle_() {
  esp_netif_ip_info_t i = {};
  char b[16];
  if (esp_netif_get_ip_info(interface_wifi(), &i) != ESP_OK) return "0.0.0.0";
  return esp_ip4addr_ntoa(&i.ip, b, sizeof(b));
}

void RelaisZendure::changer_etat_(const std::string &etat) {
  {
    LockGuard g(this->verrou_);
    if (this->etat_relais_ == etat) return;
    this->etat_relais_ = etat;
  }
  ESP_LOGI(TAG, "Relais %s", etat.c_str());
  this->noter_("-", "relais " + etat, 0, "");
}

// Demande sur le reseau qui possede l'adresse (ARP) : repond meme si l'appareil n'a aucune page web.
bool RelaisZendure::adresse_libre_(std::string &mac) {
  ip4_addr_t ip;
  ip.addr = esp_ip4addr_aton(this->relais_ip_.c_str());
  auto *lwip = (struct netif *) esp_netif_get_netif_impl(interface_wifi());
  if (lwip == nullptr) { mac = "?"; return false; }
  {
    LwIPLock l;
    etharp_cleanup_netif(lwip);  // sinon un appareil parti semble encore present pendant 5 min
  }
  for (int i = 0; i < 6; i++) {
    {
      LwIPLock l;
      etharp_request(lwip, &ip);
    }
    vTaskDelay(pdMS_TO_TICKS(250));
    eth_addr *e = nullptr;
    const ip4_addr_t *trouvee = nullptr;
    LwIPLock l;
    if (etharp_find_addr(lwip, &ip, &e, &trouvee) >= 0) {
      char b[18];
      snprintf(b, sizeof(b), "%02X:%02X:%02X:%02X:%02X:%02X", e->addr[0], e->addr[1], e->addr[2], e->addr[3], e->addr[4], e->addr[5]);
      mac = b;
      return false;
    }
  }
  return true;
}

// Garde le masque, la passerelle et le DNS donnes par la box, et change seulement l'adresse.
bool RelaisZendure::prendre_adresse_() {
  esp_netif_t *n = interface_wifi();
  esp_netif_ip_info_t i = {};
  esp_netif_dns_info_t dns = {};
  if (esp_netif_get_ip_info(n, &i) != ESP_OK) return false;
  esp_netif_get_dns_info(n, ESP_NETIF_DNS_MAIN, &dns);
  const esp_err_t e = esp_netif_dhcpc_stop(n);
  if (e != ESP_OK && e != ESP_ERR_ESP_NETIF_DHCP_ALREADY_STOPPED) return false;
  i.ip.addr = esp_ip4addr_aton(this->relais_ip_.c_str());
  if (esp_netif_set_ip_info(n, &i) != ESP_OK) {
    esp_netif_dhcpc_start(n);
    return false;
  }
  esp_netif_set_dns_info(n, ESP_NETIF_DNS_MAIN, &dns);
  return true;
}

void RelaisZendure::gerer_adresse_() {
  const int demande = this->demande_.exchange(0);
  if (demande == -1) {
    this->essai_en_cours_ = false;
    if (this->actif_) {
      this->changer_etat_("arrêté à la demande");
      this->actif_ = false;
      this->t_redemarrage_ = millis() | 1;  // moyen sur de reprendre une adresse automatique
    }
    return;
  }
  if (demande == 1) {
    this->t_relais_ = millis();
    this->essai_en_cours_ = !this->permanent_;
    this->t_essai_ = 0;
  }
  if (this->permanent_) this->essai_en_cours_ = false;
  if (this->essai_en_cours_ && millis() - this->t_relais_ > ESSAI_MS) {
    this->essai_en_cours_ = false;
    if (this->actif_) {
      this->changer_etat_("arrêté après 15 min");
      this->actif_ = false;
      this->t_redemarrage_ = millis() | 1;
    }
    return;
  }
  const bool en_place = this->connecte_ && this->ip_actuelle_() == this->relais_ip_;
  if (this->actif_ && !en_place) {  // Wi-Fi perdu, ou adresse redonnee par la box au retour du Wi-Fi
    this->actif_ = false;
    this->t_essai_ = 0;
    this->changer_etat_("interrompu, Wi-Fi perdu");
  }
  if (this->actif_ || !this->connecte_ || (!this->permanent_ && !this->essai_en_cours_)) return;
  // Nouvel essai toutes les 30 s tant que l'adresse est occupee.
  if (this->t_essai_ != 0 && millis() - this->t_essai_ < 30000) return;
  this->t_essai_ = millis() | 1;
  if (!en_place) {
    std::string mac;
    if (!this->adresse_libre_(mac)) {
      this->changer_etat_("refusé, adresse " + this->relais_ip_ + " prise par l'appareil " + mac);
      return;
    }
    if (!this->connecte_ || !this->prendre_adresse_()) return;
  }
  this->actif_ = true;
  this->changer_etat_("actif");
}

void RelaisZendure::tache_adresse_(void *self) {
  for (;;) {
    ((RelaisZendure *) self)->gerer_adresse_();
    vTaskDelay(pdMS_TO_TICKS(250));
  }
}

// ---------- Rythme de Zendure, historique, journal ----------
void RelaisZendure::noter_zendure_() {
  LockGuard g(this->verrou_);
  const uint32_t t = millis();
  if (this->nb_zendure_ > 0) this->ecarts_[(this->nb_zendure_ - 1) % NB_ECARTS] = t - this->t_zendure_;
  this->t_zendure_ = t;
  this->nb_zendure_++;
}

void RelaisZendure::rythme_(float &moyenne, float &maxi) {
  LockGuard g(this->verrou_);
  moyenne = maxi = 0;
  if (this->nb_zendure_ < 2) return;
  const int n = std::min(this->nb_zendure_ - 1, (uint32_t) NB_ECARTS);
  for (int i = 0; i < n; i++) {
    moyenne += this->ecarts_[i] / 1000.0f / n;
    maxi = std::max(maxi, this->ecarts_[i] / 1000.0f);
  }
}

static uint32_t minute_actuelle() { return esp_timer_get_time() / 60000000; }

// Un echec : Zendure n'a pas recu la mesure (Shelly muet, demande refusee, ou reponse non partie).
void RelaisZendure::noter_reponse_(const Requete &q, uint32_t ms) {
  const bool reussie = q.code == 200 && q.partie;
  LockGuard g(this->verrou_);
  this->suivi_.noter(minute_actuelle(), ms, reussie);
  if (reussie) return;
  this->nb_echecs_++;
  this->t_echec_ = millis();
  this->echec_ = !q.partie ? "réponse non reçue par Zendure" : q.code == 503 ? "Shelly injoignable" :
                             "erreur " + std::to_string(q.code);
}

// 1 h : un point par minute.  24 h : un point toutes les 10 minutes.
std::string RelaisZendure::json_zendure_(int heures) {
  const uint32_t pas = heures == 24 ? 10 : 1;
  std::string nb, echecs, moyenne, pire;
  LockGuard g(this->verrou_);
  this->suivi_.avancer(minute_actuelle());
  const uint32_t n = this->suivi_.disponibles(heures * 60), fin = this->suivi_.derniere;
  const uint32_t premier = n % pas ? n % pas : std::min(n, pas);  // le point le plus ancien peut etre plus court
  for (uint32_t d = fin - n, k = premier; d < fin; d += k, k = pas) {
    const Minute m = this->suivi_.somme(d, k);
    const char *v = nb.empty() ? "" : ",";
    nb += v + std::to_string(m.nb);
    echecs += v + std::to_string(m.echecs);
    moyenne += v + (m.nb ? std::to_string(m.somme_ms / m.nb) : std::string("null"));
    pire += v + (m.nb ? std::to_string(m.pire_ms) : std::string("null"));
  }
  return "{\"pas\":" + std::to_string(pas) + ",\"max\":" + std::to_string(heures * 60 / pas) + ",\"premier\":" +
         std::to_string(premier) + ",\"nb\":[" + nb + "],\"ech\":[" + echecs + "],\"moy\":[" + moyenne + "],\"pire\":[" + pire + "]}";
}

void RelaisZendure::noter_historique_() {
  const Mesures m = this->copier_mesures_();
  const int d = decalage_pour(m.puissance, this->situation_());
  const int32_t v = this->fraiche_(m) ? (int32_t) lroundf(m.puissance) : SANS_MESURE;
  LockGuard g(this->verrou_);
  this->histo_reel_[this->nb_histo_ % HISTO_MAX] = v;
  this->histo_vu_[this->nb_histo_ % HISTO_MAX] = v == SANS_MESURE ? v : v + d;
  this->nb_histo_++;
}

// Jamais les parametres de l'adresse : ils peuvent contenir la cle.
void RelaisZendure::noter_(const std::string &ip, const std::string &quoi, int code, const std::string &details) {
  LockGuard g(this->verrou_);
  this->journal_[this->nb_lignes_++ % JOURNAL_TAILLE] = {millis(), code, ip, quoi.substr(0, 90), details.substr(0, 80)};
}

std::string RelaisZendure::texte_journal_() {
  LockGuard g(this->verrou_);
  std::string h = "maintenant_ms=" + std::to_string(millis()) + " total=" + std::to_string(this->nb_lignes_) + "\n";
  for (uint32_t i = this->nb_lignes_ > JOURNAL_TAILLE ? this->nb_lignes_ - JOURNAL_TAILLE : 0; i < this->nb_lignes_; i++) {
    const Ligne &l = this->journal_[i % JOURNAL_TAILLE];
    h += std::to_string(l.t) + " | " + l.ip + " | " + l.quoi + " | " + std::to_string(l.code) + " | " + l.details + "\n";
  }
  return h;
}

std::string RelaisZendure::json_historique_() {
  std::string j;
  j.reserve(5000);
  j = "{\"pas\":" + std::to_string(HISTO_PAS_S) + ",\"max\":" + std::to_string(HISTO_MAX);
  LockGuard g(this->verrou_);
  const uint32_t debut = this->nb_histo_ > HISTO_MAX ? this->nb_histo_ - HISTO_MAX : 0;
  for (int k = 0; k < 2; k++) {
    const int32_t *t = k ? this->histo_vu_ : this->histo_reel_;
    j += k ? ",\"t\":[" : ",\"r\":[";
    for (uint32_t i = debut; i < this->nb_histo_; i++) {
      if (i > debut) j += ',';
      const int32_t v = t[i % HISTO_MAX];
      j += v == SANS_MESURE ? "null" : std::to_string(v);
    }
    j += ']';
  }
  return j + "}";
}

std::string RelaisZendure::json_etat_() {
  const Mesures m = this->copier_mesures_();
  const Situation s = this->situation_();
  const Charge &c = s.charge;
  float moyenne, maxi;
  this->rythme_(moyenne, maxi);
  uint32_t nb_z, t_z, nb_e, t_e;
  std::string relais, echec;
  {
    LockGuard g(this->verrou_);
    nb_z = this->nb_zendure_;
    t_z = this->t_zendure_;
    relais = this->etat_relais_;
    nb_e = this->nb_echecs_;
    t_e = this->t_echec_;
    echec = this->echec_;
  }
  const uint32_t t = millis();
  wifi_ap_record_t ap = {};
  esp_wifi_sta_get_ap_info(&ap);
  const bool actif = this->actif_, permanent = this->permanent_, secours = s.sur_secours;
  char b[1100];
  snprintf(b, sizeof(b),
           "{\"frais\":%s,\"reel\":%ld,\"u\":%.1f,\"imp\":%.1f,\"exp\":%.1f,\"dec\":%d,\"decReste\":0,"
           "\"secours\":%s,\"secDepuis\":%" PRIu32 ",\"manuel\":false,\"chg\":%s,\"chgW\":%d,\"chgMax\":%d,\"chgSoc\":%d,"
           "\"chgFin\":%s,\"chgBride\":%s,\"chgReste\":%" PRIu32 ",\"batOk\":%s,\"bat\":%d,\"soc\":%d,"
           "\"actif\":%s,\"permanent\":%s,\"relReste\":%" PRIu32 ",\"relais\":\"%s\",\"nbZ\":%" PRIu32 ",\"zMoy\":%.1f,\"zMax\":%.1f,"
           "\"zDer\":%.1f,\"zEch\":%" PRIu32 ",\"zEchDer\":%" PRIu32 ",\"zEchQuoi\":\"%s\",\"relIp\":\"%s\",\"ip\":\"%s\",\"rssi\":%d,\"marche\":%" PRIu32 ",\"mem\":%" PRIu32 "}",
           vrai(this->fraiche_(m)), lroundf(m.puissance), m.tension, m.import_kwh, m.export_kwh, decalage_pour(m.puissance, s),
           vrai(secours), secours ? (millis() - this->t_secours_) / 1000 : 0, vrai(c.active), c.w, c.maxi, c.soc,
           vrai(s.soc_atteint), vrai(this->charge_bridee()), c.active ? (c.duree - (millis() - c.debut)) / 1000 : 0,
           vrai(s.batterie_fraiche), s.bat_puissance, this->bat_soc_.load(), vrai(actif), vrai(permanent),
           actif && !permanent ? (ESSAI_MS - std::min(t - this->t_relais_, ESSAI_MS)) / 1000 : 0, relais.c_str(), nb_z, moyenne, maxi,
           (t - t_z) / 1000.0, nb_e, nb_e ? (millis() - t_e) / 1000 : 0, echec.c_str(), this->relais_ip_.c_str(), this->ip_actuelle_().c_str(), ap.rssi, (uint32_t) (esp_timer_get_time() / 1000000),
           esp_get_free_heap_size() / 1024);
  return b;
}

// ---------- Serveur web ----------
bool Requete::a(const char *nom) const {
  for (auto &p : this->params) if (p.first == nom) return true;
  return false;
}
std::string Requete::arg(const char *nom) const {
  for (auto &p : this->params) if (p.first == nom) return p.second;
  return "";
}
std::string Requete::entete(const char *nom) const {
  char b[120];
  const esp_err_t e = httpd_req_get_hdr_value_str(this->r, nom, b, sizeof(b));
  return e == ESP_OK || e == ESP_ERR_HTTPD_RESULT_TRUNC ? b : "";
}
std::string Requete::ip() const {
  sockaddr_storage a = {};
  socklen_t l = sizeof(a);
  char b[48] = "?";
  if (getpeername(httpd_req_to_sockfd(this->r), (sockaddr *) &a, &l) != 0) return b;
  if (a.ss_family == AF_INET) {
    inet_ntop(AF_INET, &((sockaddr_in *) &a)->sin_addr, b, sizeof(b));
    return b;
  }
#if LWIP_IPV6
  const uint8_t *o = ((sockaddr_in6 *) &a)->sin6_addr.s6_addr;
  snprintf(b, sizeof(b), "%d.%d.%d.%d", o[12], o[13], o[14], o[15]);
#endif
  return b;
}
void Requete::envoyer(int c, const char *type, const char *s, size_t n) {
  this->code = c;
  httpd_resp_set_status(this->r, c == 200 ? "200 OK" : c == 400 ? "400 Bad Request" : c == 403 ? "403 Forbidden" :
                                 c == 404 ? "404 Not Found" : c == 503 ? "503 Service Unavailable" : "500 Internal Server Error");
  httpd_resp_set_type(this->r, type);
  httpd_resp_set_hdr(this->r, "Connection", "close");
  this->partie = httpd_resp_send(this->r, s, n) == ESP_OK;
}

// Serveur a plusieurs connexions : un client silencieux ne bloque pas les autres.
bool RelaisZendure::demarrer_serveur_() {
  httpd_config_t cfg = HTTPD_DEFAULT_CONFIG();
  cfg.stack_size = 10240;
  cfg.max_open_sockets = 7;
  cfg.lru_purge_enable = true;
  cfg.recv_wait_timeout = 2;
  cfg.send_wait_timeout = 2;
  cfg.uri_match_fn = httpd_uri_match_wildcard;
  if (httpd_start(&this->serveur_, &cfg) != ESP_OK) return false;
  for (httpd_method_t m : {HTTP_GET, HTTP_POST}) {
    httpd_uri_t u = {};
    u.uri = "/*";
    u.method = m;
    u.handler = recevoir_;
    u.user_ctx = this;
    httpd_register_uri_handler(this->serveur_, &u);
  }
  return true;
}

esp_err_t RelaisZendure::recevoir_(httpd_req_t *r) {
  auto *x = (RelaisZendure *) r->user_ctx;
  const int64_t debut = esp_timer_get_time();
  Requete q;
  q.r = r;
  const std::string u = r->uri;
  size_t p = u.find('?');
  q.chemin = url_decoder(u.substr(0, p));
  while (p != std::string::npos) {
    const size_t f = u.find('&', p + 1);
    const std::string m = u.substr(p + 1, f == std::string::npos ? f : f - p - 1);
    const size_t e = m.find('=');
    if (!m.empty()) q.params.emplace_back(url_decoder(m.substr(0, e)), e == std::string::npos ? "" : url_decoder(m.substr(e + 1)));
    p = f;
  }
  char b[256];
  size_t reste = std::min((size_t) r->content_len, (size_t) 2048);
  while (reste > 0) {
    const int n = httpd_req_recv(r, b, std::min(reste, sizeof(b)));
    if (n <= 0) break;
    q.corps.append(b, n);
    reste -= n;
  }
  // Seul Zendure se presente ainsi, et uniquement pour lire le compteur.
  const bool zendure = commence(q.chemin, "/rpc") && commence(q.entete("User-Agent"), "ESP32 HTTP Client");
  if (zendure) x->noter_zendure_();
  x->servir_(q);
  if (zendure) x->noter_reponse_(q, (esp_timer_get_time() - debut) / 1000);
  // Les lectures reussies ne sont notees qu'au debut : elles rempliraient le journal.
  const bool mesure = commence(q.chemin, "/rpc") && q.code == 200;
  if (q.chemin != "/" && q.chemin != "/journal" && q.chemin != "/etat" && q.chemin != "/historique" && q.chemin != "/zendure" &&
      q.chemin != "/favicon.ico" &&
      !(mesure && ++x->nb_mesures_notees_ > 15))
    x->noter_(q.ip(), (r->method == HTTP_POST ? "POST " : "GET ") + q.chemin, q.code, q.entete("User-Agent"));
  httpd_sess_trigger_close(x->serveur_, httpd_req_to_sockfd(r));
  return ESP_OK;
}

void RelaisZendure::servir_(Requete &q) {
  const std::string &c = q.chemin;
  if (c == "/") return q.envoyer(200, "text/html; charset=utf-8", PAGE, sizeof(PAGE) - 1);
  if (c == "/etat") return q.envoyer(200, "application/json", this->json_etat_());
  if (c == "/historique") return q.envoyer(200, "application/json", this->json_historique_());
  if (c == "/zendure") return q.envoyer(200, "application/json", this->json_zendure_(q.arg("h") == "24" ? 24 : 1));
  if (c == "/journal") return q.envoyer(200, "text/plain; charset=utf-8", this->texte_journal_());
  if (c == "/shelly" || c == "/rpc" || commence(c, "/rpc/")) return this->relayer_(q);
  if (c == "/charge" || c == "/relais" || c == "/redemarrer") {
    // Cle dans l'adresse (?cle=) ou dans l'en-tete X-Cle.
    if (q.arg("cle") != this->cle_ && q.entete("X-Cle") != this->cle_) return q.texte(403, "clé incorrecte");
    if (c == "/charge") return this->page_charge_(q);
    if (c == "/relais") return this->page_relais_(q);
    q.texte(200, "redémarrage");
    this->t_redemarrage_ = millis() | 1;
    return;
  }
  q.envoyer(404, "application/json", "{\"error\":\"not found\"}");
}

// /charge?w=2000&max=9000&soc=95&min=480   ou   /charge?stop=1
void RelaisZendure::page_charge_(Requete &q) {
  if (q.arg("stop") == "1") {
    this->arreter_charge();
    return q.texte(200, "charge arrêtée");
  }
  if (q.arg("w").empty()) return q.texte(400, "paramètre w manquant");
  auto lire = [&q](const char *nom, int defaut) { return q.a(nom) ? atoi(q.arg(nom).c_str()) : defaut; };
  this->lancer_charge(lire("w", 0), lire("max", MAISON_MAX_W), lire("soc", 100), lire("min", 3));
  const Charge c = this->copier_charge_();
  q.texte(200, "charge : " + std::to_string(c.w) + " W, maison " + std::to_string(c.maxi) + " W maxi, jusqu'à " +
                   std::to_string(c.soc) + " %, " + std::to_string(c.duree / 60000) + " min");
}

// /relais : 15 min.  /relais?permanent=1 : toujours.  /relais?stop=1 : arret.
void RelaisZendure::page_relais_(Requete &q) {
  if (q.a("stop")) {
    this->arreter_relais();
    return q.texte(200, "relais arrêté, la carte redémarre");
  }
  const bool permanent = q.a("permanent");
  this->demander_relais(permanent);
  q.texte(200, std::string("relais ") + (permanent ? "permanent" : "pendant 15 min") +
                   " : si le Wi-Fi du Shelly est coupé, ouvrir http://" + this->relais_ip_ + " dans 10 s");
}

// Transmet une lecture au vrai Shelly, puis decale la puissance dans sa reponse si une charge est en cours.
void RelaisZendure::relayer_(Requete &q) {
  const bool post = q.r->method == HTTP_POST;
  std::string methode;
  if (q.chemin == "/shelly") methode = "Shelly.GetDeviceInfo";
  else if (commence(q.chemin, "/rpc/")) methode = q.chemin.substr(5);
  if (post && methode.empty()) methode = champ_texte(q.corps, "method");
  // "ident" fait renvoyer au Shelly sa cle cloud : jamais transmis.
  const bool permise = methode_autorisee(methode);
  if (!permise || q.corps.find("ident") != std::string::npos || q.corps.size() > 1024)
    return q.envoyer(404, "application/json", std::string("{\"code\":404,\"message\":\"No handler for ") + (permise ? "request" : "method") + "\"}");
  std::string url = "http://" + this->shelly_ + q.chemin;
  char sep = '?';
  for (auto &p : q.params) {
    if (p.first == "ident" || p.first == "cle") continue;
    url += sep + url_encoder(p.first) + "=" + url_encoder(p.second);
    sep = '&';
  }
  std::string s;
  const int code = demander(url, 1500, s, post ? &q.corps : nullptr);
  if (code <= 0) return q.envoyer(503, "application/json", "{\"code\":-114,\"message\":\"Shelly injoignable\"}");
  if (code == 200) {
    appliquer_decalage(s, methode, this->canal_, this->situation_());
    if (this->actif_)
      for (size_t i = 0; (i = s.find(this->shelly_, i)) != std::string::npos; i += this->relais_ip_.size())
        s.replace(i, this->shelly_.size(), this->relais_ip_);
  }
  q.envoyer(code, "application/json", s);
}

}  // namespace esphome::relais_zendure
