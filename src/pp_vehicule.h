#ifndef PP_COMMUN_H
#define PP_COMMUN_H
// ---- POLICE PATROUILLE : socle commun des six modules (meme texte dans chaque fichier, seul le premier inclus compte) ----
enum PcAction : int {
    PC_AUCUNE = 0,
    // vehicule (vs)
    PC_VS_RAPPELER = 100, PC_VS_VERROU, PC_VS_GYRO, PC_VS_SIRENE, PC_VS_REMPLACER, PC_VS_PRIORITE, PC_VS_FUSIL, PC_VS_RADAR, PC_VS_RADAR_VERROU,
    // pieton (pt)
    PC_PT_HALTE = 200, PC_PT_IDENTITE, PC_PT_FOUILLE, PC_PT_ALCOOL, PC_PT_QUESTION, PC_PT_AVERTIR, PC_PT_AMENDE, PC_PT_LIBERER,
    // controle routier (ca)
    PC_CA_INTERCEPTER = 300, PC_CA_PLAQUE, PC_CA_PAPIERS, PC_CA_SORTIR, PC_CA_REMONTER, PC_CA_FOUILLE, PC_CA_ALCOOL, PC_CA_AVERTIR, PC_CA_AMENDE, PC_CA_LIBERER,
    // barrage et circulation (bg)
    PC_BG_UNITE = 400, PC_BG_CONES, PC_BG_BARRIERE, PC_BG_HERSE, PC_BG_RETIRER, PC_BG_LEVER, PC_BG_STOP, PC_BG_CIRCULEZ, PC_BG_UN_PAR_UN,
    // arrestation et renforts (ar)
    PC_AR_REDDITION = 500, PC_AR_MENOTTER, PC_AR_SUIVRE, PC_AR_EMBARQUER, PC_AR_TRANSPORT, PC_AR_LIBERER, PC_AR_PATROUILLE, PC_AR_AMBULANCE, PC_AR_ANNULER,
    // roue (rp)
    PC_RP_FIN_SERVICE = 600, PC_RP_PROFIL, PC_RP_911, PC_RP_ETOILE,
    // plus (pl) : coequipier
    PC_PL_COEQUIPIER = 700,
};
enum { PC_S_RIEN = 0, PC_S_PIETON = 1, PC_S_VEHICULE = 2 };          // genre du sujet
enum { PC_T_LIBRE = 0, PC_T_PIETON = 1, PC_T_AUTO = 2 };            // qui tient le sujet : personne, le module pieton, le module controle routier
enum { PC_R_OBEIT = 0, PC_R_FUIT = 1, PC_R_ATTAQUE = 2 };           // reaction d'un PNJ
enum : unsigned {
    PC_F_ARME = 1u, PC_F_COUTEAU = 2u, PC_F_DROGUE = 4u, PC_F_MANDAT = 8u, PC_F_PERMIS = 16u, PC_F_IVRE = 32u, PC_F_FAUX_PAPIERS = 64u,
    PC_F_NERVEUX = 128u, PC_F_VOLE = 256u, PC_F_ASSURANCE = 512u, PC_F_DEFAUT = 1024u, PC_F_VITESSE = 2048u,
};
const uint32_t PC_SC_CARNET = 0x34609DAC, PC_SC_PAIEMENT = 0xFED8352F, PC_SC_GARDE = 0x797321EB, PC_SC_IVRE = 0x3F43F172;  // menu/scenariolist.h, jamais essayes
// (27/12 soir) palette de la refonte graphique : bleu nuit, bleu police vif, or, textes legerement bleutes
const uint32_t PC_BLANC = 0xF4F7FBFF, PC_GRIS = 0xB9C4D6FF, PC_SOMBRE = 0x8492A8FF, PC_JAUNE = 0xFFC940FF, PC_VERT = 0x53E08AFF, PC_ROUGE = 0xFF6B6BFF,
               PC_BLEU = 0x2D7DFFFF, PC_FOND = 0x0A1120E4;
// Le sujet : la personne ou le vehicule dont le policier s'occupe. Tant que personne ne le tient (tenu == PC_T_LIBRE), il est
// recherche cinq fois par seconde devant le joueur ; une fois tenu par un module, il ne change plus jusqu'a pcSujetLacher().
struct PcSujet {
    int genre = PC_S_RIEN;
    Ped ped{};             // le pieton, ou le conducteur du vehicule (invalide : voiture vide)
    Vehicle veh{};         // le vehicule (invalide pour un pieton)
    int tenu = PC_T_LIBRE;
    unsigned faits = 0;    // PC_F_* deja etablis par les controles
    bool identite = false, fouille = false, fouilleAuto = false, plaque = false, alcool = false, question = false;
    bool sorti = false;    // controle routier : le conducteur est descendu
    bool menotte = false;  // la personne est gardee par le module arrestation
    bool siegePris = false;  // (27/12) vehicule dont le siege conducteur est occupe sans que le jeu donne encore le conducteur
    bool rendu = false;    // elle se rend (mains en l'air)
    int amendes = 0;       // amendes deja dressees a ce sujet
    ULONGLONG depuis = 0;  // debut de la prise en charge
    float d = 0.f;         // distance au joueur au dernier releve
};
PcSujet g_pcSujet;
ULONGLONG g_pcSujetT = 0;
Vehicle g_pcAuto{};              // la voiture de service (module vehicule) ; les autres ne font que la lire
bool g_pcSireneDite = false;     // gyrophares demandes par le module vehicule (repli si la lecture de la sirene est bannie)
int g_pcAVerser = 0;             // amendes encaissees, pas encore versees au portefeuille du personnage
int g_pcGainsService = 0;        // (26/12 nuit) amendes et primes de CE service : remis a zero a chaque prise de service, c'est le chiffre affiche
int g_pcControles = 0;           // controles faits pendant ce service
std::vector<Entity> g_pcNotres;  // tout ce que les modules ont cree (voitures, agents, objets) : jamais sujet, jamais arrete, retire a la fin
struct PcFiche { char titre[64] = ""; char l[8][112] = {}; uint32_t c[8] = {}; int n = 0; ULONGLONG fin = 0; };
PcFiche g_pcFiche;               // le panneau de droite : resultat d'un controle
struct PcBandeau { char s[160] = ""; uint32_t c = 0xFFFFFFFF; ULONGLONG fin = 0; };
PcBandeau g_pcBandeau;           // une ligne en haut au centre : l'action en cours

// ce que chaque module DOIT definir (les six fichiers)
void vsDebut(); void vsTick(ULONGLONG t); void vsDessin(); void vsFin(); bool vsAction(int code); int vsDispo(int code, const char** pourquoi);
void ptDebut(); void ptTick(ULONGLONG t); void ptDessin(); void ptFin(); bool ptAction(int code); int ptDispo(int code, const char** pourquoi);
void caDebut(); void caTick(ULONGLONG t); void caDessin(); void caFin(); bool caAction(int code); int caDispo(int code, const char** pourquoi);
void plTick(ULONGLONG t); void plFin(); bool plAction(int code); int plDispo(int code, const char** pourquoi);
void arDebut(); void arTick(ULONGLONG t); void arDessin(); void arFin(); bool arAction(int code); int arDispo(int code, const char** pourquoi);
void rpDebut(); void rpTick(ULONGLONG t); void rpDessin(); void rpFin(); bool rpAction(int code); int rpDispo(int code, const char** pourquoi);
bool arEstGarde(Ped e);   // arrestation : cette personne est menottee / gardee par le joueur
int arNombre();           // arrestation : personnes gardees en ce moment
bool rpTouche(DWORD key, BOOL avant);  // roue : appelee par touche() ; vrai si la touche est prise

Ped pcMoi() { return PLAYER::PLAYER_PED_ID(); }
bool pcEnAuto(Ped p) { return PED::IS_PED_IN_ANY_VEHICLE(p, FALSE, FALSE, FALSE) != FALSE; }
Vehicle pcAutoDe(Ped p) { return pcEnAuto(p) ? PED::GET_VEHICLE_PED_IS_USING(p, FALSE) : Vehicle{}; }
bool pcExiste(Entity e) { return e.valid() && ENTITY::DOES_ENTITY_EXIST(e) != FALSE; }
void pcNoter(Entity e) { if (e.valid()) g_pcNotres.push_back(e); }
void pcOublier(Entity e) { g_pcNotres.erase(std::remove(g_pcNotres.begin(), g_pcNotres.end(), e), g_pcNotres.end()); }
bool pcEstNotre(Entity e) { return std::find(g_pcNotres.begin(), g_pcNotres.end(), e) != g_pcNotres.end(); }
int pcFautifDe(Ped e) {  // l'id de sa fiche de suspect, 0 s'il n'en a pas
    for (const Fautif& f : g_fautifs)
        if (f.e == e) return f.id;
    return 0;
}
void pcDire(const char* fmt, ...) {  // un avis en coin, avec format ; le format est traduit
    char b[240];
    va_list a;
    va_start(a, fmt);
    vsnprintf(b, sizeof(b), T(fmt), a);
    va_end(a);
    if (cfg.avis) showNotification(b);
    logf("police : %s", b);
}
void pcParole(int ms, const char* fmt, ...) {  // une replique, en sous-titre du jeu (fibre du script) ; a defaut un avis
    char b[400];
    va_list a;
    va_start(a, fmt);
    vsnprintf(b, sizeof(b), T(fmt), a);
    va_end(a);
    logf("police : parole : %s", b);
    if (essai(L"pc_sous_titre") >= 0) {
        essaiDebut(L"pc_sous_titre");
        hudSubtitle(b, std::clamp(ms, 500, 30000));
        essaiFin(L"pc_sous_titre");
    } else if (cfg.avis) showNotification(b);
}
void pcBandeauDire(int ms, uint32_t couleur, const char* fmt, ...) {
    va_list a;
    va_start(a, fmt);
    vsnprintf(g_pcBandeau.s, sizeof(g_pcBandeau.s), T(fmt), a);
    va_end(a);
    g_pcBandeau.c = couleur, g_pcBandeau.fin = GetTickCount64() + static_cast<ULONGLONG>(std::max(ms, 0));
}
void pcFicheVider() { g_pcFiche = PcFiche{}; }
void pcFicheTitre(const char* titre, int ms) {  // ms == 0 : reste jusqu'a pcFicheVider()
    g_pcFiche = PcFiche{};
    snprintf(g_pcFiche.titre, sizeof(g_pcFiche.titre), "%s", T(titre));
    g_pcFiche.fin = ms > 0 ? GetTickCount64() + static_cast<ULONGLONG>(ms) : 0;
}
void pcFicheLigne(uint32_t couleur, const char* fmt, ...) {
    if (g_pcFiche.n >= 8) return;
    va_list a;
    va_start(a, fmt);
    vsnprintf(g_pcFiche.l[g_pcFiche.n], sizeof(g_pcFiche.l[0]), T(fmt), a);
    va_end(a);
    g_pcFiche.c[g_pcFiche.n++] = couleur;
}
void pcPrendre(Entity e) {  // le jeu ne l'efface plus et ne lui redonne plus d'ordre
    if (!pcExiste(e) || essai(L"entite_de_mission") < 0) return;
    essaiDebut(L"entite_de_mission");
    ENTITY::SET_ENTITY_AS_MISSION_ENTITY(e, TRUE, TRUE);
    essaiFin(L"entite_de_mission");
}
Entity pcVise() {  // ce que le joueur met en joue (rien s'il ne vise pas)
    if (essai(L"pc_vise") < 0) return Entity{};
    alignas(16) Entity cible{};
    essaiDebut(L"pc_vise");
    const BOOL oui = PLAYER::GET_ENTITY_PLAYER_IS_FREE_AIMING_AT(PLAYER::GET_PLAYER_INDEX(), reinterpret_cast<Any>(&cible));
    essaiFin(L"pc_vise");
    return oui && pcExiste(cible) ? cible : Entity{};
}
bool pcEstPed(Entity e) {
    if (essai(L"pc_est_personne") < 0) return false;
    essaiDebut(L"pc_est_personne");
    const bool oui = ENTITY::IS_ENTITY_A_PED(e) != FALSE;
    essaiFin(L"pc_est_personne");
    return oui;
}
bool pcEstVeh(Entity e) {
    if (essai(L"pc_est_vehicule") < 0) return false;
    essaiDebut(L"pc_est_vehicule");
    const bool oui = ENTITY::IS_ENTITY_A_VEHICLE(e) != FALSE;
    essaiFin(L"pc_est_vehicule");
    return oui;
}
Ped pcSiege(Vehicle v, int siege) {  // l'occupant d'un siege (-1 : le conducteur)
    if (!pcExiste(v)) return Ped{};
    if (essai(L"pc_siege") >= 0) {
        essaiDebut(L"pc_siege");
        const Ped p = VEHICLE::GET_PED_IN_VEHICLE_SEAT(v, siege);
        essaiFin(L"pc_siege");
        if (pcExiste(p)) return p;
        if (siege != -1) return Ped{};
        // (26/12) de loin le jeu ne donne pas toujours l'occupant du siege (3 voitures dans l'axe a 38-46 m "sans conducteur") :
        // repli sur les personnes autour du joueur qui utilisent cette voiture
    }
    if (siege != -1) return Ped{};
    // (27/12 soir) avant tout releve : le jeu a une fonction qui donne le conducteur d'une voiture. Jamais eprouvee ici : sa
    // reponse n'est prise que si cette personne est bien assise dans cette voiture.
    if (essai(L"pc_conducteur_jeu") >= 0) {
        essaiDebut(L"pc_conducteur_jeu");
        const Ped p = VEHICLE::GET_DRIVER_OF_VEHICLE(v);
        essaiFin(L"pc_conducteur_jeu");
        if (pcExiste(p) && pcAutoDe(p) == v) {
            static int dits = 0;
            if (dits < 5) dits++, logf("police : conducteur donne par la fonction du jeu (siege reste sans reponse) : %s", nom(p));
            return p;
        }
    }
    // (26/12, session de 16:37 : voitures a 0,7 m de l'axe et 32 m devant encore "sans conducteur") Les personnes "autour du
    // joueur" que donne le jeu ne vont pas assez loin. Releve de TOUS les personnages assis dans un vehicule, refait au plus
    // une fois par seconde, et consulte ici.
    static std::vector<std::pair<Vehicle, Ped>> assis;
    static ULONGLONG assisT = 0;
    if (const ULONGLONG t = GetTickCount64(); t - assisT >= 2000) {
        assisT = t;
        assis.clear();
        static Entity tous[1024];
        const int n = worldGetAll(VH_WORLD_PEDS, tous, 1024);
        for (int i = 0; i < std::min(n, 1024); i++) {
            const Ped p = tous[i];
            if (!p.valid() || !pcEnAuto(p)) continue;  // la liste vient du jeu dans cette image ; l'existence est reverifiee a l'usage
            const Vehicle w = PED::GET_VEHICLE_PED_IS_USING(p, FALSE);
            if (w.valid()) assis.push_back({w, p});
        }
    }
    // (26/12 20:30) un passager etait parfois pris pour le conducteur : ceux que le jeu place lui-meme sur un siege passager
    // (0, 1, 2) sont ecartes ; s'il ne reste personne, la voiture n'a pas de conducteur.
    Ped passagers[3];
    for (int k = 0; k < 3; k++) passagers[k] = essai(L"pc_siege") >= 0 ? VEHICLE::GET_PED_IN_VEHICLE_SEAT(v, k) : Ped{};
    for (const auto& a : assis) {
        if (!(a.first == v) || !pcExiste(a.second) || !pcEnAuto(a.second)) continue;
        if ((passagers[0].valid() && a.second == passagers[0]) || (passagers[1].valid() && a.second == passagers[1]) || (passagers[2].valid() && a.second == passagers[2])) continue;
        return a.second;
    }
    // (26/12 "la detection fait lagger") le repli par les personnes autour du joueur, refait pour CHAQUE voiture vide, est retire :
    // le releve ci-dessus contient deja ces personnes.
    return Ped{};
}
float pcVitesse(Vehicle v) {  // m/s
    if (!pcExiste(v)) return 0.f;
    if (essai(L"pc_vitesse") < 0) return VEHICLE::IS_VEHICLE_STOPPED(v) != FALSE ? 0.f : 8.f;
    essaiDebut(L"pc_vitesse");
    const float s = ENTITY::GET_ENTITY_SPEED(v);
    essaiFin(L"pc_vitesse");
    return s;
}
// (27/12 soir) La vraie plaque, celle que l'on voit sur la voiture (ViceHook la lit dans l'objet du jeu). Faux : pas encore
// d'objet plaque (voiture tout juste apparue), ou lecture impossible. "AH3  76Y" devient "AH3 76Y".
bool pcPlaqueVraie(Vehicle v, char* out, size_t n) {
    if (!n) return false;
    out[0] = 0;
    if (!pcExiste(v) || essai(L"pc_plaque") < 0) return false;
    char b[16] = "";
    essaiDebut(L"pc_plaque");
    const BOOL lue = vehiclePlateGet(v, b, 9);
    essaiFin(L"pc_plaque");
    if (!lue) return false;
    size_t k = 0;
    for (const char* s = b; *s && k + 1 < n; s++)
        if (*s != ' ' || (k > 0 && out[k - 1] != ' ')) out[k++] = *s;
    while (k > 0 && out[k - 1] == ' ') k--;
    out[k] = 0;
    return k > 0;
}
bool pcSireneAllumee(Vehicle v) {
    if (!pcExiste(v)) return false;
    if (essai(L"pc_sirene_lue") < 0) return g_pcSireneDite;
    essaiDebut(L"pc_sirene_lue");
    const bool oui = VEHICLE::IS_VEHICLE_SIREN_ON(v) != FALSE;
    essaiFin(L"pc_sirene_lue");
    return oui;
}
int pcVehicules(Vehicle* out, int cap) {  // toutes les voitures connues du jeu ; 0 si la fonction manque
    if (essai(L"pc_monde") < 0) return 0;
    essaiDebut(L"pc_monde");
    const int n = worldGetAll(VH_WORLD_VEHICLES, out, cap);
    essaiFin(L"pc_monde");
    return n > 0 ? std::min(n, cap) : 0;
}
void pcVehiculesPres(const Vector3& centre, float rayon, std::vector<Vehicle>& out) {
    out.clear();
    // (28/12, RETOUR DU JOUEUR : "il y a des micro-lags quand j'active les gyrophares, sans doute la detection de
    // vehicule") CONSTAT dans le code : gyrophares allumes, cette liste etait refaite ENTIEREMENT toutes les 200 ms par la
    // detection et toutes les 300 ms par le trafic qui se range : jusqu'a 700 voitures, deux questions au jeu pour
    // chacune (existe ? ou ?), soit jusqu'a 1400 questions par passage et 8 passages par seconde. Maintenant le releve
    // complet (voiture + position) est fait AU PLUS une fois toutes les 400 ms et PARTAGE par tous ceux qui le demandent ;
    // entre deux, on ne redemande au jeu que les quelques voitures retenues dans le rayon (existe encore ? ou exactement ?).
    static Vehicle tous[700];  // (22/12) 700 : la capacite du jeu (300 en laissait de cote en ville)
    static Vector3 ou[700];
    static int n = 0;
    static ULONGLONG releveT = 0;
    const ULONGLONG tR = GetTickCount64();
    const bool neuf = !releveT || tR - releveT >= 400;
    if (neuf) {
        releveT = tR;
        const int lu = pcVehicules(tous, 700);
        n = 0;
        for (int i = 0; i < lu; i++)
            if (pcExiste(tous[i])) tous[n] = tous[i], ou[n] = ouEst(tous[i]), n++;
        if (lu <= 0) n = -1;  // la fonction manque : repli plus bas
    }
    for (int i = 0; i < n; i++) {
        if (dist(ou[i], centre) > rayon + (neuf ? 0.f : 12.f)) continue;  // releve ancien : marge, la voiture a pu avancer
        if (!neuf && (!pcExiste(tous[i]) || dist(ouEst(tous[i]), centre) > rayon)) continue;
        out.push_back(tous[i]);
    }
    if (n >= 0) return;
    std::vector<Ped> pres;  // repli : les voitures des personnes autour du joueur
    pietons(pcMoi(), pres);
    for (const Ped p : pres) {
        if (!pcExiste(p) || !pcEnAuto(p)) continue;
        const Vehicle v = PED::GET_VEHICLE_PED_IS_USING(p, FALSE);
        if (pcExiste(v) && dist(ouEst(v), centre) <= rayon && std::find(out.begin(), out.end(), v) == out.end()) out.push_back(v);
    }
}
// Arreter une voiture conduite par un PNJ : a redonner toutes les secondes tant qu'elle doit rester la. DUR : la vitesse est
// aussi mise a zero (quand les ordres seuls ne l'arretent pas). Le conducteur doit avoir ete bloque (bloquer(cond, true)).
void pcStopper(Ped cond, Vehicle v, bool dur) {
    if (!pcExiste(v)) return;
    if (essai(L"pc_halte") >= 0) {
        essaiDebut(L"pc_halte");
        VEHICLE::BRING_VEHICLE_TO_HALT(v, 5.f, 4, FALSE, FALSE);
        essaiFin(L"pc_halte");
    }
    if (cond.valid() && vivant(cond) && essai(L"pc_frein") >= 0) {
        essaiDebut(L"pc_frein");
        TASK::TASK_VEHICLE_TEMP_ACTION(cond, v, 27, 2500);
        essaiFin(L"pc_frein");
    }
    if (dur && essai(L"pc_vitesse_nulle") >= 0) {
        essaiDebut(L"pc_vitesse_nulle");
        VEHICLE::SET_VEHICLE_FORWARD_SPEED(v, 0.f, FALSE);
        essaiFin(L"pc_vitesse_nulle");
    }
}
// (27/12 soir) Frein a main de la voiture retenue pour un controle : une seule a la fois. pcRepartir(), par ou passent toutes
// les fins de controle, le desserre.
Vehicle g_pcFrein{};
void pcFreinMain(Vehicle v, bool serrer) {
    if (serrer == (g_pcFrein == v)) return;  // deja serre, ou pas serre par nous
    if (essai(L"pc_frein_main") < 0) return;
    if (serrer && g_pcFrein.valid()) pcFreinMain(g_pcFrein, false);  // une autre l'etait encore
    if (pcExiste(v)) {
        essaiDebut(L"pc_frein_main");
        VEHICLE::SET_VEHICLE_HANDBRAKE(v, serrer ? TRUE : FALSE);
        essaiFin(L"pc_frein_main");
        logf("controle routier : frein a main %s", serrer ? "serre" : "desserre");
    }
    g_pcFrein = serrer ? v : Vehicle{};
}
void pcRepartir(Ped cond, Vehicle v) {  // la voiture arretee reprend sa route au hasard
    if (!pcExiste(v)) return;
    if (g_pcFrein.valid() && g_pcFrein == v) pcFreinMain(v, false);
    if (essai(L"pc_halte") > 0 && essai(L"pc_halte_fin") >= 0) {
        essaiDebut(L"pc_halte_fin");
        VEHICLE::STOP_BRINGING_VEHICLE_TO_HALT(v);
        essaiFin(L"pc_halte_fin");
    }
    if (cond.valid() && vivant(cond) && pcAutoDe(cond) == v) {
        bloquer(cond, false);
        TASK::CLEAR_PED_TASKS(cond, TRUE, FALSE);
        TASK::TASK_VEHICLE_DRIVE_WANDER(cond, v, 11.f, 786603, FALSE);
    }
}
// (27/12, demande du joueur : "des animations pour le coffre, la fouille, la palpation, l'alcool, des choses qui rendent
// vivant le controle") Le policier joue un geste du jeu pendant le controle minute : penche sur une etagere basse
// (coffre), inspection (palpation), appareil tendu (ethylotest), carnet (papiers). Clips des scenarios d'ambiance du jeu,
// joues comme le fait ViceMenu (docs\research\animation-clips.md de ViceHook). Essai protege pc_anim ; [policier]
// animations=0 coupe. Le geste s'arrete a la fin du controle, si le controle est rompu, ou si vous etes blesse.
uint32_t pcJoaat(const char* s) {
    uint32_t h = 0;
    for (; *s; s++) {
        const char c = (*s >= 'A' && *s <= 'Z') ? static_cast<char>(*s + 32) : *s;
        h += static_cast<uint8_t>(c), h += h << 10, h ^= h >> 6;
    }
    h += h << 3, h ^= h >> 11, h += h << 15;
    return h;
}
struct PcAnim { Ped e; int dict = 0, clip = 0, vie = 0; ULONGLONG finT = 0; } g_pcAnim;
void pcAnimFin(const char* raison) {
    if (!g_pcAnim.dict) return;
    if (pcExiste(g_pcAnim.e)) TASK::STOP_ANIM_TASK(g_pcAnim.e, g_pcAnim.dict, g_pcAnim.clip, 1.f);
    STREAMING::REMOVE_ANIM_DICT(g_pcAnim.dict);
    logf("police : geste termine (%s)", raison);
    g_pcAnim = PcAnim{};
}
void pcAnimer(const char* quoi, int ms) {  // fibre du script : peut rendre la main au jeu une demi-seconde
    if (!GetPrivateProfileIntW(L"policier", L"animations", 1, g_ini.c_str()) || essai(L"pc_anim") < 0) return;
    const Ped moi = pcMoi();
    if (!vivant(moi) || pcEnAuto(moi)) return;
    pcAnimFin("un autre geste commence");
    const char* sexe = PED::IS_PED_MALE(moi) ? "male_a" : "female_a";
    const char* base = !strcmp(quoi, "coffre") ? "browse@lowshelf" : !strcmp(quoi, "palpation") ? "inspect" : !strcmp(quoi, "alcool") ? "cellphone@payterminal" : "write@notebook";
    const bool carnet = !strcmp(base, "write@notebook");
    char dict[160];
    snprintf(dict, sizeof(dict), "ambient@scenarios@stand@%s@%s@average@idles@idle_%s", base, sexe, carnet ? "lo" : "med");
    const char* clip = carnet ? "idle_a_notepad" : "idle_d";
    const int d = static_cast<int>(pcJoaat(dict)), c = static_cast<int>(pcJoaat(clip));
    essaiDebut(L"pc_anim");
    STREAMING::REQUEST_ANIM_DICT(d);
    for (int k = 0; k < 10 && !STREAMING::HAS_ANIM_DICT_LOADED(d); k++) WAIT(50);
    if (!STREAMING::HAS_ANIM_DICT_LOADED(d)) {
        essaiFin(L"pc_anim");
        logf("police : geste %s : le jeu n'a pas charge %s", quoi, dict);
        return;
    }
    alignas(16) uint8_t b[0x100] = {};
    auto put = [&](int at, const void* v, size_t n) { memcpy(b + 8 + at, v, n); };
    const uint32_t ids[] = {static_cast<uint32_t>(d), static_cast<uint32_t>(c)};
    const float one = 1.f, blend = 0.125f, minusOne = -1.f;
    const int32_t forever = -1;
    const uint64_t flags[] = {1u, 1, 0x8000};  // en boucle : arrete par pcAnimFin
    put(0, ids, 8), put(12, &one, 4), put(16, &one, 4), put(24, &blend, 4), put(28, &blend, 4), put(32, &forever, 4);
    put(48, flags, 24), put(72, &minusOne, 4);
    TASK::CLEAR_PED_TASKS(moi, TRUE, FALSE);
    TASK::PLAY_ENTITY_SCRIPTED_ANIM(moi, reinterpret_cast<Any>(b));
    essaiFin(L"pc_anim");
    g_pcAnim.e = moi, g_pcAnim.dict = d, g_pcAnim.clip = c, g_pcAnim.vie = ENTITY::GET_ENTITY_HEALTH(moi), g_pcAnim.finT = GetTickCount64() + static_cast<ULONGLONG>(ms);
    logf("police : geste %s : %s / %s, %d ms", quoi, dict, clip, ms);
}
void pcAnimVeille(ULONGLONG t) {
    if (!g_pcAnim.dict) return;
    const Ped moi = pcMoi();
    if (!(moi == g_pcAnim.e) || !vivant(moi)) pcAnimFin("vous n'etes plus ce personnage");
    else if (t >= g_pcAnim.finT) pcAnimFin("fin du controle");
    else if (g_pcSujet.tenu == PC_T_LIBRE) pcAnimFin("controle rompu");
    else if (ENTITY::GET_ENTITY_HEALTH(moi) < g_pcAnim.vie) pcAnimFin("vous etes blesse");
}
// (27/12, idees reprises de la lecture du script "Nosee Flash to Pass" telecharge par le joueur ; rien n'en est copie,
// seulement les fonctions du jeu dont il se sert)
// 1. La personne controlee dit une replique du jeu. Une voix qui n'a pas la replique reste muette : on en essaie plusieurs.
bool pcVoix(Ped e, std::initializer_list<const char*> lignes) {
    if (!vivant(e) || essai(L"pc_voix") < 0 || !GetPrivateProfileIntW(L"policier", L"voix", 1, g_ini.c_str())) return false;
    if (AUDIO::IS_ANY_SPEECH_PLAYING(e)) return false;
    for (const char* l : lignes) {
        alignas(16) uint8_t b[96] = {};
        const uint32_t contexte = pcJoaat(l), genre = 0x3CA9FB81u;
        memcpy(b + 16, &contexte, 4), memcpy(b + 28, &genre, 4);
        essaiDebut(L"pc_voix");
        const bool dit = AUDIO::PLAY_PED_AMBIENT_SPEECH_NATIVE(e, reinterpret_cast<Any>(b)) != FALSE;
        essaiFin(L"pc_voix");
        if (dit) { logf("police : %s dit \"%s\"", nom(e), l); return true; }
    }
    logf("police : %s n'a aucune des repliques demandees", nom(e));
    return false;
}
// 2. Le conducteur baisse sa vitre pendant le controle, et la remonte quand il repart.
Vehicle g_pcVitre{};
void pcVitre(Vehicle v, bool baisser) {
    if (essai(L"pc_vitre") < 0) return;
    if (baisser) {
        if (!pcExiste(v) || g_pcVitre == v) return;
        essaiDebut(L"pc_vitre");
        VEHICLE::ROLL_DOWN_WINDOW(v, 0);
        essaiFin(L"pc_vitre");
        g_pcVitre = v;
        logf("controle routier : vitre du conducteur baissee");
    } else if (g_pcVitre.valid()) {
        if (pcExiste(g_pcVitre)) {
            essaiDebut(L"pc_vitre");
            VEHICLE::ROLL_UP_WINDOW(g_pcVitre, 0);
            essaiFin(L"pc_vitre");
            logf("controle routier : vitre du conducteur remontee");
        }
        g_pcVitre = Vehicle{};
    }
}
// 3. Sirene allumee, les pietons qui sont sur la route devant votre voiture reculent sur le cote le plus proche.
void pcPietonsSEcartent(ULONGLONG t) {
    static ULONGLONG passeT = 0;
    static std::vector<std::pair<Ped, ULONGLONG>> faits;
    if (t - passeT < 500) return;
    passeT = t;
    if (!GetPrivateProfileIntW(L"policier", L"pietons_s_ecartent", 1, g_ini.c_str()) || essai(L"pc_ecart") < 0) return;
    const Ped moi = pcMoi();
    if (!vivant(moi) || !pcEnAuto(moi)) return;
    const Vehicle v = PED::GET_VEHICLE_PED_IS_USING(moi, FALSE);
    if (!pcExiste(v) || !pcSireneAllumee(v)) return;
    const float vit = ENTITY::GET_ENTITY_SPEED(v);
    if (vit < 3.f) return;
    const Vector3 ici = ouEst(v), av = ENTITY::GET_ENTITY_FORWARD_VECTOR(v);
    const float loin = std::clamp(vit * 2.5f, 12.f, 40.f);
    faits.erase(std::remove_if(faits.begin(), faits.end(), [t](const auto& f) { return t >= f.second; }), faits.end());
    static Entity tous[1024];
    const int n = std::min(worldGetAll(VH_WORLD_PEDS, tous, 1024), 1024);
    int ordres = 0;
    for (int i = 0; i < n && ordres < 3; i++) {
        const Ped p = tous[i];
        if (!p.valid() || p == moi) continue;
        const Vector3 o = ouEst(p);
        const float dx = o.x - ici.x, dy = o.y - ici.y;
        const float devant = dx * av.x + dy * av.y, cote = dx * av.y - dy * av.x;  // metres devant, metres a droite
        if (devant < 3.f || devant > loin || fabsf(cote) > 2.8f || fabsf(o.z - ici.z) > 3.f) continue;
        if (!vivant(p) || pcEnAuto(p) || policier(p) || occupe(p) || pcSujetEst(p) || arEstGarde(p)) continue;
        if (ENTITY::IS_ENTITY_A_MISSION_ENTITY(p) || PED::IS_PED_IN_COMBAT(p, Entity{}) || PED::IS_PED_FLEEING(p) || PED::IS_PED_RAGDOLL(p)) continue;
        if (std::any_of(faits.begin(), faits.end(), [p](const auto& f) { return f.first == p; })) continue;
        const float sens = cote >= 0.f ? 1.f : -1.f, pas = 5.f - fabsf(cote);
        const Vector3 but{o.x + av.y * pas * sens, o.y - av.x * pas * sens, o.z};
        essaiDebut(L"pc_ecart");
        TASK::TASK_GO_TO_COORD_ANY_MEANS(p, but, 2.f, Entity{}, FALSE, 0, 0.f);
        essaiFin(L"pc_ecart");
        faits.emplace_back(p, t + 4000);
        ordres++;
        logf("police : pieton a %.0f m devant votre voiture, sirene allumee : il recule de %.1f m vers la %s", static_cast<double>(devant), static_cast<double>(pas), sens > 0 ? "droite" : "gauche");
    }
}
void pcFiger(Ped e, Ped devant) {  // un pieton s'arrete, reste la et ne reagit plus a ce qui l'entoure
    if (!vivant(e)) return;
    bloquer(e, true);
    TASK::CLEAR_PED_TASKS(e, TRUE, FALSE);
    if (essai(L"pc_immobile") >= 0) {
        essaiDebut(L"pc_immobile");
        TASK::TASK_STAND_STILL(e, -1);
        essaiFin(L"pc_immobile");
    } else mainsEnLair(e, devant);
}
void pcLiberer(Ped e) {  // il retrouve ses reactions et repart a pied
    if (!vivant(e)) return;
    bloquer(e, false);
    TASK::CLEAR_PED_TASKS(e, TRUE, FALSE);
    if (!pcEnAuto(e)) TASK::TASK_WANDER_STANDARD(e, 10.f, 10);
    relacher(e);
}
void pcScenario(Ped p, uint32_t sc, const Vector3& vers, const wchar_t* cle) {  // un scenario jamais essaye, sous sa propre cle
    if (!vivant(p) || essai(cle) < 0) return;
    essaiDebut(cle);
    scenario(p, sc, vers);
    essaiFin(cle);
}
// Le PNJ devient un suspect recherche du systeme justice, tout de suite (la police du jeu est envoyee). 0 si le mod est coupe.
int pcSuspect(Ped e, const char* motif, int grade) {  // MOTIF : une chaine litterale ; grade 1 sans arme, 2 arme, 3 a tire
    if (!cfg.actif || !vivant(e)) return 0;
    for (Fautif& f : g_fautifs)
        if (f.e == e) {
            if (grade > f.grade) f.grade = grade;
            return f.id;
        }
    const Fautif* f = creer(e, motif, grade, GetTickCount64(), "vous (policier)");
    return f ? f->id : 0;
}
// Il sort une arme et s'en prend au policier. Un passant du jeu ne garde pas une arme : il est remplace par son double arme,
// donc LA POIGNEE CHANGE : utilisez la valeur rendue. Peut rendre la main au jeu quelques images (fibre du script seulement).
Ped pcBraquer(Ped e, const char* motif) {
    if (!vivant(e)) return Ped{};
    Ped qui = e;
    if (!WEAPON::IS_PED_ARMED(e, 6) && !pcEnAuto(e)) {
        const bool sujet = g_pcSujet.ped == e;
        const Ped neuf = doubleArme(e, ARME_PISTOLET, true);  // (23/12) arme donnee au personnage lui-meme, jamais de double
        if (neuf.valid() && !(neuf == e)) {
            qui = neuf;
            relacher(neuf);
            if (sujet) g_pcSujet.ped = neuf;
        }
    }
    bloquer(qui, false);
    armerPourTuer(qui, false);
    combattre(qui, pcMoi());
    PED::SET_PED_KEEP_TASK(qui, TRUE);
    const int id = pcSuspect(qui, motif, 2);
    logf("police : %s vous braque (%s), fiche %d", nom(qui), motif, id);
    return qui;
}
void pcFuir(Ped e, const char* motif) {  // il s'enfuit a pied et devient suspect
    if (!vivant(e)) return;
    bloquer(e, false);
    TASK::CLEAR_PED_TASKS(e, TRUE, FALSE);
    if (essai(L"fuir_personne") >= 0) {
        essaiDebut(L"fuir_personne");
        TASK::TASK_FLEE_PED(e, pcMoi(), 4, 0);
        essaiFin(L"fuir_personne");
        PED::SET_PED_KEEP_TASK(e, TRUE);
    } else TASK::TASK_WANDER_STANDARD(e, 10.f, 10);
    const int id = pcSuspect(e, motif, 1);
    logf("police : %s s'enfuit (%s), fiche %d", nom(e), motif, id);
}
void pcTenirRendu(Ped e, ULONGLONG t) {  // suspect du systeme justice tenu par le joueur : la police ne tire plus, et ne l'embarque pas a votre place
    for (Fautif& f : g_fautifs)
        if (f.e == e) f.rendu = true, f.renduT = t, f.mainsT = t;
}
void pcArret(Ped e, ULONGLONG t) {  // une arrestation au profil ; sa fiche de suspect est close "interpelle"
    g_profil.arrets++;
    carXp(CAR_XP_ARRET, "arrestation");
    profilEcrire();
    if (g_arretes.size() > 60) g_arretes.erase(g_arretes.begin(), g_arretes.begin() + 30);
    if (std::find(g_arretes.begin(), g_arretes.end(), e) == g_arretes.end()) g_arretes.push_back(e);
    for (size_t i = g_fautifs.size(); i-- > 0;)
        if (g_fautifs[i].e == e) finir(i, "interpelle", t);
    logf("police : arrestation de %s (%d au profil)", pcExiste(e) ? nom(e) : "?", g_profil.arrets);
}
void pcAVerserEcrire() {
    wchar_t b[16];
    swprintf(b, 16, L"%d", g_pcAVerser);
    WritePrivateProfileStringW(L"carriere", L"a_verser", b, g_car.c_str());
}
void pcEncaisser(int montant) {  // une amende payee : profil, et somme a verser au personnage en fin de service
    montant = carGain(montant);  // (28/12) la paie du grade
    carXp(CAR_XP_AMENDE, "amende");
    g_profil.argent += montant, g_profil.amendes++;
    profilEcrire();
    g_pcAVerser += montant, g_pcGainsService += montant;
    pcAVerserEcrire();
    logf("police : amende de %d $ encaissee (%d amende(s), %d $ au profil, %d $ a verser)", montant, g_profil.amendes, g_profil.argent, g_pcAVerser);
}
// (26/12, demande du joueur) Prime d'arrestation : un suspect menotte puis emmene par le transport rapporte 2500 $. Elle
// s'ajoute a la somme a verser, mise dans le portefeuille de votre personnage a la fin du service, comme les amendes.
const int PC_PRIME_ARRESTATION = 2500;
void pcPrime(int montant, const char* qui) {
    montant = carGain(montant);  // (28/12) la paie du grade
    g_profil.argent += montant;
    profilEcrire();
    g_pcAVerser += montant, g_pcGainsService += montant;
    pcAVerserEcrire();
    pcDire("Prime d'arrestation : %d $", montant);
    logf("police : prime d'arrestation de %d $ pour %s (%d $ au profil, %d $ a verser)", montant, qui, g_profil.argent, g_pcAVerser);
}
// (28/12, demande du joueur) "Il faut une prime lorsqu'on tue un criminel : 1 etoile 50 $, 2 150 $, 3 500 $, 4 1000 $,
// 5 1500 $, 6 2000 $. Uniquement en mode policier." Versee a la cloture de l'affaire d'un suspect MORT, en service, s'il a
// ete blesse par vous (votre personnage ou votre voiture de service) : un suspect abattu par la police du jeu ne rapporte
// rien. Les etoiles comptees sont le plus grand nombre qu'il a porte. Meme caisse que les amendes et la prime d'arrestation.
void pcPrimeNeutralise(Ped e, int etoiles) {
    if (!serviceEnCours() || etoiles < 1 || !pcExiste(e)) return;
    const Ped moi = PLAYER::PLAYER_PED_ID();
    bool parVous = moi.valid() && ENTITY::HAS_ENTITY_BEEN_DAMAGED_BY_ENTITY(e, moi, TRUE, TRUE) != FALSE;
    if (!parVous && pcExiste(g_pcAuto)) parVous = ENTITY::HAS_ENTITY_BEEN_DAMAGED_BY_ENTITY(e, g_pcAuto, TRUE, TRUE) != FALSE;
    if (!parVous) { logf("police : pas de prime pour %s (%d etoile(s)) : il n'a pas ete touche par vous", nom(e), etoiles); return; }
    const int n = std::min(etoiles, 6), montant = carGain(CAR_PRIME_TUE[n]);
    g_profil.tues++;
    carXp(CAR_XP_TUE[n], "criminel neutralise");
    g_profil.argent += montant;
    profilEcrire();
    g_pcAVerser += montant, g_pcGainsService += montant;
    pcAVerserEcrire();
    pcDire("Prime : suspect neutralis\xC3\xA9 (%d \xC3\xA9toile(s)) : %d $", n, montant);
    logf("police : prime de %d $ pour %s neutralise (%d etoile(s)) ; %d $ au profil, %d $ a verser", montant, nom(e), n, g_profil.argent, g_pcAVerser);
}
void pcVerser() {  // apres le retour au personnage du joueur : les amendes vont dans son portefeuille
    if (g_pcAVerser <= 0 || essai(L"pc_argent") < 0) return;
    essaiDebut(L"pc_argent");
    const BOOL ok = moneyAdd(VH_MONEY_WALLET, g_pcAVerser);
    essaiFin(L"pc_argent");
    logf("police : versement de %d $ : %s", g_pcAVerser, ok ? "fait" : "refuse par le jeu");
    if (!ok) return;
    pcDire("Amendes et primes vers\xC3\xA9" "es dans votre portefeuille : %d $", g_pcAVerser);
    g_pcAVerser = 0;
    pcAVerserEcrire();
}
// Ce qui est vrai pour cette personne / ce vehicule, tire une fois pour toutes (le meme PNJ repond toujours pareil).
// Les controles ne font que le reveler dans g_pcSujet.faits.
unsigned pcVerite(Ped e, Vehicle v) {
    unsigned f = 0;
    if (e.valid()) {
        if (pcExiste(e) && WEAPON::IS_PED_ARMED(e, 6)) f |= PC_F_ARME;
        // l'arme qu'il porte sans l'avoir en main (le jeu arme certains passants) : la palpation doit la trouver
        if (pcExiste(e) && !(f & PC_F_ARME) && essai(L"pc_arme_portee") >= 0) {
            essaiDebut(L"pc_arme_portee");
            const Hash arme = WEAPON::GET_BEST_PED_WEAPON(e, FALSE, FALSE);
            essaiFin(L"pc_arme_portee");
            static int dits = 0;
            if (dits < 12) dits++, logf("police : arme portee par %s : %08X", nom(e), static_cast<unsigned>(arme));
            if (arme != 0 && arme != hachage("weapon_unarmed")) f |= PC_F_ARME;
        }
        if (hasard(e, e, 101) < 5u) f |= PC_F_ARME;
        if (hasard(e, e, 102) < 6u) f |= PC_F_COUTEAU;
        if (hasard(e, e, 103) < 10u) f |= PC_F_DROGUE;
        if (hasard(e, e, 104) < 5u) f |= PC_F_MANDAT;
        if (hasard(e, e, 105) < 8u) f |= PC_F_PERMIS;
        if (hasard(e, e, 106) < 7u) f |= PC_F_IVRE;
        if (hasard(e, e, 107) < 4u) f |= PC_F_FAUX_PAPIERS;
        if (caIvreForce(e)) f |= PC_F_IVRE;  // (27/12) conducteur de type ivre : l'ethylotest, l'amende et l'attitude suivent
    }
    if (v.valid()) {
        if (hasard(v, v, 111) < 5u) f |= PC_F_VOLE;
        if (hasard(v, v, 112) < 8u) f |= PC_F_ASSURANCE;
        if (hasard(v, v, 113) < 10u) f |= PC_F_DEFAUT;
    }
    const bool lourd = (f & (PC_F_ARME | PC_F_COUTEAU | PC_F_DROGUE | PC_F_MANDAT | PC_F_VOLE)) != 0;
    if (e.valid() && hasard(e, e, 108) < (lourd ? 70u : 8u)) f |= PC_F_NERVEUX;
    return f;
}
bool pcGrave(unsigned faits) { return (faits & (PC_F_ARME | PC_F_MANDAT | PC_F_VOLE)) != 0; }  // au-dela de l'amende : arrestation
int pcMontant(unsigned faits) {  // l'amende pour les faits etablis : de 25 a 5000 $ (22/12), les plus graves au plus cher
    int m = 0;
    if (faits & PC_F_DEFAUT) m += 50;
    if (faits & PC_F_VITESSE) m += 150;
    if (faits & PC_F_ASSURANCE) m += 250;
    if (faits & PC_F_COUTEAU) m += 300;
    if (faits & PC_F_PERMIS) m += 500;
    if (faits & PC_F_IVRE) m += 750;
    if (faits & PC_F_FAUX_PAPIERS) m += 1000;
    if (faits & PC_F_DROGUE) m += 1500;
    if (faits & PC_F_MANDAT) m += 2000;
    if (faits & PC_F_ARME) m += 2500;
    if (faits & PC_F_VOLE) m += 3000;
    return std::clamp(m, 25, 5000);
}
const char* pcFaitNom(unsigned bit) {  // en francais ; a passer a T() ou a un "%s" apres T()
    switch (bit) {
    case PC_F_ARME: return "arme \xC3\xA0 feu";
    case PC_F_COUTEAU: return "couteau";
    case PC_F_DROGUE: return "stup\xC3\xA9" "fiants";
    case PC_F_MANDAT: return "mandat d'arr\xC3\xAAt";
    case PC_F_PERMIS: return "permis invalide";
    case PC_F_IVRE: return "ivresse";
    case PC_F_FAUX_PAPIERS: return "faux papiers";
    case PC_F_NERVEUX: return "nervosit\xC3\xA9";
    case PC_F_VOLE: return "v\xC3\xA9hicule vol\xC3\xA9";
    case PC_F_ASSURANCE: return "d\xC3\xA9" "faut d'assurance";
    case PC_F_DEFAUT: return "\xC3\xA9quipement d\xC3\xA9" "fectueux";
    case PC_F_VITESSE: return "exc\xC3\xA8s de vitesse";
    }
    return "";
}
// Sa reaction a un moment donne (SEL : 121 a l'ordre d'arret, 122 a la fouille, 124 aux menottes, 125 a l'ordre de descendre).
int pcReaction(Ped e, unsigned verite, unsigned sel) {
    const unsigned h = hasard(e, e, sel);
    const bool lourd = (verite & (PC_F_ARME | PC_F_MANDAT | PC_F_VOLE | PC_F_DROGUE)) != 0;
    const unsigned attaque = (verite & PC_F_ARME) ? 30u : lourd ? 12u : 4u;
    const unsigned fuite = lourd ? 25u : 6u;
    return h < attaque ? PC_R_ATTAQUE : h < attaque + fuite ? PC_R_FUIT : PC_R_OBEIT;
}
bool pcPaie(Ped e, unsigned verite, int montant) {  // devant l'amende : il paie, ou il vous braque
    const unsigned refus = 12u + static_cast<unsigned>(std::clamp(montant, 0, 5000) / 250) + (pcGrave(verite) || (verite & PC_F_DROGUE) ? 25u : 0u);
    return hasard(e, e, 123) >= refus;
}
const char* const PC_PRENOMS_H[12] = {"James", "Luis", "Marcus", "Tony", "Derek", "Carlos", "Brian", "Andre", "Miguel", "Kevin", "Ray", "Victor"};
const char* const PC_PRENOMS_F[12] = {"Maria", "Ashley", "Carmen", "Nicole", "Tanya", "Lucia", "Brenda", "Jasmine", "Elena", "Kayla", "Rosa", "Dana"};
const char* const PC_NOMS[16] = {"Alvarez", "Brooks", "Castillo", "Dawson", "Estevez", "Fuller", "Garcia", "Hayes", "Ibarra", "Jenkins", "Kowalski", "Lopez", "Mercer", "Navarro", "Ortiz", "Price"};
bool pcHomme(Ped e) {
    if (essai(L"pc_homme") < 0) return true;
    essaiDebut(L"pc_homme");
    const bool h = PED::IS_PED_MALE(e) != FALSE;
    essaiFin(L"pc_homme");
    return h;
}
void pcIdentite(Ped e, char* out, size_t n, int* age) {  // un nom et un age stables pour cette personne
    const unsigned a = hasard(e, e, 131), b = hasard(e, e, 132), c = hasard(e, e, 133);
    snprintf(out, n, "%s %s", pcHomme(e) ? PC_PRENOMS_H[a % 12] : PC_PRENOMS_F[a % 12], PC_NOMS[b % 16]);
    if (age) *age = 19 + static_cast<int>(c * 45 / 100);
}
bool pcAdmis(Ped e, Ped moi) {  // une personne que le policier peut controler
    if (!e.valid() || e == moi || e == g_service.moi || !vivant(e)) return false;
    if (!PED::IS_PED_HUMAN(e) || PED::IS_PED_A_PLAYER(e) || policier(e) || pcEstNotre(e)) return false;
    return !occupe(e) || pcFautifDe(e) != 0;
}
void pcSujetLacher() { g_pcSujet = PcSujet{}; g_pcSujetT = 0; }
// La personne ou le vehicule devant le joueur : ce qu'il met en joue, sinon le plus proche dans l'axe (a pied : 6 m, une
// voiture a 9 m ; au volant : les vehicules jusqu'a 35 m devant), sinon la voiture vide juste devant lui.
PcSujet pcSujetTrouver() {
    PcSujet s;
    const Ped moi = pcMoi();
    if (!vivant(moi)) return s;
    const Vector3 ici = ouEst(moi);
    const Vehicle mienne = pcAutoDe(moi);
    const bool auVolant = mienne.valid();
    // (26/12) Au volant, l'axe est celui de la VOITURE, pas celui du personnage assis dedans : la session de 15:54 a donne
    // 347 fois "aucune voiture retenue" avec la voiture la plus dans l'axe a 6-24 m de cote, et l'interception ne marchait
    // qu'a 3-6 m. Le journal ecrit les deux caps pour le verifier.
    const float capPerso = capDeg(moi);
    const float capAuto = auVolant ? capDeg(mienne) : capPerso;
    const float cap = capAuto * 0.0174533f;
    const float ax = -std::sin(cap), ay = std::cos(cap);
    Ped qui{};
    Vehicle quoi{};
    const Entity vise = pcVise();
    // (26/12, demande du joueur) Au volant : seulement un VEHICULE (le couloir devant vous). A pied : seulement une PERSONNE
    // a pied. Un controle deja en cours n'est pas concerne : son sujet est garde tant qu'il dure, a pied comme en voiture.
    if (vise.valid() && !(vise == moi) && !pcEstNotre(vise)) {
        if (pcEstPed(vise)) { if (!auVolant && !pcEnAuto(vise) && pcAdmis(vise, moi)) qui = vise; }
        else if (pcEstVeh(vise) && !(vise == mienne) && !auVolant && dist(ici, ouEst(vise)) <= 15.f && pcSiege(vise, -1).valid()) quoi = vise;  // (27/12) au volant : plus de voiture prise par la visee, a n'importe quelle distance  // (26/12) a pied aussi : une voiture OCCUPEE visee a moins de 15 m
    }
    if (!qui.valid() && !quoi.valid() && !auVolant) {
        std::vector<Ped> pres;
        pietons(moi, pres);
        float mieux = 1e9f;
        const float capC = g_capCam * 0.0174533f;  // la camera peut regarder ailleurs que le personnage : les deux comptent
        const float cx = -std::sin(capC), cy = std::cos(capC);
        float presD = 1e9f, presAv = 0.f;
        Ped presQui{};
        int refuses = 0;
        for (const Ped e : pres) {
            if (!pcAdmis(e, moi)) { refuses++; continue; }
            const Vector3 p = ouEst(e);
            const float dx = p.x - ici.x, dy = p.y - ici.y;
            const float d = std::sqrt(dx * dx + dy * dy);
            if (std::fabs(p.z - ici.z) > 3.f) continue;
            const bool assis = pcEnAuto(e);
            if (assis && d > 12.f) continue;  // (26/12, 2e retour du joueur) a pied : quelqu'un assis dans sa voiture compte de nouveau, jusqu'a 12 m
            if (auVolant && !assis) {  // depuis la voiture : un passant devant, jusqu'a 22 m (22/12)
                const float avP = d > 0.05f ? (dx * ax + dy * ay) / d : 1.f;
                if (d > 22.f || avP < 0.5f) continue;
                const float noteP = d * (1.7f - avP);
                if (noteP < mieux) mieux = noteP, qui = e;
                continue;
            }
            // (26/12, retour du joueur : "c'est une voiture derriere qui est prise") Au volant, les conducteurs etaient choisis
            // ici, dans un cone de 26 degres jusqu'a 35 m (14 m de large a 30 m) : la voiture d'a cote ou de derriere passait
            // devant celle que vous visiez. Ils ne sont plus choisis ici : seul le couloir des vehicules, plus bas, decide.
            if (assis && auVolant) continue;
            float av = d > 0.05f ? (dx * ax + dy * ay) / d : 1.f;  // 1 : droit devant
            if (!auVolant && d > 0.05f) av = std::max(av, (dx * cx + dy * cy) / d);
            if (d < presD) presD = d, presAv = av, presQui = e;
            if (!auVolant && d < 5.f) av = std::max(av, 0.5f);  // a moins de 5 m : il compte quelle que soit la direction
            if (d > (auVolant ? 35.f : assis ? 12.f : 10.f) || av < (auVolant ? 0.90f : 0.30f)) continue;
            const float note = d * (1.7f - av);
            if (note < mieux) mieux = note, qui = e;
        }
        static ULONGLONG ditT = 0;
        if (const ULONGLONG t = GetTickCount64(); !qui.valid() && !auVolant && t - ditT >= 3000) {  // pour le journal : pourquoi personne
            ditT = t;
            if (presQui.valid()) logf("sujet : personne de retenu ; le plus proche : %s a %.1f m, axe %.2f ; %d autour dont %d non admis", nom(presQui), presD, presAv, static_cast<int>(pres.size()), refuses);
            else logf("sujet : personne de retenu ; %d autour dont %d non admis", static_cast<int>(pres.size()), refuses);
        }
    }
    // (27/12 apres-midi, demande du joueur) "la detection propose parfois une voiture assez loin, pas celle de devant, et
    // parfois ne la propose pas : qu'elle se fasse gyrophare ou sirene allumes seulement, avec le vehicule le plus proche,
    // si possible devant la voiture". Les couloirs, l'axe de la camera et les replis sont retires. Regle unique :
    //   - rien n'est cherche tant que les gyrophares (ou la sirene) de votre voiture sont eteints ;
    //   - la voiture OCCUPEE la plus proche DEVANT votre voiture (jusqu'a 30 m, dans un eventail de 3 m + 35 % de la
    //     distance de chaque cote) est prise ;
    //   - s'il n'y en a pas devant, la plus proche tout court a moins de 14 m (a cote, derriere) ;
    //   - la voiture deja choisie garde un avantage de 4 m pour ne pas sauter de l'une a l'autre.
    if (auVolant && !quoi.valid() && (!qui.valid() || !pcEnAuto(qui)) && pcSireneAllumee(mienne)) {
        const float dPieton = qui.valid() ? dist(ici, ouEst(qui)) : 1e9f;  // un passant plus proche que la voiture garde la main
        std::vector<Vehicle> pres;
        pcVehiculesPres(ici, 32.f, pres);
        // (27/12 17h30, idee du joueur : "detecter les conducteurs assis serait peut-etre plus viable") En plus de la liste
        // des vehicules, releve des PERSONNES ASSISES AU VOLANT a moins de 34 m, deux fois par seconde : leur voiture est
        // ajoutee aux candidates si la liste des vehicules l'avait manquee, et le conducteur est connu d'avance (plus de
        // "conducteur introuvable" a l'interception pour ces voitures-la).
        static std::vector<std::pair<Vehicle, Ped>> auVolantPres;
        static ULONGLONG auVolantT = 0;
        static int ajoutees = 0;
        if (const ULONGLONG tA = GetTickCount64(); tA - auVolantT >= 1500 && essai(L"pc_conducteurs_assis") >= 0  /* (28/12) 1,5 s au lieu de 0,5 s : 1024 personnes relues a chaque fois */) {
            auVolantT = tA;
            auVolantPres.clear();
            essaiDebut(L"pc_conducteurs_assis");
            static Entity gens[1024];
            const int n = std::min(worldGetAll(VH_WORLD_PEDS, gens, 1024), 1024);
            for (int i = 0; i < n; i++) {
                const Ped e = gens[i];
                if (!e.valid() || e == moi || !pcExiste(e) || !vivant(e) || !pcEnAuto(e) || dist(ouEst(e), ici) > 34.f) continue;
                const Vehicle w = PED::GET_VEHICLE_PED_IS_USING(e, FALSE);
                if (!w.valid() || w == mienne || !pcExiste(w)) continue;
                const Ped auSiege = VEHICLE::GET_PED_IN_VEHICLE_SEAT(w, -1);
                bool passager = auSiege.valid() && !(auSiege == e);
                for (int k = 0; k < 3 && !passager; k++) passager = VEHICLE::GET_PED_IN_VEHICLE_SEAT(w, k) == e;
                if (!passager) auVolantPres.push_back({w, e});
            }
            essaiFin(L"pc_conducteurs_assis");
        }
        ajoutees = 0;
        for (const auto& a : auVolantPres)
            if (pcExiste(a.first) && std::find(pres.begin(), pres.end(), a.first) == pres.end()) pres.push_back(a.first), ajoutees++;
        // (27/12 15h, retour du joueur : "la zone ne fonctionne pas quand je suis trop pres et fonctionne trop loin quand
        // je m'ecarte") MESURE de 14:28 : la voiture a 7 m etait dite "pas devant" et celle a 17 m "devant". L'axe venait
        // du CAP lu sur la voiture ; il vient maintenant du VECTEUR AVANT de la voiture (celui qui sert, sans faute, au
        // trafic qui se range), et les distances sont comptees depuis le PARE-CHOCS avant, pas depuis le siege. Portee
        // ramenee de 30 a 22 m, eventail resserre (2,5 m + 20 % de la distance).
        const Vector3 fv = ENTITY::GET_ENTITY_FORWARD_VECTOR(mienne);
        const float fn = std::max(std::sqrt(fv.x * fv.x + fv.y * fv.y), 0.01f);
        const float fx = fv.x / fn, fy = fv.y / fn;
        const Vehicle avant = g_pcSujet.genre == PC_S_VEHICULE && g_pcSujet.tenu == PC_T_LIBRE ? g_pcSujet.veh : Vehicle{};
        float mieux = 1e9f;
        bool mieuxDevant = false;
        int nOccupees = 0, nRefus = 0;
        float pAv = 0.f, pCote = 0.f, pD = 1e9f, pVit = 0.f;  // pour le journal : la voiture la plus proche, retenue ou non
        int pCond = 0;
        for (const Vehicle v : pres) {
            if (v == mienne || pcEstNotre(v)) continue;
            const Vector3 p = ouEst(v);
            if (std::fabs(p.z - ici.z) > 6.f) continue;
            const float rx = p.x - ici.x, ry = p.y - ici.y;
            const float av = rx * fx + ry * fy - 2.3f, cote = std::fabs(rx * fy - ry * fx), d2 = std::sqrt(rx * rx + ry * ry);  // av : metres devant le pare-chocs
            const bool devant = av >= -1.f && av <= 22.f && cote <= 2.5f + std::max(av, 0.f) * 0.20f;
            if (d2 < pD) pD = d2, pAv = av, pCote = cote, pVit = pcVitesse(v), pCond = pcSiege(v, -1).valid() ? 1 : 0;
            if (!devant && d2 > 10.f) continue;
            if (d2 >= dPieton) continue;
            // (27/12 15h, retour du joueur : "les vehicules a l'arret ne sont pas detectes") Une voiture A L'ARRET sans
            // conducteur (garee) est proposee aussi, pour la plaque et la fouille ; a distance egale, une voiture occupee
            // passe avant elle (6 m de handicap). Une voiture qui roule sans conducteur connu reste ecartee.
            // (27/12 16h, retour du joueur : "la detection ne fonctionne que quand je pousse la voiture") Le jeu ne donne le
            // conducteur d'une voiture du trafic qu'une fois qu'on l'a touchee ; avant, son siege est dit OCCUPE mais sans
            // personnage. Une voiture au siege conducteur occupe compte donc comme occupee, meme sans conducteur connu :
            // il est cherche au moment de l'interception.
            Ped cond = pcSiege(v, -1);
            if (!cond.valid())
                for (const auto& a : auVolantPres)
                    if (a.first == v && pcExiste(a.second) && pcAutoDe(a.second) == v) cond = a.second;
            const bool vide = !cond.valid();
            const bool pris = vide && VEHICLE::IS_VEHICLE_SEAT_FREE(v, -1) == FALSE;
            if (vide && !pris && pcVitesse(v) > 1.f) continue;
            if (!vide || pris) nOccupees++;
            if (!vide && !pcAdmis(cond, moi)) { nRefus++; continue; }
            const float note = d2 + (devant ? 0.f : 100.f) + (vide && !pris ? 6.f : 0.f) - (avant.valid() && v == avant ? 4.f : 0.f);  // devant d'abord, puis la plus proche
            if (note < mieux) mieux = note, quoi = v, qui = cond, mieuxDevant = devant;
        }
        static ULONGLONG ditVT = 0;
        static Vehicle ditV{};
        if (const ULONGLONG t = GetTickCount64(); quoi.valid() ? !(quoi == ditV) : t - ditVT >= 3000) {  // pour le journal
            ditVT = t, ditV = quoi;
            if (quoi.valid()) logf("sujet au volant : voiture proposee a %.0f m (%d conducteur(s) assis, %d voiture(s) ajoutee(s)), %s, %s", dist(ici, ouEst(quoi)), static_cast<int>(auVolantPres.size()), ajoutees, mieuxDevant ? "devant vous" : "la plus proche (aucune devant)", qui.valid() ? "occupee" : VEHICLE::IS_VEHICLE_SEAT_FREE(quoi, -1) == FALSE ? "siege conducteur occupe, conducteur pas encore donne par le jeu" : "a l'arret sans conducteur");
            else logf("sujet au volant : aucune voiture retenue ; %d conducteur(s) assis releve(s), %d voiture(s) ajoutee(s) par eux ; %d autour a 32 m, %d occupee(s) a portee, %d conducteur(s) non admis ; la plus proche : a %.0f m, %.0f m devant le pare-chocs, %.0f m de cote, %.0f km/h, conducteur trouve %d",
                      static_cast<int>(auVolantPres.size()), ajoutees, static_cast<int>(pres.size()), nOccupees, nRefus, pD < 1e8f ? pD : -1.f, pAv, pCote, pVit * 3.6f, pCond);
        }
    }
    if (qui.valid() && pcEnAuto(qui)) {
        quoi = PED::GET_VEHICLE_PED_IS_USING(qui, FALSE);
        const Ped cond = pcSiege(quoi, -1);
        if (cond.valid() && pcAdmis(cond, moi)) qui = cond;
    } else if (!qui.valid() && quoi.valid()) {
        const Ped cond = pcSiege(quoi, -1);
        if (cond.valid() && pcAdmis(cond, moi)) qui = cond;
    } else if (false && !qui.valid() && !auVolant && essai(L"voiture_la_plus_proche") >= 0) {  // (26/12) a pied : plus de voiture comme sujet
        Vector3 devant = ici;
        devant.x += ax * 3.f, devant.y += ay * 3.f;
        essaiDebut(L"voiture_la_plus_proche");
        const Vehicle v = VEHICLE::GET_CLOSEST_VEHICLE(devant, 4.f, 0, 70);
        essaiFin(L"voiture_la_plus_proche");
        if (pcExiste(v)) {
            quoi = v;
            const Ped cond = pcSiege(v, -1);
            if (cond.valid() && pcAdmis(cond, moi)) qui = cond;
        }
    }
    const bool garde = qui.valid() && arEstGarde(qui);
    if (garde) quoi = Vehicle{};                                   // une personne gardee, meme assise dans votre voiture
    else if (quoi.valid() && pcEstNotre(quoi)) quoi = Vehicle{}, qui = Ped{};  // une voiture du mod n'est pas un sujet
    s.ped = qui, s.veh = quoi, s.menotte = garde;
    s.siegePris = quoi.valid() && !qui.valid() && pcExiste(quoi) && VEHICLE::IS_VEHICLE_SEAT_FREE(quoi, -1) == FALSE;
    s.genre = quoi.valid() ? PC_S_VEHICULE : qui.valid() ? PC_S_PIETON : PC_S_RIEN;
    if (s.genre != PC_S_RIEN) s.d = dist(ici, ouEst(quoi.valid() ? quoi : qui));
    return s;
}
void pcSujetChercher() { g_pcSujet = pcSujetTrouver(); }
// (26/12) Le vehicule que la roue prendrait si vous l'ouvriez maintenant : recalcule 3 fois par seconde quand vous etes au
// volant en service, pour le marqueur dessine dessus. Pendant un controle, c'est la voiture controlee qui est marquee.
Vehicle g_pcMarque{};
bool g_pcMarqueTenu = false;
Vehicle caVehTenu();
// (26/12) ViceHook 0.34 refuse les fonctions du jeu appelees hors du fil de script (la touche de la roue en fait partie) :
// "le policier est au volant" est releve ici, sur le fil de script, et la roue lit ce releve.
bool g_pcMoiAuVolant = false;
void pcMarqueTick(ULONGLONG t) {
    g_pcMoiAuVolant = pcEnAuto(pcMoi());
    static ULONGLONG passe = 0;
    if (t - passe < 600) return;  // (26/12) 330 -> 600 ms : la recherche complete coutait trop
    passe = t;
    g_pcMarque = Vehicle{}, g_pcMarqueTenu = false;
    if (!g_service.actif || essai(L"pc_marqueur") < 0) return;
    if (const Vehicle tenu = caVehTenu(); tenu.valid() && pcExiste(tenu)) { g_pcMarque = tenu, g_pcMarqueTenu = true; return; }
    const Ped moi = pcMoi();
    if (!vivant(moi) || !pcAutoDe(moi).valid()) return;
    essaiDebut(L"pc_marqueur");
    // (26/12 20:00, controle par 10 agents) la recherche que pcTick vient de faire (moins d'1 s) est reprise au lieu d'etre refaite
    const PcSujet s = g_pcSujet.tenu == PC_T_LIBRE && g_pcSujetT && t - g_pcSujetT < 1000 ? g_pcSujet : pcSujetTrouver();
    essaiFin(L"pc_marqueur");
    if (s.genre == PC_S_VEHICULE && s.veh.valid() && pcExiste(s.veh)) g_pcMarque = s.veh;
}
// Un controle est en cours, mais vous vous en etes eloigne (plus de 8 m) et vous avez quelqu'un d'autre devant vous : a
// l'ouverture de la roue, le premier controle est leve et la roue passe a cette autre personne ou voiture (22/12).
PcSujet g_pcAutre;
ULONGLONG g_pcAutreT = 0;
bool g_pcBascule = false;  // demandee par la roue a son ouverture, faite au tick suivant (fibre du script)
void pcAutreChercher(ULONGLONG t) {
    const int tenu = g_pcSujet.tenu;
    if ((tenu != PC_T_AUTO && tenu != PC_T_PIETON) || g_pcSujet.menotte) { g_pcAutre = PcSujet{}; return; }
    if (g_roue || t - g_pcAutreT < 300) return;
    g_pcAutreT = t;
    const Entity tenuQui = g_pcSujet.veh.valid() ? g_pcSujet.veh : g_pcSujet.ped;
    const float loin = pcExiste(tenuQui) ? dist(ouEst(pcMoi()), ouEst(tenuQui)) : 999.f;
    PcSujet s;
    if (loin > 8.f) s = pcSujetTrouver();
    if (s.genre == PC_S_RIEN || s.ped == g_pcSujet.ped || (s.veh.valid() && s.veh == g_pcSujet.veh)) s = PcSujet{};
    g_pcAutre = s;
}
bool pcAction(int code);
bool vsMuetVoulu(bool allume);
void vsRenaitre();
void pcBasculer() {
    g_pcBascule = false;
    const PcSujet autre = g_pcAutre;
    if (autre.genre == PC_S_RIEN) return;
    const int tenu = g_pcSujet.tenu;
    logf("police : bascule : le controle en cours (tenu %d) est leve pour passer a un autre sujet (genre %d, %.0f m)", tenu, autre.genre, autre.d);
    if (tenu == PC_T_AUTO) pcAction(PC_CA_LIBERER);
    else if (tenu == PC_T_PIETON) pcAction(PC_PT_LIBERER);
    if (g_pcSujet.tenu != PC_T_LIBRE) { logf("police : bascule : le premier controle n'a pas pu etre leve"); return; }
    g_pcSujet = autre, g_pcAutre = PcSujet{};
}
// ---- les quatre points d'entree appeles par plugin.cpp -----------------------------------------------------------
void pcDebut() {  // juste apres la prise de service reussie (fibre du script)
    g_pcSujet = PcSujet{}, g_pcSujetT = 0, g_pcControles = 0;
    g_pcFiche = PcFiche{}, g_pcBandeau = PcBandeau{};
    g_pcAVerser = static_cast<int>(GetPrivateProfileIntW(L"carriere", L"a_verser", 0, g_car.c_str()));
    g_pcGainsService = 0;
    logf("police : modules demarres (%d $ a verser), compteur du service remis a zero", g_pcAVerser);
    vsDebut(), ptDebut(), caDebut(), arDebut(), rpDebut();
}
void pcTick(ULONGLONG t) {  // a chaque image, fibre du script
    if (!g_service.actif) return;
    if (g_pcSujet.tenu == PC_T_LIBRE && !g_roue && t - g_pcSujetT >= 300) g_pcSujetT = t, pcSujetChercher();
    pcAutreChercher(t);
    if (g_pcBascule) pcBasculer();
    {  // (22/12) mort en service : une fois de nouveau debout, le policier repart au volant d'une voiture de service neuve
        static bool mort = false;
        static ULONGLONG deboutT = 0;
        const Ped moiP = pcMoi();
        if (!vivant(moiP)) {
            if (!mort) logf("service : le policier est tombe");
            mort = true, deboutT = 0;
        } else if (mort) {
            if (!deboutT) deboutT = t;
            if (t - deboutT > 3000) mort = false, vsRenaitre();
        }
    }
    {  // (23/12) son de la sirene. Avant, le mod coupait le son en allumant les gyrophares seuls (interception) et ne le
       // rendait jamais : la sirene mise ensuite par la touche du jeu restait muette. Le son n'est coupe que pendant que
       // les gyrophares seuls du MOD sont allumes, ou avec l'option "Sirene muette".
        static ULONGLONG muetT = 0;
        static int dit = -1;
        if (t - muetT >= 500 && pcExiste(g_pcAuto)) {
            muetT = t;
            const bool allume = pcSireneAllumee(g_pcAuto);
            const bool muet = vsMuetVoulu(allume);
            // rien n'est redonne ici : le son est regle une fois, a l'appui dans la roue (vsFeux)
            const int e = (allume ? 2 : 0) | (muet ? 1 : 0);
            if (e != dit) dit = e, logf("vehicule : sirene %s, son %s", allume ? "allumee" : "eteinte", muet ? "coupe" : "audible");
        }
    }
    pcAnimVeille(t);
    pcPietonsSEcartent(t);
    vsTick(t), ptTick(t), caTick(t), arTick(t), rpTick(t), plTick(t);
}
void pcDessin() {  // a chaque image, fibre de l'affichage
    if (!g_service.actif) return;
    const ULONGLONG t = GetTickCount64();
    if (g_pcBandeau.s[0] && t < g_pcBandeau.fin) {
        const float bw = std::clamp(getTextWidth(g_pcBandeau.s, 0.022f) + 0.050f, 0.22f, 0.70f), bx = 0.5f - bw * 0.5f;
        stPanneau(bx, 0.086f, bw, 0.044f);
        drawGradient(bx + 0.006f, 0.095f, 0.0026f, 0.026f, g_pcBandeau.c, g_pcBandeau.c, 0, 0.0015f, 0.f);  // un trait a la couleur du message
        drawText(g_pcBandeau.s, 0.5f, 0.096f, 0.022f, g_pcBandeau.c, 1);
    }
    if (g_pcFiche.titre[0] && (!g_pcFiche.fin || t < g_pcFiche.fin)) {
        const float x = 0.715f, y = 0.30f, w = 0.265f, h = 0.027f;
        stPanneau(x, y, w, 0.040f + h * static_cast<float>(g_pcFiche.n) + 0.012f);
        stLisere(x, y, w);
        if (!stBeau()) drawRect(x, y, w, 0.036f, PC_BLEU);
        else drawRect(x + 0.008f, y + 0.0375f, w - 0.016f, 0.0011f, 0xFFFFFF22);
        stTitre(g_pcFiche.titre, x + 0.010f, y + 0.010f, 0.022f, PC_BLANC, 0);
        for (int i = 0; i < g_pcFiche.n; i++) drawText(g_pcFiche.l[i], x + 0.008f, y + 0.044f + h * static_cast<float>(i), 0.018f, g_pcFiche.c[i], 0);
    }
    vsDessin(), ptDessin(), caDessin(), arDessin(), rpDessin();
}
void pcFin() {  // fin de service ou mod coupe (fibre du script) : chaque module rend tout ce qu'il a pris ou cree
    pcAnimFin("fin de service");
    pcVitre(Vehicle{}, false);
    plFin();
    rpFin(), arFin(), caFin(), ptFin(), vsFin();
    for (const Entity e : g_pcNotres)
        if (pcExiste(e)) supprimer(e);
    g_pcNotres.clear();
    g_pcSujet = PcSujet{}, g_pcAuto = Vehicle{}, g_pcSireneDite = false;
    g_pcFiche = PcFiche{}, g_pcBandeau = PcBandeau{};
    logf("police : modules arretes");
}
int pcDispo(int code, const char** pourquoi) {  // 1 : l'action est possible ; 0 : non, *pourquoi dit pourquoi (ou reste nul)
    if (pourquoi) *pourquoi = nullptr;
    switch (code / 100) {
    case 1: return vsDispo(code, pourquoi);
    case 2: return ptDispo(code, pourquoi);
    case 3: return caDispo(code, pourquoi);
    case 5: return arDispo(code, pourquoi);
    case 6: return rpDispo(code, pourquoi);
    case 7: return plDispo(code, pourquoi);
    }
    return 0;
}
bool pcAction(int code) {  // la roue a choisi une action (fibre du script)
    logf("police : action %d", code);
    switch (code / 100) {
    case 1: return vsAction(code);
    case 2: return ptAction(code);
    case 3: return caAction(code);
    case 5: return arAction(code);
    case 6: return rpAction(code);
    case 7: return plAction(code);
    }
    return false;
}
#endif  // PP_COMMUN_H

// =====================================================================================================================
// ---- POLICE PATROUILLE : module VEHICULE (vs) ----------------------------------------------------------------------
// La prise de service se fait AU VOLANT de la voiture de service ; le module l'entretient (perte, remplacement, verrou,
// gyrophares, sirene), la ramene au policier sur demande, et fait ceder le passage a la circulation quand la sirene
// tourne : les voitures de devant se rangent sur le cote, celles d'en face ralentissent.
// Cles d'essai du module : vs_moteur, vs_joueur_au_volant, vs_roulable, vs_verrou, vs_sirene_sans_conducteur,
// vs_vitesse_croisiere, vs_sortie_immediate (plus voiture_la_plus_proche, deja connue du mod).
// =====================================================================================================================
bool g_vsVerrou = false;       // verrou voulu par le joueur
bool g_vsVerrouMis = false;    // verrou pose sur la voiture en ce moment
bool g_vsGyro = false, g_vsSon = false;
ULONGLONG g_vsFeuxT = 0;  // la derniere fois que la roue a allume ou eteint
// (27/12 17h, demande du joueur) "le mode sirene ou gyrophare de la roue doit etre le mode on/off quand j'appuie sur la
// manette". La roue CHOISIT le mode (gyrophares seuls, ou sirene avec le son) et il est garde : la touche du jeu
// allume et eteint ensuite dans ce mode. [policier] mode_sirene (0 sirene avec le son, 1 gyrophares seuls).
int g_vsMode = -1;
int vsMode() {
    if (g_vsMode < 0) g_vsMode = GetPrivateProfileIntW(L"policier", L"mode_sirene", 0, g_ini.c_str()) ? 1 : 0;
    return g_vsMode;
}
void vsModeChoisir(int mode) {
    if (vsMode() == mode) return;
    g_vsMode = mode;
    WritePrivateProfileStringW(L"policier", L"mode_sirene", mode ? L"1" : L"0", g_ini.c_str());
}
bool vsMuetVoulu(bool allume) {
    static int applique = -1;
    const bool muet = allume && vsMode() == 1;
    g_vsGyro = allume, g_vsSon = allume && vsMode() == 0;
    if (const int e = allume ? (muet ? 2 : 1) : 0; e != applique && pcExiste(g_pcAuto) && GetTickCount64() - g_vsFeuxT > 400) {
        applique = e;
        if (allume) VEHICLE::SET_VEHICLE_HAS_MUTED_SIRENS(g_pcAuto, muet ? TRUE : FALSE);  // allumee par la touche du jeu : le son suit le mode de la roue
    }
    return muet;
}
bool g_vsFusilPris = false;       // le fusil a pompe du coffre a deja ete pris pendant ce service (ou depuis la derniere voiture neuve)
ULONGLONG g_vsCoffreFermerT = 0;  // quand refermer le coffre ouvert pour prendre le fusil
bool g_vsRoulable = true;      // dernier releve (lu par vsDispo sans appeler le jeu)
int g_vsRappel = 0;            // 0 rien, 1 le collegue conduit, 2 le collegue s'en va
Ped g_vsValet{};
bool g_vsValetLibre = false;   // etape 2 : il a retrouve ses reactions et s'eloigne
ULONGLONG g_vsRappelT = 0, g_vsRappelOrdre = 0, g_vsScanT = 0, g_vsEtatT = 0, g_vsAssisT = 0;
ULONGLONG g_vsPerduT = 0, g_vsVoleT = 0, g_vsJournalT = 0;
bool g_vsAssisVerifie = true;
char g_vsLigne[96] = "";

// ---- petites fonctions protegees (une cle par fonction du jeu) -----------------------------------------------------
bool vsRoulable(Vehicle v) {  // vrai si le jeu ne peut pas le dire
    if (essai(L"vs_roulable") < 0) return true;
    essaiDebut(L"vs_roulable");
    const bool oui = VEHICLE::IS_VEHICLE_DRIVEABLE(v, FALSE, FALSE) != FALSE;
    essaiFin(L"vs_roulable");
    return oui;
}
bool vsVerrouiller(bool oui) {  // faux : la fonction est bannie, rien n'a change
    if (!pcExiste(g_pcAuto)) { g_vsVerrouMis = false; return false; }
    if (essai(L"vs_verrou") < 0) return false;
    essaiDebut(L"vs_verrou");
    VEHICLE::SET_VEHICLE_DOORS_LOCKED(g_pcAuto, oui ? 2 : 1);
    essaiFin(L"vs_verrou");
    g_vsVerrouMis = oui;
    logf("vehicule : portes %s", oui ? "verrouillees" : "deverrouillees");
    return true;
}
// (26/12 nuit, retour du joueur : "quand je clique gyrophare ou sirene dans la roue, il ne s'active pas") Depuis que la sirene
// est laissee au jeu, ces deux boutons ne faisaient plus que dire "utilisez la touche du jeu". Ils allument et eteignent de
// nouveau, par UN ordre a chaque appui (rien n'est redonne ensuite, le jeu garde la main) : GYROPHARES = feux sans le son,
// SIRENE = feux et son. L'option "Sirene muette" est supprimee.
void vsFeux(bool gyro, bool son) {
    g_vsGyro = gyro, g_vsSon = gyro && son, g_vsFeuxT = GetTickCount64();
    if (gyro) vsModeChoisir(son ? 0 : 1);
    g_pcSireneDite = gyro;
    if (!pcExiste(g_pcAuto)) return;
    VEHICLE::_0x1B9107B9A2DDFF65(g_pcAuto, gyro ? TRUE : FALSE);
    VEHICLE::SET_VEHICLE_HAS_MUTED_SIRENS(g_pcAuto, (gyro && !son) ? TRUE : FALSE);
    logf("vehicule : roue : gyrophares %d, son %d ; le jeu dit sirene allumee : %d", gyro ? 1 : 0, g_vsSon ? 1 : 0, pcSireneAllumee(g_pcAuto) ? 1 : 0);
}
bool vsPlaceLibre(const Vector3& n) {  // pas de voiture a moins de 4 m de ce point (vrai si le jeu ne peut pas le dire)
    if (essai(L"voiture_la_plus_proche") < 0) return true;
    essaiDebut(L"voiture_la_plus_proche");
    const Vehicle v = VEHICLE::GET_CLOSEST_VEHICLE(n, 4.f, 0, 70);
    essaiFin(L"voiture_la_plus_proche");
    return !pcExiste(v);
}


// (27/12 21h30, RETOUR DU JOUEUR : "les phares ne marchent toujours pas pour les vehicules du mod, ce n'est pas GTA V")
// Faits de CE jeu (lus dans deux mods et dans la table des fonctions, jamais copies) : SET_VEHICLE_LIGHTS ne prend que
// 1 = eteints et 2 = allumes (0 = automatique selon l'un, refuse selon l'autre ; 3 = pleins phares). L'etat se LIT avec
// 0x869C1F4818C690F1 (les 3 bits du reglage des feux). Trois autres fonctions peuvent tenir des phares eteints :
// "phares desactives" 0x815106AA134B48C1, "feux forces eteints" 0xD5CB7CBD91099B78, "peut actionner ses feux"
// 0x1AE2DB228675D0A9. A 20h38 le mod avait demande 2 UNE fois, a la creation, avant que le moteur tourne : rien n'a tenu.
// Maintenant : les trois blocages sont leves a la creation, puis au volant l'etat est LU chaque seconde, ecrit dans le
// journal quand il change, et la nuit (20 h - 6 h) "allumes" est redemande tant que le jeu ne le dit pas.
// [policier] phares=0 coupe tout. Chaque fonction a son essai : vs_phares, vs_phares_lus, vs_phares_a/b/c.
int vsPharesEtat(Vehicle v) {
    if (essai(L"vs_phares_lus") < 0) return -1;
    essaiDebut(L"vs_phares_lus");
    const int e = static_cast<int>(vh::invoke<uint32_t>(0x869C1F4818C690F1ull, v) & 7u);
    essaiFin(L"vs_phares_lus");
    return e;
}
void vsPharesLiberer(Vehicle) {}  // (22h30) retire : trois fonctions au sens incertain, sans effet constate ; rien n'est plus envoye
// (27/12 22h, RETOUR DU JOUEUR : "les feux toujours pas corriges ; dans une voiture classique j'allume eteint /
// croisement / plein phare") MESURE de 21h05 : dans la voiture du mod, le reglage des feux change bien avec votre bouton
// (0 -> 1 -> 2 -> 0) et la demande "allumes" du mod est effacee aussitot par le jeu (144 demandes, reglage reste 0). Le
// reglage n'est donc pas en cause : ce sont les feux eux-memes qui ne s'allument pas sur la voiture creee. Faute de
// pouvoir le voir d'ici, QUATRE METHODES au choix dans le menu F5 ("Phares de nuit"), essayables en roulant :
//   1 "tous les feux allumes" (0x330984446DA4D737), la nuit ;   2 "allumes" redemande dix fois par seconde ;
//   3 pleins phares + "allumes" ;   4 moteur coupe puis redemarre comme le ferait un conducteur, une fois par voiture.
// 0 laisse tout au jeu. Le journal ecrit la methode, l'etat lu et ce qui est envoye.
void vsPhotoDans(ULONGLONG dans, const char* nom);
void vsPharesTick(ULONGLONG t) {  // au volant de la voiture de service
    static ULONGLONG passeT = 0, viteT = 0, moteurT = 0;
    static Vehicle de;
    static int ditEtat = -9, ditMethode = -1, moteurFait = 0;
    static bool misTous = false, misPleins = false, ditNuit = false;
    if (!GetPrivateProfileIntW(L"policier", L"phares", 1, g_ini.c_str())) return;
    const bool nuitIci = g_heure >= 20 || g_heure < 6;
    const int m = g_pharesMethode;
    if (m == 2 && nuitIci && t - viteT >= 100 && essai(L"vs_phares") >= 0) {  // methode 2 : dix fois par seconde
        viteT = t;
        VEHICLE::SET_VEHICLE_LIGHTS(g_pcAuto, 2);
    }
    if (t - passeT < 1000) return;
    passeT = t;
    if (!(de == g_pcAuto)) {
        de = g_pcAuto, ditEtat = -9, ditMethode = -1, moteurFait = 0, misTous = false, misPleins = false;
        vsPharesLiberer(g_pcAuto);
        BOOL g = FALSE, d = FALSE;
        if (essai(L"vs_phares_casse") >= 0) {
            essaiDebut(L"vs_phares_casse");
            g = vh::invoke<BOOL>(0x91C3DD274DB23C2Bull, g_pcAuto), d = vh::invoke<BOOL>(0xBC956B2BF73179A5ull, g_pcAuto);
            essaiFin(L"vs_phares_casse");
        }
        logf("vehicule : phares : blocages leves ; phare gauche casse %d, droit casse %d", g ? 1 : 0, d ? 1 : 0);
    }
    const int etat = vsPharesEtat(g_pcAuto);
    if (etat != ditEtat || m != ditMethode || nuitIci != ditNuit) {
        ditEtat = etat, ditMethode = m, ditNuit = nuitIci;
        logf("vehicule : phares : methode %d, le jeu dit reglage %d, heure %d (%s)", m, etat, g_heure, nuitIci ? "nuit" : "jour");
        if (etat > 0) vsPhotoDans(1500, etat == 1 ? "feux-reglage1" : etat == 2 ? "feux-reglage2" : "feux-reglage3");
    }
    const bool tous = m == 1 && nuitIci;
    if (tous != misTous && essai(L"vs_phares_tous") >= 0) {  // methode 1 ; rendue le jour ou quand on change de methode
        misTous = tous;
        essaiDebut(L"vs_phares_tous");
        vh::invoke<void>(0x330984446DA4D737ull, g_pcAuto, tous ? TRUE : FALSE);
        essaiFin(L"vs_phares_tous");
        logf("vehicule : phares : tous les feux %s", tous ? "allumes" : "rendus au jeu");
    }
    const bool pleins = m == 3 && nuitIci;
    if ((pleins || misPleins) && essai(L"vs_phares_pleins") >= 0) {  // methode 3, redonnee chaque seconde
        essaiDebut(L"vs_phares_pleins");
        if (pleins) VEHICLE::SET_VEHICLE_LIGHTS(g_pcAuto, 2);
        VEHICLE::SET_VEHICLE_FULLBEAM(g_pcAuto, pleins ? TRUE : FALSE);
        essaiFin(L"vs_phares_pleins");
        if (pleins != misPleins) logf("vehicule : phares : pleins phares %s", pleins ? "demandes" : "rendus au jeu");
        misPleins = pleins;
    }
    if (m == 4 && nuitIci && moteurFait < 2 && essai(L"vs_phares_moteur") >= 0) {  // methode 4 : a l'arret seulement
        if (moteurFait == 0 && pcVitesse(g_pcAuto) < 1.f) {
            essaiDebut(L"vs_phares_moteur");
            VEHICLE::SET_VEHICLE_ENGINE_ON(g_pcAuto, FALSE, TRUE, FALSE);
            essaiFin(L"vs_phares_moteur");
            moteurFait = 1, moteurT = t;
            logf("vehicule : phares : moteur coupe, il redemarre dans 2 s (restez a l'arret)");
        } else if (moteurFait == 1 && t - moteurT >= 2000) {
            essaiDebut(L"vs_phares_moteur");
            VEHICLE::SET_VEHICLE_ENGINE_ON(g_pcAuto, TRUE, FALSE, FALSE);  // demarrage ordinaire, pas instantane
            essaiFin(L"vs_phares_moteur");
            moteurFait = 2;
            logf("vehicule : phares : moteur redemarre comme par le conducteur");
        }
    }
}
// ---- la voiture de service -----------------------------------------------------------------------------------------
// (28/12, RETOUR DU JOUEUR : "phares toujours eteints, voiture toujours noire : recherche et trouve les defauts au lieu
// de supposer") FAITS relus (notes de mesure des mods Leonida Dispatch, aucun code repris) et dans mon journal :
//   - le jeu pose les pieces par defaut d'une voiture JUSTE APRES sa creation : la livree se demande 0,25 s plus tard ;
//   - apres la livree, les pieces mettent 0,7 s a se poser ;
//   - chaque piece ajoutee reconstruit un morceau de la voiture : plus de 3 par tour laisse les FEUX MORTS (mesure du
//     14/12 chez eux). Je posais 95 pieces dans le meme tour, 0,3 s apres la livree ;
//   - une carrosserie sans piece dans l'emplacement "peinture 1" (FDB508CB) est NOIRE ; les listes apprises par le mod
//     ne contiennent aucune des 830 peintures du jeu (croise hors jeu avec la table de ViceHook) ;
//   - en completant, je remplacais aussi la livree, les couches de peinture et le chassis de la recette officielle.
// La creation suit maintenant ces faits, et le mod ECRIT ce qu'il voit (fiche par emplacement, a chaque etape, et la
// meme fiche pour une vraie voiture de police du jeu) et prend des photos : plus rien n'est suppose.
const uint32_t VS_COUCHES[9] = {0xFDB508CBu, 0xC22B0BD3u, 0x1FD596CBu, 0xDD9E4400u, 0xACE68306u, 0x96853611u, 0x7F520968u, 0x5A3D8325u, 0x05271C29u};  // peinture 1 d'abord
const uint32_t VS_GARDER[5] = {0xD418625Eu, 0x75939B79u, 0x5F826643u, 0x18824E6Bu, 0x32A87BF6u};  // chassis, usure (2), salete, peinture 4
const uint32_t VS_LIVREE = 0x805D8F10u, VS_RAMPE = 0x3B15E7E2u, VS_FEUX_INT = 0x216993EAu;
bool vsEstCouche(uint32_t e) { return std::find(VS_COUCHES, VS_COUCHES + 9, e) != VS_COUCHES + 9; }
bool vsEstGarde(uint32_t e) { return std::find(VS_GARDER, VS_GARDER + 5, e) != VS_GARDER + 5; }
void vsEmplacements(const uint32_t* pieces, int n, uint32_t* out) {  // l'emplacement de chaque piece du catalogue ; 0 : inconnu
    for (int i = 0; i < n; i++) out[i] = 0;
    if (n <= 0 || essai(L"vs_emplacement") < 0) return;
    essaiDebut(L"vs_emplacement");
    for (int i = 0; i < n; i++) out[i] = static_cast<uint32_t>(vh::invoke<int>(0xAC7E989CA0303B7Aull, static_cast<int>(pieces[i])));
    essaiFin(L"vs_emplacement");
}
uint32_t vsPieceEn(Vehicle v, uint32_t emplacement) {  // la piece posee dans cet emplacement ; 0 : aucune
    if (essai(L"vs_piece_en") < 0) return 0;
    essaiDebut(L"vs_piece_en");
    const uint32_t p = static_cast<uint32_t>(vh::invoke<int>(0x5F92584040AFFA8Bull, v, static_cast<int>(emplacement)));
    essaiFin(L"vs_piece_en");
    return p == 0xFFFFFFFFu ? 0 : p;
}
int vsPharesEtat(Vehicle v);
void vsFiche(Vehicle v, const char* quand) {
    if (!g_journal || !pcExiste(v)) return;  // releve pour le journal seulement
    uint32_t l[400];
    const int n = getVehicleParts(v, l, 400);
    uint32_t c[9];
    for (int i = 0; i < 9; i++) c[i] = vsPieceEn(v, VS_COUCHES[i]);
    logf("fiche (%s) : %d pieces ; peinture 1 %08X ; autres couches %08X %08X %08X %08X %08X %08X %08X %08X", quand, n, c[0], c[1], c[2], c[3], c[4], c[5], c[6], c[7], c[8]);
    logf("fiche (%s) : livree %08X ; rampe de toit %08X ; feux interieurs %08X ; reglage des feux %d ; vehicule de police %d", quand, vsPieceEn(v, VS_LIVREE), vsPieceEn(v, VS_RAMPE), vsPieceEn(v, VS_FEUX_INT),
         vsPharesEtat(v), _UNNAMED::VI_IS_LAW_VEHICLE(v) != FALSE ? 1 : 0);
}
void vsListe(const char* titre, const std::vector<uint32_t>& pieces) {  // EMPLACEMENT:PIECE, douze par ligne
    if (!g_journal) return;
    if (pieces.empty()) { logf("liste (%s) : vide", titre); return; }
    std::vector<uint32_t> e(pieces.size());
    vsEmplacements(pieces.data(), static_cast<int>(pieces.size()), e.data());
    for (size_t i = 0; i < pieces.size(); i += 12) {
        char b[300];
        int k = 0;
        for (size_t j = i; j < pieces.size() && j < i + 12; j++) k += snprintf(b + k, sizeof(b) - k, " %08X:%08X", e[j], pieces[j]);
        logf("liste (%s) %d/%d :%s", titre, static_cast<int>(i / 12) + 1, static_cast<int>((pieces.size() + 11) / 12), b);
    }
}
void vsFicheComplete(Vehicle v, const char* quoi) {
    if (!g_journal || !pcExiste(v)) return;
    uint32_t l[400];
    const int n = std::clamp(getVehicleParts(v, l, 400), 0, 400);
    vsFiche(v, quoi);
    vsListe(quoi, std::vector<uint32_t>(l, l + n));
}
// Photos de controle : l'image du jeu avec le dessin du mod, dans mods\PolicePatrouille-photos (12 par partie au plus).
ULONGLONG g_vsPhotoT = 0;
char g_vsPhotoNom[40] = "";
void vsPhotoDans(ULONGLONG dans, const char* nom) {
    if (!g_journal || !GetPrivateProfileIntW(L"policier", L"photos", 1, g_ini.c_str())) return;  // photos de controle : avec le journal seulement
    g_vsPhotoT = GetTickCount64() + dans, snprintf(g_vsPhotoNom, sizeof(g_vsPhotoNom), "%s", nom);
}
void vsPhotoTick(ULONGLONG t) {
    static int prises = 0, attend = 0;
    static char attendNom[80] = "";
    if (attend) {
        const int e = captureScreenState(attend);
        if (e) logf("photo %s : %s", attendNom, e == 1 ? "ecrite" : "REFUSEE"), attend = 0;
        return;
    }
    if (!g_vsPhotoT || t < g_vsPhotoT) return;
    g_vsPhotoT = 0;
    if (prises >= 12) return;
    std::wstring d = g_ini.substr(0, g_ini.find_last_of(L'\\')) + L"\\PolicePatrouille-photos";
    CreateDirectoryW(d.c_str(), nullptr);
    SYSTEMTIME h;
    GetLocalTime(&h);
    snprintf(attendNom, sizeof(attendNom), "PolicePatrouille-photos\\%02d%02d%02d-%s.png", h.wHour, h.wMinute, h.wSecond, g_vsPhotoNom);
    attend = captureScreen(attendNom, TRUE);
    if (!attend) logf("photo %s : REFUSEE par ViceHook", attendNom);
    else prises++;
}
// (28/12 22h30) FAITS de l'essai de 21h56 (fiches et photos) : la recette officielle RETIRE la peinture 1 (07446F7B a la
// creation, vide apres) et les couches 5 a 9 ; les trois vraies voitures de police relevees (Montagne, Stanier, Lowline)
// portent toutes peinture 1 = 07446F7B et les couches BE2AB100 5EFDCEED C3A8A3FB F124D5AA 3FEE5791. Les ajouts de
// peinture par addVehiclePart et par vehiclePaintNearest sont dits "faits" mais l'emplacement reste VIDE (relu apres,
// et absent de la liste finale) : la voiture reste noire (photo). La peinture passe donc par la fonction du jeu
// elle-meme, _ADD_MOD_ITEM_TO_VEHICLE (vehicule, piece, faux), et le resultat est RELU.
// Blanc du jeu dans la peinture 1 : BF536A49 (table de peintures relevee par Leonida Dispatch).
bool vsPoserPiece(Vehicle v, uint32_t piece) {
    if (essai(L"vs_poser_piece") < 0) return false;
    essaiDebut(L"vs_poser_piece");
    vh::invoke<void>(0xF8D9720AB9633C40ull, v, static_cast<int>(piece), FALSE);
    essaiFin(L"vs_poser_piece");
    return true;
}
void vsPeindre(Vehicle v, bool blanche, const char* pourquoi) {
    static const uint32_t COUCHES_POLICE[5] = {0xBE2AB100u, 0x5EFDCEEDu, 0xC3A8A3FBu, 0xF124D5AAu, 0x3FEE5791u};  // couches 5 a 9 des vraies voitures
    const uint32_t veut = blanche ? 0xBF536A49u : 0x07446F7Bu;
    const uint32_t avant = vsPieceEn(v, VS_COUCHES[0]);
    if (avant != veut) vsPoserPiece(v, veut);
    int couches = 0;
    for (int i = 0; i < 5; i++)
        if (!vsPieceEn(v, VS_COUCHES[4 + i])) vsPoserPiece(v, COUCHES_POLICE[i]), couches++;
    for (int i = 0; i < 4 && pcExiste(v); i++) WAIT(0);
    uint32_t apres = vsPieceEn(v, VS_COUCHES[0]);
    if (apres != veut && pcExiste(v)) {  // la fonction du jeu n'a pas pris : la voie de ViceHook, puis relecture
        addVehiclePart(v, veut);
        for (int i = 0; i < 4 && pcExiste(v); i++) WAIT(0);
        apres = vsPieceEn(v, VS_COUCHES[0]);
    }
    logf("vehicule : peinture (%s, %s) : peinture 1 avant %08X, demandee %08X, relue apres %08X : %s ; %d couche(s) vide(s) remplie(s)", blanche ? "blanche" : "d'origine de la police", pourquoi, avant, veut, apres,
         apres == veut ? "PRISE" : "PAS PRISE", couches);
}
void vsBlanc(Vehicle v, const char* pourquoi) { vsPeindre(v, true, pourquoi); }
bool vsCreer(bool asseoir) {
    const Ped moi = pcMoi();
    if (!vivant(moi)) return false;
    const Vector3 ici = ouEst(moi);
    const float capMoi = capDeg(moi);
    const float devant = capMoi * 0.0174533f + 1.5707963f;  // l'angle de route() : convention mathematique
    static const float RAYON[5] = {6.f, 10.f, 10.f, 12.f, 18.f};
    static const float ANGLE[5] = {0.f, 1.57f, -1.57f, 3.14f, 0.f};
    Vector3 pos{};
    float cap = capMoi;
    int choix = -1;
    for (int i = 0; i < 5 && choix < 0; i++) {
        Vector3 n{};
        float c = 0.f;
        if (!route(ici, RAYON[i], devant + ANGLE[i], &n, &c)) continue;
        if (dist(n, ici) > 25.f || !vsPlaceLibre(n)) continue;
        if (std::fabs(n.z - ici.z) > 4.f) { logf("vehicule : point de route ecarte : %.1f m plus %s que vous (pont, tunnel)", std::fabs(n.z - ici.z), n.z > ici.z ? "haut" : "bas"); continue; }
        pos = n, cap = c, choix = i;
    }
    if (choix < 0) {
        pos = ENTITY::GET_OFFSET_FROM_ENTITY_IN_WORLD_COORDS(moi, Vector3{3.5f, 0.f, 0.f});
        cap = capMoi;
        logf("vehicule : pas de route proche, voiture posee a cote");
    }
    pos.z += 0.5f;
    tirerAutoPolice(true);
    if (!g_autoPolice) {
        pcDire("Aucune voiture de police connue pour l'instant");
        logf("vehicule : creation refusee : aucun modele de voiture de police appris");
        return false;
    }
    Vehicle v{};
    if (!spawnVehicle(g_autoPolice, pos, cap, &v) || !pcExiste(v)) {  // rend la main au jeu quelques images
        pcDire("Le jeu a refus\xC3\xA9 la voiture de service");
        logf("vehicule : creation refusee par le jeu");
        return false;
    }
    uint32_t piecesLues[400];
    const int piecesCreation = getVehicleParts(v, piecesLues, 400);
    const std::vector<uint32_t> aCreation(piecesLues, piecesLues + std::clamp(piecesCreation, 0, 400));
    bool livree = false;
    if (g_livreePolice) {  // la livree officielle du jeu : 0,3 s apres la creation, puis 0,7 s pour que les pieces se posent ; deux coups au plus
        for (int i = 0; i < 9 && pcExiste(v); i++) WAIT(0);
        vsFiche(v, "avant la livree");
        int coups = 0;
        for (; coups < 2 && !livree && pcExiste(v); coups++) {
            essaiDebut(L"vs_livree");
            vh::invoke<void>(0x6641A3E95C5A9BCFull, v, g_livreePolice);
            essaiFin(L"vs_livree");
            for (int i = 0; i < 22 && pcExiste(v); i++) WAIT(0);
            livree = pcExiste(v) && _UNNAMED::VI_IS_LAW_VEHICLE(v) != FALSE;
        }
        logf("vehicule : livree officielle %08X appliquee (%d coup(s)) ; vehicule de police pour le jeu : %d", g_livreePolice, coups, livree ? 1 : 0);
        if (!pcExiste(v)) { pcDire("Le jeu a refus\xC3\xA9 la voiture de service"); return false; }
    }
    if (!livree) {
        if (g_livreePolice) logf("vehicule : livree non reconnue par le jeu : habillage appris (%d pieces)", static_cast<int>(g_piecesPolice.size()));
        int mis = 0;
        for (const uint32_t piece : g_piecesPolice) {
            addVehiclePart(v, piece);
            if (++mis % 3 == 0) WAIT(0);  // trois pieces par tour au plus
            if (!pcExiste(v)) { pcDire("Le jeu a refus\xC3\xA9 la voiture de service"); return false; }
        }
    }
    {
        const int apres = std::clamp(getVehicleParts(v, piecesLues, 400), 0, 400);
        const std::vector<uint32_t> apresL(piecesLues, piecesLues + apres);
        vsFiche(v, "apres la livree");
        std::vector<uint32_t> retirees, manque;
        for (const uint32_t piece : aCreation)
            if (std::find(apresL.begin(), apresL.end(), piece) == apresL.end()) retirees.push_back(piece);
        for (const uint32_t piece : g_piecesPolice)
            if (std::find(apresL.begin(), apresL.end(), piece) == apresL.end()) manque.push_back(piece);
        vsListe("pieces de la creation retirees par la livree", retirees);
        vsListe("pieces de la voiture de police apprise absentes apres la livree", manque);
        const bool completer = livree && !manque.empty() && GetPrivateProfileIntW(L"policier", L"completer_pieces", 1, g_ini.c_str()) != 0;
        int mis = 0, laissees = 0, peintures = 0;
        if (completer) {
            std::vector<uint32_t> empl(manque.size());
            vsEmplacements(manque.data(), static_cast<int>(manque.size()), empl.data());
            for (size_t i = 0; i < manque.size(); i++) {
                const uint32_t e = empl[i];
                // la livree, le chassis, l'usure et la salete de la recette officielle restent ; une couche de peinture
                // de la voiture apprise ne vient que dans une couche VIDE
                if (e == VS_LIVREE || vsEstGarde(e)) { laissees++; continue; }
                if (vsEstCouche(e)) { laissees++; continue; }  // la peinture est posee apres, par vsPeindre
                addVehiclePart(v, manque[i]);
                if (++mis % 3 == 0) WAIT(0);  // trois pieces par tour au plus : au-dela les feux restent morts
                if (!pcExiste(v)) { pcDire("Le jeu a refus\xC3\xA9 la voiture de service"); return false; }
            }
            for (int i = 0; i < 15 && pcExiste(v); i++) WAIT(0);
        }
        const int fin = getVehicleParts(v, piecesLues, 400);
        logf("vehicule : pieces : %d a la creation, %d apres la livree (%d retirees) ; voiture de police apprise : %d pieces, %d absentes ici ; %d ajoutees trois par tour (dont %d peintures dans une couche vide), %d laissees a la recette ; a la fin %d pieces, vehicule de police : %d",
             piecesCreation, apres, static_cast<int>(retirees.size()), static_cast<int>(g_piecesPolice.size()), static_cast<int>(manque.size()), mis, peintures, laissees, fin, _UNNAMED::VI_IS_LAW_VEHICLE(v) != FALSE ? 1 : 0);
        // Couleur : "blanche" au menu F5 peint la carrosserie ; "d'origine" garde la peinture de la recette, et si la
        // peinture 1 est VIDE a la fin (carrosserie noire, fait releve) elle est peinte en blanc et le journal le dit.
        vsPeindre(v, g_couleurService == 1, "a la creation");
        for (int i = 0; i < 6 && pcExiste(v); i++) WAIT(0);
        poserAuSol(v, "voiture de service");
        vsFicheComplete(v, "voiture de service a la fin");
        vsPhotoDans(2500, "voiture-creee");
    }
    // (27/12 17h, demande du joueur) "le systeme de traceur doit etre supprime sur les Coquette" : la voiture de service
    // n'est ni volee, ni sous alarme, ni suivie. Trois fonctions du jeu jamais eprouvees ici, chacune sous son essai.
    if (essai(L"vs_pas_volee") >= 0) {
        essaiDebut(L"vs_pas_volee");
        VEHICLE::SET_VEHICLE_IS_STOLEN(v, FALSE);
        VEHICLE::SET_VEHICLE_ALARM(v, FALSE);
        essaiFin(L"vs_pas_volee");
    }
    // (27/12 20h45, retour du joueur : "le traceur est toujours sur les Coquette") Le journal montre 2 etoiles contre
    // vous, score 400, peu apres chaque prise d'une Coquette : le jeu tient ces voitures pour recherchees / suivies.
    // Deux fonctions de plus, lues dans la table du jeu : SET_VEHICLE_IS_WANTED et _SET_VEHICLE_TRACKED_FOR_PLAYER.
    if (essai(L"vs_pas_recherchee") >= 0) {
        essaiDebut(L"vs_pas_recherchee");
        vh::invoke<void>(0x61DEA2C9752A9062ull, v, FALSE);
        essaiFin(L"vs_pas_recherchee");
    }
    if (essai(L"vs_pas_pistee") >= 0) {
        essaiDebut(L"vs_pas_pistee");
        VEHICLE::_0x965BAB901B3D392E(v, FALSE);
        essaiFin(L"vs_pas_pistee");
    }
    // (27/12 20h45, retour du joueur : "les phares de base ne fonctionnent pas") phares remis en mode normal a la creation
    vsPharesLiberer(v);
    if (essai(L"vs_pas_suivie") >= 0) {
        essaiDebut(L"vs_pas_suivie");
        vh::invoke<void>(0xB48B18AC6B115480ull, v, FALSE);  // VEHICLE::_TRACK_VEHICLE_POSITION
        essaiFin(L"vs_pas_suivie");
    }
    pcNoter(v);
    pcPrendre(v);  // le jeu ne l'efface pas quand le policier s'eloigne
    g_pcAuto = v;
    g_vsVerrouMis = false, g_vsRoulable = true, g_vsPerduT = 0, g_vsVoleT = 0;
    if (essai(L"vs_moteur") >= 0) {
        essaiDebut(L"vs_moteur");
        VEHICLE::SET_VEHICLE_ENGINE_ON(v, TRUE, TRUE, FALSE);
        essaiFin(L"vs_moteur");
    } else logf("vehicule : repli : moteur laisse eteint");
    VEHICLE::_0x1B9107B9A2DDFF65(v, FALSE);
    g_pcSireneDite = false, g_vsGyro = false, g_vsSon = false;
    g_vsAssisVerifie = true;
    const Ped maintenant = pcMoi();  // relu : la creation a rendu la main au jeu
    if (asseoir && vivant(maintenant) && !pcEnAuto(maintenant)) {
        if (essai(L"vs_joueur_au_volant") >= 0) {
            const Ped agent = pcExiste(g_service.agent) ? g_service.agent : maintenant;
            essaiDebut(L"vs_joueur_au_volant");
            PED::SET_PED_INTO_VEHICLE(agent, v, -1);
            essaiFin(L"vs_joueur_au_volant");
            g_vsAssisT = GetTickCount64() + 700, g_vsAssisVerifie = false;
        } else {
            logf("vehicule : repli : le policier reste a pied a cote de sa voiture");
            pcDire("Votre voiture de service est gar\xC3\xA9" "e \xC3\xA0 c\xC3\xB4t\xC3\xA9 de vous");
        }
    }
    logf("vehicule : voiture de service creee a %.0f m (route %d), cap %.0f", dist(pos, ici), choix, cap);
    return true;
}
void vsValetRetirer() {
    if (g_vsValet.valid()) {
        pcOublier(g_vsValet);
        if (pcExiste(g_vsValet)) supprimer(g_vsValet);
        logf("vehicule : collegue retire (1 agent supprime)");
    }
    g_vsValet = Ped{}, g_vsRappel = 0, g_vsValetLibre = false;
}
bool vsRamener(Ped moi) {  // la voiture est posee sur la route, derriere le policier
    if (!pcExiste(g_pcAuto) || !vivant(moi) || pcAutoDe(moi) == g_pcAuto) return false;  // jamais avec le policier a bord
    const Vector3 ici = ouEst(moi);
    const float devant = capDeg(moi) * 0.0174533f + 1.5707963f;
    Vector3 n{};
    float cap = 0.f;
    if (!route(ici, 30.f, devant + 3.14159f, &n, &cap) || dist(n, ici) < 15.f || dist(n, ici) > 60.f) {
        pcDire("Pas de route proche pour ramener la voiture");
        logf("vehicule : rappel refuse : pas de route entre 15 et 60 m derriere le policier");
        return false;
    }
    const float d = dist(n, ici);
    n.z += 0.5f;
    ENTITY::SET_ENTITY_COORDS_NO_OFFSET(g_pcAuto, n, FALSE, FALSE, FALSE, 0.f);
    ENTITY::SET_ENTITY_HEADING(g_pcAuto, cap);
    pcDire("Un coll\xC3\xA8gue a ramen\xC3\xA9 votre voiture derri\xC3\xA8re vous");
    logf("vehicule : voiture ramenee a %.0f m derriere le policier", d);
    return true;
}
void vsPerdue(const char* pourquoi) {
    logf("vehicule : voiture de service perdue (%s)", pourquoi);
    vsValetRetirer();
    pcOublier(g_pcAuto);
    if (pcExiste(g_pcAuto)) relacher(g_pcAuto);  // une epave ou le policier est peut-etre encore assis n'est pas supprimee
    g_pcAuto = Vehicle{};
    g_pcSireneDite = false, g_vsGyro = false, g_vsSon = false, g_vsVerrouMis = false;
    g_vsRoulable = true, g_vsPerduT = 0, g_vsVoleT = 0;
    pcDire("Voiture de service perdue. Roue : V\xC3\x89HICULE, NOUVELLE VOITURE");
}
void vsRappelSuivre(ULONGLONG t, Ped moi, const Vector3& ici) {
    if (g_vsRappel == 0) return;
    const bool valetLa = g_vsValet.valid() && vivant(g_vsValet);
    if (g_vsRappel == 1) {
        const bool auVolant = valetLa && pcAutoDe(g_vsValet) == g_pcAuto;
        if (!valetLa || (!auVolant && t - g_vsRappelT > 1500) || t - g_vsRappelT > 45000) {
            logf("vehicule : rappel : le collegue n'arrive pas (%s), voiture ramenee autrement", !valetLa ? "disparu" : !auVolant ? "plus au volant" : "45 s");
            vsValetRetirer();
            vsRamener(moi);
            return;
        }
        const float d = dist(ouEst(g_pcAuto), ici);
        const bool monte = pcAutoDe(moi) == g_pcAuto;
        const bool arrive = d < 12.f || (d < 25.f && t - g_vsRappelT > 3000 && VEHICLE::IS_VEHICLE_STOPPED(g_pcAuto) != FALSE);
        if (monte || arrive) {
            if (!monte) pcStopper(g_vsValet, g_pcAuto, true);
            TASK::TASK_LEAVE_VEHICLE(g_vsValet, g_pcAuto, 0, Entity{}, 0, 0);
            g_vsRappel = 2, g_vsRappelT = t, g_vsValetLibre = false;
            logf("vehicule : rappel : voiture arrivee a %.0f m en %.0f s, le collegue descend", d, static_cast<float>(t - g_vsRappelOrdre) / 1000.f);
            return;
        }
        if (t - g_vsRappelOrdre >= 4000 && auVolant) {  // l'ordre est redonne : la police du jeu a pu le lui retirer
            g_vsRappelOrdre = t;
            conduire(g_vsValet, g_pcAuto, Ped{}, ici, 1);
        }
        return;
    }
    // etape 2 : il descend, s'eloigne a pied, puis disparait
    if (!valetLa) {
        vsValetRetirer();
        return;
    }
    const bool assis = pcEnAuto(g_vsValet);
    if (!g_vsValetLibre && t - g_vsRappelT >= 2500 && !assis) {
        g_vsValetLibre = true;
        bloquer(g_vsValet, false);
        TASK::TASK_WANDER_STANDARD(g_vsValet, 10.f, 10);
    }
    if ((assis && t - g_vsRappelT > 6000) || dist(ouEst(g_vsValet), ici) > 60.f || t - g_vsRappelT > 40000) vsValetRetirer();
}

// ---- le radar (27/12 soir, demande du joueur) ------------------------------------------------------------------------
// Au volant de la voiture de service : vitesse et plaque de la voiture devant et de celle derriere, dans un petit bandeau en
// haut. Lecture seule, 4 fois par seconde ; la liste des voitures proches est relevee 2 fois par seconde. Devant, la voiture
// deja pointee par la roue passe avant toute autre. [policier] radar (1 en marche, garde le choix de la roue), radar_seuil
// (km/h, quand le jeu ne donne pas la limite de la route). Cles d'essai : pc_plaque, vs_limite_route. Journal : "radar :".
struct VsCible {
    Vehicle v;
    float kmh = 0.f, limite = 0.f;  // limite : 0 si inconnue
    char plaque[12] = "---";
    bool lue = false, exces = false, dit = false;
    ULONGLONG plaqueT = 0, limiteT = 0;
};
VsCible g_vsRad[2];             // 0 devant, 1 derriere
int g_vsRadar = -1;             // -1 : reglage pas encore lu
bool g_vsRadarVerrou = false;   // la lecture est figee
bool g_vsRadarVisible = false;
ULONGLONG g_vsRadarT = 0;
char g_vsRadarTxt[2][80] = {};
bool vsRadarOn() {  // (27/12 19h, demande du joueur : "enleve le radar de vehicule") retire de la roue et de l'ecran ; coupe ici
    g_vsRadar = 0;
    return false;
}
float vsLimiteRoute(Vehicle v) {  // km/h, 0 si le jeu ne la donne pas ; l'unite rendue n'est pas connue : le journal ecrit la valeur brute
    if (essai(L"vs_limite_route") < 0) return 0.f;
    essaiDebut(L"vs_limite_route");
    const float brut = vh::invoke<float>(0x0E2EAF351DD42328ull, v, FALSE);  // VEHICLE::_GET_SEGMENT_SPEED_LIMIT_FOR_VEHICLE
    essaiFin(L"vs_limite_route");
    static int dits = 0;
    static float dernier = -1.f;
    if (dits < 12 && brut != dernier) dits++, dernier = brut, logf("radar : limite de la route rendue par le jeu : %.2f (prise pour des m/s entre 5 et 42)", brut);
    return brut >= 5.f && brut <= 42.f ? brut * 3.6f : 0.f;
}
void vsRadarEcrire() {
    for (int k = 0; k < 2; k++) {
        const VsCible& c = g_vsRad[k];
        const char* ou = T(k ? "DERRI\xC3\x88RE" : "DEVANT");
        char lim[24] = "";
        if (c.limite > 0.f) snprintf(lim, sizeof(lim), " / %.0f", c.limite);
        if (!c.v.valid()) snprintf(g_vsRadarTxt[k], sizeof(g_vsRadarTxt[k]), "%s   ---", ou);
        else snprintf(g_vsRadarTxt[k], sizeof(g_vsRadarTxt[k]), "%s   %.0f%s km/h   %s%s%s", ou, c.kmh, lim, c.plaque, c.exces ? "   " : "", c.exces ? T("EXC\xC3\x88S") : "");
    }
}
void vsRadarTick(ULONGLONG t, Ped moi) {
    if (t - g_vsRadarT < 250) return;
    g_vsRadarT = t;
    g_vsRadarVisible = vsRadarOn() && pcExiste(g_pcAuto) && pcAutoDe(moi) == g_pcAuto && !g_zoneScripteeVu() && !(g_missionT && t - g_missionT < 20000);
    if (g_vsRadarVerrou) return;  // la lecture reste telle quelle, meme si vous descendez puis remontez
    if (!g_vsRadarVisible) { g_vsRad[0] = g_vsRad[1] = VsCible{}; return; }
    const Vector3 o = ouEst(g_pcAuto), f = ENTITY::GET_ENTITY_FORWARD_VECTOR(g_pcAuto);
    const float fn = std::max(std::sqrt(f.x * f.x + f.y * f.y), 0.01f), fx = f.x / fn, fy = f.y / fn;
    Vehicle trouve[2]{};
    float mieux[2] = {60.f, 40.f};  // portee devant, derriere
    if (g_pcSujet.genre == PC_S_VEHICULE && pcExiste(g_pcSujet.veh) && !(g_pcSujet.veh == g_pcAuto)) {
        const Vector3 p = ouEst(g_pcSujet.veh);
        const float av = (p.x - o.x) * fx + (p.y - o.y) * fy;
        if (av > 2.f && av < 60.f) trouve[0] = g_pcSujet.veh, mieux[0] = 0.f;  // la voiture pointee : aucune autre ne passe devant elle
    }
    static Vehicle proches[48];
    static int nb = 0;
    static ULONGLONG procheT = 0, pas = 500;
    if (t - procheT >= pas) {
        procheT = t, pas = 500, nb = 0;
        int n = -1;
        if (essai(L"ia_autos") >= 0) {
            essaiDebut(L"ia_autos");
            n = worldGetNear(VH_WORLD_VEHICLES, &o, 60.f, proches, 48);
            essaiFin(L"ia_autos");
        }
        if (n >= 0) nb = std::min(n, 48);
        else {  // fonction absente : l'ancien releve, une fois par seconde
            pas = 1000;
            static std::vector<Vehicle> pres;
            pcVehiculesPres(o, 60.f, pres);
            for (const Vehicle v : pres)
                if (nb < 48) proches[nb++] = v;
        }
    }
    for (int i = 0; i < nb; i++) {
        const Vehicle v = proches[i];
        if (v == g_pcAuto || v == trouve[0] || !pcExiste(v) || pcEstNotre(v)) continue;
        const Vector3 p = ouEst(v);
        const float dx = p.x - o.x, dy = p.y - o.y, av = dx * fx + dy * fy, d = std::fabs(av);
        const int k = av > 0.f ? 0 : 1;
        if (d < 2.f || d >= mieux[k] || std::fabs(dx * fy - dy * fx) > 2.2f + d * 0.05f || std::fabs(p.z - o.z - f.z * av) > 4.f) continue;
        if (pcVitesse(v) < 0.5f && VEHICLE::IS_VEHICLE_SEAT_FREE(v, -1) != FALSE) continue;  // garee
        trouve[k] = v, mieux[k] = d;
    }
    for (int k = 0; k < 2; k++) {
        VsCible& c = g_vsRad[k];
        if (!(c.v == trouve[k])) c = VsCible{}, c.v = trouve[k];
        if (!c.v.valid()) continue;
        c.kmh = pcVitesse(c.v) * 3.6f;
        if (!c.lue && t - c.plaqueT >= 1000) {
            c.plaqueT = t;
            c.lue = pcPlaqueVraie(c.v, c.plaque, sizeof(c.plaque));
            if (!c.lue) snprintf(c.plaque, sizeof(c.plaque), "---");
            static int dits = 0;
            if (dits < 8) dits++, logf("radar : plaque %s : %s", k ? "derriere" : "devant", c.lue ? c.plaque : "illisible pour l'instant");
        }
        if (t - c.limiteT >= 1000) c.limiteT = t, c.limite = vsLimiteRoute(c.v);
        static int seuil = 0;
        if (!seuil) seuil = std::max(static_cast<int>(GetPrivateProfileIntW(L"policier", L"radar_seuil", 90, g_ini.c_str())), 10);
        c.exces = c.kmh > (c.limite > 0.f ? c.limite * 1.1f + 5.f : static_cast<float>(seuil));  // tolerance : 10 % et 5 km/h
        if (c.exces && !c.dit) {
            c.dit = true;
            logf("radar : exces de vitesse %s : %.0f km/h, plaque %s, %s %.0f", k ? "derriere" : "devant", c.kmh, c.plaque, c.limite > 0.f ? "limite du jeu" : "seuil fixe", c.limite > 0.f ? c.limite : static_cast<float>(seuil));
        }
    }
    vsRadarEcrire();
}
void vsRadarDessin() {
    if (!cfg.avis || !g_vsRadarVisible || !g_vsRadarTxt[0][0]) return;
    const float w = std::max({0.20f, getTextWidth(g_vsRadarTxt[0], 0.017f) + 0.016f, getTextWidth(g_vsRadarTxt[1], 0.017f) + 0.016f}), x = 0.5f - w * 0.5f;
    stPanneau(x - 0.004f, 0.033f, w + 0.008f, 0.052f, 0.007f);
    if (g_vsRadarVerrou) drawGradient(x - 0.001f, 0.040f, 0.0026f, 0.038f, PC_JAUNE, PC_JAUNE, 0, 0.0015f, 0.f);  // un trait or : lecture figee
    for (int k = 0; k < 2; k++)
        drawText(g_vsRadarTxt[k], x + 0.008f, 0.039f + 0.021f * static_cast<float>(k), 0.017f, g_vsRad[k].exces ? PC_ROUGE : g_vsRadarVerrou ? PC_JAUNE : g_vsRad[k].v.valid() ? PC_BLANC : PC_SOMBRE, 0);
}

// ---- les six fonctions du module -----------------------------------------------------------------------------------
void vsDebut() {
    g_vsRadarVerrou = false, g_vsRadarVisible = false, g_vsRadar = -1;
    g_vsVerrou = false, g_vsVerrouMis = false, g_vsGyro = false, g_vsSon = false, g_vsRoulable = true;
    g_vsRappel = 0, g_vsValet = Ped{}, g_vsValetLibre = false;
    g_vsRappelT = 0, g_vsRappelOrdre = 0, g_vsScanT = 0, g_vsEtatT = 0, g_vsAssisT = 0;
    g_vsPerduT = 0, g_vsVoleT = 0, g_vsJournalT = 0;
    g_vsAssisVerifie = true, g_vsLigne[0] = 0;
    g_pcAuto = Vehicle{}, g_pcSireneDite = false;
    g_vsFusilPris = false, g_vsCoffreFermerT = 0;
    const bool ok = vsCreer(true);
    logf("vehicule : module demarre, voiture de service : %s", ok ? "oui" : "non");
}
void vsTick(ULONGLONG t) {
    const Ped moi = pcMoi();
    if (!vivant(moi)) { g_vsRadarVisible = false; return; }
    vsRadarTick(t, moi);
    if (g_vsCoffreFermerT && t >= g_vsCoffreFermerT) {  // le coffre ouvert pour le fusil se referme
        g_vsCoffreFermerT = 0;
        if (pcExiste(g_pcAuto)) VEHICLE::SET_VEHICLE_DOOR_SHUT(g_pcAuto, 5, FALSE);
    }
    if (!g_vsAssisVerifie && t >= g_vsAssisT) {  // la mise au volant a-t-elle pris ?
        g_vsAssisVerifie = true;
        const bool assis = pcExiste(g_pcAuto) && pcAutoDe(moi) == g_pcAuto;
        logf("vehicule : assis = %d", assis ? 1 : 0);
        if (assis) pcDire("En service, \xC3\xA0 bord de votre voiture de patrouille");
        else pcDire("Votre voiture de service est gar\xC3\xA9" "e \xC3\xA0 c\xC3\xB4t\xC3\xA9 de vous");
    }
    if (t - g_vsEtatT >= 250) {
        g_vsEtatT = t;
        const Vector3 ici = ouEst(moi);
        // a) la voiture est-elle perdue ?
        if (g_pcAuto.valid()) {
            const bool existe = pcExiste(g_pcAuto);
            g_vsRoulable = existe && vsRoulable(g_pcAuto);
            if (!g_vsRoulable) {
                if (!g_vsPerduT) g_vsPerduT = t;
                else if (t - g_vsPerduT > 3000) vsPerdue(existe ? "hors d'usage" : "disparue");
            } else g_vsPerduT = 0;
        }
        if (g_pcAuto.valid() && pcExiste(g_pcAuto)) {
            const Vector3 ou = ouEst(g_pcAuto);
            const float d = dist(ou, ici);
            const bool dedans = pcAutoDe(moi) == g_pcAuto;
            // (27/12 16h, demande du joueur) "la sirene doit rester quand je sors du vehicule pour que la circulation reste
            // stoppee, sans le son si possible" : si les gyrophares etaient allumes au volant, ils sont rallumes a la
            // descente, son coupe, et tenus allumes tant que vous etes dehors. En remontant, le son est rendu (les feux
            // restent : la touche du jeu ou la roue les eteint). [policier] gyro_a_pied=0 coupe.
            {
                static bool allumeAuVolant = false, tenuDehors = false, etaitDedans = false;
                const bool allume = pcSireneAllumee(g_pcAuto);
                if (dedans) {
                    if (tenuDehors) {
                        tenuDehors = false;
                        VEHICLE::SET_VEHICLE_HAS_MUTED_SIRENS(g_pcAuto, (g_vsGyro && !g_vsSon) ? TRUE : FALSE);
                        logf("vehicule : vous remontez : le son de la sirene est rendu");
                    }
                    allumeAuVolant = allume;
                    {  // (27/12 21h30) au volant : phares (vsPharesTick) ; la voiture n'est ni recherchee ni pistee
                        static ULONGLONG suiviT = 0;
                        vsPharesTick(t);
                        vsPhotoTick(t);
                        {  // "blanche" choisi au menu pendant le service : la voiture en cours est repeinte tout de suite
                            static int couleurVue = -1;
                            static Vehicle couleurDe;
                            if (!(couleurDe == g_pcAuto)) couleurDe = g_pcAuto, couleurVue = g_couleurService;
                            if (couleurVue != g_couleurService) {
                                couleurVue = g_couleurService;
                                if (g_couleurService == 1) vsBlanc(g_pcAuto, "choix du menu, en service");
                            }
                        }
                        if (t - suiviT >= 3000) {
                            suiviT = t;
                            if (essai(L"vs_pas_recherchee") > 0) vh::invoke<void>(0x61DEA2C9752A9062ull, g_pcAuto, FALSE);
                            if (essai(L"vs_pas_pistee") > 0) VEHICLE::_0x965BAB901B3D392E(g_pcAuto, FALSE);
                            if (essai(L"vs_pas_volee") > 0) VEHICLE::SET_VEHICLE_IS_STOLEN(g_pcAuto, FALSE);
                        }
                    }
                    // (27/12 17h, retour du joueur : "le gyrophare ne reste pas allume quand je sors") Le jeu coupe le moteur
                    // a la descente, et moteur coupe la rampe reste eteinte meme quand il dit "sirene allumee" (constat
                    // lu dans les notes du mod Leonida Dispatch). Le moteur est donc garde en marche tant que les
                    // gyrophares sont allumes : l'ordre est donne AVANT que vous descendiez.
                    static int moteurTenu = -1;
                    if (const int veut = allume ? 1 : 0; veut != moteurTenu && essai(L"vs_moteur_tenu") >= 0) {
                        moteurTenu = veut;
                        essaiDebut(L"vs_moteur_tenu");
                        VEHICLE::SET_VEHICLE_KEEP_ENGINE_ON_WHEN_ABANDONED(g_pcAuto, allume ? TRUE : FALSE);
                        essaiFin(L"vs_moteur_tenu");
                    }
                } else if (etaitDedans && allumeAuVolant && GetPrivateProfileIntW(L"policier", L"gyro_a_pied", 1, g_ini.c_str()) != 0) {
                    tenuDehors = true;
                    logf("vehicule : vous descendez gyrophares allumes : moteur garde en marche, gyrophares tenus, sans le son");
                }
                if (!dedans && tenuDehors) {
                    if (d > 150.f) tenuDehors = false;  // vous etes parti : la voiture est laissee au jeu
                    else {
                        static ULONGLONG dehorsT = 0, ditT = 0;
                        if (t - dehorsT >= 1000) {  // une fois par seconde : moteur, puis gyrophares, puis le son coupe (dans cet ordre)
                            dehorsT = t;
                            VEHICLE::SET_VEHICLE_ENGINE_ON(g_pcAuto, TRUE, TRUE, FALSE);
                            if (essai(L"vs_sirene_sans_conducteur") >= 0) {
                                essaiDebut(L"vs_sirene_sans_conducteur");
                                AUDIO::SET_SIREN_WITH_NO_DRIVER(g_pcAuto, TRUE);
                                essaiFin(L"vs_sirene_sans_conducteur");
                            }
                            if (!allume) VEHICLE::_0x1B9107B9A2DDFF65(g_pcAuto, TRUE);
                            // (27/12 soir, FAIT lu dans le depot leonida-patrol, pas son code) La rampe a un "etat" a part de
                            // l'interrupteur de sirene : VEHICLE::_SET_EMERGENCY_VEHICLE_SIREN_STATE(voiture, motif 1-5, 0, 0),
                            // a renvoyer apres avoir remis le moteur en marche. Jamais eprouvee ici : sous essai.
                            if (essai(L"vs_etat_rampe") >= 0) {
                                essaiDebut(L"vs_etat_rampe");
                                vh::invoke<void>(0x23E82748BCEE97B8ull, g_pcAuto, 1, 0, 0);
                                essaiFin(L"vs_etat_rampe");
                            }
                            VEHICLE::SET_VEHICLE_HAS_MUTED_SIRENS(g_pcAuto, TRUE);
                            if (t - ditT >= 5000) ditT = t, logf("vehicule : a pied : le jeu dit sirene allumee %d", pcSireneAllumee(g_pcAuto) ? 1 : 0);
                        }
                        g_pcSireneDite = true;
                    }
                }
                etaitDedans = dedans;
            }
            // volee : un autre que le policier ou son collegue est au volant, loin de lui
            // (26/12 20:00, controle par 10 agents) pres de la voiture le resultat ne servait pas, mais relancait le releve de tous les personnages
            const Ped cond = dedans || d <= 30.f ? Ped{} : pcSiege(g_pcAuto, -1);
            if (cond.valid() && !(cond == moi) && !(cond == g_vsValet) && !arEstGarde(cond) && d > 30.f) {  // un suspect menotte a bord n'est pas un voleur
                if (!g_vsVoleT) g_vsVoleT = t;
                else if (t - g_vsVoleT > 5000) vsPerdue("volee");
            } else g_vsVoleT = 0;
            // b) le verrou suit le policier
            if (g_pcAuto.valid()) {
                bool veut = g_vsVerrouMis;
                if (!g_vsVerrou || g_vsRappel != 0 || dedans || d < 3.5f) veut = false;
                else if (d > 10.f) veut = true;
                if (veut != g_vsVerrouMis) vsVerrouiller(veut);
            }
        }
        // d) le rappel
        if (g_vsRappel != 0) {
            if (pcExiste(g_pcAuto)) vsRappelSuivre(t, moi, ici);
            else vsValetRetirer();
        }
        // f) la ligne d'etat
        g_vsLigne[0] = 0;
        if (!g_pcAuto.valid()) snprintf(g_vsLigne, sizeof(g_vsLigne), "%s", T("Voiture de service : aucune"));
        else if (!pcEnAuto(moi) && pcExiste(g_pcAuto))
            snprintf(g_vsLigne, sizeof(g_vsLigne), T("Voiture de service : %.0f m%s"), dist(ouEst(g_pcAuto), ici), g_vsVerrouMis ? T(", verrouill\xC3\xA9" "e") : "");
    }
}
void vsDessin() {
    vsRadarDessin();
    if (!cfg.avis || !g_vsLigne[0]) return;
    stPastille(g_vsLigne, 0.010f, 0.804f, 0.016f, PC_GRIS);
}
void vsFin() {
    g_vsRadarVerrou = false, g_vsRadarVisible = false, g_vsRad[0] = g_vsRad[1] = VsCible{};
    vsValetRetirer();
    if (pcExiste(g_pcAuto)) {
        VEHICLE::_0x1B9107B9A2DDFF65(g_pcAuto, FALSE);
        const Ped moi = pcMoi();
        if (vivant(moi) && pcAutoDe(moi) == g_pcAuto) {  // le policier descend avant que la voiture soit retiree
            if (essai(L"vs_sortie_immediate") >= 0) {
                essaiDebut(L"vs_sortie_immediate");
                PED::_WARP_PED_OUT_OF_VEHICLE(moi);
                essaiFin(L"vs_sortie_immediate");
                logf("vehicule : fin : policier sorti de la voiture");
            } else {
                const Vector3 dehors = ENTITY::GET_OFFSET_FROM_ENTITY_IN_WORLD_COORDS(g_pcAuto, Vector3{-2.5f, 0.f, 0.f});
                ENTITY::SET_ENTITY_COORDS_NO_OFFSET(moi, dehors, FALSE, FALSE, FALSE, 0.f);
                logf("vehicule : fin : repli : policier pose a cote de la voiture");
            }
            for (int i = 0; i < 20 && pcAutoDe(pcMoi()) == g_pcAuto; i++) WAIT(0);  // la sortie prend une image ou deux
        }
    }
    if (pcExiste(g_pcAuto) && vivant(pcMoi()) && pcAutoDe(pcMoi()) == g_pcAuto) {  // la sortie n'a pas pris : pas de suppression sous le policier
        logf("vehicule : fin : le policier est encore a bord, voiture rendue au jeu au lieu d'etre supprimee");
        pcOublier(g_pcAuto);
        relacher(g_pcAuto);
    }
    if (g_pcAuto.valid()) logf("vehicule : module arrete");
    // la voiture reste dans g_pcNotres : pcFin la supprime juste apres
    g_pcAuto = Vehicle{}, g_pcSireneDite = false;
    g_vsVerrou = false, g_vsVerrouMis = false, g_vsGyro = false, g_vsSon = false, g_vsRoulable = true;
    g_vsRappelT = 0, g_vsRappelOrdre = 0, g_vsScanT = 0, g_vsEtatT = 0, g_vsAssisT = 0;
    g_vsPerduT = 0, g_vsVoleT = 0, g_vsJournalT = 0;
    g_vsAssisVerifie = true, g_vsLigne[0] = 0;
}
int vsDispo(int code, const char** pourquoi) {
    const char* non = nullptr;
    const Ped moi = pcMoi();
    if (code == PC_VS_FUSIL) {
        if (!pcExiste(g_pcAuto)) non = "Aucune voiture de service";
        else if (pcEnAuto(moi)) non = "Descendez d'abord";
        else if (dist(ouEst(g_pcAuto), ouEst(moi)) > 6.f) non = "Approchez-vous de votre voiture";
        else if (g_vsFusilPris) non = "Le fusil est d\xC3\xA9j\xC3\xA0 pris";
        if (non && pourquoi) *pourquoi = non;
        return non ? 0 : 1;
    }
    const bool auto_ = pcExiste(g_pcAuto);
    const bool dedans = auto_ && pcAutoDe(moi) == g_pcAuto;
    const float d = auto_ ? dist(ouEst(g_pcAuto), ouEst(moi)) : 0.f;
    switch (code) {
    case PC_VS_RAPPELER:
        if (!auto_) non = "Aucune voiture de service";
        else if (dedans) non = "Vous \xC3\xAAtes \xC3\xA0 bord";
        else if (g_vsRappel != 0) non = "D\xC3\xA9j\xC3\xA0 en route";
        else if (d <= 15.f) non = "Elle est juste l\xC3\xA0";
        break;
    case PC_VS_VERROU:
        if (!auto_) non = "Aucune voiture de service";
        else if (essai(L"vs_verrou") < 0) non = "Verrou indisponible";
        break;
    case PC_VS_GYRO:
    case PC_VS_SIRENE:
        if (!auto_) non = "Aucune voiture de service";
        break;
    case PC_VS_REMPLACER:
        if (auto_ && g_vsRoulable && d <= 300.f) non = "Votre voiture est encore l\xC3\xA0";
        else if (pcEnAuto(moi)) non = "Descendez d'abord";
        break;
    case PC_VS_RADAR:
    case PC_VS_RADAR_VERROU:
        if (!auto_) non = "Aucune voiture de service";
        else if (!dedans) non = "Montez dans votre voiture";
        else if (code == PC_VS_RADAR) break;
        else if (!vsRadarOn()) non = "Allumez d'abord le radar";
        else if (!g_vsRadarVerrou && !g_vsRad[0].v.valid() && !g_vsRad[1].v.valid()) non = "Aucun v\xC3\xA9hicule au radar";
        break;
    default:
        return 0;
    }
    if (non && pourquoi) *pourquoi = non;
    return non ? 0 : 1;
}
bool vsAction(int code) {
    const char* non = nullptr;
    if (!vsDispo(code, &non)) {
        if (non) pcDire(non);
        logf("vehicule : action %d refusee (%s)", code, non ? non : "code inconnu");
        return false;
    }
    const ULONGLONG t = GetTickCount64();
    const Ped moi = pcMoi();
    if (!vivant(moi)) return false;
    const Vector3 ici = ouEst(moi);
    switch (code) {
    case PC_VS_FUSIL: {  // (22/12) le fusil a pompe range dans le coffre de la voiture de service
        if (essai(L"ca_coffre") >= 0) {
            essaiDebut(L"ca_coffre");
            VEHICLE::SET_VEHICLE_DOOR_OPEN(g_pcAuto, 5, FALSE, FALSE);
            essaiFin(L"ca_coffre");
            g_vsCoffreFermerT = t + 3000;
        }
        if (const ArmeFiche* fp = armeFiche(0xE33BF980); fp && fp->grade > carGrade()) {  // (28/12) il s'ouvre avec le grade
            char b[160];
            snprintf(b, sizeof(b), T("Fusil \xC3\xA0 pompe : grade %s requis"), T(CAR_GRADES[fp->grade]));
            pcDire("%s", b);
            return false;
        }
        const bool ok = giveWeapon(moi, 0xE33BF980) != FALSE;  // "Shotgun", le fusil a pompe du jeu
        logf("vehicule : fusil a pompe pris dans le coffre : %s", ok ? "oui" : "refuse par le jeu");
        if (!ok) { pcDire("Le jeu a refus\xC3\xA9 le fusil"); return false; }
        g_vsFusilPris = true;
        pcDire("Fusil \xC3\xA0 pompe pris dans le coffre");
        return true;
    }
    case PC_VS_RAPPELER: {
        const float d = dist(ouEst(g_pcAuto), ici);
        if (g_vsVerrouMis) vsVerrouiller(false);
        const uint64_t cle = d > 120.f ? 0 : cleDe(POLICE[0]);
        if (!cle) {  // loin, hors de vue : elle est posee derriere le policier
            if (d <= 120.f) logf("vehicule : rappel : repli : modele d'agent inconnu");
            return vsRamener(moi);
        }
        const Vector3 porte = ENTITY::GET_OFFSET_FROM_ENTITY_IN_WORLD_COORDS(g_pcAuto, Vector3{-1.5f, 0.f, 0.5f});
        Ped valet{};
        const bool cree = spawnPed(cle, porte, capDeg(g_pcAuto), &valet) != FALSE && pcExiste(valet);  // rend la main au jeu
        if (cree) pcNoter(valet);
        if (!cree || !pcExiste(g_pcAuto) || pcAutoDe(pcMoi()) == g_pcAuto) {  // refuse, ou tout a change pendant la creation
            if (cree) {
                pcOublier(valet);
                supprimer(valet);
            }
            logf("vehicule : rappel : pas de collegue (%s)", cree ? "la situation a change" : "refuse par le jeu");
            return !cree && vsRamener(pcMoi());
        }
        g_vsValet = valet;
        PED::SET_PED_INTO_VEHICLE(valet, g_pcAuto, -1);
        bloquer(valet, true);
        conduire(valet, g_pcAuto, Ped{}, ici, 1);
        g_vsRappel = 1, g_vsRappelT = t, g_vsRappelOrdre = t, g_vsValetLibre = false;
        pcDire("Votre voiture arrive");
        logf("vehicule : rappel : un collegue amene la voiture depuis %.0f m (1 agent cree)", d);
        return true;
    }
    case PC_VS_VERROU:
        g_vsVerrou = !g_vsVerrou;
        if (!g_vsVerrou && g_vsVerrouMis) vsVerrouiller(false);
        pcDire(g_vsVerrou ? "Voiture verrouill\xC3\xA9" "e" : "Voiture d\xC3\xA9verrouill\xC3\xA9" "e");
        return true;
    case PC_VS_RADAR:
        g_vsRadar = vsRadarOn() ? 0 : 1, g_vsRadarVerrou = false, g_vsRadarT = 0;
        WritePrivateProfileStringW(L"policier", L"radar", g_vsRadar ? L"1" : L"0", g_ini.c_str());
        pcDire(g_vsRadar ? "Radar allum\xC3\xA9" : "Radar coup\xC3\xA9");
        return true;
    case PC_VS_RADAR_VERROU: {
        g_vsRadarVerrou = !g_vsRadarVerrou;
        if (!g_vsRadarVerrou) { pcDire("Radar lib\xC3\xA9r\xC3\xA9"); return true; }
        const VsCible& c = g_vsRad[g_vsRad[0].v.valid() ? 0 : 1];
        pcDire("Radar verrouill\xC3\xA9 : %s, %.0f km/h", c.plaque, c.kmh);
        return true;
    }
    case PC_VS_GYRO: {
        const bool allume = pcSireneAllumee(g_pcAuto);
        if (allume && !g_vsSon) {
            vsFeux(false, false);
            pcDire("Gyrophares \xC3\xA9teints");
        } else {  // eteints, ou sirene en marche : gyrophares seuls
            vsFeux(true, false);
            pcDire("Gyrophares allum\xC3\xA9s");
        }
        return true;
    }
    case PC_VS_SIRENE: {
        const bool sonne = pcSireneAllumee(g_pcAuto) && g_vsSon;
        if (sonne) {
            vsFeux(false, false);
            pcDire("Gyrophares \xC3\xA9teints");
        } else {
            vsFeux(true, true);
            pcDire("Sir\xC3\xA8ne en marche");
        }
        return true;
    }
    case PC_VS_REMPLACER: {
        vsValetRetirer();
        if (g_pcAuto.valid()) {
            const Vehicle vieille = g_pcAuto;
            g_pcAuto = Vehicle{};
            g_pcSireneDite = false, g_vsGyro = false, g_vsSon = false, g_vsVerrouMis = false;
            pcOublier(vieille);
            if (pcExiste(vieille)) {
                const bool loin = dist(ouEst(vieille), ici) > 120.f;
                if (loin) supprimer(vieille);
                else relacher(vieille);
                logf("vehicule : ancienne voiture %s", loin ? "supprimee (1 vehicule)" : "rendue au jeu");
            }
        }
        if (!vsCreer(false)) return false;
        g_vsFusilPris = false;  // (22/12) une voiture neuve a son fusil dans le coffre
        pcDire("Nouvelle voiture de service \xC3\xA0 %.0f m", dist(ouEst(g_pcAuto), ouEst(pcMoi())));
        return true;
    }
    }
    return false;
}
void vsRenaitre() {  // apres une mort en service : l'ancienne voiture est rendue au jeu ou retiree, une neuve arrive, policier au volant
    const Ped moi = pcMoi();
    if (!vivant(moi)) return;
    if (pcEnAuto(moi)) { logf("service : de retour, deja en voiture : pas de nouvelle voiture"); return; }
    vsValetRetirer();
    if (g_pcAuto.valid()) {
        const Vehicle vieille = g_pcAuto;
        g_pcAuto = Vehicle{};
        g_pcSireneDite = false, g_vsGyro = false, g_vsSon = false, g_vsVerrouMis = false;
        pcOublier(vieille);
        if (pcExiste(vieille)) {
            if (dist(ouEst(vieille), ouEst(moi)) > 120.f) supprimer(vieille);
            else relacher(vieille);
        }
    }
    g_vsFusilPris = false;
    serviceEquiper(moi);  // (22/12) taser, Zombix, adrenaline, arme de service, vie et pare-balles, comme a la prise de service
    const bool ok = vsCreer(true);
    logf("service : de retour apres une mort, voiture de service neuve : %s", ok ? "oui" : "non");
    if (ok) pcDire("De retour en service, \xC3\xA0 bord d'une nouvelle voiture");
}

/* MOTS_EN - a coller dans MOTS_EN de plugin.cpp
    {"Aucune voiture de police connue pour l'instant", "No police car known yet"},
    {"Le jeu a refus\xC3\xA9 la voiture de service", "The game refused the service car"},
    {"Votre voiture de service est gar\xC3\xA9" "e \xC3\xA0 c\xC3\xB4t\xC3\xA9 de vous", "Your service car is parked next to you"},
    {"En service, \xC3\xA0 bord de votre voiture de patrouille", "On duty, aboard your patrol car"},
    {"Voiture de service perdue. Roue : V\xC3\x89HICULE, NOUVELLE VOITURE", "Service car lost. Wheel: VEHICLE, NEW CAR"},
    {"Pas de route proche pour ramener la voiture", "No road nearby to bring the car back"},
    {"Un coll\xC3\xA8gue a ramen\xC3\xA9 votre voiture derri\xC3\xA8re vous", "A colleague brought your car back behind you"},
    {"Votre voiture arrive", "Your car is on its way"},
    {"Voiture verrouill\xC3\xA9" "e", "Car locked"},
    {"Voiture d\xC3\xA9verrouill\xC3\xA9" "e", "Car unlocked"},
    {"Gyrophares allum\xC3\xA9s", "Emergency lights on"},
    {"Gyrophares et sir\xC3\xA8ne : utilisez la touche du jeu", "Lights and siren: use the game's own key"},
    {"Gyrophares \xC3\xA9teints", "Emergency lights off"},
    {"Sir\xC3\xA8ne en marche", "Siren on"},
    {"Nouvelle voiture de service \xC3\xA0 %.0f m", "New service car %.0f m away"},
    {"Priorit\xC3\xA9 sir\xC3\xA8ne : activ\xC3\xA9" "e", "Siren right of way: on"},
    {"Priorit\xC3\xA9 sir\xC3\xA8ne : coup\xC3\xA9" "e", "Siren right of way: off"},
    {"Voiture de service : %.0f m%s", "Service car: %.0f m%s"},
    {", verrouill\xC3\xA9" "e", ", locked"},
    {"Voiture de service : aucune", "Service car: none"},
    {"Priorit\xC3\xA9 : %d v\xC3\xA9hicule(s) se rangent", "Right of way: %d vehicle(s) pulling over"},
    {"Aucune voiture de service", "No service car"},
    {"Vous \xC3\xAAtes \xC3\xA0 bord", "You are aboard"},
    {"Elle est juste l\xC3\xA0", "It is right here"},
    {"D\xC3\xA9j\xC3\xA0 en route", "Already on its way"},
    {"Verrou indisponible", "Lock unavailable"},
    {"Votre voiture est encore l\xC3\xA0", "Your car is still here"},
    {"Descendez d'abord", "Get out first"},
*/
