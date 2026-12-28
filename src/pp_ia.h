// Police Patrouille : pp_ia.h, l'IA complete des criminels a etoiles (27/12)
// Demande du joueur : "un systeme IA complet pour les personnes qui ont des etoiles, a pied et en voiture, ils ne se tirent
// pas entre criminels, ils font des actions comme dans la realite, ils trouvent toujours des actions ou des crimes a
// commettre, integres aussi aux forcenes et aux rassemblements". Reproche d'origine : "il y a encore des criminels qui
// stagnent sans rien faire quelques secondes".
// Un acteur par criminel (fiche, complice, forcene, emeutier). Il a TOUJOURS un comportement en cours : chaque
// comportement rend "en cours", "reussi" ou "rate", et la suite est choisie dans le meme regard. Le forcene reste mene par
// fou() tant que la police est loin, l'attroupement par emeute() tant qu'il n'a pas bascule.
// Cout : 4 acteurs regardes au plus par passage de 150 ms, 2 decisions, 1 recherche de voitures, 1 arme donnee.
// Ce fichier est inclus apres tous les modules : pas de socle recopie. [police] ia_criminels=0 coupe tout (ancien cerveau).
// (27/12) Vol a l'arrache (IA_ARRACHER, evenement au hasard : lancerArrache en fin de fichier) et fuyard coince qui sort
// arme de sa voiture (faceTirer, iaFaceAFace).
#pragma once

extern Vehicle g_apercu;  // la voiture montree par le menu, definie plus bas dans plugin.cpp

// ---- donnees --------------------------------------------------------------------------------------------------------
enum IaRole { IR_AUCUN, IR_SUSPECT, IR_COMPLICE, IR_SOLO, IR_FOU, IR_FOULE, IR_MENEUR, IR_VOLEUR };  // IR_VOLEUR : il va arracher un sac, pas encore criminel
enum IaC { IA_RIEN,
    IA_TIRER, IA_FONCER, IA_FLANC, IA_FUIR, IA_CACHER, IA_AIR, IA_RUE, IA_REJOINDRE,                // a pied
    IA_AGRESSER, IA_BRAQUER, IA_ARRACHER, IA_CASSER, IA_REPERER, IA_VOLER,                          // crimes
    IA_A_FUITE, IA_A_SEMER, IA_A_DEGAGER, IA_A_QUITTER, IA_A_GARER, IA_A_CIRCULER, IA_A_PORTIERE,   // en voiture
    IA_N };
enum IaR { IS_ENCOURS, IS_REUSSI, IS_RATE };
const char* const IA_NOMS[IA_N] = {"rien", "il tire a couvert", "il fonce", "il prend la police de flanc", "il s'enfuit", "il se cache derriere une voiture",
    "il marche l'air de rien", "il change de rue", "il rejoint les siens", "il s'en prend a un passant", "il braque un passant", "il arrache le sac d'un passant", "il casse une vitre",
    "il repere une victime", "il vole une voiture", "il fuit au volant", "il tente de semer", "il degage sa voiture", "il abandonne sa voiture",
    "il se gare et se fait oublier", "il circule", "il tire par la portiere"};
const char* const IA_ROLES[] = {"aucun", "suspect", "complice", "isole", "forcene", "emeutier", "meneur", "voleur a l'arrache"};
const int IA_AUTOS = 12;
const ULONGLONG IA_PAS = 500;       // un acteur est regarde au plus toutes les 500 ms
struct IaActeur {
    Ped e;
    IaRole role = IR_AUCUN;
    IaC c = IA_RIEN, suite = IA_RIEN;      // suite : l'enchainement impose quand le comportement reussit
    int etape = 0, echecs = 0, relances = 0, degage = 0;
    ULONGLONG vu = 0, debut = 0, etapeT = 0, fin = 0, ordreT = 0;
    ULONGLONG bougeT = 0, tirT = 0, progresT = 0, amiT = 0, autosT = 0, arretT = 0, semeT = 0, semerT = 0, rouleT = 0, poursuiteT = 0, controleT = 0, rienT = 0, armeT = 0;
    ULONGLONG portT = 0, portDebut = 0;
    Vector3 ou{}, but{}, rate{}, depart{};
    float dmin = 1e9f, cote = 1.f;
    Ped cible, victime;                    // victime : celle qu'il tient en respect (braquage)
    Ped prochaine;                         // la personne visee par la suite imposee
    Vehicle prochaineAuto;                 // la voiture visee par la suite imposee
    Vehicle auto_, refusee;
    ULONGLONG refuseeT = 0;
    Vehicle autos[IA_AUTOS];               // dernier releve des voitures autour de lui
    int nAutos = 0;
    int hist[3] = {0, 0, 0};
    ULONGLONG repos[IA_N] = {};            // pas avant cette heure
    uint32_t arme = 0;
    int dons = 0, controleN = 0, retourne = 0, ordresFuite = 0, semerEssais = 0, portRates = 0, sorties = 0;
    bool bloque = false, neuf = true, pose = false, couvert = false, enCombat = false;  // pose : immobilite voulue
    bool presPolice = false, marche = false, errance = false, mesuree = false, occupee = false, precis = false;
    bool dispense = true;                  // rien a decider pour lui en ce moment (suspendu, ou mene par un autre systeme)
    bool sansButDit = false, sortieForcee = false;
    bool conduitVu = false;                // il a deja recu (ou deja garde) une conduite : ensuite l'ordre est toujours redonne
    bool camp = false, campVu = false;
    Hash groupeAvant = 0;
    bool portiereNon = false;
};
std::vector<IaActeur> g_ia;
struct IaMort { Ped e; ULONGLONG t; };
std::vector<IaMort> g_iaMorts;             // criminels morts ou sortis depuis moins de 30 s
struct IaAEnrager { Ped e; int essais; };
std::vector<IaAEnrager> g_iaEnrager;       // emeutiers a armer, un par un
struct IaReglage {
    bool lu = false;
    ULONGLONG t = 0;
    int actif = 1, voiture = 1, crimes = 1, camp = 1, viseJoueur = 1, braquageEtoile = 1, portiere = 1, styleFuite = 4, journal = 1;
    int conduite = -1, mission = 1;
} g_iaCfg;
struct IaCompte { int decisions = 0, rates = 0, amis = 0; float calme = 0.f, voulue = 0.f, arret = 0.f; char qui[64] = "personne"; const char* quoi = "rien"; } g_iaCompte;
int g_iaDecisions = 0, g_iaRecherches = 0, g_iaArmes = 0;   // budget du passage en cours
bool g_iaViserNon = false;                 // tenir en respect fait tirer : plus employe de la session
bool g_iaOccupeeNon = false;               // il n'arrive pas a prendre une voiture occupee : plus essaye de la session
int g_iaOccupeeRates = 0;
bool g_iaMoteurNon = false;                // l'etat du moteur ne se lit pas comme prevu
int g_iaMoteurLus = 0;
Hash g_iaGroupe = 0;                       // le camp des criminels (0 : pas encore cree)
bool g_iaCampNon = false;                  // camp abandonne pour la session

// ---- reglages -------------------------------------------------------------------------------------------------------
void iaReglages(ULONGLONG t) {
    IaReglage& r = g_iaCfg;
    if (r.lu && t - r.t < 10000) return;
    auto lire1 = [](const wchar_t* cle, int defaut) { return static_cast<int>(GetPrivateProfileIntW(L"police", cle, defaut, g_ini.c_str())); };
    const int avant = r.actif;
    r.actif = lire1(L"ia_criminels", 1), r.voiture = lire1(L"ia_voiture", 1), r.crimes = lire1(L"ia_crimes", 1), r.camp = lire1(L"ia_camp", 1);
    r.viseJoueur = lire1(L"ia_vise_joueur", 1), r.braquageEtoile = lire1(L"ia_braquage_etoile", 1), r.portiere = lire1(L"ia_portiere", 1);
    r.styleFuite = lire1(L"ia_style_fuite", 4), r.journal = lire1(L"ia_journal", 1);
    r.conduite = lire1(L"conduite_fuite", -1), r.mission = lire1(L"fuite_mission", 1);
    if (r.actif && (!r.lu || !avant))
        logf("ia : active (voiture %d, crimes %d, camp %d, vise le joueur policier %d, portiere %d, style de fuite %d)", r.voiture, r.crimes, r.camp, r.viseJoueur, r.portiere, r.styleFuite);
    r.lu = true, r.t = t;
}
bool iaActif() { iaReglages(GetTickCount64()); return g_iaCfg.actif != 0; }
bool iaVoiture() { return iaActif() && g_iaCfg.voiture != 0; }

// ---- qui est qui ----------------------------------------------------------------------------------------------------
Fautif* iaFiche(Ped e) {
    for (Fautif& f : g_fautifs)
        if (f.e == e) return &f;
    return nullptr;
}
Complice* iaComplice(Ped e) {
    for (Complice& c : g_complices)
        if (c.e == e) return &c;
    return nullptr;
}
IaActeur* iaActeur(Ped e) {
    for (IaActeur& a : g_ia)
        if (a.e == e) return &a;
    return nullptr;
}
bool iaDansFoule(Ped e) { return std::find(g_emeute.foule.begin(), g_emeute.foule.end(), e) != g_emeute.foule.end(); }
bool iaEstCriminel(Ped e) {
    if (!e.valid()) return false;
    if (g_fou.actif && g_fou.e == e) return true;
    if (g_arrache.actif && g_arrache.e == e) return true;
    if (iaFiche(e) || estDuGang(e) || iaDansFoule(e)) return true;
    for (const IaMort& m : g_iaMorts)
        if (m.e == e) return true;
    return false;
}
bool iaIntouchable(Ped e) { return iaActif() && (iaEstCriminel(e) || arEstGarde(e) || pcSujetEst(e)); }
bool iaVictime(Ped e) {  // tenue en respect par un criminel
    if (!e.valid()) return false;
    for (const IaActeur& a : g_ia)
        if (a.victime == e) return true;
    return false;
}
bool iaMenottage(Ped e) { return g_arPose.valid() && g_arPose == e; }  // vous etes en train de lui poser les menottes (0,8 s) : fige
// Tenu par un autre systeme (menottes, controle, arrestation, reddition) ou personnage de script : ni ordre, ni reactions rendues.
bool iaTenu(Ped e) {
    if (iaMenottage(e) || arEstGarde(e) || pcSujetEst(e)) return true;
    if (std::find(g_arretes.begin(), g_arretes.end(), e) != g_arretes.end()) return true;
    for (const Embarque& b : g_embarques)
        if (b.e == e) return true;
    const Fautif* f = iaFiche(e);
    return f && (paisible(*f) || f->script);
}
// Vrai si l'IA a le droit de lui donner un ordre. APIED : un ordre de combat, donc jamais a quelqu'un d'assis ou qui monte.
bool iaPeutOrdre(Ped e, bool aPied) {
    if (!vivant(e) || g_zoneScripteeVu() || iaTenu(e)) return false;
    if (const Fautif* f = iaFiche(e); f && (f->blsEtat == 1 || f->terreT)) return false;
    if (PED::IS_PED_RAGDOLL(e)) return false;
    if (essai(L"a_terre") >= 0) {
        essaiDebut(L"a_terre");
        const bool releve = TASK::IS_PED_GETTING_UP(e) != FALSE;
        essaiFin(L"a_terre");
        if (releve) return false;
    }
    return !aPied || (!pcEnAuto(e) && !PED::IS_PED_GETTING_INTO_A_VEHICLE(e));
}
int iaCaractere(Fautif& f) {  // le meme tirage que criminels() : stable pour une personne
    if (f.caractere < 0) {
        const unsigned h = hasard(f.e, f.e, 9);
        const unsigned fuyards = f.grade >= 2 || f.tirs || WEAPON::IS_PED_ARMED(f.e, 6) ? 20u : 60u;
        f.caractere = h < fuyards ? 0 : h < fuyards + (100u - fuyards) / 2 ? 1 : 2;
    }
    return f.caractere;
}
// La police la plus proche : celle du jeu, votre coequipier, et VOUS en service (a moins de 45 m, ou sirene allumee).
Ped iaMenace(const Vector3& ou, float* dOut) {
    float d = 1e9f;
    Ped qui = flicProche(ou, &d);
    if (!qui.valid()) d = 1e9f;
    for (const Vu& v : g_vus)
        if (v.notre && plEstCoequipier(v.e) && vivant(v.e))
            if (const float dc = dist(v.ou, ou); dc < d) d = dc, qui = v.e;
    if (serviceEnCours()) {
        static ULONGLONG sirT = 0;
        static bool sirene = false;
        if (const ULONGLONG t = GetTickCount64(); t - sirT >= 1000) sirT = t, sirene = pcSireneAllumee(g_pcAuto);
        const Ped moi = PLAYER::PLAYER_PED_ID();
        const float dm = dist(g_ici, ou);
        if (dm < d && (dm < 45.f || sirene) && moi.valid() && vivant(moi)) d = dm, qui = moi;
    }
    *dOut = d;
    return qui;
}

// ---- outils ---------------------------------------------------------------------------------------------------------
float iaPlat(const Vector3& a, const Vector3& b) { const float x = a.x - b.x, y = a.y - b.y; return std::sqrt(x * x + y * y); }
void iaDebloquer(IaActeur& a) { bloquer(a.e, false), a.bloque = false; }
void iaBloquer(IaActeur& a) { bloquer(a.e, true), a.bloque = true; }
void iaLacher(IaActeur& a) {  // la victime tenue en respect est liberee : elle s'enfuit
    if (!a.victime.valid()) return;
    const Ped v = a.victime;
    a.victime = Ped{};
    if (!vivant(v)) return;
    bloquer(v, false);
    TASK::CLEAR_PED_TASKS(v, TRUE, FALSE);
    if (essai(L"fuir_personne") > 0 && ENTITY::DOES_ENTITY_EXIST(a.e)) TASK::TASK_FLEE_PED(v, a.e, 4, 0);
    else TASK::TASK_WANDER_STANDARD(v, 10.f, 10);
}
// Un point ou aller, dans la direction (dx,dy), ou n'importe ou si elle est nulle : la place d'un passant (un sol sur), le
// trottoir d'une route, ou a defaut tout droit. Rend toujours un but.
bool iaPoint(const IaActeur& a, float dx, float dy, float mini, float maxi, Vector3* but) {
    const Vector3 ou = a.ou;
    const float n = std::sqrt(dx * dx + dy * dy);
    const bool dir = n > 0.01f;
    if (dir) dx /= n, dy /= n;
    std::vector<const Vu*> bons;
    for (const Vu& v : g_vus) {
        if (v.police || v.e == a.e || std::fabs(v.ou.z - ou.z) >= 5.f) continue;
        const float d = iaPlat(v.ou, ou);
        if (d < mini || d > maxi || (dir && ((v.ou.x - ou.x) * dx + (v.ou.y - ou.y) * dy) / std::max(d, 0.1f) < 0.5f) || iaPlat(v.ou, a.rate) <= 6.f) continue;
        bons.push_back(&v);
    }
    for (int essaiN = 0; essaiN < 3 && !bons.empty(); essaiN++) {
        const size_t i = static_cast<size_t>(auSort(0, bons.size() - 1));
        const Vu* v = bons[i];
        if (ENTITY::DOES_ENTITY_EXIST(v->e) && !pcEnAuto(v->e)) {  // un conducteur est au milieu de la route
            *but = v->ou;
            but->x += auSort(0, 1) ? 0.6f : -0.6f, but->y += auSort(0, 1) ? 0.6f : -0.6f;
            return true;
        }
        bons.erase(bons.begin() + i);
    }
    const float milieu = (mini + maxi) * 0.5f, angle = dir ? std::atan2(dy, dx) : static_cast<float>(auSort(0, 628)) * 0.01f;
    Vector3 q;
    float cap = 0.f;
    if (route(ou, milieu, angle, &q, &cap)) {
        q.x += std::cos(cap) * 5.f, q.y += std::sin(cap) * 5.f;  // le trottoir de droite
        const float d = iaPlat(q, ou);
        if (std::fabs(q.z - ou.z) < 8.f && d >= mini * 0.5f && d <= maxi * 1.6f && iaPlat(q, a.rate) > 6.f) { *but = q; return true; }
    }
    *but = ou;
    but->x += std::cos(angle) * milieu, but->y += std::sin(angle) * milieu;
    return true;
}
void iaBut(IaActeur& a, const Vector3& but, ULONGLONG t) {  // un nouvel ordre de deplacement : la mesure du progres repart
    a.but = but, a.dmin = iaPlat(a.ou, but), a.progresT = a.ordreT = t, a.enCombat = false;
}
void iaAller(IaActeur& a, const Vector3& but, float vitesse, ULONGLONG t) {
    iaDebloquer(a);
    TASK::CLEAR_PED_TASKS(a.e, TRUE, FALSE);
    if (essai(L"aller_au_point") >= 0) {
        essaiDebut(L"aller_au_point");
        TASK::TASK_GO_TO_COORD_ANY_MEANS(a.e, but, vitesse, Entity{}, FALSE, 0, -1.f);
        essaiFin(L"aller_au_point");
    } else TASK::TASK_WANDER_STANDARD(a.e, 10.f, 10);
    a.marche = vitesse < 1.5f;
    iaBut(a, but, t);
}
void iaSuivre(IaActeur& a, Ped qui, float arret, float vitesse, ULONGLONG t) {  // il rejoint une personne
    iaDebloquer(a);
    TASK::CLEAR_PED_TASKS(a.e, TRUE, FALSE);
    TASK::TASK_GO_TO_ENTITY(a.e, qui, -1, arret, vitesse);
    a.marche = vitesse < 1.5f;
    iaBut(a, ouEst(qui), t);
}
// Il avance vers BUT ? Rate s'il ne gagne plus un metre et ne bouge plus, ou s'il tourne en rond 5 s.
IaR iaAvance(IaActeur& a, const Vector3& but, float arrive, ULONGLONG t) {
    const float d = iaPlat(a.ou, but);
    if (d < arrive && std::fabs(a.ou.z - but.z) < 6.f) return IS_REUSSI;
    if (d < a.dmin - 1.f) a.dmin = d, a.progresT = t;
    if (t - a.ordreT > 1200 && ((t - a.progresT > (a.marche ? 2500u : 1500u) && t - a.bougeT > 700) || t - a.progresT > 5000)) return IS_RATE;
    return IS_ENCOURS;
}
bool iaPorteArme(IaActeur& a) {  // il a une arme sur lui, en main ou rangee (rien n'est sorti ni donne)
    if (WEAPON::IS_PED_ARMED(a.e, 6)) return true;
    if (a.arme && essai(L"a_cette_arme") >= 0 && !perimPossede(a.e, a.arme)) a.arme = 0;  // il ne l'a plus
    if (a.arme) return true;
    if (essai(L"pc_arme_portee") >= 0) {
        essaiDebut(L"pc_arme_portee");
        const Hash portee = WEAPON::GET_BEST_PED_WEAPON(a.e, FALSE, FALSE);
        essaiFin(L"pc_arme_portee");
        if (portee != 0 && portee != hachage("weapon_unarmed")) { a.arme = portee; return true; }
    }
    return false;
}
// Il a une arme a feu en main (ou l'a demandee au jeu). DONNER peut rendre la main au jeu quelques images : tout reverifier apres.
bool iaArmer(IaActeur& a, Fautif* f, bool donner) {
    if (WEAPON::IS_PED_ARMED(a.e, 6)) return true;
    if (iaPorteArme(a)) { enMain(a.e, a.arme); return true; }
    if (!donner || g_iaArmes >= 1 || a.dons >= 3) return false;
    g_iaArmes++, a.dons++;
    const bool donnee = giveWeapon(a.e, ARME_PISTOLET) != FALSE;  // rend la main au jeu quelques images
    if (!vivant(a.e) || !donnee) return false;
    a.arme = ARME_PISTOLET;
    enMain(a.e, ARME_PISTOLET);
    if (f && f->grade < 2) f->grade = 2;
    return true;
}
bool iaDonne(const IaActeur& a, int car) { return car >= 1 && (a.role == IR_SUSPECT || a.role == IR_SOLO || a.role == IR_COMPLICE); }
// L'ordre de combat. Refuse contre un autre criminel. Deja aux prises de la meme facon avec la meme personne : aucun ordre.
bool iaCombat(IaActeur& a, Fautif* f, Ped cible, bool couvert, bool police, ULONGLONG t) {
    if (!cible.valid() || iaIntouchable(cible) || iaEstCriminel(cible) || serviceEstMoi(cible) || !vivant(cible) || !iaPeutOrdre(a.e, true)) return false;
    if (cible == PLAYER::PLAYER_PED_ID() && !serviceEnCours() && a.role != IR_MENEUR) return false;  // hors service, l'IA ne vous vise pas
    if (police && f) f->riposteT = t, f->reveille = true;
    if (a.enCombat && a.cible == cible && a.couvert == couvert && PED::IS_PED_IN_COMBAT(a.e, cible)) return true;
    iaDebloquer(a);
    PED::SET_PED_COMBAT_ATTRIBUTES(a.e, 46, TRUE);
    PED::SET_PED_COMBAT_ATTRIBUTES(a.e, 5, TRUE);
    PED::SET_PED_COMBAT_ATTRIBUTES(a.e, 0, couvert ? TRUE : FALSE);
    PED::SET_PED_COMBAT_ABILITY(a.e, 2);
    PED::SET_PED_COMBAT_MOVEMENT(a.e, couvert ? 1 : 2);
    PED::SET_PED_COMBAT_RANGE(a.e, couvert ? 1 : 2);
    PED::SET_PED_FLEE_ATTRIBUTES(a.e, 0, FALSE);
    if (police && !a.precis && a.role != IR_FOU && a.role != IR_FOULE && !(f && f->blsEtat == 2)) a.precis = true, PED::SET_PED_ACCURACY(a.e, 45);  // comme armerPourTuer
    TASK::CLEAR_PED_TASKS(a.e, TRUE, FALSE);
    PED::REGISTER_TARGET(a.e, cible, TRUE);
    TASK::TASK_COMBAT_PED(a.e, cible, 0, 16, 0, 0);
    PED::SET_PED_KEEP_TASK(a.e, TRUE);
    a.cible = cible, a.couvert = couvert, a.enCombat = true, a.ordreT = t;
    return true;
}
Ped iaVolant(Vehicle v) {  // l'occupant du siege conducteur, sans le releve general de pcSiege()
    if (!pcExiste(v) || essai(L"pc_siege") < 0) return Ped{};
    essaiDebut(L"pc_siege");
    const Ped p = VEHICLE::GET_PED_IN_VEHICLE_SEAT(v, -1);
    essaiFin(L"pc_siege");
    return pcExiste(p) ? p : Ped{};
}
bool iaVolantLibre(Vehicle v) {
    if (essai(L"ar_siege_libre") < 0) return !iaVolant(v).valid();
    essaiDebut(L"ar_siege_libre");
    const bool libre = VEHICLE::IS_VEHICLE_SEAT_FREE(v, -1) != FALSE;
    essaiFin(L"ar_siege_libre");
    return libre;
}
int iaAutosBrut(const Vector3& ou, float rayon, Vehicle* out) {  // les voitures autour d'un point, la plus proche d'abord
    g_iaRecherches++;
    if (essai(L"ia_autos") >= 0) {
        essaiDebut(L"ia_autos");
        const int n = worldGetNear(VH_WORLD_VEHICLES, &ou, rayon, out, IA_AUTOS);
        essaiFin(L"ia_autos");
        if (n >= 0) return std::min(n, IA_AUTOS);
        static bool dit = false;
        if (!dit) dit = true, logf("ia : la liste des voitures proches n'est pas disponible, repli sur l'ancienne fonction");
    }
    if (essai(L"voiture_la_plus_proche") <= 0) return 0;
    out[0] = VEHICLE::GET_CLOSEST_VEHICLE(ou, rayon, 0, 70);
    return pcExiste(out[0]) ? 1 : 0;
}
void iaAutos(IaActeur& a, ULONGLONG t) {  // releve a 25 m, au plus toutes les 3 s par acteur et un seul par passage
    if (t - a.autosT < 3000 || g_iaRecherches >= 1) {
        if (t - a.autosT > 8000) a.nAutos = 0;  // trop vieux
        return;
    }
    a.autosT = t;
    a.nAutos = iaAutosBrut(a.ou, 25.f, a.autos);
}
bool iaAutoNotre(Vehicle v) {  // une voiture du mod, ou celle ou vous etes : il n'y touche pas
    if (v == g_pcAuto || pcEstNotre(v) || v == g_gang.auto_) return true;
    for (const Voiture& c : g_voitures)
        if (c.v == v) return true;
    for (const Equipe& q : g_equipes)
        if (q.v == v) return true;
    for (const Renfort& r : g_renforts)
        if (r.auto_ == v || r.voiture == v) return true;
    return pcAutoDe(PLAYER::PLAYER_PED_ID()) == v;
}
bool iaAutoOk(IaActeur& a, Vehicle v, bool occupeePermise, ULONGLONG t, bool* occupee) {
    *occupee = false;
    if (!pcExiste(v) || iaAutoNotre(v) || fvNotre(v) || v == g_pcSujet.veh || v == g_apercu) return false;
    if (v == a.refusee && t - a.refuseeT < 60000) return false;
    for (const Fautif& f : g_fautifs)
        if (!(f.e == a.e) && f.voleur && f.fuiteAuto == v) return false;
    if (ENTITY::IS_ENTITY_A_MISSION_ENTITY(v) || _UNNAMED::VI_IS_LAW_VEHICLE(v) || std::fabs(ouEst(v).z - a.ou.z) > 3.f || pcVitesse(v) > 1.5f || !vsRoulable(v)) return false;
    if (iaVolantLibre(v)) return true;
    if (!occupeePermise) return false;
    const Ped c = iaVolant(v);
    if (!c.valid() || !vivant(c) || policier(c) || PED::IS_PED_A_PLAYER(c) || occupe(c) || iaIntouchable(c) || ENTITY::IS_ENTITY_A_MISSION_ENTITY(c)) return false;
    *occupee = true;
    return true;
}
void iaAgression(Fautif* f, Ped v, const char* quoi) {  // un braquage ou un vol a l'arrache vaut l'agression : +1 etoile, une seule fois par affaire
    if (!g_iaCfg.braquageEtoile || !f || f->coupsComptes) return;
    if (std::find(f->frappes.begin(), f->frappes.end(), v) == f->frappes.end()) f->frappes.push_back(v);
    const bool agresseur = dejaAgresseur(*f);
    if (f->frappes.size() < (agresseur ? 2u : 1u)) return;
    f->coupsComptes = true, f->delits++;
    logf("delit : %s %s : +1 etoile (%d)", nom(f->e), quoi, std::min(cfg.maxi, etoilesSelonCrime(*f)));
}

// ---- ce qu'il voit a l'instant du regard ----------------------------------------------------------------------------
struct IaCtx {
    ULONGLONG t = 0;
    Ped menace;
    float d = 1e9f, seuil = 70.f;
    Vector3 mou{};
    bool police = false, moi = false;   // police : assez pres pour compter ; moi : la police la plus proche, c'est vous
    int car = 2, etoiles = 0;
    bool part = false;                  // complice sans chef ni police : il s'en va
};
struct IaChoix { Ped victime, allie; Vehicle cachette, vitre, vole; bool occupee = false; };
float iaUx(const IaActeur& a, const IaCtx& x) { return (a.ou.x - x.mou.x) / std::max(iaPlat(a.ou, x.mou), 0.5f); }  // de la police vers lui
float iaUy(const IaActeur& a, const IaCtx& x) { return (a.ou.y - x.mou.y) / std::max(iaPlat(a.ou, x.mou), 0.5f); }
bool iaMeute(const IaActeur& a) { return a.role == IR_FOULE || a.role == IR_MENEUR; }

Ped iaCherVictime(const IaActeur& a, const IaCtx& x) {
    if (iaMeute(a)) {
        const Ped moi = PLAYER::PLAYER_PED_ID();
        if (a.role == IR_MENEUR && !x.police && !serviceEnCours() && dist(a.ou, g_ici) < 25.f && moi.valid() && vivant(moi)) return moi;  // comme avant : le meneur seul
        const Ped v = victimeProche(a.e);
        return v.valid() && !iaIntouchable(v) ? v : Ped{};
    }
    Ped qui;
    float md = 35.f;
    for (const Vu& v : g_vus) {  // les memes refus que passant(), et personne qu'un autre criminel vise deja
        if (v.police || v.script || v.arme || v.e == a.e) continue;
        const float d = dist(v.ou, a.ou);
        if (d >= md || std::fabs(v.ou.z - a.ou.z) > 6.f || iaIntouchable(v.e) || occupe(v.e)) continue;
        bool pris = false;
        for (const IaActeur& o : g_ia) pris = pris || (!(o.e == a.e) && o.cible == v.e && o.c >= IA_AGRESSER && o.c <= IA_REPERER);
        if (pris || !vivant(v.e) || PED::IS_PED_A_PLAYER(v.e) || pcEnAuto(v.e) || ENTITY::IS_ENTITY_A_MISSION_ENTITY(v.e)) continue;
        md = d, qui = v.e;
    }
    return qui;
}
Ped iaCherAllie(const IaActeur& a) {
    if (a.role == IR_FOU) return Ped{};
    float mini = 8.f, md = 60.f;
    Ped chefE;
    if (a.role == IR_COMPLICE)
        if (const Complice* k = iaComplice(a.e))
            if (const Fautif* chef = fautifDe(k->chef)) chefE = chef->e, mini = 12.f, md = 150.f;
    if (a.role == IR_COMPLICE && !chefE.valid()) return Ped{};
    Ped qui;
    for (const IaActeur& o : g_ia) {
        if (o.e == a.e || o.role == IR_FOU || o.role == IR_FOULE || (chefE.valid() && !(o.e == chefE))) continue;
        const float d = dist(o.ou, a.ou);
        if (d < mini || d >= md || !iaPeutOrdre(o.e, true)) continue;
        int autour = 0;
        for (const IaActeur& p : g_ia) autour += p.c == IA_REJOINDRE && p.cible == o.e;
        if (autour >= 3) continue;
        md = d, qui = o.e;
    }
    return qui;
}
// Le comportement est-il possible ici et maintenant ? Remplit CH (sans ecraser une victime ou une voiture imposee).
bool iaPreparer(IaActeur& a, Fautif* f, const IaCtx& x, IaC c, IaChoix& ch) {
    const ULONGLONG t = x.t;
    const bool vise = !(x.moi && !g_iaCfg.viseJoueur);
    switch (c) {
    case IA_TIRER:
    case IA_FONCER: return x.menace.valid() && x.d < x.seuil && vise;
    case IA_FLANC: return x.menace.valid() && x.d > 6.f && x.d < x.seuil;
    case IA_FUIR: return x.menace.valid() && x.d < 90.f;
    case IA_CACHER:
        if (!x.menace.valid() || x.d <= 15.f || x.d > 120.f) return false;
        iaAutos(a, t);
        for (int i = 0; i < a.nAutos && !ch.cachette.valid(); i++)
            if (pcExiste(a.autos[i]) && dist(ouEst(a.autos[i]), a.ou) < 20.f && std::fabs(ouEst(a.autos[i]).z - a.ou.z) < 3.f && pcVitesse(a.autos[i]) < 0.5f) ch.cachette = a.autos[i];
        return ch.cachette.valid();
    case IA_AIR:
    case IA_RUE: return true;
    case IA_REJOINDRE:
        if (iaMeute(a)) return g_emeute.actif && dist(a.ou, g_emeute.centre) > 12.f;
        if (!ch.allie.valid()) ch.allie = iaCherAllie(a);
        return ch.allie.valid();
    case IA_AGRESSER:
    case IA_BRAQUER:
    case IA_REPERER:
        if (c == IA_BRAQUER && !iaPorteArme(a)) return false;  // on ne leve pas les mains devant quelqu'un qui n'a rien
        if (ch.victime.valid() && (!vivant(ch.victime) || (iaIntouchable(ch.victime)))) ch.victime = Ped{};
        if (!ch.victime.valid()) ch.victime = iaCherVictime(a, x);
        if (!ch.victime.valid()) return false;
        return c == IA_AGRESSER || !PED::IS_PED_A_PLAYER(ch.victime);
    case IA_ARRACHER: {  // sans arme : il arrache le sac et court
        if (iaMeute(a) || a.role == IR_FOU || iaPorteArme(a) || (f && f->arraches >= 3)) return false;
        if (a.role != IR_VOLEUR && x.menace.valid() && x.d < 35.f) return false;
        if (ch.victime.valid() && (!vivant(ch.victime) || iaIntouchable(ch.victime))) ch.victime = Ped{};
        if (!ch.victime.valid() && a.role != IR_VOLEUR) ch.victime = iaCherVictime(a, x);
        if (!ch.victime.valid() || PED::IS_PED_A_PLAYER(ch.victime)) return false;
        if (f && std::find(f->frappes.begin(), f->frappes.end(), ch.victime) != f->frappes.end()) return false;
        const Vector3 p = ouEst(ch.victime);
        return dist(p, a.ou) < 25.f && std::fabs(p.z - a.ou.z) < 2.5f;  // trop loin : la victime reste possible pour un autre comportement
    }
    case IA_CASSER: {
        if (essai(L"ia_vitre") < 0 && essai(L"ia_alarme") < 0) return false;
        iaAutos(a, t);
        bool occ = false;
        for (int i = 0; i < a.nAutos && !ch.vitre.valid(); i++)
            if (pcExiste(a.autos[i]) && dist(ouEst(a.autos[i]), a.ou) < 20.f && iaAutoOk(a, a.autos[i], false, t, &occ)) ch.vitre = a.autos[i];
        return ch.vitre.valid();
    }
    case IA_VOLER: {
        if (!f || f->vols >= 3 || !iaVoiture() || (a.role != IR_SUSPECT && a.role != IR_SOLO) || essai(L"monter_en_voiture") < 0) return false;
        const bool permis = !g_iaOccupeeNon && (x.car == 2 || x.d < 70.f);
        bool occ = false;
        if (ch.vole.valid()) {
            if (iaAutoOk(a, ch.vole, false, t, &occ)) return true;
            ch.vole = Vehicle{};
        }
        iaAutos(a, t);
        for (int i = 0; i < a.nAutos && !ch.vole.valid(); i++) {
            if (!pcExiste(a.autos[i])) continue;
            const float d = dist(ouEst(a.autos[i]), a.ou);
            if (d < 27.f && iaAutoOk(a, a.autos[i], permis && d < 15.f, t, &occ)) ch.vole = a.autos[i], ch.occupee = occ;
        }
        return ch.vole.valid();
    }
    default: return false;
    }
}

// ---- le debut d'un comportement a pied ------------------------------------------------------------------------------
ULONGLONG iaRepos(const IaActeur& a, IaC c) {
    switch (c) {
    case IA_FLANC: return 6000;
    case IA_CACHER: return 30000;
    case IA_AGRESSER: return iaMeute(a) ? 4000 : 15000;  // une emeute ne s'essouffle pas : 4 s, comme avant
    case IA_BRAQUER: return 25000;
    case IA_ARRACHER: return 30000;
    case IA_CASSER: return 20000;
    case IA_REPERER: return 15000;
    case IA_VOLER: return 20000;
    case IA_REJOINDRE: return 15000;
    default: return 0;
    }
}
void iaEntrer(IaActeur& a, IaC c, ULONGLONG duree, const IaCtx& x) {  // commun a tous les comportements
    const ULONGLONG t = x.t;
    if (a.victime.valid()) iaLacher(a);
    if (a.c != IA_RIEN) a.repos[a.c] = std::max(a.repos[a.c], t + iaRepos(a, a.c));
    a.hist[2] = a.hist[1], a.hist[1] = a.hist[0], a.hist[0] = c;
    a.c = c, a.suite = IA_RIEN, a.etape = 0, a.relances = 0;
    a.debut = a.etapeT = t, a.fin = t + duree;
    a.dmin = 1e9f, a.progresT = t, a.depart = a.ou;
    a.pose = a.errance = a.mesuree = a.marche = false;
    a.presPolice = x.menace.valid() && x.d < 35.f;
    a.dispense = false, a.rienT = 0, a.sansButDit = false;
    a.prochaine = Ped{}, a.prochaineAuto = Vehicle{};
}
void iaDit(const IaActeur& a, const IaCtx& x, const char* quoi) {
    g_iaCompte.decisions++;
    if (g_iaCfg.journal) logf("ia : %s (%s, caractere %d, %d etoile(s), police a %.0f m) : %s", nom(a.e), IA_ROLES[a.role], x.car, x.etoiles, x.d < 1e8f ? x.d : -1.f, quoi);
}
bool iaFlancOrdre(IaActeur& a, const IaCtx& x) {
    Vector3 but;
    iaPoint(a, -iaUy(a, x) * a.cote, iaUx(a, x) * a.cote, 10.f, 18.f, &but);
    iaAller(a, but, 2.f, x.t);
    return true;
}
void iaFuirCourir(IaActeur& a, const IaCtx& x) {  // la fuite a pied vers un point precis, a l'oppose
    Vector3 but;
    iaPoint(a, iaUx(a, x), iaUy(a, x), 45.f, 65.f, &but);
    iaAller(a, but, 2.f, x.t);
    a.etape = 2;
}
void iaRueOrdre(IaActeur& a, const IaCtx& x) {
    Vector3 but;
    if (iaMeute(a) && g_emeute.actif) {
        const float angle = static_cast<float>(auSort(0, 628)) * 0.01f, r = static_cast<float>(auSort(15, 20));
        but = g_emeute.centre;
        but.x += std::cos(angle) * r, but.y += std::sin(angle) * r;
    } else {
        const bool loin = x.menace.valid() && x.d < 120.f;
        iaPoint(a, loin ? iaUx(a, x) : 0.f, loin ? iaUy(a, x) : 0.f, 25.f, 45.f, &but);
    }
    iaAller(a, but, 2.f, x.t);
}
void iaErrer(IaActeur& a, const IaCtx& x) {  // le dernier recours : il marche au hasard, mais il marche
    if (!vivant(a.e)) return;
    iaEntrer(a, IA_AIR, 6000, x);
    a.errance = true;
    iaDebloquer(a);
    TASK::CLEAR_PED_TASKS(a.e, TRUE, FALSE);
    TASK::TASK_WANDER_STANDARD(a.e, 10.f, 10);
    iaBut(a, a.ou, x.t);
}
// Ce que vise le comportement existe-t-il encore ? Une arme donnee juste avant a pu rendre la main au jeu quelques images.
bool iaEncoreLa(const IaActeur& a, const IaCtx& x, IaC c, const IaChoix& ch) {
    switch (c) {
    case IA_TIRER:
    case IA_FONCER:
    case IA_FUIR: return pcExiste(x.menace);
    case IA_CACHER: return pcExiste(ch.cachette);
    case IA_REJOINDRE: return iaMeute(a) || (ch.allie.valid() && vivant(ch.allie));
    case IA_AGRESSER:
    case IA_BRAQUER:
    case IA_ARRACHER:
    case IA_REPERER: return ch.victime.valid() && vivant(ch.victime);
    case IA_CASSER: return pcExiste(ch.vitre);
    case IA_VOLER: return pcExiste(ch.vole);
    default: return true;
    }
}
// Lance le comportement C (deja juge possible par iaPreparer). Faux si l'ordre n'a pas pu etre donne.
bool iaCommencer(IaActeur& a, Fautif* f, const IaCtx& x, IaC c, const IaChoix& ch) {
    if (!vivant(a.e) || !iaEncoreLa(a, x, c, ch)) return false;
    const ULONGLONG t = x.t;
    const bool fuyait = a.c == IA_FUIR && a.etape == 1 && t - a.bougeT < 700;
    switch (c) {
    case IA_TIRER:
    case IA_FONCER: {
        iaEntrer(a, c, c == IA_TIRER ? 8000 : 7000, x);
        iaArmer(a, f, iaDonne(a, x.car));
        if (!iaCombat(a, f, x.menace, c == IA_TIRER, true, t)) return false;
        break;
    }
    case IA_FLANC:
        iaEntrer(a, c, 5000, x);
        a.cote = auSort(0, 1) ? 1.f : -1.f;
        iaFlancOrdre(a, x);
        if (f) f->riposteT = t;
        break;
    case IA_FUIR:
        iaEntrer(a, c, 10000, x);
        if (fuyait && PED::IS_PED_FLEEING(a.e)) {  // il court deja : l'ordre n'est pas redonne
            a.etape = 1, a.mesuree = true;
            break;
        }
        if (x.d < 25.f && essai(L"fuir_personne") >= 0) {
            iaDebloquer(a);
            TASK::CLEAR_PED_TASKS(a.e, TRUE, FALSE);
            essaiDebut(L"fuir_personne");
            TASK::TASK_FLEE_PED(a.e, x.menace, g_iaCfg.styleFuite, 0);
            essaiFin(L"fuir_personne");
            PED::SET_PED_KEEP_TASK(a.e, TRUE);
            iaBut(a, a.ou, t);
            a.etape = 1;
        } else iaFuirCourir(a, x);
        if (f) f->reveille = true;
        break;
    case IA_CACHER: {
        iaEntrer(a, c, 6000, x);
        Vector3 p = ouEst(ch.cachette);
        const float n = std::max(iaPlat(p, x.mou), 0.5f);
        p.x += (p.x - x.mou.x) / n * 2.4f, p.y += (p.y - x.mou.y) / n * 2.4f;
        a.auto_ = ch.cachette;
        iaAller(a, p, 2.f, t);
        break;
    }
    case IA_AIR: {
        iaEntrer(a, c, 20000, x);
        Vector3 but;
        const bool loin = x.menace.valid() && x.d < 120.f;
        iaPoint(a, loin ? iaUx(a, x) : 0.f, loin ? iaUy(a, x) : 0.f, 20.f, 40.f, &but);
        iaAller(a, but, 1.f, t);
        if (f && x.car == 0) f->cache = true;
        break;
    }
    case IA_RUE:
        iaEntrer(a, c, 12000, x);
        iaRueOrdre(a, x);
        break;
    case IA_REJOINDRE:
        iaEntrer(a, c, 10000, x);
        if (iaMeute(a)) a.cible = Ped{}, iaAller(a, g_emeute.centre, 2.f, t);
        else a.cible = ch.allie, iaSuivre(a, ch.allie, 4.f, 2.f, t);
        break;
    case IA_AGRESSER:
        iaEntrer(a, c, 10000, x);
        iaArmer(a, f, false);
        if (!iaCombat(a, f, ch.victime, false, false, t)) return false;
        break;
    case IA_BRAQUER:
        iaEntrer(a, c, 8000, x);
        iaArmer(a, f, false);
        a.cible = ch.victime;
        iaSuivre(a, ch.victime, 3.f, 2.f, t);
        break;
    case IA_ARRACHER:  // il s'approche au pas, l'air de rien, puis s'elance
        iaEntrer(a, c, 14000, x);
        a.cible = ch.victime;
        iaSuivre(a, ch.victime, 5.f, 1.f, t);
        break;
    case IA_CASSER: {
        iaEntrer(a, c, 9000, x);
        a.auto_ = ch.vitre;
        const Vector3 av = ENTITY::GET_ENTITY_FORWARD_VECTOR(ch.vitre), p = ouEst(ch.vitre);
        const float cote = (a.ou.x - p.x) * av.y - (a.ou.y - p.y) * av.x >= 0.f ? 2.2f : -2.2f;  // le cote ou il se trouve deja
        iaAller(a, Vector3{p.x + av.y * cote, p.y - av.x * cote, a.ou.z}, 2.f, t);
        break;
    }
    case IA_REPERER:
        iaEntrer(a, c, 9000, x);
        a.cible = ch.victime, a.etapeT = 0;
        iaSuivre(a, ch.victime, 8.f, 1.f, t);
        break;
    case IA_VOLER:
        if (!f) return false;
        iaEntrer(a, c, 12000, x);
        a.auto_ = ch.vole, a.occupee = ch.occupee;
        f->voleur = true, f->roule = false, f->fuiteAuto = ch.vole, f->volT = t, f->vols++;
        TASK::CLEAR_PED_TASKS(a.e, TRUE, FALSE);
        iaBloquer(a);  // il ne se retourne pas pour se battre : il court a la voiture
        essaiDebut(L"monter_en_voiture");
        TASK::TASK_ENTER_VEHICLE(a.e, ch.vole, 12000, -1, 2.f, 1);
        essaiFin(L"monter_en_voiture");
        PED::SET_PED_KEEP_TASK(a.e, TRUE);
        iaBut(a, ouEst(ch.vole), t);
        break;
    default: return false;
    }
    iaDit(a, x, IA_NOMS[c]);
    return true;
}

// ---- le choix -------------------------------------------------------------------------------------------------------
const IaC IA_COL_POLICE[8] = {IA_TIRER, IA_FONCER, IA_FLANC, IA_FUIR, IA_CACHER, IA_REJOINDRE, IA_VOLER, IA_CASSER};
const int IA_POIDS_POLICE[6][8] = {
    {0, 0, 0, 6, 3, 1, 4, 0},   // caractere 0 : il fuit
    {6, 0, 4, 1, 2, 1, 2, 0},   // caractere 1 : a couvert
    {3, 6, 3, 0, 0, 1, 1, 0},   // caractere 2, et l'agresseur isole
    {4, 5, 3, 0, 0, 1, 0, 0},   // complice
    {3, 6, 2, 0, 0, 0, 0, 0},   // forcene
    {2, 6, 3, 0, 0, 0, 0, 1},   // emeutier, meneur
};
const IaC IA_COL_SANS[10] = {IA_AGRESSER, IA_BRAQUER, IA_CASSER, IA_REPERER, IA_VOLER, IA_AIR, IA_RUE, IA_REJOINDRE, IA_CACHER, IA_ARRACHER};
const int IA_POIDS_SANS[6][10] = {
    {0, 2, 2, 0, 4, 4, 2, 2, 2, 4},
    {3, 4, 2, 3, 2, 2, 1, 2, 1, 3},
    {5, 3, 3, 2, 2, 1, 2, 2, 0, 2},
    {3, 2, 1, 1, 0, 1, 2, 6, 0, 1},
    {0, 0, 0, 0, 0, 4, 1, 0, 0, 0},  // complice ou isole qui s'en va
    {5, 0, 2, 0, 0, 0, 2, 6, 0, 0},
};
bool iaEstCrime(IaC c) { return c == IA_AGRESSER || c == IA_BRAQUER || c == IA_ARRACHER || c == IA_CASSER || c == IA_REPERER; }
void iaChoisir(IaActeur& a, Fautif* f, const IaCtx& x) {
    if (!vivant(a.e)) return;
    const ULONGLONG t = x.t;
    int poids[IA_N] = {};
    const bool meute = iaMeute(a);
    if (x.police) {
        const int l = a.role == IR_FOU ? 4 : meute ? 5 : a.role == IR_COMPLICE ? 3 : x.car == 0 ? 0 : x.car == 1 ? 1 : 2;
        for (int i = 0; i < 8; i++) poids[IA_COL_POLICE[i]] = IA_POIDS_POLICE[l][i];
        if (l == 1 && f && f->blesse) poids[IA_FUIR] = 3;
        if (x.moi && !g_iaCfg.viseJoueur) {  // reglage : on ne vous tire pas dessus
            poids[IA_TIRER] = poids[IA_FONCER] = 0, poids[IA_FLANC] = 2;
            if (a.role != IR_FOU && !meute) poids[IA_FUIR] = 6, poids[IA_CACHER] = 3;
        }
    } else {
        const int l = meute ? 5 : x.part ? 4 : a.role == IR_COMPLICE ? 3 : x.car == 0 ? 0 : x.car == 1 ? 1 : 2;
        for (int i = 0; i < 10; i++) poids[IA_COL_SANS[i]] = IA_POIDS_SANS[l][i];
        if (meute) {
            if (!cfg.tuerie) poids[IA_AGRESSER] = 0;
            if (!g_emeute.actif || dist(a.ou, g_emeute.centre) <= 45.f) poids[IA_REJOINDRE] = 0;
        }
        if (x.d < 70.f || x.d > 120.f) poids[IA_CACHER] = 0;
    }
    if (!g_iaCfg.crimes) {
        if (!meute) poids[IA_AGRESSER] = 0;
        poids[IA_BRAQUER] = poids[IA_ARRACHER] = poids[IA_CASSER] = poids[IA_REPERER] = 0;
    }
    IaChoix ch;
    for (int c = 1; c < IA_A_FUITE; c++)
        if (poids[c] > 0 && (t < a.repos[c] || !iaPreparer(a, f, x, static_cast<IaC>(c), ch))) poids[c] = 0;
    // les siens : il couvre la fuite d'un proche, il se joint au crime d'un proche
    bool couvre = false;
    IaC crime = IA_RIEN;
    for (const IaActeur& o : g_ia) {
        if (o.e == a.e || o.role == IR_FOU) continue;
        const float d = dist(o.ou, a.ou);
        couvre = couvre || (d < 30.f && (o.c == IA_FUIR || o.c == IA_VOLER));
        if (d < 10.f && iaEstCrime(o.c)) crime = o.c;
    }
    if (couvre && poids[IA_TIRER] > 0 && WEAPON::IS_PED_ARMED(a.e, 6)) poids[IA_TIRER] += 4;
    if (crime != IA_RIEN && poids[crime] > 0) poids[crime] += 4;
    for (int i = 0; i < 3; i++)  // pas deux fois de suite la meme chose
        if (a.hist[i] > 0 && a.hist[i] < IA_N && poids[a.hist[i]] > 0) poids[a.hist[i]] = i == 0 ? (poids[a.hist[i]] + 2) / 3 : (poids[a.hist[i]] + 1) / 2;
    for (int essaiN = 0; essaiN < 3; essaiN++) {
        int somme = 0;
        for (const int w : poids) somme += w;
        if (somme <= 0) break;
        int tire = static_cast<int>(auSort(0, static_cast<ULONGLONG>(somme) - 1)), c = 0;
        while (c < IA_N - 1 && tire >= poids[c]) tire -= poids[c++];
        if (iaCommencer(a, f, x, static_cast<IaC>(c), ch) || !vivant(a.e)) return;
        poids[c] = 0;
    }
    if (iaCommencer(a, f, x, IA_RUE, ch)) return;
    iaErrer(a, x), iaDit(a, x, "il marche au hasard");
}
bool iaTenter(IaActeur& a, Fautif* f, const IaCtx& x, IaC c, Ped victime = Ped{}, Vehicle vole = Vehicle{}) {  // un enchainement impose
    IaChoix ch;
    ch.victime = victime, ch.vole = vole;
    if (!vivant(a.e) || (iaEstCrime(c) && !g_iaCfg.crimes && !iaMeute(a))) return false;
    return iaPreparer(a, f, x, c, ch) && iaCommencer(a, f, x, c, ch);
}

// ---- le suivi a pied ------------------------------------------------------------------------------------------------
IaR iaSuivreCombat(IaActeur& a, Fautif* f, const IaCtx& x, const char** raison) {
    const ULONGLONG t = x.t;
    const bool police = a.c != IA_AGRESSER;
    if (a.cible.valid()) {
        if (!vivant(a.cible) || serviceEstMoi(a.cible)) return IS_REUSSI;
        const float d = dist(ouEst(a.cible), a.ou);
        if (d > (police ? 90.f : iaMeute(a) ? 120.f : 40.f)) return IS_REUSSI;
    }
    if (t > a.fin) return IS_REUSSI;
    if (police && t - a.armeT > 2500 && iaDonne(a, x.car) && !WEAPON::IS_PED_ARMED(a.e, 6)) {
        a.armeT = t, iaArmer(a, f, true);
        if (!vivant(a.e)) return IS_REUSSI;  // iaRegarder s'arrete la
    }
    if (t - a.ordreT > 1500 && !PED::IS_PED_IN_COMBAT(a.e, Entity{})) {
        if (!a.cible.valid()) return IS_REUSSI;  // combat adopte, sa cible n'est pas connue : fini
        if (a.relances++ > 0) { *raison = "l'ordre de combat ne prend pas"; return IS_RATE; }
        a.enCombat = false;
        if (!iaCombat(a, f, a.cible, a.couvert, police, t)) { *raison = "ordre de combat impossible"; return IS_RATE; }
        return IS_ENCOURS;
    }
    if (t - std::max(std::max(a.bougeT, a.tirT), a.ordreT) > 3000) { *raison = "ni pas ni tir depuis 3 s"; return IS_RATE; }
    return IS_ENCOURS;
}
// ---- le vol a l'arrache (27/12) -------------------------------------------------------------------------------------
struct IaAEffrayer { Ped v, voleur; ULONGLONG t; };
std::vector<IaAEffrayer> g_iaEffrayer;  // les victimes a faire fuir une fois relevees
// Le contact : le sac est pris, la victime bousculee, il part en courant. Un voleur au hasard devient un criminel ICI (1 etoile).
bool iaArracher(IaActeur& a, Fautif* f, Ped v, const IaCtx& x) {
    const ULONGLONG t = x.t;
    const Vector3 pv = ouEst(v);
    const float n = std::max(iaPlat(pv, a.ou), 0.3f), dx = (pv.x - a.ou.x) / n, dy = (pv.y - a.ou.y) / n;
    if (a.role == IR_VOLEUR) {
        marquer(a.e, VOL_ARRACHE, 1);  // garde ses refus : zone scriptee, deja arrete, a terre
        f = iaFiche(a.e);              // marquer a pu deplacer g_fautifs
        if (!f) return false;          // l'appelant le rend au jeu
        g_arrache = Arrache{};
        a.role = IR_SUSPECT, f->caractere = 0;
        f->frappes.push_back(v);
    } else iaAgression(f, v, "a arrache le sac d'un passant");
    if (f) f->arraches++, f->arracheT = t + 12000, f->amisAppeles = true, f->fvTente = true;
    if (essai(L"ia_lache_objet") >= 0) {
        essaiDebut(L"ia_lache_objet");
        PED::DROP_AMBIENT_PROP(v);
        essaiFin(L"ia_lache_objet");
    }
    if (vivant(v) && essai(L"ia_bouscule") >= 0) {
        essaiDebut(L"ia_bouscule");
        ENTITY::APPLY_FORCE_TO_ENTITY_CENTER_OF_MASS(v, 1, Vector3{dx * 30.f, dy * 30.f, 5.f}, FALSE, FALSE, TRUE, FALSE);
        essaiFin(L"ia_bouscule");
    }
    pcVoix(v, {"what_the_hell", "quit_it", "whats_your_problem"});
    if (g_iaEffrayer.size() < 8) g_iaEffrayer.push_back({v, a.e, t});
    const bool loin = x.menace.valid() && x.d < 60.f;
    Vector3 but;
    iaPoint(a, loin ? iaUx(a, x) : dx, loin ? iaUy(a, x) : dy, 45.f, 65.f, &but);
    iaAller(a, but, 3.f, t);
    a.etape = 2, a.etapeT = t, a.fin = t + 12000, a.mesuree = false, a.depart = a.ou;
    if (dist(a.ou, g_ici) < 100.f) dire("Vol \xC3\xA0 l'arrach\xC3\xA9 : le voleur s'enfuit en courant !");
    logf("ia : %s arrache le sac de %s, a %.0f m de vous", nom(a.e), nom(v), dist(a.ou, g_ici));
    return true;
}
void iaEffrayer(ULONGLONG t) {  // la victime d'un vol s'enfuit, une fois debout : une par passage
    for (size_t i = 0; i < g_iaEffrayer.size(); i++) {
        const IaAEffrayer q = g_iaEffrayer[i];
        const bool fini = !vivant(q.v) || t - q.t > 6000;
        if (!fini && (t - q.t < 700 || occupe(q.v) || !iaPeutOrdre(q.v, true))) continue;
        g_iaEffrayer.erase(g_iaEffrayer.begin() + static_cast<std::ptrdiff_t>(i));
        if (fini || essai(L"fuir_personne") <= 0 || !ENTITY::DOES_ENTITY_EXIST(q.voleur)) return;
        TASK::CLEAR_PED_TASKS(q.v, TRUE, FALSE);
        TASK::TASK_FLEE_PED(q.v, q.voleur, 4, 0);
        return;
    }
}
void iaArracheFin(const char* pourquoi, ULONGLONG t) {  // le vol n'a pas eu lieu : il redevient un passant
    if (!g_arrache.actif) return;
    logf("arrache : %s renonce (%s)", nom(g_arrache.e), pourquoi);
    const Ped e = g_arrache.e;
    g_arrache = Arrache{};
    if (vivant(e) && !pcEnAuto(e) && iaPeutOrdre(e, true)) TASK::CLEAR_PED_TASKS(e, TRUE, FALSE), TASK::TASK_WANDER_STANDARD(e, 10.f, 10);
    if (g_evt.apres > t + 60000) g_evt.apres = t + 60000;  // rien ne s'est passe : nouvel essai bientot
}
IaR iaSuivrePied(IaActeur& a, Fautif* f, const IaCtx& x, const char** raison) {
    const ULONGLONG t = x.t;
    *raison = "il n'avance plus";
    switch (a.c) {
    case IA_TIRER:
    case IA_FONCER:
    case IA_AGRESSER: {
        const IaR r = iaSuivreCombat(a, f, x, raison);
        if (r == IS_REUSSI && a.c == IA_AGRESSER) a.suite = IA_RUE;  // il quitte les lieux
        return r;
    }
    case IA_FLANC: {
        IaR r = iaAvance(a, a.but, 2.5f, t);
        if (r == IS_ENCOURS && t > a.fin) *raison = "trop long", r = IS_RATE;
        if (r == IS_REUSSI) a.suite = x.car == 2 ? IA_FONCER : IA_TIRER;
        if (r == IS_RATE && a.etape == 0 && x.menace.valid()) {  // l'autre cote, une fois
            a.etape = 1, a.cote = -a.cote, a.rate = a.but, a.fin = t + 5000;
            iaFlancOrdre(a, x);
            return IS_ENCOURS;
        }
        return r;
    }
    case IA_FUIR: {
        if (!x.menace.valid() || x.d > 90.f) { a.suite = IA_AIR; return IS_REUSSI; }
        if (!a.mesuree && t - a.debut >= 2000) {
            a.mesuree = true;
            const float v = dist(a.ou, a.depart) / (static_cast<float>(t - a.debut) / 1000.f);
            logf("ia fuite : %s, style %d : %.1f m/s apres 2 s%s", nom(a.e), a.etape == 1 ? g_iaCfg.styleFuite : -1, v, a.etape == 1 ? "" : " (vers un point)");
            if (a.etape == 1 && v < 2.f) { iaFuirCourir(a, x); return IS_ENCOURS; }
        }
        if (a.etape == 1) {
            if (t - std::max(a.bougeT, a.ordreT) > 1500) { iaFuirCourir(a, x); return IS_ENCOURS; }
            return t > a.fin ? IS_REUSSI : IS_ENCOURS;
        }
        if (t > a.fin) { *raison = "trop long"; return IS_RATE; }
        return iaAvance(a, a.but, 2.5f, t);
    }
    case IA_CACHER:
        if (a.etape == 0) {
            const IaR r = iaAvance(a, a.but, 2.5f, t);
            if (r == IS_RATE) return r;
            if (r == IS_ENCOURS) { if (t > a.fin) { *raison = "trop long"; return IS_RATE; } return r; }
            a.etape = 1, a.pose = true, a.fin = t + 5000;
            if (essai(L"amb_genou") > 0) scenario(a.e, AMB_SC_GENOU, x.menace.valid() ? x.mou : a.but);
            else perimTourner(a.e, x.menace.valid() ? x.mou : a.but);
            return IS_ENCOURS;
        }
        if (x.menace.valid() && x.d < 35.f) return IS_REUSSI;  // on vient sur lui : il choisit autre chose
        if (t > a.fin) { a.suite = IA_AIR; return IS_REUSSI; }
        return IS_ENCOURS;
    case IA_AIR:
        if (a.errance) {
            if (t > a.fin) return IS_REUSSI;
            return t - std::max(a.bougeT, a.ordreT) > 2500 ? IS_RATE : IS_ENCOURS;
        }
        if (t > a.fin) { *raison = "trop long"; return IS_RATE; }
        return iaAvance(a, a.but, 2.5f, t);
    case IA_RUE: {
        IaR r = iaAvance(a, a.but, 2.5f, t);
        if (r == IS_ENCOURS && t > a.fin) *raison = "trop long", r = IS_RATE;
        if (r == IS_RATE && a.etape == 0) {  // une autre direction, une fois
            a.etape = 1, a.rate = a.but, a.fin = t + 12000;
            iaRueOrdre(a, x);
            return IS_ENCOURS;
        }
        return r;
    }
    case IA_REJOINDRE: {
        if (iaMeute(a)) {
            if (!g_emeute.actif) return IS_REUSSI;
            const IaR r = iaAvance(a, g_emeute.centre, 8.f, t);
            if (r == IS_ENCOURS && t > a.fin) { *raison = "trop long"; return IS_RATE; }
            return r;
        }
        if (!vivant(a.cible) || pcEnAuto(a.cible)) { *raison = "l'autre n'est plus la"; return IS_RATE; }
        const IaR r = iaAvance(a, ouEst(a.cible), 6.f, t);
        if (r == IS_ENCOURS && t > a.fin) { *raison = "trop long"; return IS_RATE; }
        return r;
    }
    case IA_BRAQUER: {
        const Ped v = a.cible;
        if (!vivant(v)) { a.suite = IA_RUE; return IS_REUSSI; }
        const float d = dist(ouEst(v), a.ou);
        if (a.etape == 0) {
            if (d > 45.f) { *raison = "sa victime est partie"; return IS_RATE; }
            if (d >= 5.f) {
                const IaR r = iaAvance(a, ouEst(v), 5.f, t);
                if (r == IS_RATE || t > a.fin) return IS_RATE;
                if (r == IS_ENCOURS) return r;
            }
            if (iaIntouchable(v) || occupe(v) || pcEnAuto(v) || !iaPeutOrdre(v, true)) { *raison = "sa victime est prise ailleurs"; return IS_RATE; }
            if (auSort(0, 3) == 0) {  // un sur quatre refuse
                a.suite = IA_AGRESSER, a.prochaine = v;
                logf("ia : %s refuse de se laisser braquer par %s", nom(v), nom(a.e));
                return IS_REUSSI;
            }
            TASK::CLEAR_PED_TASKS(a.e, TRUE, FALSE);
            mainsEnLair(v, a.e);
            bloquer(v, true);
            a.victime = v, a.etape = 1, a.etapeT = t, a.fin = t + 8000, a.pose = true;
            if (WEAPON::IS_PED_ARMED(a.e, 6) && !g_iaViserNon && essai(L"ia_viser") >= 0) {
                essaiDebut(L"ia_viser");
                TASK::TASK_GO_TO_ENTITY_WHILE_AIMING_AT_ENTITY(a.e, v, v, 1.f, 2.5f, 0, 0, 0xC6EE6B4C);
                essaiFin(L"ia_viser");
                a.mesuree = true;  // il vise : un tir pendant ce temps condamne la fonction
            } else perimTourner(a.e, ouEst(v));
            static ULONGLONG ditT = 0;
            if (t - ditT > 20000 && dist(a.ou, g_ici) < 100.f) ditT = t, dire("Un suspect braque un passant !");
            return IS_ENCOURS;
        }
        if (a.mesuree && a.tirT > a.etapeT && !g_iaViserNon) {
            g_iaViserNon = true;
            logf("ia : %s a tire en tenant sa victime en respect : cette facon de viser n'est plus employee", nom(a.e));
        }
        if (d > 15.f) { *raison = "sa victime s'est sauvee"; return IS_RATE; }
        if (t - a.etapeT < 4500) return IS_ENCOURS;
        iaLacher(a);
        iaAgression(f, v, "a braque un passant");
        a.suite = IA_RUE;
        return IS_REUSSI;
    }
    case IA_ARRACHER: {  // etape 0 : il s'approche au pas ; 1 : il s'elance ; 2 : il court avec le sac
        const Ped v = a.cible;
        if (a.etape == 2) {
            if (!a.mesuree && t - a.etapeT >= 2000) a.mesuree = true, logf("ia arrache : %s court a %.1f m/s", nom(a.e), dist(a.ou, a.depart) / (static_cast<float>(t - a.etapeT) / 1000.f));
            const IaC apres = x.police ? IA_FUIR : IA_AIR;  // la police est encore derriere lui : il continue de courir
            if (t > a.fin) { a.suite = apres; return IS_REUSSI; }
            const IaR r = iaAvance(a, a.but, 3.f, t);
            if (r == IS_REUSSI) a.suite = apres;
            return r;
        }
        if (!vivant(v) || pcEnAuto(v)) { *raison = "sa victime est partie"; return IS_RATE; }
        if (t > a.fin) { *raison = "trop long"; return IS_RATE; }
        const float d = dist(ouEst(v), a.ou);
        if (d > 35.f) { *raison = "sa victime est loin"; return IS_RATE; }
        if (a.etape == 0) {
            if (d > 6.f && t - a.etapeT < 4000) return IS_ENCOURS;
            a.etape = 1, a.etapeT = t;
            iaSuivre(a, v, 0.8f, 3.f, t);
            return IS_ENCOURS;
        }
        const IaR r = iaAvance(a, ouEst(v), 1.9f, t);
        if (r != IS_REUSSI) return r;
        const bool prise = iaIntouchable(v) || iaVictime(v) || (occupe(v) && !(g_arrache.actif && g_arrache.v == v));
        if (prise || !iaPeutOrdre(v, true)) { *raison = "sa victime est prise ailleurs"; return IS_RATE; }
        if (!iaArracher(a, f, v, x)) { *raison = "pas de fiche possible"; return IS_RATE; }
        return IS_ENCOURS;  // f peut etre perime : on sort sans s'en servir
    }
    case IA_CASSER: {
        const Vehicle v = a.auto_;
        if (!pcExiste(v)) { *raison = "la voiture n'est plus la"; return IS_RATE; }
        if (t > a.fin) { *raison = "trop long"; return IS_RATE; }
        if (a.etape == 0) {
            const IaR r = iaAvance(a, a.but, 1.6f, t);
            const bool pres = dist(ouEst(v), a.ou) < 3.4f;  // il la touche presque : la carrosserie empeche d'aller plus pres
            if (r == IS_ENCOURS) return r;
            if (r == IS_RATE && !pres) return r;
            a.etape = 1, a.etapeT = t, a.pose = true;
            perimTourner(a.e, ouEst(v));
            return IS_ENCOURS;
        }
        if (a.etape == 1) {
            if (t - a.etapeT < 700) return IS_ENCOURS;
            a.etape = 2;
            if (essai(L"ia_vitre") >= 0) {
                essaiDebut(L"ia_vitre");
                _UNNAMED::SMASH_VEHICLE_WINDOW(v, 0);
                essaiFin(L"ia_vitre");
            }
            return IS_ENCOURS;
        }
        if (essai(L"ia_alarme") >= 0) {
            essaiDebut(L"ia_alarme");
            _UNNAMED::START_VEHICLE_ALARM(v);
            essaiFin(L"ia_alarme");
        }
        if (auSort(0, 99) < 40 && iaVoiture()) a.suite = IA_VOLER, a.prochaineAuto = v;
        else a.suite = IA_RUE;
        return IS_REUSSI;
    }
    case IA_REPERER: {
        const Ped v = a.cible;
        if (!vivant(v) || pcEnAuto(v)) { *raison = "sa victime est partie"; return IS_RATE; }
        const float d = dist(ouEst(v), a.ou);
        if (d < 10.f) {
            if (!a.etapeT) a.etapeT = t;
            if (t - a.etapeT >= 1500) {
                a.suite = iaPorteArme(a) ? IA_BRAQUER : auSort(0, 99) < 60 ? IA_ARRACHER : IA_AGRESSER;
                a.prochaine = v;
                return IS_REUSSI;
            }
            return IS_ENCOURS;
        }
        a.etapeT = 0;
        if (t > a.fin) { *raison = "trop long"; return IS_RATE; }
        return iaAvance(a, ouEst(v), 8.f, t) == IS_RATE ? IS_RATE : IS_ENCOURS;
    }
    case IA_VOLER: {
        const Vehicle v = a.auto_;
        const bool monte = PED::IS_PED_GETTING_INTO_A_VEHICLE(a.e) != FALSE;
        if (!pcExiste(v)) { *raison = "la voiture n'est plus la"; return IS_RATE; }
        const float d = dist(ouEst(v), a.ou);
        if (monte) {
            if (!a.arretT) a.arretT = t;
            a.progresT = a.bougeT = t;
            if (t - a.arretT > 8000) { *raison = "il n'arrive pas a monter"; return IS_RATE; }
            return IS_ENCOURS;
        }
        a.arretT = 0;
        if (d < a.dmin - 1.f) a.dmin = d, a.progresT = t;
        if (t > a.fin) { *raison = "pas monte en 12 s"; return IS_RATE; }
        if (d > 6.f && pcVitesse(v) > 4.f) { *raison = "la voiture est partie"; return IS_RATE; }
        if (t - a.progresT > (d > 3.5f ? 3000u : 5000u)) return IS_RATE;
        return IS_ENCOURS;
    }
    default: return IS_REUSSI;
    }
}
void iaVolFini(IaActeur& a, Fautif* f, ULONGLONG t) {  // le vol n'aboutit pas : il redevient un pieton
    if (f) f->voleur = f->roule = false, f->volT = t;
    iaDebloquer(a);
    TASK::CLEAR_PED_TASKS(a.e, TRUE, FALSE);
    a.refusee = a.auto_, a.refuseeT = t, a.arretT = 0;
    if (a.occupee && ++g_iaOccupeeRates >= 2 && !g_iaOccupeeNon) g_iaOccupeeNon = true, logf("ia : deux voitures occupees de suite n'ont pas pu etre prises : plus essaye de la session");
}
// La suite, dans le MEME regard : l'enchainement impose, le plan de secours, ou un nouveau choix.
void iaEnchainer(IaActeur& a, Fautif* f, const IaCtx& x, IaR r, const char* raison) {
    const IaC c = a.c;
    if (r == IS_REUSSI) {
        a.echecs = 0;
        const IaC s = a.suite;
        const Ped v = a.prochaine;
        const Vehicle w = a.prochaineAuto;
        if (s == IA_RIEN || !iaTenter(a, f, x, s, v, w)) iaChoisir(a, f, x);
        return;
    }
    a.echecs++, a.rate = a.but, g_iaCompte.rates++;
    logf("ia : %s : %s rate (%s)", nom(a.e), IA_NOMS[c], raison);
    if (c == IA_VOLER) iaVolFini(a, f, x.t);
    if (a.echecs >= 3) {
        logf("ia : %s : trois echecs de suite a (%.0f, %.0f, %.0f), il marche au hasard", nom(a.e), a.ou.x, a.ou.y, a.ou.z);
        a.echecs = 0;
        iaErrer(a, x);
        iaDit(a, x, "il marche au hasard");
        return;
    }
    const Ped v = a.cible;
    switch (c) {
    case IA_TIRER:
    case IA_FONCER: if (iaTenter(a, f, x, IA_FLANC)) return; break;
    case IA_FUIR: if (iaTenter(a, f, x, IA_CACHER) || iaTenter(a, f, x, IA_RUE)) return; break;
    case IA_AGRESSER: if (iaTenter(a, f, x, IA_REPERER) || iaTenter(a, f, x, IA_RUE)) return; break;
    case IA_BRAQUER: if (iaTenter(a, f, x, occupe(v) ? IA_RUE : IA_REPERER, v)) return; break;  // prise ailleurs : il ne la suit pas
    case IA_ARRACHER:
    case IA_REPERER: if (iaTenter(a, f, x, IA_RUE)) return; break;
    case IA_VOLER: if ((x.police && iaTenter(a, f, x, IA_FUIR)) || iaTenter(a, f, x, IA_RUE)) return; break;
    default: break;
    }
    iaChoisir(a, f, x);
}

// ---- en voiture -----------------------------------------------------------------------------------------------------
// Un conducteur ne recoit JAMAIS d'ordre de combat ni de CLEAR_PED_TASKS (mesure du 26/12 : sa mission de fuite est effacee
// et il freine), sauf quand il quitte sa voiture.
void iaPret(IaActeur& a, Vehicle v) {
    if (!(v == g_pcSujet.veh)) pcRepartir(Ped{}, v);  // leve un ordre d'arret reste d'un controle
    if (essai(L"vs_moteur") >= 0) {
        essaiDebut(L"vs_moteur");
        VEHICLE::SET_VEHICLE_ENGINE_ON(v, TRUE, TRUE, FALSE);
        essaiFin(L"vs_moteur");
    }
    iaBloquer(a);
}
void iaFuiteOrdre(IaActeur& a, Vehicle v, const IaCtx& x) {
    iaPret(a, v);
    const float vit = a.ordresFuite == 0 ? 45.f : x.etoiles <= 1 ? 28.f : x.etoiles == 2 ? 33.f : x.etoiles == 3 ? 38.f : 45.f;
    a.ordresFuite++;
    if (g_iaCfg.mission && essai(L"fuite_mission") >= 0 && x.menace.valid()) {
        essaiDebut(L"fuite_mission");
        PED::SET_DRIVER_ABILITY(a.e, 1.f);
        PED::SET_DRIVER_AGGRESSIVENESS(a.e, 1.f);
        TASK::TASK_VEHICLE_MISSION_PED_TARGET(a.e, v, x.menace, 8, vit, static_cast<Hash>(g_iaCfg.conduite >= 0 ? g_iaCfg.conduite : 0), 500.f, -1.f, TRUE);
        essaiFin(L"fuite_mission");
    } else TASK::TASK_VEHICLE_DRIVE_WANDER(a.e, v, 32.f, 0, FALSE);
    PED::SET_PED_KEEP_TASK(a.e, TRUE);
    a.cible = x.menace, a.ordreT = x.t;
    if (g_iaCfg.journal) logf("ia conduite : %s recoit une mission de fuite (%.0f m/s, police a %.0f m, %.0f km/h)", nom(a.e), vit, x.d < 1e8f ? x.d : -1.f, pcVitesse(v) * 3.6f);
}
void iaRouler(IaActeur& a, const IaCtx& x, Vehicle v, bool ordre) {  // il est recherche mais personne ne le suit
    iaEntrer(a, IA_A_CIRCULER, auSort(25000, 45000), x);
    a.arretT = 0, a.ordreT = x.t;
    if (ordre) {
        iaPret(a, v);
        TASK::TASK_VEHICLE_DRIVE_WANDER(a.e, v, x.car == 2 ? 22.f : 13.f, x.car == 2 ? 0x2u : 0x104087u, FALSE);
        PED::SET_PED_KEEP_TASK(a.e, TRUE);
    }
    iaDit(a, x, IA_NOMS[IA_A_CIRCULER]);
}
void iaPartir(IaActeur& a, const IaCtx& x, Vehicle v, bool ordre) {  // au volant : fuir si on le suit, sinon circuler
    a.conduitVu = true;
    if (!x.police) { iaRouler(a, x, v, ordre); return; }
    iaEntrer(a, IA_A_FUITE, 600000, x);
    a.arretT = a.semeT = a.poursuiteT = 0, a.semerEssais = 0, a.ordreT = x.t, a.cible = x.menace;
    if (ordre) iaFuiteOrdre(a, v, x);
    iaDit(a, x, IA_NOMS[IA_A_FUITE]);
}
// ---- le fuyard coince qui sort arme (27/12) ---------------------------------------------------------------------------
// Un seul tirage par fiche, au moment de quitter la voiture. Aucune arme ici : appelee aussi depuis la fibre d'affichage.
// La decision est dans la fiche, pas dans l'acteur : une chute efface l'etat de l'acteur (iaSuspendre).
void faceTirer(Fautif& f, float d, bool moi, bool armePortee, ULONGLONG t) {
    if (f.face || !cfg.fuyardArme || !cfg.crime || f.script || d > 40.f || (moi && !g_iaCfg.viseJoueur)) return;
    int chance = selonFrequence(15, 30, 50);
    if (f.armeVue || f.tirs || f.grade >= 2 || armePortee) chance += 20;
    if (f.caractere == 2) chance += 10;
    if (caTypeDe(f.e) == CA_T_TETE) chance += 10;
    const int de = static_cast<int>(auSort(0, 99));
    f.face = de < chance ? 1 : 2, f.faceT = t;
    logf("ia face-a-face : %s coince (police a %.0f m) : chance %d, tirage %d : %s", nom(f.e), d, chance, de, f.face == 1 ? "il sortira arme" : "il fuira a pied");
}
bool iaFaceAFace(IaActeur& a, Fautif* f, IaCtx& x) {  // il est dehors ; vrai : regle pour ce regard. L'arme donnee rend la main au jeu : verifier vivant() apres
    if (!f || f->face != 1) return false;
    if (!x.menace.valid() || x.d > 60.f || x.t - f->faceT > 25000 || (x.moi && !g_iaCfg.viseJoueur)) { f->face = 2; return false; }
    if (g_iaArmes >= 1 && !iaPorteArme(a)) return true;  // une arme par passage : au regard suivant
    const int avant = f->caractere;
    f->face = 3;
    if (!iaArmer(a, f, true) || !vivant(a.e)) { logf("ia face-a-face : arme refusee, il fuit a pied"); return false; }
    f->caractere = 2, x.car = 2, f->reveille = true, f->amisAppeles = true, f->vols = 3, f->fvTente = true;
    const IaC c = auSort(0, 99) < 60 ? IA_TIRER : IA_FONCER;
    if (!iaTenter(a, f, x, c) && !iaTenter(a, f, x, c == IA_TIRER ? IA_FONCER : IA_TIRER)) {
        f->caractere = avant, x.car = std::max(avant, 0), a.c = IA_RIEN;  // l'ordre n'est pas parti : un choix ordinaire suit
        logf("ia face-a-face : ordre de combat impossible, il fuit a pied");
        return false;
    }
    g_iaDecisions++;
    dire("Le suspect sort de sa voiture, une arme \xC3\xA0 la main !");
    logf("ia face-a-face : %s sort arme, police a %.0f m", nom(a.e), x.d);
    return true;
}
void iaQuitter(IaActeur& a, const IaCtx& x, Vehicle v, const char* pourquoi, IaC apres, bool vite) {
    iaEntrer(a, IA_A_QUITTER, 10000, x);
    a.auto_ = v, a.suite = apres, a.etape = 0, a.sortieForcee = vite, a.sorties = 0;
    logf("ia conduite : %s quitte sa voiture (%s), %.0f km/h, police a %.0f m", nom(a.e), pourquoi, pcVitesse(v) * 3.6f, x.d < 1e8f ? x.d : -1.f);
    Fautif* f = iaFiche(a.e);
    const bool libre = !strcmp(pourquoi, "il est gare") || !strcmp(pourquoi, "le volant est pris");
    if (f && !vite && !libre && x.police) faceTirer(*f, x.d, x.moi, iaPorteArme(a), x.t);  // toit, eau, feu : il se sauve, c'est tout
    if (x.police && x.d < 100.f && strcmp(pourquoi, "il est gare") && !(f && f->face == 1)) dire("Le suspect abandonne sa voiture et fuit \xC3\xA0 pied !");
    g_iaCompte.decisions++;
}
void iaSortir(IaActeur& a, Vehicle v, ULONGLONG t) {
    iaDebloquer(a);
    TASK::CLEAR_PED_TASKS(a.e, TRUE, FALSE);
    TASK::TASK_LEAVE_VEHICLE(a.e, v, 0, Entity{}, 0, 0);
    a.ordreT = t;
}
void iaFrein(IaActeur& a, Vehicle v, int ms) {
    if (essai(L"pc_frein") < 0) return;
    essaiDebut(L"pc_frein");
    TASK::TASK_VEHICLE_TEMP_ACTION(a.e, v, 27, ms);
    essaiFin(L"pc_frein");
}
void iaDegager(IaActeur& a, const IaCtx& x, Vehicle v) {  // la voiture est arretee : marche arriere, autre route, ou il descend
    if (a.degage >= 2) { iaQuitter(a, x, v, "arretee encore apres deux degagements", IA_RIEN, false); return; }
    iaEntrer(a, IA_A_DEGAGER, 60000, x);
    iaDit(a, x, IA_NOMS[IA_A_DEGAGER]);
    const Vector3 p = ouEst(v), av = ENTITY::GET_ENTITY_FORWARD_VECTOR(v);
    a.depart = p;
    Vehicle pres[IA_AUTOS];
    const int n = iaAutosBrut(p, 14.f, pres);
    float devant = -1.f, vDevant = 0.f;
    bool derriere = false;
    auto dos = [&](const Vector3& q) { return dist(q, p) < 10.f && (q.x - p.x) * av.x + (q.y - p.y) * av.y < -1.f; };
    for (int i = 0; i < n; i++) {
        if (pres[i] == v || !pcExiste(pres[i])) continue;
        const Vector3 q = ouEst(pres[i]);
        if (dos(q)) derriere = true;
        const float lx = q.x - p.x, ly = q.y - p.y;
        if (const float d = dist(q, p); lx * av.x + ly * av.y > 0.7f * d && (devant < 0.f || d < devant)) devant = d, vDevant = pcVitesse(pres[i]) * 3.6f;
    }
    derriere = derriere || dos(g_ici) || (x.menace.valid() && dos(x.mou));
    logf("ia conduite : %s a l'arret, voiture devant a %.1f m (%.0f km/h), police a %.0f m, roulable %d", nom(a.e), devant, vDevant, x.d < 1e8f ? x.d : -1.f, vsRoulable(v) ? 1 : 0);
    if (derriere) { a.etape = 1, a.etapeT = 0; return; }  // rien derriere lui, sinon palier 2 tout de suite
    iaPret(a, v);
    TASK::TASK_VEHICLE_DRIVE_TO_COORD(a.e, v, Vector3{p.x - av.x * 10.f, p.y - av.y * 10.f, p.z}, 6.f, 0, 0, 0x400, 2.f, -1.f);
    a.ordreT = a.etapeT = x.t;
}
void iaSuivreDegager(IaActeur& a, const IaCtx& x, Vehicle v) {
    const ULONGLONG t = x.t;
    const float fait = dist(ouEst(v), a.depart);
    if (a.etape == 9) {  // degage : il roule deux secondes, puis reprend sa route
        if (t - a.etapeT >= 2000) iaPartir(a, x, v, true);
        return;
    }
    if (fait > 5.f) {
        a.degage++;
        logf("ia conduite : degagement palier %d : %.1f m, reussi", a.etape == 2 ? 2 : 1, fait);
        a.etape = 9, a.etapeT = t;
        return;
    }
    if (a.etape == 0 && t - a.etapeT > 2500) {
        logf("ia conduite : degagement palier 1 : %.1f m, rate", fait);
        a.etape = 1, a.etapeT = 0;
    }
    if (a.etape == 1) {
        const float angle = x.menace.valid() ? std::atan2(iaUy(a, x), iaUx(a, x)) + (static_cast<float>(auSort(0, 80)) - 40.f) * 0.01745f : static_cast<float>(auSort(0, 628)) * 0.01f;
        Vector3 n;
        float cap = 0.f;
        if (route(ouEst(v), static_cast<float>(auSort(60, 90)), angle, &n, &cap) && dist(n, ouEst(v)) > 20.f) {
            iaPret(a, v);
            TASK::TASK_VEHICLE_DRIVE_TO_COORD(a.e, v, n, 30.f, 0, 0, 0, 8.f, -1.f);
            a.etape = 2, a.etapeT = a.ordreT = t;
            return;
        }
        iaQuitter(a, x, v, "bloquee, aucune route", IA_RIEN, false);
        return;
    }
    if (a.etape == 2 && t - a.etapeT > 3000) {
        logf("ia conduite : degagement palier 2 : %.1f m, rate", fait);
        iaQuitter(a, x, v, "bloquee", IA_RIEN, false);
    }
}
// Une verification a la fois, toutes les 2 s : la voiture est-elle encore bonne ? Rend la raison de la quitter, ou nul.
const char* iaEpave(IaActeur& a, Vehicle v, ULONGLONG t, bool* vite) {
    *vite = false;
    if (t - a.controleT < 2000) return nullptr;
    a.controleT = t;
    if (!vsRoulable(v)) return "elle ne roule plus";
    const int quoi = a.retourne ? 0 : a.controleN++ % 4;
    if (quoi == 0 && essai(L"ia_retournee") >= 0) {
        essaiDebut(L"ia_retournee");
        const bool oui = ENTITY::IS_ENTITY_UPSIDEDOWN(v) != FALSE;
        essaiFin(L"ia_retournee");
        a.retourne = oui ? a.retourne + 1 : 0;
        if (a.retourne >= 2) { a.retourne = 0, *vite = true; return "elle est sur le toit"; }
    } else if (quoi == 0) a.retourne = 0;
    if (quoi == 1 && essai(L"ia_eau") >= 0) {
        essaiDebut(L"ia_eau");
        const bool oui = ENTITY::IS_ENTITY_IN_WATER(v) != FALSE;
        essaiFin(L"ia_eau");
        if (oui && pcVitesse(v) < 6.f) { *vite = true; return "elle est dans l'eau"; }  // une flaque traversee vite ne compte pas
    }
    if (quoi == 2 && essai(L"ia_feu") >= 0) {
        essaiDebut(L"ia_feu");
        const bool oui = FIRE::IS_ENTITY_ON_FIRE(v) != FALSE;
        essaiFin(L"ia_feu");
        if (oui) { *vite = true; return "elle brule"; }
    }
    if (quoi == 3 && !g_iaMoteurNon && essai(L"ia_moteur") >= 0) {
        essaiDebut(L"ia_moteur");
        const float etat = VEHICLE::GET_VEHICLE_ENGINE_HEALTH(v);
        essaiFin(L"ia_moteur");
        if (g_iaMoteurLus < 3) {
            logf("ia conduite : etat du moteur lu : %.1f", etat);
            if (g_iaMoteurLus == 0 && etat <= 1.f) g_iaMoteurNon = true, logf("ia conduite : cette echelle n'est pas celle attendue, le moteur n'est plus lu");
            g_iaMoteurLus++;
        }
        if (!g_iaMoteurNon && etat < 150.f) return "le moteur lache";
    }
    return nullptr;
}
// Le passager tire sur la police par la portiere, par rafales de 4 s. Seul son propre ordre est efface ensuite.
void iaPortiere(IaActeur& a, Vehicle v, const IaCtx& x, int siege) {
    const ULONGLONG t = x.t;
    if (a.c == IA_A_PORTIERE) {
        if (t - a.portDebut < 4000 && x.menace.valid() && x.d < 80.f) return;
        a.c = IA_RIEN;
        TASK::CLEAR_PED_TASKS(a.e, TRUE, FALSE);
        iaDebloquer(a);
        a.portT = t + auSort(3000, 6000);
        if (a.tirT > a.portDebut) a.portRates = 0;
        else if (++a.portRates >= 2) a.portiereNon = true, logf("ia : %s : le tir par la portiere reste sans effet, il reste assis", nom(a.e));
        return;
    }
    if (!g_iaCfg.portiere || a.portiereNon || t < a.portT || siege < 0 || siege > 2 || x.etoiles < 2 || !x.menace.valid() || x.d < 8.f || x.d > 55.f || pcVitesse(v) < 3.f) return;
    if (essai(L"ia_tir_portiere") < 0 || essai(L"ligne_de_vue") < 0 || (x.moi && (!serviceEnCours() || !g_iaCfg.viseJoueur)) || iaIntouchable(x.menace)) return;
    if (const Complice* k = iaComplice(a.e); k && !k->descendu && dist(a.ou, k->but) < 60.f) return;  // il va descendre
    if (!WEAPON::IS_PED_ARMED(a.e, 6) && !a.arme && !iaArmer(a, nullptr, false)) return;
    essaiDebut(L"ligne_de_vue");
    const bool vue = ENTITY::HAS_ENTITY_CLEAR_LOS_TO_ENTITY(a.e, x.menace, TRUE, FALSE) != FALSE;
    essaiFin(L"ligne_de_vue");
    if (!vue) { a.portT = t + 1500; return; }
    iaEntrer(a, IA_A_PORTIERE, 4000, x);
    iaBloquer(a);
    essaiDebut(L"ia_tir_portiere");
    TASK::TASK_DRIVE_BY(a.e, x.menace, Entity{}, Vector3{0.f, 0.f, 0.f}, 60.f, 35, TRUE, 0xD31265F2);
    essaiFin(L"ia_tir_portiere");
    a.portDebut = t;
    iaDit(a, x, IA_NOMS[IA_A_PORTIERE]);
}
int iaSiegePassager(Ped e, Vehicle v) {  // 0 a 2, ou -1 si le jeu ne le place sur aucun de ces sieges
    if (essai(L"pc_siege") < 0) return -1;
    int s = -1;
    essaiDebut(L"pc_siege");
    for (int k = 0; k < 3 && s < 0; k++)
        if (VEHICLE::GET_PED_IN_VEHICLE_SEAT(v, k) == e) s = k;
    essaiFin(L"pc_siege");
    return s;
}
void iaRegarderAuto(IaActeur& a, Fautif* f, const Complice* k, IaCtx& x) {
    const ULONGLONG t = x.t;
    a.dispense = false;
    a.bougeT = t;
    const Vehicle v = PED::GET_VEHICLE_PED_IS_USING(a.e, FALSE);
    if (!pcExiste(v)) { a.dispense = true; return; }
    if (serviceEnCours() && !x.moi) {  // au volant, vous comptez jusqu'a 150 m, sirene allumee ou non
        const Ped moi = PLAYER::PLAYER_PED_ID();
        if (const float dm = dist(g_ici, a.ou); dm < 150.f && dm < x.d && moi.valid() && vivant(moi)) x.d = dm, x.menace = moi, x.mou = g_ici, x.moi = true;
    }
    x.police = x.menace.valid() && x.d < 150.f;
    const Ped cond = iaVolant(v);
    int siege = -1;
    bool volant = cond.valid() && (cond == a.e || dist(ouEst(cond), a.ou) < 0.5f);
    if (!volant) {
        siege = iaSiegePassager(a.e, v);
        if (!cond.valid() && siege < 0 && a.c != IA_VOLER) volant = true;  // de loin, le jeu ne donne pas toujours le conducteur
    }
    // ---- la voiture volee : il vient de s'asseoir ----
    if (a.c == IA_VOLER) {
        if (!volant && a.etape == 0) { a.etape = 1, a.etapeT = t; return; }
        if (!volant && t - a.etapeT < 4000) return;
        if (!volant && cond.valid()) { iaVolFini(a, f, t); iaQuitter(a, x, v, "le volant est pris", IA_RIEN, false); return; }
        if (a.occupee) g_iaOccupeeRates = 0;
        if (f) {
            f->roule = true, f->bonus++;
            f->fuiteAuto = v;
            if (x.menace.valid() && x.d < 150.f) {
                radio("Suspect en fuite en v\xC3\xA9hicule, %s. Poursuite engag\xC3\xA9" "e", versOu(g_ici, a.ou));
                dire("Le suspect a vol\xC3\xA9 une voiture : poursuite !");
            }
        }
        a.auto_ = v, a.degage = 0, a.ordresFuite = 0, a.arretT = 0;
        iaPartir(a, x, v, true);
        return;
    }
    if (!volant) {  // passager
        if (v == g_pcAuto) { a.c = IA_RIEN, a.dispense = true; return; }
        const bool chefBande = cond.valid() && vivant(cond) && iaEstCriminel(cond);
        if (chefBande || (a.c == IA_A_PORTIERE && cond.valid())) {
            iaPortiere(a, v, x, siege);
            a.dispense = a.c == IA_RIEN;  // assis a cote des siens : il n'y a rien a decider
            return;
        }
        if (k && !k->descendu) { a.dispense = true; return; }  // criminels() s'occupe de sa descente
        if (a.c == IA_A_QUITTER) {
            if (t - a.ordreT > 5000) iaSortir(a, v, t);
            return;
        }
        if (pcVitesse(v) < 3.f && !iaAutoNotre(v)) { iaQuitter(a, x, v, "personne ne la conduit pour lui", IA_RIEN, false); a.etape = 1, a.etapeT = t; iaSortir(a, v, t); return; }
        a.c = IA_RIEN, a.dispense = true;
        return;
    }
    // ---- conducteur ----
    if (iaAutoNotre(v) || v == g_apercu || (k && !k->descendu)) { a.c = IA_RIEN, a.dispense = true; return; }
    const float vit = pcVitesse(v);
    if (vit > 8.f) { if (!a.rouleT) a.rouleT = t; if (t - a.rouleT > 10000) a.degage = 0; }
    else a.rouleT = 0;
    if (vit < 3.f) { if (!a.arretT) a.arretT = t; }
    else a.arretT = 0;
    if (a.arretT) g_iaCompte.arret = std::max(g_iaCompte.arret, static_cast<float>(t - a.arretT) / 1000.f);
    a.auto_ = v;
    if (a.c < IA_A_FUITE || a.c == IA_A_PORTIERE) {
        // Tout premier regard au volant : sa conduite n'est gardee que si elle est deja la bonne (personne ne le suit, ou delit
        // de fuite : caFuite() vient de lui donner sa mission). Sinon il suit la circulation : l'ordre est donne tout de suite.
        const bool garde = !a.conduitVu && vit > 8.f && (!x.police || (f && !strcmp(f->pourquoi, "d\xC3\xA9lit de fuite")));
        a.neuf = false;
        a.ordresFuite = 0;
        iaPartir(a, x, v, !garde);
        return;
    }
    if (a.c != IA_A_QUITTER) {
        bool vite = false;
        if (const char* pourquoi = iaEpave(a, v, t, &vite)) { iaQuitter(a, x, v, pourquoi, IA_RIEN, vite); return; }
    }
    switch (a.c) {
    case IA_A_FUITE: {
        if (!x.police) {
            if (!a.semeT) a.semeT = t;
            if (t - a.semeT > 12000) {
                if (f && f->engage) {
                    iaEntrer(a, IA_A_GARER, 12000, x), a.etape = -1, a.sortieForcee = false;  // l'ordre part au regard suivant
                    iaDit(a, x, IA_NOMS[IA_A_GARER]);
                } else iaRouler(a, x, v, true);
                return;
            }
        } else a.semeT = 0;
        // (27/12 soir, regle commune avec suiviVitesses) l'ordre de fuite n'est JAMAIS redonne a une voiture qui roule : chaque
        // nouvel ordre la fait freiner. Sous 3 m/s depuis 4 s, elle est degagee, et l'ordre est redonne ensuite.
        if (a.arretT && t - a.ordreT >= 2500 && t - a.arretT >= 4000) { iaDegager(a, x, v); return; }
        if (!x.police) return;
        // seule exception : le policier qu'il fuyait n'existe plus. Sa mission est finie, elle est redonnee avant qu'il ne s'arrete
        if (a.ordresFuite > 0 && !pcExiste(a.cible) && t - a.ordreT > 3000) { iaFuiteOrdre(a, v, x); return; }
        // semer : deux etoiles, la police colle depuis 12 s
        if (x.d >= 15.f && x.d <= 90.f) { if (!a.poursuiteT) a.poursuiteT = t; }
        else a.poursuiteT = 0;
        if (x.etoiles >= 2 && a.poursuiteT && t - a.poursuiteT > 12000 && vit > 10.f && t - a.semerT > 20000) {
            const Vector3 ouV = ouEst(v);
            const float ecart = static_cast<float>(auSort(70, 110)) * 0.01745f * (auSort(0, 1) ? 1.f : -1.f);
            Vector3 n;
            float cap = 0.f;
            if (route(ouV, 110.f, std::atan2(iaUy(a, x), iaUx(a, x)) + ecart, &n, &cap) && dist(n, ouV) > 60.f && dist(n, x.mou) > 50.f && std::fabs(n.z - ouV.z) < 15.f) {
                const float vite = x.etoiles == 2 ? 33.f : x.etoiles == 3 ? 38.f : 45.f;
                a.semerEssais = 0;
                iaEntrer(a, IA_A_SEMER, 9000, x);
                iaPret(a, v);
                TASK::TASK_VEHICLE_DRIVE_TO_COORD(a.e, v, n, vite, 0, 0, 0, 12.f, -1.f);
                PED::SET_PED_KEEP_TASK(a.e, TRUE);
                a.but = n, a.ordreT = t;
                iaDit(a, x, IA_NOMS[IA_A_SEMER]);
            } else if (++a.semerEssais >= 6) a.semerEssais = 0, a.semerT = t;  // aucune rue ici : on verra plus tard
        }
        return;
    }
    case IA_A_SEMER:
        if (a.arretT && t - a.ordreT >= 2500 && t - a.arretT >= 4000) { a.semerT = t; iaDegager(a, x, v); return; }
        if (t > a.fin || dist(ouEst(v), a.but) < 20.f) a.semerT = t, iaPartir(a, x, v, true);
        return;
    case IA_A_DEGAGER: iaSuivreDegager(a, x, v); return;
    case IA_A_QUITTER:
        if (a.etape == 0) {  // il freine d'abord
            if (vit > 3.f && !a.sortieForcee && t - a.debut < 4500) {
                if (t - a.ordreT > 1400) a.ordreT = t, iaFrein(a, v, 1500);
                return;
            }
            a.etape = 1, a.etapeT = t;
            iaSortir(a, v, t);
            return;
        }
        if (t - a.etapeT > 10000) {
            if (a.sorties++ == 0 && essai(L"ia_sortie_forcee") >= 0) {  // sinon : sortie ratee, degagement, sortie ratee, sans fin
                logf("ia conduite : %s ne descend pas en 10 s : sorti d'office", nom(a.e));
                essaiDebut(L"ia_sortie_forcee");
                PED::_WARP_PED_OUT_OF_VEHICLE(a.e);
                essaiFin(L"ia_sortie_forcee");
                a.etapeT = a.ordreT = t;
                return;
            }
            a.degage = 0;
            iaDegager(a, x, v);
            return;
        }
        if (t - a.ordreT > 5000) iaSortir(a, v, t);
        return;
    case IA_A_GARER:
        if (x.menace.valid() && x.d < 100.f) { a.pose = false; iaPartir(a, x, v, true); return; }
        if (a.etape < 0) {  // une place le long de la route, devant lui
            const Vector3 ouV = ouEst(v), av = ENTITY::GET_ENTITY_FORWARD_VECTOR(v);
            Vector3 n;
            float cap = 0.f;
            if (!route(ouV, static_cast<float>(auSort(40, 80)), std::atan2(av.y, av.x), &n, &cap) || dist(n, ouV) < 12.f) { iaRouler(a, x, v, true); return; }
            n.x += av.y * 4.f, n.y -= av.x * 4.f;
            iaPret(a, v);
            TASK::TASK_VEHICLE_DRIVE_TO_COORD(a.e, v, n, 10.f, 0, 0, 786603, 4.f, -1.f);
            a.but = n, a.etape = 0, a.ordreT = t, a.fin = t + 12000;
            return;
        }
        if (a.etape == 0) {
            const float d = iaPlat(ouEst(v), a.but);
            if (d < 7.f || (d < 14.f && a.arretT)) { a.etape = 1, a.etapeT = t; iaFrein(a, v, 2500); return; }
            if (t > a.fin) iaRouler(a, x, v, true);
            return;
        }
        if (a.etape == 1) {
            if (t - a.etapeT < 2500) return;
            if (a.sortieForcee || auSort(0, 1)) { const bool crime = a.sortieForcee; a.sortieForcee = false; iaQuitter(a, x, v, "il est gare", crime ? IA_RIEN : IA_AIR, false); return; }
            a.etape = 2, a.pose = true, a.fin = t + auSort(5000, 8000);
            if (essai(L"vs_moteur") >= 0) {
                essaiDebut(L"vs_moteur");
                VEHICLE::SET_VEHICLE_ENGINE_ON(v, FALSE, TRUE, FALSE);
                essaiFin(L"vs_moteur");
            }
            if (f) f->cache = true;
            return;
        }
        if (t > a.fin) iaPartir(a, x, v, true);
        return;
    case IA_A_CIRCULER:
        if (x.police) { iaPartir(a, x, v, true); return; }
        if (a.arretT && t - a.arretT > 15000 && t - a.ordreT > 4000) { iaDegager(a, x, v); return; }  // le jeu contourne seul au bout de 9 s
        if (t > a.fin) {
            if (auSort(0, 99) < 60) {
                iaEntrer(a, IA_A_GARER, 12000, x);
                a.etape = -1, a.sortieForcee = true;  // il descend ensuite chercher autre chose a faire
                iaDit(a, x, IA_NOMS[IA_A_GARER]);
            } else a.fin = t + auSort(25000, 45000);
        }
        return;
    default: iaPartir(a, x, v, true); return;
    }
}

// ---- le regard ------------------------------------------------------------------------------------------------------
void iaSuspendre(IaActeur& a, ULONGLONG t) {  // il n'est plus a l'IA pour l'instant : aucun ordre sur lui
    iaLacher(a);
    a.c = a.suite = IA_RIEN, a.pose = false, a.enCombat = false, a.neuf = true, a.dispense = true;
    a.bougeT = t, a.rienT = 0;
}
Ped iaCibleAmie(IaActeur& a, bool* corrigeable) {  // un criminel qu'il est en train de viser
    *corrigeable = true;
    if (essai(L"ia_cible") >= 0) {
        essaiDebut(L"ia_cible");
        const Ped c = PED::GET_CURRENT_TARGET_FOR_PED(a.e);
        essaiFin(L"ia_cible");
        if (c.valid() && !(c == a.e)) {
            if (iaEstCriminel(c)) return c;
            if (g_iaGroupe && !g_iaCampNon && g_iaCfg.camp && pcExiste(c) && !PED::IS_PED_A_PLAYER(c) && PED::GET_PED_RELATIONSHIP_GROUP_HASH(c) == g_iaGroupe) return c;
            return Ped{};
        }
    }
    for (const IaActeur& o : g_ia)
        if (!(o.e == a.e) && dist(o.ou, a.ou) < 80.f && ENTITY::DOES_ENTITY_EXIST(o.e) && PED::IS_PED_IN_COMBAT(a.e, o.e)) return o.e;
    return Ped{};
}
void iaRegarder(IaActeur& a, ULONGLONG t) {
    a.vu = t;
    Fautif* f = iaFiche(a.e);
    const Complice* k = iaComplice(a.e);
    // ---- a qui on ne donne pas d'ordre ----
    const bool attroupe = a.role == IR_FOULE && g_emeute.phase == 0;
    if (!iaPeutOrdre(a.e, false) || (f && (t < f->appel || (a.role == IR_SUSPECT && niveau(*f, t) < 1))) || (a.role == IR_SUSPECT && f && !cfg.crime && !f->complice) ||
        (a.role == IR_FOU && !g_fou.sorti)) { iaSuspendre(a, t); return; }
    const bool enAuto = pcEnAuto(a.e);
    if (k && !k->descendu && !enAuto) { iaSuspendre(a, t); return; }
    if (!iaVoiture() && (enAuto || (f && (f->voleur || f->fvEtat == 1 || f->fvEtat == 2)))) { iaSuspendre(a, t); return; }
    if (!enAuto && a.c != IA_VOLER && PED::IS_PED_GETTING_INTO_A_VEHICLE(a.e)) { a.dispense = true, a.bougeT = t; return; }
    IaCtx x;
    x.t = t;
    const Vector3 ou = ouEst(a.e);
    if (dist(ou, a.ou) > 0.4f || (!enAuto && PED::IS_PED_IN_MELEE_COMBAT(a.e))) a.bougeT = t;
    a.ou = ou;
    x.menace = iaMenace(ou, &x.d);
    if (x.menace.valid()) x.mou = ouEst(x.menace);
    x.moi = x.menace.valid() && x.menace == PLAYER::PLAYER_PED_ID();
    x.seuil = iaMeute(a) ? 90.f : a.role == IR_FOU ? 60.f : 70.f;
    x.police = x.menace.valid() && x.d < x.seuil;
    x.car = f && a.role == IR_SUSPECT ? iaCaractere(*f) : 2;
    if (f && a.role == IR_SOLO && f->caractere >= 0) x.car = f->caractere;
    x.etoiles = f ? niveau(*f, t) : 1;
    if (!f && k)
        if (const Fautif* chef = fautifDe(k->chef)) x.etoiles = niveau(*chef, t);
    x.part = k && k->seul != 0;
    if (f && iaVoiture() && (f->fvEtat == 1 || f->fvEtat == 2)) f->fvEtat = 3;  // l'ancienne fuite en voiture passe la main
    if (enAuto) {
        if (a.role == IR_VOLEUR) { iaArracheFin("il est monte en voiture", t); a.dispense = true; return; }  // pas un fuyard : aucune conduite
        const IaC avant = a.c;
        const ULONGLONG ordreAvant = a.ordreT;
        iaRegarderAuto(a, f, k, x);
        if (a.c != avant || a.ordreT != ordreAvant) g_iaDecisions++;  // seul un vrai ordre compte dans le budget
        return;
    }
    // ---- il est descendu de voiture ----
    if (a.c == IA_A_QUITTER) {
        if (f) f->voleur = f->roule = false, f->volT = t;
        iaDebloquer(a);
        a.refusee = a.auto_, a.refuseeT = t, a.repos[IA_VOLER] = t + 2000, a.arretT = 0, a.neuf = false;
        const IaC s = a.suite;
        g_iaDecisions++;
        if (iaFaceAFace(a, f, x)) return;
        if (!vivant(a.e)) return;
        if (x.police ? iaTenter(a, f, x, IA_FUIR) : s != IA_RIEN && iaTenter(a, f, x, s)) return;
        iaChoisir(a, f, x);
        return;
    }
    if (a.c >= IA_A_FUITE || (a.c != IA_VOLER && (a.bloque || (f && f->voleur)))) {
        if (a.bloque) iaDebloquer(a);
        if (f) f->voleur = f->roule = false, f->volT = t;
        a.c = IA_RIEN, a.arretT = 0;
    }
    // ---- l'attroupement : personne ne reste fige, mais ni crime ni combat ----
    if (attroupe) {
        a.dispense = true, a.neuf = true, a.c = IA_RIEN;
        const float dc = dist(ou, g_emeute.centre);
        if (dc > 8.f) {
            a.pose = false;
            if (!(x.menace.valid() && x.d < 8.f) && t - a.bougeT > 1500 && t - a.ordreT > 3000 && essai(L"aller_au_point") >= 0) {
                const float angle = static_cast<float>(auSort(0, 628)) * 0.01f, r = static_cast<float>(auSort(3, 7));
                essaiDebut(L"aller_au_point");
                TASK::TASK_GO_TO_COORD_ANY_MEANS(a.e, Vector3{g_emeute.centre.x + std::cos(angle) * r, g_emeute.centre.y + std::sin(angle) * r, g_emeute.centre.z}, 1.f, Entity{}, FALSE, 0, -1.f);
                essaiFin(L"aller_au_point");
                a.ordreT = t, g_iaDecisions++;
            }
        } else if (t - a.bougeT > 1000 && t > a.fin) {
            a.pose = true, a.fin = t + auSort(6000, 10000);
            perimTourner(a.e, g_emeute.centre);
        }
        return;
    }
    const float calme = static_cast<float>(t - std::max(a.bougeT, a.tirT)) / 1000.f;
    if (!a.pose && !a.dispense && calme > g_iaCompte.calme) {
        g_iaCompte.calme = calme, g_iaCompte.quoi = IA_NOMS[a.c];
        snprintf(g_iaCompte.qui, sizeof(g_iaCompte.qui), "%s", nom(a.e));
    }
    if (a.pose) g_iaCompte.voulue = std::max(g_iaCompte.voulue, calme);  // cache derriere une voiture, braquage : comptee a part
    // ---- tir ami ----
    if (a.role != IR_VOLEUR && t - a.amiT > 2000 && PED::IS_PED_IN_COMBAT(a.e, Entity{})) {
        bool ok = false;
        if (const Ped ami = iaCibleAmie(a, &ok); ami.valid() && ok) {
            a.amiT = t, g_iaCompte.amis++, g_iaDecisions++;
            logf("ia camp : %s visait %s, corrige", nom(a.e), nom(ami));
            TASK::CLEAR_PED_TASKS(a.e, TRUE, FALSE);
            a.enCombat = false, a.neuf = false;
            if (a.role == IR_FOU) g_fou.cible = Ped{}, g_fou.cibleT = 0;
            if (a.role != IR_FOU || (x.police && f)) iaChoisir(a, f, x);
            return;
        }
    }
    // ---- le forcene : fou() le mene tant que la police est loin ----
    if (a.role == IR_FOU && !(x.police && f && cfg.crime)) {
        if (a.c != IA_RIEN) a.c = IA_RIEN, a.enCombat = false, a.relances = 0, g_fou.cibleT = 0;  // la police est partie : fou() reprend tout de suite
        a.dispense = true, a.neuf = true, a.pose = false;
        if (t - std::max(a.bougeT, a.tirT) < 700 && t - a.ordreT > 6000) a.relances = 0;
        if (t - std::max(std::max(a.bougeT, a.tirT), a.ordreT) > 3000) {
            g_iaDecisions++;
            if (a.relances++ % 2 == 0) {
                a.ordreT = t;
                g_fou.cibleT = 0;  // la cible est gardee : fou() en prend une AUTRE a son passage suivant
                if (g_iaCfg.journal) logf("ia : le forcene ne fait plus rien depuis 3 s : autre cible");
            } else {
                Vector3 but;
                iaPoint(a, 0.f, 0.f, 12.f, 20.f, &but);
                iaAller(a, but, 2.f, t);
                g_fou.cibleT = t - 8000;  // quatre secondes de marche, puis une autre cible
                if (g_iaCfg.journal) logf("ia : le forcene est bloque : il change de place");
            }
        }
        return;
    }
    a.dispense = false;
    // ---- le voleur a l'arrache, pas encore criminel : ce comportement, ou rien ----
    if (a.role == IR_VOLEUR) {
        const bool vu = x.menace.valid() && x.d < (x.moi || plEstCoequipier(x.menace) ? 12.f : 35.f);  // vous ou votre coequipier, plus pres : le vol doit pouvoir se voir
        IaR r = IS_RATE;
        const char* raison = "impossible";
        a.neuf = false;
        if (!vu && t - g_arrache.debut < 25000) {
            if (a.c == IA_RIEN) { g_iaDecisions++; r = iaTenter(a, f, x, IA_ARRACHER, g_arrache.v) ? IS_ENCOURS : IS_RATE; }
            else r = iaSuivrePied(a, f, x, &raison);
        }
        if (r == IS_ENCOURS) return;  // le vol vient peut-etre d'avoir lieu : f est perime, le regard suivant reprend
        a.c = IA_RIEN, a.dispense = true;
        iaArracheFin(vu ? "la police est la" : raison, t);
        return;
    }
    // ---- le fuyard coince : il est sorti avec une chute, ou par l'ancien chemin (ia_voiture=0) ----
    if (a.c != IA_VOLER && iaFaceAFace(a, f, x)) return;
    if (!vivant(a.e)) return;
    // ---- premier regard : ce qu'il fait deja est adopte ----
    if (a.neuf) {
        a.neuf = false;
        if (a.c == IA_RIEN && PED::IS_PED_FLEEING(a.e)) {
            iaEntrer(a, IA_FUIR, 10000, x);
            a.etape = 1, a.ordreT = t;
        } else if (a.c == IA_RIEN && PED::IS_PED_IN_COMBAT(a.e, Entity{})) {
            Ped cible;
            if (essai(L"ia_cible") >= 0) {
                essaiDebut(L"ia_cible");
                cible = PED::GET_CURRENT_TARGET_FOR_PED(a.e);
                essaiFin(L"ia_cible");
            }
            if (!pcExiste(cible)) cible = Ped{};
            // la police est la et il s'en prend a quelqu'un d'autre : il doit choisir, pas continuer
            if (!x.police || !cible.valid() || policier(cible) || cible == PLAYER::PLAYER_PED_ID()) {
                iaEntrer(a, x.police ? IA_TIRER : IA_AGRESSER, x.police ? 8000 : 10000, x);
                a.cible = cible, a.enCombat = true, a.couvert = false, a.ordreT = t;
            }
        }
        if (a.c != IA_RIEN) return;
    }
    if (a.c == IA_RIEN && f && t < f->arracheT && iaTenter(a, f, x, IA_RUE)) { g_iaDecisions++; return; }  // tombe en percutant sa victime : il repart en courant
    if (a.c == IA_RIEN) { g_iaDecisions++; iaChoisir(a, f, x); return; }
    // ---- interruptions : la police arrive, ou elle n'est plus la ----
    const bool calmeC = a.c == IA_AIR || a.c == IA_RUE || a.c == IA_CACHER || a.c == IA_REJOINDRE || iaEstCrime(a.c);
    const bool surprise = calmeC && !a.presPolice && x.menace.valid() && x.d < 35.f && ((a.c != IA_RUE && a.c != IA_REJOINDRE) || t - a.debut > 2000);
    const bool seul = (a.c == IA_TIRER || a.c == IA_FONCER || a.c == IA_FLANC) && (!x.menace.valid() || x.d > x.seuil + 20.f);
    if (surprise || seul) {
        g_iaDecisions++;
        iaChoisir(a, f, x);
        return;
    }
    const char* raison = "";
    const IaR r = iaSuivrePied(a, f, x, &raison);
    if (r == IS_ENCOURS) return;
    g_iaDecisions++;
    if (!vivant(a.e)) return;  // une arme donnee rend la main au jeu quelques images
    iaEnchainer(a, f, x, r, raison);
}

// ---- le camp des criminels : le jeu ne les fait plus se battre entre eux --------------------------------------------
// Aucune relation n'est reglee avec le joueur ni avec la police. Si la police tire moins sur eux : [police] ia_camp=0.
void iaCampSortir(IaActeur& a) {
    if (!a.camp) return;
    a.camp = false;
    if (!vivant(a.e)) return;
    if (essai(L"ia_camp_balles") > 0) ENTITY::SET_ENTITY_CAN_BE_DAMAGED_BY_RELATIONSHIP_GROUP(a.e, TRUE, g_iaGroupe);
    if (essai(L"ia_camp_entre") > 0) PED::SET_PED_RELATIONSHIP_GROUP_HASH(a.e, a.groupeAvant);
}
void iaCamp(ULONGLONG t) {
    static ULONGLONG passe = 0;
    if (t - passe < 500) return;
    passe = t;
    if (!g_iaCfg.camp || g_iaCampNon) {
        for (IaActeur& a : g_ia)
            if (a.camp) { iaCampSortir(a); a.campVu = false; return; }  // reglage coupe en jeu : ils en sortent un par un
        return;
    }
    if (g_ia.empty()) return;
    if (!g_iaGroupe) {
        if (essai(L"ia_camp_groupe") < 0 || essai(L"ia_camp_relation") < 0 || essai(L"ia_camp_entre") < 0) { g_iaCampNon = true; logf("ia camp : une fonction est bannie, pas de camp"); return; }
        const Hash voulu = hachage("pp_criminels");
        alignas(16) uint64_t s[2] = {};
        essaiDebut(L"ia_camp_groupe");
        PED::ADD_RELATIONSHIP_GROUP(static_cast<int>(voulu), reinterpret_cast<Any>(s));
        essaiFin(L"ia_camp_groupe");
        const Hash rendu = static_cast<Hash>(s[0]);
        g_iaGroupe = rendu ? rendu : voulu;
        logf("ia camp : groupe rendu par le jeu %08X, cle calculee %08X", static_cast<unsigned>(rendu), static_cast<unsigned>(voulu));
        essaiDebut(L"ia_camp_relation");
        PED::SET_RELATIONSHIP_BETWEEN_GROUPS(1, g_iaGroupe, g_iaGroupe);
        essaiFin(L"ia_camp_relation");
        return;
    }
    for (IaActeur& a : g_ia) {
        if (a.camp || a.campVu || a.role == IR_VOLEUR || (a.role == IR_FOULE && g_emeute.phase == 0) || !vivant(a.e) || policier(a.e) || PED::IS_PED_A_PLAYER(a.e) || serviceEstMoi(a.e) || arEstGarde(a.e) || pcSujetEst(a.e)) continue;
        if (const Fautif* f = iaFiche(a.e); f && f->script) continue;
        a.campVu = true;
        essaiDebut(L"ia_camp_entre");
        a.groupeAvant = PED::GET_PED_RELATIONSHIP_GROUP_HASH(a.e);
        PED::SET_PED_RELATIONSHIP_GROUP_HASH(a.e, g_iaGroupe);
        const Hash relu = PED::GET_PED_RELATIONSHIP_GROUP_HASH(a.e);
        if (relu != g_iaGroupe) PED::SET_PED_RELATIONSHIP_GROUP_HASH(a.e, a.groupeAvant);
        essaiFin(L"ia_camp_entre");
        if (relu != g_iaGroupe) {
            g_iaCampNon = true;
            logf("ia camp : le jeu ne garde pas le groupe (%08X relu au lieu de %08X) : camp abandonne pour la session", static_cast<unsigned>(relu), static_cast<unsigned>(g_iaGroupe));
            return;
        }
        a.camp = true;
        if (essai(L"ia_camp_balles") >= 0) {
            essaiDebut(L"ia_camp_balles");
            ENTITY::SET_ENTITY_CAN_BE_DAMAGED_BY_RELATIONSHIP_GROUP(a.e, FALSE, g_iaGroupe);
            essaiFin(L"ia_camp_balles");
        }
        logf("ia camp : %s entre (groupe d'avant %08X)", nom(a.e), static_cast<unsigned>(a.groupeAvant));
        return;  // un a la fois
    }
}

// ---- entree et sortie des acteurs -----------------------------------------------------------------------------------
void iaATire(Ped e, ULONGLONG t) {
    if (IaActeur* a = iaActeur(e)) a->tirT = t;
}
void iaReprendre(Ped e) {  // un autre systeme vient de lui donner un ordre : l'IA repart de ce qu'il fait
    IaActeur* a = iaActeur(e);
    if (!a) return;
    iaLacher(*a);
    a->c = a->suite = IA_RIEN, a->vu = 0, a->pose = false, a->enCombat = false, a->neuf = true;
}
void iaEnragerPlusTard(Ped p) { g_iaEnrager.push_back({p, 0}); }
// Une mission commence : les ordres de l'IA (combat, fuite) ne doivent pas continuer pendant la pause. Un conducteur ne recoit
// pas d'effacement (il freinerait) : une conduite ordinaire remplace sa fuite. Le forcene est nettoye par fou().
void iaRendreAuJeu(IaActeur& a) {
    if (!g_zoneScripteeVu() || a.role == IR_FOU || (a.c == IA_RIEN && !a.ordreT) || iaTenu(a.e)) return;
    const bool enAuto = pcEnAuto(a.e);
    if (enAuto && a.c != IA_A_PORTIERE) {
        const Vehicle v = PED::GET_VEHICLE_PED_IS_USING(a.e, FALSE);
        if (!pcExiste(v) || (a.c != IA_A_FUITE && a.c != IA_A_SEMER && a.c != IA_A_DEGAGER && a.c != IA_A_GARER)) return;
        iaPret(a, v);  // gare moteur coupe : il redemarre ; ses reactions sont rendues par iaOubli()
        TASK::TASK_VEHICLE_DRIVE_WANDER(a.e, v, 13.f, 0x104087u, FALSE);
        PED::SET_PED_KEEP_TASK(a.e, FALSE);
        return;
    }
    PED::SET_PED_KEEP_TASK(a.e, FALSE);
    TASK::CLEAR_PED_TASKS(a.e, TRUE, FALSE);
    if (!enAuto) TASK::TASK_WANDER_STANDARD(a.e, 10.f, 10);
}
void iaOubli(Ped e) {  // il n'est plus un criminel (ou il est mort) : tout lui est rendu ; ses ordres ne sont effaces qu'en zone scriptee
    size_t i = 0;
    while (i < g_ia.size() && !(g_ia[i].e == e)) i++;
    if (i == g_ia.size()) return;
    IaActeur a = g_ia[i];
    g_ia.erase(g_ia.begin() + i);
    iaLacher(a);
    if (a.role != IR_VOLEUR && g_iaMorts.size() < 60) g_iaMorts.push_back({e, GetTickCount64()});
    if (!ENTITY::DOES_ENTITY_EXIST(e)) return;
    if (vivant(e)) {
        iaRendreAuJeu(a);
        if (a.bloque && !arEstGarde(e) && !pcSujetEst(e) && !iaMenottage(e)) bloquer(e, false);
        iaCampSortir(a);
        return;
    }
    if (essai(L"pc_tueur") < 0) return;
    essaiDebut(L"pc_tueur");
    const Ped tueur = PED::GET_PED_SOURCE_OF_DEATH(e);
    essaiFin(L"pc_tueur");
    if (tueur.valid() && !(tueur == e) && iaEstCriminel(tueur)) logf("ia camp : ECHEC, %s tue par un autre criminel %s", nom(e), nom(tueur));
}
void iaFermer() {
    iaArracheFin("IA arretee", GetTickCount64());
    while (!g_ia.empty()) iaOubli(g_ia.back().e);
    g_iaMorts.clear(), g_iaEnrager.clear(), g_iaEffrayer.clear();
}
void iaRecenser(ULONGLONG t) {
    static std::vector<std::pair<Ped, IaRole>> liste;
    liste.clear();
    auto ajouter = [&](Ped e, IaRole r) {
        if (!e.valid()) return;
        for (const auto& l : liste)
            if (l.first == e) return;  // le premier role gagne
        liste.push_back({e, r});
    };
    if (g_fou.actif) ajouter(g_fou.e, IR_FOU);
    for (const Complice& c : g_complices)
        if (c.emeute) ajouter(c.e, IR_MENEUR);
    if (g_emeute.actif)
        for (const Ped p : g_emeute.foule) ajouter(p, IR_FOULE);
    for (const Complice& c : g_complices)
        if (!c.emeute && !c.gang && !c.convoi) ajouter(c.e, c.solo ? IR_SOLO : IR_COMPLICE);
    for (const Fautif& f : g_fautifs) ajouter(f.e, IR_SUSPECT);
    if (g_arrache.actif) ajouter(g_arrache.e, IR_VOLEUR);  // en dernier : fiche entre-temps, il est un suspect
    for (size_t i = g_ia.size(); i-- > 0;) {
        const Ped e = g_ia[i].e;
        IaRole r = IR_AUCUN;
        for (const auto& l : liste)
            if (l.first == e) r = l.second;
        if (r == IR_AUCUN || !vivant(e)) iaOubli(e);
        else g_ia[i].role = r;
    }
    for (const auto& l : liste) {
        if (iaActeur(l.first) || !vivant(l.first) || policier(l.first) || serviceEstMoi(l.first) || PED::IS_PED_A_PLAYER(l.first)) continue;
        IaActeur a;
        a.e = l.first, a.role = l.second;
        a.vu = t - auSort(0, 400), a.bougeT = t, a.ou = ouEst(l.first);
        g_ia.push_back(a);
    }
    for (size_t i = g_iaMorts.size(); i-- > 0;)
        if (t > g_iaMorts[i].t && t - g_iaMorts[i].t > 30000) g_iaMorts.erase(g_iaMorts.begin() + i);
}
void iaBilan(ULONGLONG t) {
    static ULONGLONG passe = 0;
    if (g_ia.empty()) { passe = t; return; }
    if (t - passe < 60000) return;
    passe = t;
    int camp = 0;
    for (const IaActeur& a : g_ia) camp += a.camp;
    IaCompte& c = g_iaCompte;
    logf("ia bilan : %d acteur(s), %d dans le camp, %d decision(s), %d rate(s), %d tir(s) ami(s) corrige(s), immobilite max %.1f s (%s, %s), voulue %.1f s (cache, braquage), voiture arretee %.1f s", static_cast<int>(g_ia.size()), camp, c.decisions, c.rates, c.amis,
         c.calme, c.qui, c.quoi, c.voulue, c.arret);
    c = IaCompte{};
}
void iaTick(ULONGLONG t) {  // a chaque balayage (150 ms)
    if (g_zoneScripteeVu()) { iaFermer(); return; }
    if (g_arrache.actif && (iaFiche(g_arrache.e) || !vivant(g_arrache.e))) g_arrache = Arrache{};
    else if (g_arrache.actif && t - g_arrache.debut > 40000) iaArracheFin("trop long", t);
    else if (g_arrache.actif && g_missionT && t - g_missionT < 20000) iaArracheFin("mission", t);  // meme avec pause_zones_scriptees=0
    iaRecenser(t);
    iaEffrayer(t);
    g_iaDecisions = g_iaRecherches = g_iaArmes = 0;
    iaCamp(t);
    static ULONGLONG enrageT = 0;
    if (!g_iaEnrager.empty() && t - enrageT >= 300) {  // avant de tenir une reference : enrager() ouvre parfois une fiche
        enrageT = t;
        IaAEnrager q = g_iaEnrager.front();
        g_iaEnrager.erase(g_iaEnrager.begin());
        if (vivant(q.e) && g_emeute.actif) {
            if (iaPeutOrdre(q.e, true)) {
                enrager(q.e, t), iaReprendre(q.e);
                g_iaArmes = 1;
            } else if (++q.essais < 15) g_iaEnrager.push_back(q);  // au sol un instant : il sera arme ensuite
        }
    }
    static std::vector<size_t> ordre;
    ordre.clear();
    for (size_t i = 0; i < g_ia.size(); i++) {
        const ULONGLONG pas = g_ia[i].c == IA_ARRACHER && g_ia[i].etape == 1 ? 150 : IA_PAS;  // il s'elance : le contact serait vu trop tard
        if (t >= g_ia[i].vu && t - g_ia[i].vu >= pas) ordre.push_back(i);
    }
    std::sort(ordre.begin(), ordre.end(), [](size_t p, size_t q) { return g_ia[p].vu < g_ia[q].vu; });
    int regards = 0;
    for (const size_t i : ordre) {
        if (regards >= 4 || g_iaDecisions >= 2) break;  // les autres passent en premier dans 150 ms
        iaRegarder(g_ia[i], t);
        regards++;
    }
    for (IaActeur& a : g_ia) {  // le controle : personne sans but
        if (a.dispense || a.c != IA_RIEN) { a.rienT = 0; continue; }
        if (!a.rienT) a.rienT = t;
        else if (t - a.rienT > 1000 && !a.sansButDit) a.sansButDit = true, logf("ia : SANS BUT %s depuis %.1f s (role %s)", nom(a.e), (t - a.rienT) / 1000.f, IA_ROLES[a.role]);
    }
    iaBilan(t);
}
// ---- l'evenement au hasard : un passant ordinaire va arracher le sac d'un autre (27/12) -------------------------------
// Appele par evenements(). Il ne devient un criminel qu'au contact (iaArracher). [police] vol_arrache=0 coupe l'evenement.
bool lancerArrache(ULONGLONG t, bool force) {
    if (!cfg.actif || !iaActif() || !g_iaCfg.crimes || !cfg.arrache || g_zoneScripteeVu() || g_recherche > 0 || evtGrosEnCours() || !g_fautifs.empty()) return false;
    static std::vector<const Vu*> bons;
    static std::vector<std::pair<Ped, Ped>> couples;
    bons.clear(), couples.clear();
    for (const Vu& v : g_vus)
        if (dist(v.ou, g_ici) < 76.f && passantOrdinaire(v)) bons.push_back(&v);
    for (const Vu* q : bons) {
        const float d = dist(q->ou, g_ici);
        if (d < 18.f || d > 60.f) continue;
        float dp = 1e9f;
        if (flicProche(q->ou, &dp).valid() && dp < 40.f) continue;  // la meme police que iaMenace(), renforts du mod compris
        for (const Vu* v : bons) {
            const float dv = dist(v->ou, q->ou);
            if (!(v->e == q->e) && dv >= 3.f && dv <= 16.f && std::fabs(v->ou.z - q->ou.z) < 2.f) couples.push_back({q->e, v->e});
        }
    }
    bons.clear();  // ces pointeurs ne valent que pour ce passage
    if (couples.empty()) {
        if (force) dire("Aucun passant ici pour un vol \xC3\xA0 l'arrach\xC3\xA9");
        return false;
    }
    const auto choisi = couples[static_cast<size_t>(auSort(0, couples.size() - 1))];
    g_arrache.actif = true, g_arrache.e = choisi.first, g_arrache.v = choisi.second, g_arrache.debut = t;
    logf("arrache : %s va s'en prendre a %s, a %.0f m de vous", nom(choisi.first), nom(choisi.second), dist(ouEst(choisi.first), g_ici));
    return true;
}
