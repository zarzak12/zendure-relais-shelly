// Relais Zendure : la carte prend l'adresse que lit Zendure (relais_ip) et transmet les lectures au
// vrai Shelly Pro 3EM, reste en ligne par cable (shelly). La nuit, elle decale la puissance montree
// pour faire charger la batterie. Aucune commande ni aucun secret du Shelly n'est transmis.
//
// Taches : loop() d'ESPHome, serveur web, lecture du Shelly, lecture de la batterie, adresse du relais.
// Tout ce qu'elles partagent est sous verrou_, sauf les simples indicateurs, qui sont atomiques.
#pragma once
#include <atomic>
#include <string>
#include <utility>
#include <vector>
#include <esp_http_server.h>
#include "esphome/core/component.h"
#include "esphome/core/helpers.h"
#include "esphome/core/preferences.h"
#include "calcul.h"

namespace esphome::relais_zendure {

struct Mesures {
  float puissance = 0, tension = 230;
  double import_kwh = 0, export_kwh = 0;
  uint32_t t = 0;
  bool ok = false, energie_lue = false;
};

struct MemoireCharge {
  int32_t w, maxi, soc;
  int64_t fin;
};

struct Requete {  // une page demandee a la carte
  httpd_req_t *r = nullptr;
  std::string chemin, corps;
  std::vector<std::pair<std::string, std::string>> params;
  int code = 0;
  bool partie = false;  // reponse envoyee en entier
  bool a(const char *nom) const;
  std::string arg(const char *nom) const;
  std::string entete(const char *nom) const;
  std::string ip() const;
  void envoyer(int code, const char *type, const char *s, size_t n);
  void envoyer(int code, const char *type, const std::string &s) { this->envoyer(code, type, s.data(), s.size()); }
  void texte(int code, const std::string &s) { this->envoyer(code, "text/plain; charset=utf-8", s); }
};

class RelaisZendure : public Component {
 public:
  void setup() override;
  void loop() override;
  void dump_config() override;
  float get_setup_priority() const override { return setup_priority::AFTER_WIFI; }

  void set_relais_ip(const std::string &v) { this->relais_ip_ = v; }
  void set_shelly(const std::string &v) { this->shelly_ = v; }
  void set_batterie(const std::string &v) { this->batterie_ = v; }
  void set_cle(const std::string &v) { this->cle_ = v; }
  void set_canal(int v) { this->canal_ = v; }

  // Commandes, utilisables depuis Home Assistant et depuis la page web.
  void lancer_charge(int w, int maxi, int soc, int minutes);
  void arreter_charge();
  void demander_relais(bool permanent);  // permanent, ou 15 min
  void arreter_relais();                 // la carte redemarre et reprend son adresse normale

  // Valeurs pour Home Assistant : NAN si la mesure est trop ancienne.
  float puissance_reelle();
  float puissance_vue();
  float decalage();
  float tension();
  float energie_prise();
  float energie_rendue();
  float bat_puissance() { return this->batterie_fraiche_() ? this->bat_puissance_.load() : NAN; }
  float bat_soc() { return this->batterie_fraiche_() ? this->bat_soc_.load() : NAN; }
  float intervalle_zendure();
  float derniere_lecture();
  bool charge_active() { return this->copier_charge_().active; }
  bool charge_bridee();
  bool niveau_atteint() { return this->charge_active() && this->soc_atteint_; }
  bool sur_secours() { return this->sur_secours_; }
  bool relais_actif() { return this->actif_; }
  bool relais_permanent() { return this->permanent_; }
  float minutes_restantes();
  std::string diagnostic();  // memes mots que sensor.zendure_relais_diagnostic
  std::string cause_demarrage();

 protected:
  // reglages
  std::string relais_ip_, shelly_, batterie_, cle_;
  int canal_ = 0;

  Mutex verrou_;  // protege mesures_, charge_, journal_, historiques, ecarts_, suivi_, echecs, etat_relais_
  Mesures mesures_;
  Charge charge_;
  std::atomic<int> bat_puissance_{0}, bat_soc_{0};
  std::atomic<uint32_t> t_batterie_{0}, t_secours_{0}, t_redemarrage_{0};
  std::atomic<bool> bat_lue_{false}, soc_atteint_{false}, sur_secours_{false}, connecte_{false};
  std::atomic<bool> charge_a_garder_{false}, permanent_a_garder_{false};

  Mesures copier_mesures_();
  Charge copier_charge_();
  void fixer_charge_(int w, int maxi, int soc, uint32_t ms);
  bool fraiche_(const Mesures &m) const { return m.ok && millis() - m.t < 10000; }
  bool batterie_fraiche_() { uint32_t t = this->t_batterie_; return this->bat_lue_ && millis() - t < 15000; }
  Situation situation_();

  // taches de lecture
  static void tache_shelly_(void *self);
  static void tache_batterie_(void *self);
  static void tache_adresse_(void *self);
  void lire_mesure_();
  void lire_energie_();
  void lire_batterie_();
  DetecteurCoupure detecteur_;

  // adresse du relais
  std::atomic<bool> actif_{false}, permanent_{true};
  std::atomic<int> demande_{0};  // 1 = activer, -1 = arreter
  std::atomic<uint32_t> t_relais_{0};
  bool essai_en_cours_ = false;
  uint32_t t_essai_ = 0;
  std::string etat_relais_ = "arrêté";
  void gerer_adresse_();
  void changer_etat_(const std::string &etat);
  bool adresse_libre_(std::string &mac);
  bool prendre_adresse_();
  std::string ip_actuelle_();

  // rythme de Zendure
  static constexpr int NB_ECARTS = 20;
  uint32_t ecarts_[NB_ECARTS] = {}, nb_zendure_ = 0, t_zendure_ = 0;
  void noter_zendure_();

  // reponses faites a Zendure : duree et echecs
  SuiviReponses suivi_;
  uint32_t nb_echecs_ = 0, t_echec_ = 0;
  std::string echec_;
  void noter_reponse_(const Requete &q, uint32_t ms);
  std::string json_zendure_(int heures);
  void rythme_(float &moyenne, float &maxi);

  // historique : une valeur toutes les 2 s pendant 10 min
  static constexpr int HISTO_MAX = 300, HISTO_PAS_S = 2;
  int32_t histo_reel_[HISTO_MAX], histo_vu_[HISTO_MAX];
  uint32_t nb_histo_ = 0;
  void noter_historique_();

  // journal
  static constexpr int JOURNAL_TAILLE = 60;
  struct Ligne { uint32_t t = 0; int code = 0; std::string ip, quoi, details; };
  Ligne journal_[JOURNAL_TAILLE];
  uint32_t nb_lignes_ = 0;
  int nb_mesures_notees_ = 0;
  void noter_(const std::string &ip, const std::string &quoi, int code, const std::string &details);

  // serveur web
  httpd_handle_t serveur_ = nullptr;
  bool demarrer_serveur_();
  static esp_err_t recevoir_(httpd_req_t *r);
  void servir_(Requete &q);
  void relayer_(Requete &q);
  void page_charge_(Requete &q);
  void page_relais_(Requete &q);
  std::string json_etat_();
  std::string json_historique_();
  std::string texte_journal_();

  // memoire
  ESPPreferenceObject pref_charge_, pref_permanent_;
  bool charge_relue_ = false;
  void gerer_memoire_();
};

}  // namespace esphome::relais_zendure
