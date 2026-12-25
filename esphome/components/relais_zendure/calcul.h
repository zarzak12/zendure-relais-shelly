// Calculs du relais, sans aucune dependance a ESPHome : ils peuvent etre testes sur un PC.
#pragma once
#include <algorithm>
#include <cmath>
#include <cstdint>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <string>
#include <strings.h>

namespace esphome::relais_zendure {

// Champ numerique d'un JSON simple : "cle":valeur
inline bool extraire(const std::string &s, const char *cle, double &v) {
  size_t i = s.find(std::string("\"") + cle + "\":");
  if (i == std::string::npos) return false;
  const char *p = s.c_str() + i + strlen(cle) + 3;
  while (*p == ' ' || *p == '\t' || *p == '\r' || *p == '\n') p++;
  if (strncmp(p, "null", 4) == 0) return false;
  v = strtod(p, nullptr);
  return true;
}

// Champ texte d'un JSON simple : "champ":"valeur"
inline std::string champ_texte(const std::string &s, const char *champ) {
  size_t i = s.find(std::string("\"") + champ + "\"");
  if (i == std::string::npos || (i = s.find(':', i)) == std::string::npos || (i = s.find('"', i)) == std::string::npos) return "";
  size_t j = s.find('"', i + 1);
  return j == std::string::npos ? "" : s.substr(i + 1, j - i - 1);
}

// Lectures seulement : Get... et List... des composants de mesure et d'etat.
inline bool methode_autorisee(const std::string &m) {
  size_t p = m.find('.');
  if (p == std::string::npos) return false;
  const std::string composant = m.substr(0, p), action = m.substr(p + 1);
  if (action.compare(0, 3, "Get") != 0 && action.compare(0, 4, "List") != 0) return false;
  for (const char *c : {"Shelly", "EM", "EM1", "EMData", "EM1Data", "Sys", "Cloud", "WiFi", "Eth", "Temperature"})
    if (strcasecmp(composant.c_str(), c) == 0) return true;
  return false;
}

inline std::string nombre(double v, int decimales) {
  char b[40];
  snprintf(b, sizeof(b), "%.*f", decimales, v);
  return b;
}

struct Charge {
  bool active = false;
  int w = 0, maxi = 9000, soc = 100;
  uint32_t debut = 0, duree = 0;
};

// Ce que la carte sait au moment du calcul.
struct Situation {
  bool sur_secours = false, batterie_fraiche = false, soc_atteint = false;
  int bat_puissance = 0;  // + charge, - decharge
  Charge charge;
};

// Zendure ramene toujours a 0 la puissance qu'on lui montre. On lui montre donc l'ecart :
//   (charge actuelle - w)   ou, s'il est plus grand,   (compteur - max).
// Renvoie le decalage a ajouter a la puissance reelle. Jamais positif.
inline int decalage_pour(float reel, const Situation &s) {
  if (s.sur_secours || !s.charge.active || !s.batterie_fraiche) return 0;
  const float ecart = s.bat_puissance - (s.soc_atteint ? 0 : s.charge.w);
  const float vu = std::max(ecart, reel - s.charge.maxi);
  return std::min(0L, lroundf(vu - reel));
}

inline void remplacer_nombre(std::string &s, size_t debut, size_t fin, const char *champ, const std::string &valeur) {
  const std::string motif = std::string("\"") + champ + "\":";
  size_t i = s.find(motif, debut);
  if (i == std::string::npos || i > fin) return;
  i += motif.size();
  size_t j = i;
  while (j < s.size() && s[j] != ',' && s[j] != '}') j++;
  s.replace(i, j - i, valeur);
}

// debut : position de l'accolade ouvrante de l'objet EM1.
inline void decaler_voie(std::string &s, size_t debut, const Situation &sit) {
  double p, u;
  const size_t fin = s.find('}', debut);
  if (fin == std::string::npos) return;
  const std::string objet = s.substr(debut, fin - debut + 1);
  if (!extraire(objet, "act_power", p)) return;
  const int d = decalage_pour((float) p, sit);
  if (d == 0) return;
  if (!extraire(objet, "voltage", u) || u <= 0) u = 230;
  p += d;
  // Du dernier au premier : chaque remplacement decale la suite du texte.
  remplacer_nombre(s, debut, fin, "pf", "1.00");
  remplacer_nombre(s, debut, fin, "aprt_power", nombre(fabs(p), 1));
  remplacer_nombre(s, debut, fin, "act_power", nombre(p, 1));
  remplacer_nombre(s, debut, fin, "current", nombre(fabs(p) / u, 3));
}

// Decale la voie du compteur dans une reponse du Shelly, avec la puissance que contient cette reponse.
inline void appliquer_decalage(std::string &s, const std::string &methode, int canal, const Situation &sit) {
  size_t v;
  if (strcasecmp(methode.c_str(), "EM1.GetStatus") == 0) {
    v = s.find("\"voltage\":");  // objet {"id":0,"voltage":...
    if (v == std::string::npos || v == 0 || s.rfind("\"id\":" + std::to_string(canal) + ",", v) == std::string::npos) return;
  } else {  // Shelly.GetStatus, Shelly.GetComponents
    size_t i = s.find("\"em1:" + std::to_string(canal) + "\"");
    if (i == std::string::npos || (v = s.find("\"voltage\":", i)) == std::string::npos) return;
  }
  const size_t debut = s.rfind('{', v);
  if (debut != std::string::npos) decaler_voie(s, debut, sit);
}

// Coupure du reseau : la maison est alors isolee du compteur, ou il ne passe presque plus de courant
// (0,03 A pendant un essai, contre plus de 1,6 A en temps normal, meme a 0 W).
struct DetecteurCoupure {
  bool sur_secours = false;
  int coupe = 0, present = 0;
  // Renvoie vrai si l'etat vient de changer.
  bool lire(float courant) {
    courant = fabsf(courant);
    coupe = courant < 0.15f ? coupe + 1 : 0;
    present = courant > 0.3f ? present + 1 : 0;
    if (!sur_secours && coupe >= 3) return sur_secours = true;
    if (sur_secours && present >= 3) { sur_secours = false; return true; }
    return false;
  }
};

inline std::string url_decoder(const std::string &s) {
  std::string v;
  for (size_t i = 0; i < s.size(); i++) {
    if (s[i] == '+') v += ' ';
    else if (s[i] == '%' && i + 2 < s.size()) { v += (char) strtol(s.substr(i + 1, 2).c_str(), nullptr, 16); i += 2; }
    else v += s[i];
  }
  return v;
}

inline std::string url_encoder(const std::string &v) {
  std::string r;
  char h[4];
  for (unsigned char c : v) {
    if (isalnum(c) || (c && strchr("-_.~", c))) r += (char) c;
    else { snprintf(h, sizeof(h), "%%%02X", c); r += h; }
  }
  return r;
}

// Reponses faites a Zendure, minute par minute, sur 24 h. "minute" compte depuis le demarrage.
struct Minute {
  uint16_t nb = 0, echecs = 0;  // echecs : compris dans nb
  uint32_t somme_ms = 0, pire_ms = 0;
  void ajouter(const Minute &m) {
    this->nb += m.nb;
    this->echecs += m.echecs;
    this->somme_ms += m.somme_ms;
    if (m.pire_ms > this->pire_ms) this->pire_ms = m.pire_ms;
  }
};

struct SuiviReponses {
  static constexpr uint32_t TAILLE = 1441;  // 24 h, plus la minute en cours
  Minute cases[TAILLE] = {};
  uint32_t derniere = 0;

  void avancer(uint32_t minute) {
    if (minute - this->derniere >= TAILLE) {
      for (auto &m : this->cases) m = Minute{};
    } else {
      for (uint32_t i = this->derniere + 1; i <= minute; i++) this->cases[i % TAILLE] = Minute{};
    }
    this->derniere = minute;
  }
  void noter(uint32_t minute, uint32_t ms, bool reussie) {
    this->avancer(minute);
    this->cases[minute % TAILLE].ajouter(Minute{1, (uint16_t) (reussie ? 0 : 1), ms, ms});
  }
  // Minutes terminees et disponibles sur la duree demandee : la minute en cours, incomplete, est exclue.
  uint32_t disponibles(uint32_t duree) const {
    const uint32_t d = duree < TAILLE - 1 ? duree : TAILLE - 1;
    return this->derniere < d ? this->derniere : d;
  }
  // Somme de n minutes a partir de "debut".
  Minute somme(uint32_t debut, uint32_t n) const {
    Minute t;
    for (uint32_t i = 0; i < n; i++) t.ajouter(this->cases[(debut + i) % TAILLE]);
    return t;
  }
};

}  // namespace esphome::relais_zendure
