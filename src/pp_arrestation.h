#ifndef PP_COMMUN_H
#define PP_COMMUN_H
// ---- POLICE PATROUILLE : socle commun des six modules (meme texte dans chaque fichier, seul le premier inclus compte) ----
enum PcAction : int {
    PC_AUCUNE = 0,
    // vehicule (vs)
    PC_VS_RAPPELER = 100, PC_VS_VERROU, PC_VS_GYRO, PC_VS_SIRENE, PC_VS_REMPLACER, PC_VS_PRIORITE, PC_VS_FUSIL,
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
};
enum { PC_S_RIEN = 0, PC_S_PIETON = 1, PC_S_VEHICULE = 2 };          // genre du sujet
enum { PC_T_LIBRE = 0, PC_T_PIETON = 1, PC_T_AUTO = 2 };            // qui tient le sujet : personne, le module pieton, le module controle routier
enum { PC_R_OBEIT = 0, PC_R_FUIT = 1, PC_R_ATTAQUE = 2 };           // reaction d'un PNJ
enum : unsigned {
    PC_F_ARME = 1u, PC_F_COUTEAU = 2u, PC_F_DROGUE = 4u, PC_F_MANDAT = 8u, PC_F_PERMIS = 16u, PC_F_IVRE = 32u, PC_F_FAUX_PAPIERS = 64u,
    PC_F_NERVEUX = 128u, PC_F_VOLE = 256u, PC_F_ASSURANCE = 512u, PC_F_DEFAUT = 1024u, PC_F_VITESSE = 2048u,
};
const uint32_t PC_SC_CARNET = 0x34609DAC, PC_SC_PAIEMENT = 0xFED8352F, PC_SC_GARDE = 0x797321EB, PC_SC_IVRE = 0x3F43F172;  // menu/scenariolist.h, jamais essayes
const uint32_t PC_BLANC = 0xFFFFFFFF, PC_GRIS = 0xC0C0C0FF, PC_SOMBRE = 0x9A9A9AFF, PC_JAUNE = 0xFFD23CFF, PC_VERT = 0x6EE07AFF, PC_ROUGE = 0xE07A6EFF,
               PC_BLEU = 0x1E5AA8FF, PC_FOND = 0x101418D0;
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
void bgDebut(); void bgTick(ULONGLONG t); void bgDessin(); void bgFin(); bool bgAction(int code); int bgDispo(int code, const char** pourquoi);
void arDebut(); void arTick(ULONGLONG t); void arDessin(); void arFin(); bool arAction(int code); int arDispo(int code, const char** pourquoi);
void rpDebut(); void rpTick(ULONGLONG t); void rpDessin(); void rpFin(); bool rpAction(int code); int rpDispo(int code, const char** pourquoi);
bool arEstGarde(Ped e);   // arrestation : cette personne est menottee / gardee par le joueur
int arNombre();           // arrestation : personnes gardees en ce moment
int bgNombre();           // barrage : unites en place
bool bgRetient(Vehicle v); // barrage : ce vehicule est retenu par l'ordre "circulation arretee"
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
        return pcExiste(p) ? p : Ped{};
    }
    if (siege != -1) return Ped{};
    std::vector<Ped> pres;
    pietons(pcMoi(), pres);
    for (const Ped p : pres)
        if (pcExiste(p) && pcEnAuto(p) && PED::GET_VEHICLE_PED_IS_USING(p, FALSE) == v) return p;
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
    static Vehicle tous[300];
    const int n = pcVehicules(tous, 300);
    for (int i = 0; i < n; i++)
        if (pcExiste(tous[i]) && dist(ouEst(tous[i]), centre) <= rayon) out.push_back(tous[i]);
    if (n > 0) return;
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
void pcRepartir(Ped cond, Vehicle v) {  // la voiture arretee reprend sa route au hasard
    if (!pcExiste(v)) return;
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
    g_profil.argent += montant, g_profil.amendes++;
    profilEcrire();
    g_pcAVerser += montant;
    pcAVerserEcrire();
    logf("police : amende de %d $ encaissee (%d amende(s), %d $ au profil, %d $ a verser)", montant, g_profil.amendes, g_profil.argent, g_pcAVerser);
}
void pcVerser() {  // apres le retour au personnage du joueur : les amendes vont dans son portefeuille
    if (g_pcAVerser <= 0 || essai(L"pc_argent") < 0) return;
    essaiDebut(L"pc_argent");
    const BOOL ok = moneyAdd(VH_MONEY_WALLET, g_pcAVerser);
    essaiFin(L"pc_argent");
    logf("police : versement de %d $ : %s", g_pcAVerser, ok ? "fait" : "refuse par le jeu");
    if (!ok) return;
    pcDire("Amendes vers\xC3\xA9" "es dans votre portefeuille : %d $", g_pcAVerser);
    g_pcAVerser = 0;
    pcAVerserEcrire();
}
// Ce qui est vrai pour cette personne / ce vehicule, tire une fois pour toutes (le meme PNJ repond toujours pareil).
// Les controles ne font que le reveler dans g_pcSujet.faits.
unsigned pcVerite(Ped e, Vehicle v) {
    unsigned f = 0;
    if (e.valid()) {
        if (pcExiste(e) && WEAPON::IS_PED_ARMED(e, 6)) f |= PC_F_ARME;
        if (hasard(e, e, 101) < 5u) f |= PC_F_ARME;
        if (hasard(e, e, 102) < 6u) f |= PC_F_COUTEAU;
        if (hasard(e, e, 103) < 10u) f |= PC_F_DROGUE;
        if (hasard(e, e, 104) < 5u) f |= PC_F_MANDAT;
        if (hasard(e, e, 105) < 8u) f |= PC_F_PERMIS;
        if (hasard(e, e, 106) < 7u) f |= PC_F_IVRE;
        if (hasard(e, e, 107) < 4u) f |= PC_F_FAUX_PAPIERS;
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
int pcMontant(unsigned faits) {  // l'amende pour les faits etablis : de 25 a 500 $
    int m = 0;
    if (faits & PC_F_DEFAUT) m += 50;
    if (faits & PC_F_VITESSE) m += 150;
    if (faits & PC_F_COUTEAU) m += 150;
    if (faits & PC_F_ASSURANCE) m += 200;
    if (faits & PC_F_PERMIS) m += 250;
    if (faits & PC_F_IVRE) m += 300;
    if (faits & PC_F_FAUX_PAPIERS) m += 350;
    if (faits & PC_F_DROGUE) m += 400;
    return std::clamp(m, 25, 500);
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
    const unsigned refus = 12u + static_cast<unsigned>(std::clamp(montant, 0, 500) / 25) + (pcGrave(verite) || (verite & PC_F_DROGUE) ? 25u : 0u);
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
void pcSujetChercher() {
    PcSujet s;
    const Ped moi = pcMoi();
    if (!vivant(moi)) { g_pcSujet = s; return; }
    const Vector3 ici = ouEst(moi);
    const float cap = ENTITY::GET_ENTITY_HEADING(moi) * 0.0174533f;
    const float ax = -std::sin(cap), ay = std::cos(cap);
    const Vehicle mienne = pcAutoDe(moi);
    const bool auVolant = mienne.valid();
    Ped qui{};
    Vehicle quoi{};
    const Entity vise = pcVise();
    if (vise.valid() && !(vise == moi) && !pcEstNotre(vise)) {
        if (pcEstPed(vise)) { if (pcAdmis(vise, moi)) qui = vise; }
        else if (pcEstVeh(vise) && !(vise == mienne)) quoi = vise;
    }
    if (!qui.valid() && !quoi.valid()) {
        std::vector<Ped> pres;
        pietons(moi, pres);
        float mieux = 1e9f;
        for (const Ped e : pres) {
            if (!pcAdmis(e, moi)) continue;
            const Vector3 p = ouEst(e);
            const float dx = p.x - ici.x, dy = p.y - ici.y;
            const float d = std::sqrt(dx * dx + dy * dy);
            if (std::fabs(p.z - ici.z) > 3.f) continue;
            const bool assis = pcEnAuto(e);
            if (auVolant && !assis) continue;
            if (assis && auVolant && PED::GET_VEHICLE_PED_IS_USING(e, FALSE) == mienne) continue;
            const float av = d > 0.05f ? (dx * ax + dy * ay) / d : 1.f;  // 1 : droit devant
            if (d > (auVolant ? 35.f : assis ? 9.f : 6.f) || av < (auVolant ? 0.90f : 0.45f)) continue;
            const float note = d * (1.7f - av);
            if (note < mieux) mieux = note, qui = e;
        }
    }
    if (qui.valid() && pcEnAuto(qui)) {
        quoi = PED::GET_VEHICLE_PED_IS_USING(qui, FALSE);
        const Ped cond = pcSiege(quoi, -1);
        if (cond.valid() && pcAdmis(cond, moi)) qui = cond;
    } else if (!qui.valid() && quoi.valid()) {
        const Ped cond = pcSiege(quoi, -1);
        if (cond.valid() && pcAdmis(cond, moi)) qui = cond;
    } else if (!qui.valid() && !auVolant && essai(L"voiture_la_plus_proche") >= 0) {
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
    s.genre = quoi.valid() ? PC_S_VEHICULE : qui.valid() ? PC_S_PIETON : PC_S_RIEN;
    if (s.genre != PC_S_RIEN) s.d = dist(ici, ouEst(quoi.valid() ? quoi : qui));
    g_pcSujet = s;
}
// ---- les quatre points d'entree appeles par plugin.cpp -----------------------------------------------------------
void pcDebut() {  // juste apres la prise de service reussie (fibre du script)
    g_pcSujet = PcSujet{}, g_pcSujetT = 0, g_pcControles = 0;
    g_pcFiche = PcFiche{}, g_pcBandeau = PcBandeau{};
    g_pcAVerser = static_cast<int>(GetPrivateProfileIntW(L"carriere", L"a_verser", 0, g_car.c_str()));
    logf("police : modules demarres (%d $ a verser)", g_pcAVerser);
    vsDebut(), ptDebut(), caDebut(), bgDebut(), arDebut(), rpDebut();
}
void pcTick(ULONGLONG t) {  // a chaque image, fibre du script
    if (!g_service.actif) return;
    if (g_pcSujet.tenu == PC_T_LIBRE && !g_roue && t - g_pcSujetT >= 200) g_pcSujetT = t, pcSujetChercher();
    vsTick(t), ptTick(t), caTick(t), bgTick(t), arTick(t), rpTick(t);
}
void pcDessin() {  // a chaque image, fibre de l'affichage
    if (!g_service.actif) return;
    const ULONGLONG t = GetTickCount64();
    if (g_pcBandeau.s[0] && t < g_pcBandeau.fin) {
        drawRect(0.30f, 0.088f, 0.40f, 0.040f, PC_FOND);
        drawText(g_pcBandeau.s, 0.5f, 0.096f, 0.022f, g_pcBandeau.c, 1);
    }
    if (g_pcFiche.titre[0] && (!g_pcFiche.fin || t < g_pcFiche.fin)) {
        const float x = 0.715f, y = 0.30f, w = 0.265f, h = 0.027f;
        drawRect(x, y, w, 0.040f + h * static_cast<float>(g_pcFiche.n) + 0.010f, PC_FOND);
        drawRect(x, y, w, 0.036f, PC_BLEU);
        drawText(g_pcFiche.titre, x + 0.008f, y + 0.007f, 0.022f, PC_BLANC, 0);
        for (int i = 0; i < g_pcFiche.n; i++) drawText(g_pcFiche.l[i], x + 0.008f, y + 0.044f + h * static_cast<float>(i), 0.018f, g_pcFiche.c[i], 0);
    }
    vsDessin(), ptDessin(), caDessin(), bgDessin(), arDessin(), rpDessin();
}
void pcFin() {  // fin de service ou mod coupe (fibre du script) : chaque module rend tout ce qu'il a pris ou cree
    rpFin(), arFin(), caFin(), ptFin(), bgFin(), vsFin();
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
    case 4: return bgDispo(code, pourquoi);
    case 5: return arDispo(code, pourquoi);
    case 6: return rpDispo(code, pourquoi);
    }
    return 0;
}
bool pcAction(int code) {  // la roue a choisi une action (fibre du script)
    logf("police : action %d", code);
    switch (code / 100) {
    case 1: return vsAction(code);
    case 2: return ptAction(code);
    case 3: return caAction(code);
    case 4: return bgAction(code);
    case 5: return arAction(code);
    case 6: return rpAction(code);
    }
    return false;
}
#endif  // PP_COMMUN_H

// ====================================================================================================================
// ---- POLICE PATROUILLE : module ARRESTATION (menottes, garde, embarquement, transport, renforts) -------------------
// Codes 500 a 508. Les personnes gardees sont des PNJ du jeu (jamais crees ici) : elles sont prises avec pcPrendre() et
// rendues avec pcLiberer(). Le transport est une voiture de police et deux agents crees ici (notes dans g_pcNotres).
// Rien n'attend : tout est fait d'etats et d'heures. arDispo() ne lit que de la memoire et des fonctions eprouvees ; ce
// qui demande une fonction protegee (siege libre, blesse proche) est releve une fois par seconde par arTick().
// ====================================================================================================================
enum { AR_DEBOUT = 1, AR_MONTE = 2, AR_A_BORD = 3, AR_VERS_TRANSPORT = 4, AR_PARTI = 5, AR_DEPOSE = 6 };  // 6 (26/12) : remis au commissariat, il y entre seul
const char* const AR_ETATS[6] = {"?", "debout", "monte", "a bord", "vers le transport", "parti"};
// (27/12, "quand la personne est menottee, qu'elle rentre dans la voiture correctement, elle se fait teleporter
// parfois") Cause : elle etait posee sur le siege 8 s apres l'ordre (12 s pour le transport), meme en train de marcher
// vers la voiture, et l'ordre lui-meme expirait au bout de 15 s. Maintenant on la laisse marcher tant qu'elle avance ou
// qu'elle monte ; l'ordre est redonne si elle reste plantee 5 s ; elle n'est posee sur le siege qu'en dernier recours
// (3 ordres sans effet, ou 60 s).
void arMonter(Ped e, Vehicle v, int siege);
struct ArPas {
    Vector3 ou{};
    ULONGLONG vuT = 0, avanceT = 0;
    int ordres = 0;
};
void arPasDebut(ArPas& p, Ped e, ULONGLONG t) { p.ou = ouEst(e), p.vuT = p.avanceT = t, p.ordres = 1; }
// 0 : elle avance ou monte ; 1 : plantee, l'ordre vient d'etre redonne ; 2 : rien n'y fait, dernier recours
int arPasSuivre(ArPas& p, Ped e, Vehicle v, int siege, ULONGLONG debut, ULONGLONG t) {
    if (t - p.vuT >= 1000) {
        const Vector3 ici = ouEst(e);
        if (dist(ici, p.ou) > 0.5f || PED::IS_PED_GETTING_INTO_A_VEHICLE(e) || PED::IS_PED_RAGDOLL(e)) p.avanceT = t;
        p.ou = ici, p.vuT = t;
    }
    if (t - debut > 60000) return 2;
    if (t - p.avanceT < 5000) return 0;
    if (p.ordres >= 3) return 2;
    p.ordres++, p.avanceT = t;
    logf("arrestation : %s reste sur place a %.0f m de la voiture : ordre de monter redonne (%d/3)", nom(e), static_cast<double>(dist(ouEst(e), ouEst(v))), p.ordres);
    arMonter(e, v, siege);
    return 1;
}
struct ArGarde {
    ArPas pas;
    ULONGLONG forceT = 0;      // heure de la montee forcee
    Ped e{};
    int etat = AR_DEBOUT;
    ULONGLONG depuis = 0, ordre = 0, etatT = 0;
    int siege = 0;
    bool suit = false;
    bool force = false;        // la montee forcee a deja ete tentee
    bool suspect = false;      // (26/12) il avait une fiche de suspect quand il a ete menotte : prime au transport
    bool prime = false;        // la prime a deja ete versee
    ULONGLONG loinT = 0;       // depuis quand le joueur est trop loin
    ULONGLONG horsT = 0;       // a bord : depuis quand elle est vue hors de la voiture
    ULONGLONG libereT = 0;     // liberation demandee alors qu'elle etait assise : heure a laquelle elle est relachee
    ULONGLONG figeT = 0;       // dernier controle de sa position
    Vector3 figeOu{};          // ou elle a ete laissee
};
std::vector<ArGarde> g_arGardes;
const size_t AR_MAX = 3;
Ped g_arRendu{};                       // reddition en cours (une personne a la fois)
ULONGLONG g_arRenduT = 0, g_arMainsT = 0, g_arRenduTenirT = 0, g_arRenduLoinT = 0;
Ped g_arOrdreA{};                      // dernier suspect somme de se rendre, et quand (un ordre toutes les 5 s)
ULONGLONG g_arOrdreT = 0;
Ped g_arPose{};                        // pose des menottes en cours
ULONGLONG g_arPoseFin = 0;
struct ArTransport {
    int etat = 0;                      // 0 aucun, 1 en route, 2 sur place (la personne monte), 3 il repart
    Vehicle v{};
    Ped a{}, b{};
    Ped pour{};
    ULONGLONG debut = 0, ordre = 0, etatT = 0;
    ULONGLONG arretT = 0;              // en route : depuis quand la voiture est a l'arret pres du but
    ULONGLONG monteT = 0;              // sur place : heure de l'ordre de monter (0 : deja donne)
    ULONGLONG stopT = 0;               // sur place : dernier ordre d'arret
    ULONGLONG journalT = 0;
    ArPas pas;
    bool verifie = false;              // depart : la presence de la personne a bord a ete verifiee
};
ArTransport g_arTr;
char g_arLigne[96] = "";
ULONGLONG g_arTickT = 0, g_arRenfortT = 0, g_arFraisT = 0;
int g_arSiege = -1;                    // un siege arriere libre de la voiture de service (-1 : aucun), releve chaque seconde
Ped g_arBlesse{};                      // la personne a terre la plus proche, relevee chaque seconde

bool arEstGarde(Ped e) {
    if (!e.valid()) return false;
    for (const ArGarde& g : g_arGardes)
        if (g.e == e) return true;
    return false;
}
int arNombre() { return static_cast<int>(g_arGardes.size()); }

int arNon(const char** pourquoi, const char* raison) {
    if (pourquoi) *pourquoi = raison;
    return 0;
}
bool arDans(Ped e, Vehicle v) {  // cette personne est assise dans cette voiture
    return pcExiste(v) && pcExiste(e) && pcEnAuto(e) && PED::GET_VEHICLE_PED_IS_USING(e, FALSE) == v;
}
float arDistMoi(Entity e) {
    const Ped moi = pcMoi();
    return pcExiste(moi) && pcExiste(e) ? dist(ouEst(moi), ouEst(e)) : 9999.f;
}
bool arFautifRendu(Ped e) {  // un suspect du systeme justice qui s'est deja rendu
    for (const Fautif& f : g_fautifs)
        if (f.e == e) return f.rendu;
    return false;
}
void arEtat(ArGarde& g, int etat, ULONGLONG t) {
    logf("arrestation : %s : %s -> %s", pcExiste(g.e) ? nom(g.e) : "?", AR_ETATS[std::clamp(g.etat, 0, 5)], AR_ETATS[std::clamp(etat, 0, 5)]);
    g.etat = etat, g.etatT = t;
}
void arFiger(ArGarde& g, ULONGLONG t) {  // elle reste la ou elle est
    pcFiger(g.e, pcMoi());
    g.figeT = t;
    if (pcExiste(g.e)) g.figeOu = ouEst(g.e);
}
void arRetirer(size_t i) {  // sortie de la liste (la personne n'est pas touchee)
    if (i >= g_arGardes.size()) return;
    if (g_pcSujet.ped == g_arGardes[i].e && g_pcSujet.tenu == PC_T_LIBRE) pcSujetLacher();
    g_arGardes.erase(g_arGardes.begin() + static_cast<std::ptrdiff_t>(i));
}
// La personne gardee devant le joueur ; a defaut la seule qui soit debout ou a bord a moins de 15 m.
ArGarde* arSujetGarde() {
    if (g_pcSujet.ped.valid())
        for (ArGarde& g : g_arGardes)
            if (g.e == g_pcSujet.ped) return &g;
    const Ped moi = pcMoi();
    if (!pcExiste(moi)) return nullptr;
    const Vector3 ici = ouEst(moi);
    ArGarde* seule = nullptr;
    int n = 0;
    for (ArGarde& g : g_arGardes)
        if ((g.etat == AR_DEBOUT || g.etat == AR_A_BORD) && pcExiste(g.e) && dist(ouEst(g.e), ici) <= 15.f) seule = &g, n++;
    return n == 1 ? seule : nullptr;
}
bool arTransportable(const ArGarde& g) { return (g.etat == AR_DEBOUT || g.etat == AR_A_BORD) && !g.libereT && pcExiste(g.e); }
ArGarde* arPourTransport() {  // celle devant le joueur, sinon la plus ancienne
    ArGarde* g = arSujetGarde();
    if (g && arTransportable(*g)) return g;
    for (ArGarde& x : g_arGardes)
        if (arTransportable(x)) return &x;
    return nullptr;
}
ArGarde* arTrGarde() {  // la personne attendue par le transport
    if (!g_arTr.pour.valid()) return nullptr;
    for (ArGarde& g : g_arGardes)
        if (g.e == g_arTr.pour) return &g;
    return nullptr;
}

// ---- les fonctions du jeu jamais eprouvees, chacune sous sa cle ----------------------------------------------------
void arMenottesVisibles(Ped e, bool oui) {  // sens des deux derniers arguments non verifie
    if (!pcExiste(e) || essai(L"ar_menottes_visibles") < 0) return;
    essaiDebut(L"ar_menottes_visibles");
    PED::SET_ENABLE_HANDCUFFS(e, oui ? TRUE : FALSE, FALSE);
    essaiFin(L"ar_menottes_visibles");
}
void arMenottes(Ped e) {
    if (pcExiste(e) && essai(L"ar_menottes") >= 0) {
        essaiDebut(L"ar_menottes");
        TASK::CUFF_PED(e);
        essaiFin(L"ar_menottes");
    } else logf("arrestation : menottes du jeu indisponibles, repli sur l'immobilisation");
    arMenottesVisibles(e, true);
}
void arDemenotter(Ped e) {  // seulement ce qui a vraiment ete pose
    if (!pcExiste(e)) return;
    if (essai(L"ar_menottes") > 0 && essai(L"ar_demenotter") >= 0) {
        essaiDebut(L"ar_demenotter");
        TASK::UNCUFF_PED(e);
        essaiFin(L"ar_demenotter");
    }
    if (essai(L"ar_menottes_visibles") > 0) arMenottesVisibles(e, false);
}
void arMonter(Ped e, Vehicle v, int siege) {  // ordre de monter ; sans cet ordre, la personne est posee sur le siege
    if (!vivant(e) || !pcExiste(v)) return;
    TASK::CLEAR_PED_TASKS(e, TRUE, FALSE);
    if (essai(L"monter_en_voiture") >= 0) {
        essaiDebut(L"monter_en_voiture");
        TASK::TASK_ENTER_VEHICLE(e, v, 60000, siege, 1.f, 1);  // (27/12) 60 s au lieu de 15 : le temps de marcher jusqu'a la portiere
        essaiFin(L"monter_en_voiture");
    } else {
        logf("arrestation : ordre de monter indisponible, %s est pose sur le siege %d", nom(e), siege);
        PED::SET_PED_INTO_VEHICLE(e, v, siege);
    }
}
bool arSiegePris(int siege) {
    for (const ArGarde& g : g_arGardes)
        if ((g.etat == AR_MONTE || g.etat == AR_A_BORD) && g.siege == siege) return true;
    return false;
}
int arSiegeLibre() {  // un siege arriere (1 ou 2) de la voiture de service, -1 s'il n'y en a pas ; fibre du script
    if (!pcExiste(g_pcAuto)) return -1;
    for (int s = 1; s <= 2; s++) {
        if (arSiegePris(s)) continue;
        bool libre = true;
        if (essai(L"ar_siege_libre") >= 0) {
            essaiDebut(L"ar_siege_libre");
            libre = VEHICLE::IS_VEHICLE_SEAT_FREE(g_pcAuto, s) != FALSE;
            essaiFin(L"ar_siege_libre");
        }
        if (libre) return s;
    }
    return -1;
}
Ped arBlesseProche(ULONGLONG t) {  // la personne morte ou a terre la plus proche, a 40 m au plus
    const Ped moi = pcMoi();
    if (!pcExiste(moi)) return Ped{};
    const Vector3 ici = ouEst(moi);
    std::vector<Ped> pres;
    pietons(moi, pres);
    Ped qui{};
    float mieux = 40.f;
    for (const Ped e : pres) {
        if (!pcExiste(e) || e == moi || e == g_service.moi || pcEstNotre(e)) continue;
        if (PED::IS_PED_HUMAN(e) == FALSE) continue;
        if (vivant(e) && !aTerre(e, t)) continue;
        const float d = dist(ouEst(e), ici);
        if (d <= mieux) mieux = d, qui = e;
    }
    return qui;
}
void arRafraichir(ULONGLONG t) {  // ce que arDispo() lit sans rien appeler de protege
    g_arFraisT = t;
    g_arSiege = arSiegeLibre();
    g_arBlesse = cfg.actif ? arBlesseProche(t) : Ped{};
}

// ---- reddition -----------------------------------------------------------------------------------------------------
void arRenduFin(bool avis) {  // la reddition s'arrete sans menottes
    const Ped e = g_arRendu;
    g_arRendu = Ped{};
    g_arRenduT = g_arMainsT = g_arRenduTenirT = g_arRenduLoinT = 0;
    if (!e.valid()) return;
    const bool sujet = g_pcSujet.ped == e;
    if (sujet) g_pcSujet.rendu = false;
    if (vivant(e)) {
        if (sujet && g_pcSujet.tenu != PC_T_LIBRE) {
            // un controle le tient toujours : c'est a ce module de le relacher
        } else if (pcFautifDe(e) != 0) {  // suspect : la poursuite reprend
            bloquer(e, false);
            for (Fautif& f : g_fautifs)
                if (f.e == e) f.rendu = false;
        } else pcLiberer(e);
    } else if (pcExiste(e)) relacher(e);
    logf("arrestation : fin de la reddition de %s", pcExiste(e) ? nom(e) : "?");
    if (avis) pcDire("Il baisse les mains et repart");
}
void arRenduDebut(Ped e, ULONGLONG t);
bool arReddition(ULONGLONG t) {
    const Ped e = g_pcSujet.ped;
    const Ped moi = pcMoi();
    pcParole(2500, "Police ! Mains en l'air, ne bougez plus !");
    const bool vise = pcVise() == e;
    const int fiche = pcFautifDe(e);
    if (g_pcSujet.tenu != PC_T_LIBRE) {
        logf("arrestation : reddition de %s, tenu par un controle : il obeit", nom(e));
    } else if (fiche != 0) {
        g_arOrdreA = e, g_arOrdreT = t;
        bool obeit = arFautifRendu(e);
        if (!obeit) {
            int chance = 20;
            if (vise) chance += 35;
            if (WEAPON::IS_PED_ARMED(e, 6) == FALSE) chance += 25;
            if (ENTITY::GET_ENTITY_HEALTH(e) < 150) chance += 20;
            chance = std::min(chance, 90);
            const int tirage = static_cast<int>(auSort(0, 99));
            obeit = tirage < chance;
            logf("arrestation : reddition du suspect %s (fiche %d) : chance %d, tirage %d, vise %d -> %s", nom(e), fiche, chance, tirage, vise ? 1 : 0, obeit ? "il se rend" : "il refuse");
        }
        if (!obeit) {
            pcDire("Il refuse de se rendre");
            return true;
        }
    } else {
        if (ENTITY::IS_ENTITY_A_MISSION_ENTITY(e) != FALSE) {  // personnage d'une mission ou du mod
            logf("arrestation : reddition refusee : %s appartient a une mission ou au mod", nom(e));
            pcDire("Personne devant vous");
            return false;
        }
        const int r = pcReaction(e, pcVerite(e, Vehicle{}), 124);
        logf("arrestation : reddition du passant %s : reaction %d", nom(e), r);
        if (r == PC_R_FUIT) {
            pcFuir(e, "refus d'obtemp\xC3\xA9rer");
            pcSujetLacher();
            return true;
        }
        if (r == PC_R_ATTAQUE) {
            pcBraquer(e, "braquage d'un policier");
            pcSujetLacher();
            return true;
        }
    }
    arRenduDebut(e, t);
    pcDire("Il se rend : menottez-le");
    return true;
}
void arRenduDebut(Ped e, ULONGLONG t) {  // (27/12) la personne leve les mains et attend les menottes ; aussi appele par l'arme pointee
    const Ped moi = pcMoi();
    if (g_arRendu.valid() && !(g_arRendu == e)) arRenduFin(false);
    g_arRendu = e;
    g_arRenduT = g_arMainsT = g_arRenduTenirT = t;
    g_arRenduLoinT = 0;
    pcPrendre(e);
    bloquer(e, true);
    mainsEnLair(e, moi);
    if (g_pcSujet.ped == e) g_pcSujet.rendu = true;
    pcTenirRendu(e, t);
}
void arTickRendu(Ped moi, const Vector3& ici, ULONGLONG t) {
    if (!g_arRendu.valid()) return;
    const Ped e = g_arRendu;
    if (!vivant(e)) {
        arRenduFin(false);
        return;
    }
    if (t - g_arRenduTenirT >= 1000) g_arRenduTenirT = t, pcTenirRendu(e, t);
    if (t - g_arMainsT >= 6000) g_arMainsT = t, mainsEnLair(e, moi);
    if (g_arPose == e) return;  // les menottes sont en train d'etre posees
    if (dist(ouEst(e), ici) > 40.f) {
        if (!g_arRenduLoinT) g_arRenduLoinT = t;
        else if (t - g_arRenduLoinT > 8000) {
            arRenduFin(true);
            return;
        }
    } else g_arRenduLoinT = 0;
    if (t - g_arRenduT > 60000) arRenduFin(true);
}

// ---- menottes ------------------------------------------------------------------------------------------------------
// (26/12, demande du joueur) En intervention, les menottes sont FORCEES : un suspect du mod, ou quelqu'un au sol, sonne par
// le taser, en train de tomber ou de se relever, peut etre menotte dans n'importe quelle position, a 4 m. Il est fige a
// l'instant ou vous validez (il ne se releve plus pour tirer) et les menottes sont posees en 0,8 s au lieu de 2 s.
bool arForce(Ped e, ULONGLONG t) {
    if (!e.valid() || !vivant(e) || pcEnAuto(e)) return false;
    if (pcFautifDe(e) != 0 || aTerre(e, t)) return true;
    if (essai(L"ar_force") < 0) return false;
    essaiDebut(L"ar_force");
    const bool oui = PED::IS_PED_RAGDOLL(e) || PED::IS_PED_BEING_STUNNED(e, 0) || PED::IS_PED_FALLING(e) || TASK::IS_PED_GETTING_UP(e);
    essaiFin(L"ar_force");
    return oui;
}
bool arMenotterDebut(ULONGLONG t) {
    const Ped e = g_pcSujet.ped;
    if (g_pcSujet.tenu == PC_T_LIBRE && !(g_arRendu == e) && arForce(e, t)) {
        const bool sol = PED::IS_PED_RAGDOLL(e) != FALSE;
        bloquer(e, true);
        TASK::CLEAR_PED_TASKS_IMMEDIATELY(e, FALSE, TRUE);  // il lache ce qu'il faisait, meme a terre ou en train de se relever
        pcFiger(e, pcMoi());
        g_arPose = e, g_arPoseFin = t + 800;
        pcBandeauDire(800, PC_JAUNE, "Pose des menottes...");
        pcParole(1500, "Ne bougez plus ! Mains dans le dos");
        logf("arrestation : menottes FORCEES sur %s (suspect %d, au sol %d, a %.1f m) : fige, pose en 0,8 s", nom(e), pcFautifDe(e) != 0 ? 1 : 0, sol ? 1 : 0, arDistMoi(e));
        return true;
    }
    const bool calme = g_pcSujet.tenu != PC_T_LIBRE && !(g_arRendu == e) && pcFautifDe(e) == 0;
    if (calme) {  // quelqu'un qui a beaucoup a perdre tente sa chance au dernier moment
        const unsigned verite = pcVerite(e, g_pcSujet.veh);
        if (pcGrave(verite)) {
            const int r = pcReaction(e, verite, 124);
            logf("arrestation : menottes pour %s (faits graves) : reaction %d", nom(e), r);
            if (r == PC_R_FUIT) {
                relacher(e);
                pcFuir(e, "refus d'obtemp\xC3\xA9rer");
                pcSujetLacher();
                pcDire("Il refuse les menottes et s'enfuit !");
                return true;
            }
            if (r == PC_R_ATTAQUE) {
                relacher(e);
                pcBraquer(e, "braquage d'un policier");
                pcSujetLacher();
                pcDire("Il sort une arme !");
                return true;
            }
        }
    }
    g_arPose = e, g_arPoseFin = t + 2000;
    pcBandeauDire(2000, PC_JAUNE, "Pose des menottes...");
    pcParole(2000, "Mains dans le dos");
    logf("arrestation : pose des menottes a %s", nom(e));
    return true;
}
void arPoser(Ped e, ULONGLONG t) {  // les menottes sont mises : la personne passe sous la garde du joueur
    const bool suspect = pcFautifDe(e) != 0;
    arMenottes(e);
    pcFiger(e, pcMoi());
    pcArret(e, t);  // profil, et cloture de sa fiche de suspect (qui le rend au jeu)
    pcPrendre(e);
    if (suspect) pcFiger(e, pcMoi());
    ArGarde g;
    g.e = e, g.etat = AR_DEBOUT, g.depuis = t, g.etatT = t, g.figeT = t, g.figeOu = ouEst(e);
    g.suspect = suspect;
    g_arGardes.push_back(g);
    if (g_arRendu == e) {  // la reddition est finie, sans le relacher
        g_arRendu = Ped{};
        g_arRenduT = g_arMainsT = g_arRenduTenirT = g_arRenduLoinT = 0;
    }
    if (g_pcSujet.ped == e) {  // reprise du sujet : le module qui le tenait s'efface de lui-meme
        g_pcSujet.tenu = PC_T_LIBRE;
        g_pcSujet.menotte = true;
        g_pcSujet.genre = PC_S_PIETON;
        g_pcSujet.veh = Vehicle{};
    }
    pcDire("Menott\xC3\xA9. Arrestation n\xC2\xB0 %d", g_profil.arrets);
    if (hasard(e, e, 200) < 50u) pcParole(2500, "C'est bon, c'est bon, je me laisse faire");
    else pcParole(2500, "Vous faites une erreur !");
    logf("arrestation : %s menotte (suspect %d, cles : ar_menottes %d, ar_menottes_visibles %d), %d personne(s) gardee(s)", nom(e), suspect ? 1 : 0,
         essai(L"ar_menottes"), essai(L"ar_menottes_visibles"), arNombre());
}
void arTickPose(const Vector3& ici, ULONGLONG t) {
    if (!g_arPose.valid() || t < g_arPoseFin) return;
    const Ped e = g_arPose;
    g_arPose = Ped{}, g_arPoseFin = 0;
    if (!vivant(e) || dist(ouEst(e), ici) > 4.f || arEstGarde(e) || g_arGardes.size() >= AR_MAX) {
        logf("arrestation : menottage interrompu");
        pcDire("Menottage interrompu");
        return;
    }
    arPoser(e, t);
}

// ---- garde : suivre, embarquer, liberer ----------------------------------------------------------------------------
void arEmbarquer(ArGarde& g, int siege, ULONGLONG t) {
    arEtat(g, AR_MONTE, t);
    g.siege = siege, g.suit = false, g.force = false, g.loinT = 0, g.forceT = 0;
    arMonter(g.e, g_pcAuto, siege);
    arPasDebut(g.pas, g.e, t);
    pcParole(2000, "Montez \xC3\xA0 l'arri\xC3\xA8re");
    logf("arrestation : %s monte dans la voiture de service, siege %d", nom(g.e), siege);
}
void arRendreLibre(Ped e) {  // menottes otees, la personne repart
    arDemenotter(e);
    pcLiberer(e);
}
void arTickGardes(Ped moi, const Vector3& ici, ULONGLONG t) {
    for (size_t i = g_arGardes.size(); i-- > 0;) {
        ArGarde& g = g_arGardes[i];
        const Ped e = g.e;
        if (!pcExiste(e)) {
            logf("arrestation : une personne gardee a disparu");
            arRetirer(i);
            continue;
        }
        if (!vivant(e)) {
            logf("arrestation : %s est morte sous votre garde", nom(e));
            relacher(e);
            arRetirer(i);
            pcDire("La personne gard\xC3\xA9" "e est morte");
            continue;
        }
        if (g.etat == AR_VERS_TRANSPORT || g.etat == AR_PARTI || g.etat == AR_DEPOSE) continue;  // suivie par le transport, ou remise au commissariat
        if (g.libereT) {
            if (t >= g.libereT) {
                logf("arrestation : %s relache apres etre descendu", nom(e));
                arRendreLibre(e);
                arRetirer(i);
                pcDire("Personne rel\xC3\xA2" "ch\xC3\xA9" "e");
            }
            continue;
        }
        const float d = dist(ouEst(e), ici);
        if (g.etat == AR_DEBOUT) {
            if (g.suit) {
                if (pcExiste(g_pcAuto) && arDans(moi, g_pcAuto) && dist(ouEst(e), ouEst(g_pcAuto)) <= 10.f) {  // vous etes au volant : elle monte
                    const int siege = arSiegeLibre();
                    if (siege > 0) {
                        arEmbarquer(g, siege, t);
                        continue;
                    }
                }
                if (d > 40.f) {
                    if (!g.loinT) g.loinT = t;
                    else if (t - g.loinT > 10000) {
                        g.suit = false, g.loinT = 0;
                        arFiger(g, t);
                        logf("arrestation : %s ne suit plus (trop loin)", nom(e));
                        pcDire("La personne menott\xC3\xA9" "e ne vous suit plus");
                        continue;
                    }
                } else g.loinT = 0;
                if (t - g.ordre >= 1500) {
                    g.ordre = t;
                    if (d > 3.f) TASK::TASK_GO_TO_ENTITY(e, moi, -1, 1.8f, d > 8.f ? 2.0f : 1.5f);
                }
            } else {
                if (d > 150.f) {
                    if (!g.loinT) g.loinT = t;
                    else if (t - g.loinT > 60000) {
                        logf("arrestation : %s laisse a plus de 150 m pendant une minute : relache", nom(e));
                        arRendreLibre(e);
                        arRetirer(i);
                        pcDire("La personne menott\xC3\xA9" "e, trop loin de vous, a \xC3\xA9t\xC3\xA9 rel\xC3\xA2" "ch\xC3\xA9" "e");
                        continue;
                    }
                } else g.loinT = 0;
                if (t - g.figeT >= 8000) {
                    g.figeT = t;
                    if (dist(ouEst(e), g.figeOu) > 2.f) arFiger(g, t);
                }
            }
        } else if (g.etat == AR_MONTE) {
            if (!pcExiste(g_pcAuto)) {
                arEtat(g, AR_DEBOUT, t);
                arFiger(g, t);
            } else if (arDans(e, g_pcAuto)) {
                arEtat(g, AR_A_BORD, t);
                g.horsT = 0;
                bloquer(e, true);
                logf("arrestation : %s assis = 1 (%s)", nom(e), g.force ? "montee forcee" : "monte de lui-meme");
                pcDire("Suspect \xC3\xA0 bord. Demandez un transport ou gardez-le avec vous");
            } else if (!g.force) {
                if (arPasSuivre(g.pas, e, g_pcAuto, g.siege, g.etatT, t) == 2) {
                    g.force = true, g.forceT = t;
                    PED::SET_PED_INTO_VEHICLE(e, g_pcAuto, g.siege);
                    logf("arrestation : montee forcee de %s, siege %d, en dernier recours (%d ordre(s), %llu s)", nom(e), g.siege, g.pas.ordres, (t - g.etatT) / 1000);
                }
            } else if (t - g.forceT > 4000) {
                logf("arrestation : %s assis = 0 apres la montee forcee", nom(e));
                arEtat(g, AR_DEBOUT, t);
                arFiger(g, t);
                pcDire("Impossible de le faire monter dans la voiture");
            }
        } else if (g.etat == AR_A_BORD) {
            if (arDans(e, g_pcAuto)) g.horsT = 0;
            else if (!g.horsT) g.horsT = t;
            else if (t - g.horsT > 2000) {
                g.horsT = 0;
                logf("arrestation : %s n'est plus dans la voiture de service", nom(e));
                arEtat(g, AR_DEBOUT, t);
                arFiger(g, t);
            }
        }
    }
}

// ---- transport -----------------------------------------------------------------------------------------------------
void arTrSupprimer(bool avecLui) {  // la voiture et ses deux agents sont retires ; AVECLUI : la personne emmenee aussi
    const ArTransport tr = g_arTr;
    g_arTr = ArTransport{};
    if (avecLui && tr.pour.valid())
        for (size_t i = g_arGardes.size(); i-- > 0;) {
            if (!(g_arGardes[i].e == tr.pour) || g_arGardes[i].etat != AR_PARTI) continue;
            const Ped e = g_arGardes[i].e;
            arRetirer(i);
            if (pcExiste(e)) supprimer(e);
            logf("arrestation : la personne emmenee est retiree, %d encore gardee(s)", arNombre());
            break;
        }
    const Entity tout[3] = {tr.a, tr.b, tr.v};
    int n = 0;
    for (const Entity x : tout) {
        if (!x.valid()) continue;
        if (pcExiste(x)) supprimer(x), n++;
        pcOublier(x);
    }
    if (tr.etat) logf("arrestation : transport retire (%d entite(s) supprimee(s))", n);
}
void arTrEchec(ULONGLONG t, const char* raison) {  // il n'arrivera pas : la personne reste gardee
    logf("arrestation : transport abandonne (%s)", raison);
    ArGarde* g = arTrGarde();
    if (g && (g->etat == AR_VERS_TRANSPORT || g->etat == AR_PARTI)) {
        arEtat(*g, AR_DEBOUT, t);
        arFiger(*g, t);
    }
    const bool la = g != nullptr;
    arTrSupprimer(false);
    if (la) pcDire("Le transport n'a pas pu arriver : r\xC3\xA9" "essayez");
}
void arTrPartir(bool avecLui, ULONGLONG t) {  // la voiture repart ; elle est retiree plus loin
    ArTransport& tr = g_arTr;
    tr.etat = 3, tr.etatT = t, tr.verifie = !avecLui;
    ArGarde* g = avecLui ? arTrGarde() : nullptr;
    if (g) {
        arEtat(*g, AR_PARTI, t);
        bloquer(g->e, true);
    } else tr.pour = Ped{};
    if (vivant(tr.a) && pcExiste(tr.v)) {
        if (essai(L"pc_halte") > 0) pcRepartir(tr.a, tr.v);  // leve l'arret force
        bloquer(tr.a, true);
        if (arDans(tr.a, tr.v)) TASK::TASK_VEHICLE_DRIVE_WANDER(tr.a, tr.v, 14.f, 786603, FALSE);
    }
    logf("arrestation : le transport repart (%s)", g ? "avec la personne" : "a vide");
    if (g) {
        pcParole(2500, "Suspect embarqu\xC3\xA9, retour au poste");
        pcDire("Suspect emmen\xC3\xA9 au poste");
    }
}
bool arTransportAppeler(ULONGLONG t) {  // trois creations : la fibre rend la main quelques images, l'etat n'est ecrit qu'a la fin
    const ArGarde* g0 = arPourTransport();
    if (!g0) return false;
    const Ped qui = g0->e;
    const Vector3 cible = ouEst(qui), ici = ouEst(pcMoi());
    Vector3 n{};
    float cap = 0.f;
    bool ok = false;
    for (int k = 0; k < 6 && !ok; k++)
        ok = routeVers(cible, 80.f, static_cast<float>(k) * 1.05f + static_cast<float>(auSort(0, 60)) / 100.f, cible, ici, &n, &cap);
    if (!ok) {
        pcDire("Aucune route pour l'unit\xC3\xA9 de transport");
        return false;
    }
    tirerAutoPolice();
    if (!g_autoPolice) {
        pcDire("Aucune voiture de police connue");
        return false;
    }
    const std::vector<uint32_t> pieces = g_piecesPolice;
    Vehicle v{};
    Vector3 sol = n;
    sol.z += 0.5f;
    if (!spawnVehicle(g_autoPolice, sol, cap, &v) || !pcExiste(v)) {
        logf("arrestation : voiture de transport refusee par le jeu");
        pcDire("Unit\xC3\xA9 de transport indisponible");
        return false;
    }
    poserAuSol(v, "transport");
    pcNoter(v);
    for (const uint32_t x : pieces) addVehiclePart(v, x);
    VEHICLE::_0x1B9107B9A2DDFF65(v, TRUE);
    VEHICLE::SET_VEHICLE_HAS_MUTED_SIRENS(v, TRUE);
    Vector3 pied = n;
    pied.z += 1.5f;
    Ped eq[2] = {};
    for (int i = 0; i < 2; i++) {
        const uint64_t k = cleDe(POLICE[i]);
        Ped e{};
        if (!k || !spawnPed(k, pied, cap, &e) || !pcExiste(e)) continue;
        pcNoter(e);
        giveWeapon(e, ARME_PISTOLET);
        PED::SET_PED_INTO_VEHICLE(e, v, i == 0 ? -1 : 0);
        bloquer(e, true);
        eq[i] = e;
    }
    if (!eq[0].valid() || !pcExiste(v)) {
        logf("arrestation : conducteur du transport refuse par le jeu");
        const Entity tout[3] = {eq[0], eq[1], v};
        for (const Entity x : tout) {
            if (!x.valid()) continue;
            if (pcExiste(x)) supprimer(x);
            pcOublier(x);
        }
        pcDire("Unit\xC3\xA9 de transport indisponible");
        return false;
    }
    conduire(eq[0], v, Ped{}, cible, 1);
    ArTransport tr;
    tr.etat = 1, tr.v = v, tr.a = eq[0], tr.b = eq[1], tr.pour = qui;
    tr.debut = tr.ordre = tr.etatT = tr.journalT = t;
    g_arTr = tr;
    logf("arrestation : transport cree a %.0f m de %s (voiture + %d agent(s))", dist(n, cible), nom(qui), eq[1].valid() ? 2 : 1);
    pcDire("Unit\xC3\xA9 de transport en route");
    pcParole(2500, "Central, une unit\xC3\xA9 de transport pour un interpell\xC3\xA9");
    return true;
}
void arTickTransport(const Vector3& ici, ULONGLONG t) {
    ArTransport& tr = g_arTr;
    if (!tr.etat) return;
    ArGarde* g = arTrGarde();
    const bool autoLa = pcExiste(tr.v);
    if (tr.etat == 3) {
        if (!tr.verifie && t - tr.etatT > 3000) {  // la personne est-elle vraiment montee ?
            tr.verifie = true;
            if (g && g->etat == AR_PARTI) {
                const bool assis = arDans(g->e, tr.v);
                logf("arrestation : transport, personne assise = %d", assis ? 1 : 0);
                if (assis && g->suspect && !g->prime) g->prime = true, pcPrime(PC_PRIME_ARRESTATION, nom(g->e));
                else if (assis && !g->suspect) logf("arrestation : pas de prime, la personne emmenee n'etait pas un suspect");
                if (!assis) {
                    arEtat(*g, AR_DEBOUT, t);
                    arFiger(*g, t);
                    tr.pour = Ped{};
                    pcDire("Le transport n'a pas pu arriver : r\xC3\xA9" "essayez");
                }
            }
        }
        const float d = autoLa ? dist(ouEst(tr.v), ici) : 9999.f;
        if (!autoLa || d > 130.f || t - tr.etatT > 90000) {
            logf("arrestation : fin du transport (%.0f m, %llu s apres le depart)", d, (t - tr.etatT) / 1000);
            arTrSupprimer(true);
        }
        return;
    }
    if (!autoLa) {
        arTrEchec(t, "voiture detruite ou disparue");
        return;
    }
    if (!vivant(tr.a)) {
        arTrEchec(t, "conducteur mort");
        return;
    }
    if (!g || !vivant(g->e) || g->libereT) {  // plus personne a emmener
        logf("arrestation : transport sans objet, la personne n'est plus gardee");
        if (g && g->etat == AR_VERS_TRANSPORT) {
            arEtat(*g, AR_DEBOUT, t);
            arFiger(*g, t);
        }
        arTrPartir(false, t);
        return;
    }
    const Ped e = g->e;
    if (tr.etat == 1) {
        const Vector3 but = ouEst(e);
        const float d = dist(ouEst(tr.v), but);
        if (t - tr.ordre >= 4000) {
            tr.ordre = t;
            if (arDans(tr.a, tr.v) && !PED::IS_PED_IN_COMBAT(tr.a, Entity{})) conduire(tr.a, tr.v, Ped{}, but, 1);
        }
        if (t - tr.journalT >= 5000) tr.journalT = t, logf("arrestation : transport en route, %.0f m, %llu s", d, (t - tr.debut) / 1000);
        if (d < 35.f && VEHICLE::IS_VEHICLE_STOPPED(tr.v) != FALSE) {
            if (!tr.arretT) tr.arretT = t;
        } else tr.arretT = 0;
        bool arrive = d < 16.f || (tr.arretT && t - tr.arretT >= 2000);
        if (!arrive && t - tr.debut > 60000) {
            if (d < 70.f) arrive = true;
            else {
                arTrEchec(t, "delai depasse");
                return;
            }
        }
        if (!arrive) return;
        logf("arrestation : transport sur place a %.0f m de la personne apres %llu s", d, (t - tr.debut) / 1000);
        pcStopper(tr.a, tr.v, true);
        tr.etat = 2, tr.etatT = tr.stopT = t;
        if (pcEnAuto(e)) {  // elle descend d'abord de la voiture de service
            TASK::TASK_LEAVE_VEHICLE(e, PED::GET_VEHICLE_PED_IS_USING(e, FALSE), 0, Entity{}, 0, 0);
            tr.monteT = t + 1500;
        } else tr.monteT = t;
        arEtat(*g, AR_VERS_TRANSPORT, t);
        g->suit = false, g->loinT = 0, g->horsT = 0;
        pcDire("L'unit\xC3\xA9 de transport prend le suspect en charge");
        return;
    }
    // etat 2 : sur place, la personne monte a l'arriere
    if (t - tr.stopT >= 1000) tr.stopT = t, pcStopper(tr.a, tr.v, true);
    if (tr.monteT && t >= tr.monteT) {
        tr.monteT = 0;
        arMonter(e, tr.v, 1);
        arPasDebut(tr.pas, e, t);
    }
    if (arDans(e, tr.v)) {
        logf("arrestation : %s assis = 1 dans le transport", nom(e));
        arTrPartir(true, t);
    } else if (!tr.monteT && arPasSuivre(tr.pas, e, tr.v, 1, tr.etatT, t) == 2) {
        logf("arrestation : %s assis = 0 apres %llu s et %d ordre(s), pose sur le siege arriere du transport en dernier recours", nom(e), (t - tr.etatT) / 1000, tr.pas.ordres);
        PED::SET_PED_INTO_VEHICLE(e, tr.v, 1);
        arTrPartir(true, t);
    }
}
bool arTransportAnnuler(ULONGLONG t) {
    ArGarde* g = arTrGarde();
    if (g && g->etat == AR_VERS_TRANSPORT) {
        arEtat(*g, AR_DEBOUT, t);
        arFiger(*g, t);
    }
    arTrPartir(false, t);
    pcDire("Transport annul\xC3\xA9");
    return true;
}

// ---- renforts ------------------------------------------------------------------------------------------------------
bool arPatrouille(ULONGLONG t) {
    const Vector3 ici = ouEst(pcMoi());
    for (int k = 0; k < 6; k++) {
        g_equipeDemandee = true;
        const bool cree = creerEquipe(CONTROLE, ici, 90.f, static_cast<float>(auSort(0, 628)) / 100.f, t);
        g_equipeDemandee = false;
        if (cree) {
            g_arRenfortT = t;
            logf("arrestation : patrouille en renfort accordee (essai %d)", k + 1);
            pcDire("Patrouille en renfort : en route");
            pcParole(2500, "Central, je demande une patrouille en renfort");
            return true;
        }
    }
    logf("arrestation : patrouille en renfort refusee (6 routes essayees)");
    pcDire("Aucune unit\xC3\xA9 disponible pour l'instant");
    return false;
}
bool arAmbulance(ULONGLONG t) {
    const Ped corps = g_arBlesse;
    if (!pcExiste(corps)) {
        pcDire("Aucun bless\xC3\xA9 pr\xC3\xA8s de vous");
        return false;
    }
    const Vector3 ou = ouEst(corps);
    for (int k = 0; k < 8; k++)
        if (creerEquipe(SECOURS, ou, 90.f, static_cast<float>(auSort(0, 628)) / 100.f, t, 0, corps)) {
            g_arRenfortT = t;
            logf("arrestation : ambulance accordee pour %s (essai %d)", nom(corps), k + 1);
            pcDire("Ambulance en route");
            pcParole(2500, "Central, une ambulance \xC3\xA0 ma position");
            return true;
        }
    logf("arrestation : ambulance refusee (8 routes essayees)");
    pcDire("Ambulance indisponible pour l'instant");
    return false;
}

// ---- les six points d'entree ---------------------------------------------------------------------------------------
void arRaz() {  // tout l'etat a zero, sans toucher a personne
    g_arGardes.clear();
    g_arRendu = Ped{}, g_arOrdreA = Ped{}, g_arPose = Ped{}, g_arBlesse = Ped{};
    g_arRenduT = g_arMainsT = g_arRenduTenirT = g_arRenduLoinT = 0;
    g_arOrdreT = 0, g_arPoseFin = 0;
    g_arTr = ArTransport{};
    g_arLigne[0] = 0;
    g_arTickT = g_arRenfortT = g_arFraisT = 0;
    g_arSiege = -1;
}
void arDebut() {
    arRaz();
    logf("arrestation : module demarre");
}
void arLigne() {  // la ligne d'etat, en bas a gauche
    const int n = arNombre();
    if (!n && !g_arTr.etat) {
        g_arLigne[0] = 0;
        return;
    }
    char b[64];
    snprintf(b, sizeof(b), T("En garde : %d"), n);
    if (g_arTr.etat == 1) snprintf(g_arLigne, sizeof(g_arLigne), "%s - %s", b, T("transport en route"));
    else if (g_arTr.etat == 2) snprintf(g_arLigne, sizeof(g_arLigne), "%s - %s", b, T("transport sur place"));
    else snprintf(g_arLigne, sizeof(g_arLigne), "%s", b);
}
// ---- depot au commissariat (26/12, demande du joueur) ----------------------------------------------------------------
// Une personne menottee est a bord de votre voiture de service : le commissariat le plus proche recoit un point sur la
// carte. Arrive a moins de 70 m, a l'arret, elle descend seule, marche jusqu'au commissariat et y disparait. Un suspect
// rapporte alors la meme prime que par le transport (2500 $). Positions : les interieurs nommes du jeu (version 1.0.2.1,
// liste de ViceHook menu/interiorlabels.h).
struct ArPoste { const char* nom; float x, y, z; };
const ArPoste AR_POSTES[] = {
    {"Vice City Police Department", -1276.3f, -1414.8f, 4.0f},
    {"Vice-Dale Police Dept.", -793.5f, 804.2f, 5.6f},
    {"Hamlet Police Dept.", -2644.8f, -3518.2f, 11.0f},
    {"Highway Patrol", -2529.1f, 7934.0f, 25.1f},
};
int g_arPoste = -1, g_arPosteMarque = 0;
bool g_arPosteGps = false;  // (26/12) l'itineraire GPS vers le commissariat a ete pose par le mod
ULONGLONG g_arPosteT = 0;
void arPosteOublier() {
    if (g_arPosteMarque) mapMarkerRemove(g_arPosteMarque), g_arPosteMarque = 0;
    if (g_arPosteGps && essai(L"ar_gps") >= 0) {  // l'itineraire pose par le mod est retire
        essaiDebut(L"ar_gps");
        HUD::SET_WAYPOINT_OFF();
        essaiFin(L"ar_gps");
    }
    g_arPosteGps = false;
    g_arPoste = -1;
}
void arDepotTick(ULONGLONG t) {
    if (t - g_arPosteT < 500 || essai(L"ar_depot") < 0) return;
    g_arPosteT = t;
    // ceux qui ont ete deposes : ils marchent vers le commissariat, puis sont retires (arrives, ou apres 25 s)
    for (size_t i = g_arGardes.size(); i-- > 0;) {
        ArGarde& g = g_arGardes[i];
        if (g.etat != AR_DEPOSE) continue;
        const Ped e = g.e;
        const ArPoste& p = AR_POSTES[std::clamp(g.siege, 0, static_cast<int>(std::size(AR_POSTES)) - 1)];  // siege : ici, le numero du commissariat
        Vector3 but;
        but.x = p.x, but.y = p.y, but.z = p.z;
        const bool la = pcExiste(e) && vivant(e);
        const float d = la ? dist(ouEst(e), but) : 0.f;
        if (!la || d < 6.f || t - g.etatT > 25000) {
            logf("arrestation : depot : %s %s (%.0f m du commissariat, %.0f s)", la ? nom(e) : "?", !la ? "a disparu" : d < 6.f ? "est entre au commissariat" : "est retire apres 25 s", d, (t - g.etatT) / 1000.f);
            arRetirer(i);
            if (pcExiste(e)) supprimer(e);
            continue;
        }
        if (!pcEnAuto(e) && t - g.ordre >= 5000) {
            g.ordre = t;
            essaiDebut(L"ar_depot");
            TASK::TASK_GO_TO_COORD_ANY_MEANS(e, but, 1.6f, Entity{}, FALSE, 0, -1.f);
            essaiFin(L"ar_depot");
        }
    }
    bool aBord = false;
    for (const ArGarde& g : g_arGardes) aBord = aBord || (g.etat == AR_A_BORD && !g.libereT);
    if (!aBord || !pcExiste(g_pcAuto)) { arPosteOublier(); return; }
    const Vector3 ou = ouEst(g_pcAuto);
    int idx = 0;
    float mieux = 1e12f;
    for (int i = 0; i < static_cast<int>(std::size(AR_POSTES)); i++) {
        const float dx = AR_POSTES[i].x - ou.x, dy = AR_POSTES[i].y - ou.y;
        if (const float d = std::sqrt(dx * dx + dy * dy); d < mieux) mieux = d, idx = i;
    }
    if (idx != g_arPoste) {
        arPosteOublier();
        g_arPoste = idx;
        Vector3 pos;
        pos.x = AR_POSTES[idx].x, pos.y = AR_POSTES[idx].y, pos.z = AR_POSTES[idx].z;
        essaiDebut(L"ar_depot");
        g_arPosteMarque = mapMarkerAdd(pos, VH_MARKER_OBJECTIVE);
        essaiFin(L"ar_depot");
        // (26/12, retour du joueur : "le GPS ne s'est pas enclenche") le point seul ne trace pas d'itineraire : la destination
        // GPS du jeu est posee sur le commissariat (elle remplace celle que vous aviez mise), et retiree a la depose.
        int gps = -1;
        if (essai(L"ar_gps") >= 0) {
            essaiDebut(L"ar_gps");
            TASK::SET_NEW_WAYPOINT(pos.x, pos.y, pos.z, 0);
            gps = HUD::IS_WAYPOINT_ACTIVE() != FALSE ? 1 : 0;
            essaiFin(L"ar_gps");
            g_arPosteGps = gps == 1;
        }
        logf("arrestation : depot : itineraire GPS %s", gps == 1 ? "pose" : gps == 0 ? "demande, le jeu ne l'indique pas actif" : "indisponible");
        pcDire("Commissariat le plus proche : %s, \xC3\xA0 %d m (point sur la carte)", AR_POSTES[idx].nom, static_cast<int>(mieux));
        logf("arrestation : depot : commissariat le plus proche %s a %.0f m, point sur la carte %d", AR_POSTES[idx].nom, mieux, g_arPosteMarque);
    }
    if (mieux > 70.f || pcVitesse(g_pcAuto) > 1.5f) return;
    int n = 0;
    for (ArGarde& g : g_arGardes) {
        if (g.etat != AR_A_BORD || g.libereT || !pcExiste(g.e) || !vivant(g.e)) continue;
        const Ped e = g.e;
        bloquer(e, true);
        TASK::TASK_LEAVE_VEHICLE(e, PED::GET_VEHICLE_PED_IS_USING(e, FALSE), 0, Entity{}, 0, 0);
        arEtat(g, AR_DEPOSE, t);
        g.siege = idx, g.ordre = t - 3000, g.suit = false, g.loinT = 0, g.horsT = 0;  // l'ordre de marche part 2 s plus tard, une fois descendu
        n++;
        if (g.suspect && !g.prime) g.prime = true, pcPrime(PC_PRIME_ARRESTATION, nom(e));
        else if (!g.suspect) logf("arrestation : depot : pas de prime, %s n'etait pas un suspect", nom(e));
    }
    if (n) {
        pcDire("Remis au commissariat : %s", AR_POSTES[idx].nom);
        logf("arrestation : depot : %d personne(s) remise(s) a %s, a %.0f m", n, AR_POSTES[idx].nom, mieux);
        arPosteOublier();
    }
}
void arTick(ULONGLONG t) {
    if (t - g_arTickT < 250) return;
    g_arTickT = t;
    const Ped moi = pcMoi();
    if (!vivant(moi)) return;
    const Vector3 ici = ouEst(moi);
    if (t - g_arFraisT >= 1000) arRafraichir(t);
    arTickPose(ici, t);
    arTickRendu(moi, ici, t);
    arTickGardes(moi, ici, t);
    arTickTransport(ici, t);
    arDepotTick(t);
    arLigne();
}
void arDessin() {
    if (!cfg.avis || !g_arLigne[0]) return;
    stPastille(g_arLigne, 0.010f, 0.833f, 0.016f, PC_BLANC);
}
void arFin() {  // tout est rendu : reddition, personnes gardees, transport
    if (g_arRendu.valid()) arRenduFin(false);
    int n = 0;
    for (const ArGarde& g : g_arGardes) {
        const Ped e = g.e;
        if (!pcExiste(e)) continue;
        n++;
        if (g.etat == AR_PARTI && arDans(e, g_arTr.v)) {  // deja dans la voiture du transport, qui va etre retiree
            supprimer(e);
            continue;
        }
        if (!vivant(e)) {
            relacher(e);
            continue;
        }
        arDemenotter(e);
        if (pcEnAuto(e)) {  // assise dans la voiture de service : elle descendra d'elle-meme
            bloquer(e, false);
            relacher(e);
        } else pcLiberer(e);
    }
    if (n) logf("arrestation : fin de service, %d personne(s) gardee(s) rendue(s) au jeu", n);
    g_arGardes.clear();
    arPosteOublier();  // (26/12) le point du commissariat est retire de la carte
    arTrSupprimer(false);
    arRaz();
}
int arDispo(int code, const char** pourquoi) {
    const ULONGLONG t = GetTickCount64();
    const PcSujet& s = g_pcSujet;
    switch (code) {
    case PC_AR_REDDITION: {
        const Ped e = s.ped;
        if (!e.valid() || !vivant(e) || pcEnAuto(e)) return arNon(pourquoi, "Personne devant vous");
        if (s.menotte || arEstGarde(e)) return arNon(pourquoi, "D\xC3\xA9j\xC3\xA0 menott\xC3\xA9");
        if (g_arRendu == e) return arNon(pourquoi, "Il se rend d\xC3\xA9j\xC3\xA0");
        if (arDistMoi(e) > 20.f) return arNon(pourquoi, "Trop loin");
        if (g_arOrdreA == e && t - g_arOrdreT < 5000) return arNon(pourquoi, "Laissez-lui le temps de r\xC3\xA9pondre");
        return 1;
    }
    case PC_AR_MENOTTER: {
        const Ped e = s.ped;
        if (!e.valid() || !vivant(e)) return arNon(pourquoi, "Personne devant vous");
        if (s.menotte || arEstGarde(e)) return arNon(pourquoi, "D\xC3\xA9j\xC3\xA0 menott\xC3\xA9");
        if (g_arPose.valid()) return arNon(pourquoi, "Menottage en cours");
        if (pcEnAuto(pcMoi())) return arNon(pourquoi, "Descendez de voiture");
        if (pcEnAuto(e) || (s.tenu == PC_T_AUTO && !s.sorti)) return arNon(pourquoi, "Faites-le descendre du v\xC3\xA9hicule");
        if (g_arGardes.size() >= AR_MAX) return arNon(pourquoi, "Maximum atteint (3 personnes gard\xC3\xA9" "es)");
        const bool tenu = s.tenu == PC_T_PIETON || (s.tenu == PC_T_AUTO && s.sorti);
        const bool rendu = g_arRendu == e;
        const bool suspect = arForce(e, t);  // (26/12) en intervention : tout suspect, et toute personne au sol ou sonnee
        if (!tenu && !rendu && !suspect) return arNon(pourquoi, "Arr\xC3\xAAtez-le ou obtenez sa reddition d'abord");
        if (arDistMoi(e) > (suspect ? 4.f : 3.f)) return arNon(pourquoi, "Approchez-vous");
        return 1;
    }
    case PC_AR_SUIVRE: {
        const ArGarde* g = arSujetGarde();
        if (!g || g->libereT) return arNon(pourquoi, "Aucune personne menott\xC3\xA9" "e pr\xC3\xA8s de vous");
        if (g->etat != AR_DEBOUT) return arNon(pourquoi, "Elle est d\xC3\xA9j\xC3\xA0 en voiture");
        return 1;
    }
    case PC_AR_EMBARQUER: {
        const ArGarde* g = arSujetGarde();
        if (!g || g->libereT) return arNon(pourquoi, "Aucune personne menott\xC3\xA9" "e pr\xC3\xA8s de vous");
        if (g->etat != AR_DEBOUT) return arNon(pourquoi, "Elle est d\xC3\xA9j\xC3\xA0 en voiture");
        if (!pcExiste(g_pcAuto) || !pcExiste(g->e) || dist(ouEst(g->e), ouEst(g_pcAuto)) > 20.f) return arNon(pourquoi, "Votre voiture de service est trop loin");
        if (g_arSiege < 0 || arSiegePris(g_arSiege)) return arNon(pourquoi, "Plus de place \xC3\xA0 l'arri\xC3\xA8re");
        return 1;
    }
    case PC_AR_TRANSPORT:
        if (g_arTr.etat != 0) return arNon(pourquoi, "Un transport est d\xC3\xA9j\xC3\xA0 en route");
        if (!arPourTransport()) return arNon(pourquoi, "Aucune personne \xC3\xA0 transporter");
        if (!g_autoPolice && g_autosPolice.empty()) return arNon(pourquoi, "Aucune voiture de police connue");
        return 1;
    case PC_AR_LIBERER: {
        const ArGarde* g = arSujetGarde();
        if (!g || g->libereT || (g->etat != AR_DEBOUT && g->etat != AR_A_BORD)) return arNon(pourquoi, "Aucune personne menott\xC3\xA9" "e pr\xC3\xA8s de vous");
        return 1;
    }
    case PC_AR_PATROUILLE:
        if (!cfg.actif) return arNon(pourquoi, "Syst\xC3\xA8me justice coup\xC3\xA9");
        if (g_arRenfortT && t - g_arRenfortT < 20000) return arNon(pourquoi, "Patientez avant un nouvel appel");
        return 1;
    case PC_AR_AMBULANCE:
        if (!cfg.actif) return arNon(pourquoi, "Syst\xC3\xA8me justice coup\xC3\xA9");
        if (g_arRenfortT && t - g_arRenfortT < 20000) return arNon(pourquoi, "Patientez avant un nouvel appel");
        if (!pcExiste(g_arBlesse)) return arNon(pourquoi, "Aucun bless\xC3\xA9 pr\xC3\xA8s de vous");
        return 1;
    case PC_AR_ANNULER:
        if (g_arTr.etat != 1 && g_arTr.etat != 2) return arNon(pourquoi, "Aucun transport en route");
        return 1;
    }
    return arNon(pourquoi, nullptr);
}
bool arAction(int code) {
    const ULONGLONG t = GetTickCount64();
    if (!vivant(pcMoi())) return false;
    arRafraichir(t);  // les releves de arDispo() peuvent dater d'une seconde
    const char* pourquoi = nullptr;
    if (!arDispo(code, &pourquoi)) {
        logf("arrestation : action %d refusee (%s)", code, pourquoi ? pourquoi : "code inconnu");
        pcDire("%s", T(pourquoi ? pourquoi : "Action impossible"));
        return false;
    }
    switch (code) {
    case PC_AR_REDDITION: return arReddition(t);
    case PC_AR_MENOTTER: return arMenotterDebut(t);
    case PC_AR_SUIVRE: {
        ArGarde* g = arSujetGarde();
        if (!g) return false;
        g->suit = !g->suit, g->loinT = 0;
        logf("arrestation : %s : %s", nom(g->e), g->suit ? "suit le joueur" : "reste sur place");
        if (g->suit) {
            pcParole(2000, "Suivez-moi");
            TASK::CLEAR_PED_TASKS(g->e, TRUE, FALSE);
            TASK::TASK_GO_TO_ENTITY(g->e, pcMoi(), -1, 1.8f, 1.5f);
            g->ordre = t;
        } else {
            pcParole(2000, "Restez l\xC3\xA0");
            arFiger(*g, t);
        }
        return true;
    }
    case PC_AR_EMBARQUER: {
        ArGarde* g = arSujetGarde();
        if (!g || g_arSiege < 0) return false;
        arEmbarquer(*g, g_arSiege, t);
        return true;
    }
    case PC_AR_TRANSPORT: return arTransportAppeler(t);
    case PC_AR_LIBERER: {
        ArGarde* g = arSujetGarde();
        if (!g) return false;
        const Ped e = g->e;
        pcParole(2000, "Vous \xC3\xAAtes libre. Filez");
        if (pcEnAuto(e)) {  // elle descend d'abord ; relachee deux secondes plus tard par arTick()
            TASK::TASK_LEAVE_VEHICLE(e, PED::GET_VEHICLE_PED_IS_USING(e, FALSE), 0, Entity{}, 0, 0);
            g->libereT = t + 2000, g->suit = false;
            logf("arrestation : %s descend pour etre relache", nom(e));
            return true;
        }
        logf("arrestation : %s relache", nom(e));
        arRendreLibre(e);
        for (size_t i = g_arGardes.size(); i-- > 0;)
            if (g_arGardes[i].e == e) arRetirer(i);
        if (g_pcSujet.ped == e) pcSujetLacher();
        pcDire("Personne rel\xC3\xA2" "ch\xC3\xA9" "e");
        return true;
    }
    case PC_AR_PATROUILLE: return arPatrouille(t);
    case PC_AR_AMBULANCE: return arAmbulance(t);
    case PC_AR_ANNULER: return arTransportAnnuler(t);
    }
    return false;
}

/* MOTS_EN - a coller dans MOTS_EN de plugin.cpp
    {"Personne devant vous", "Nobody in front of you"},
    {"D\xC3\xA9j\xC3\xA0 menott\xC3\xA9", "Already handcuffed"},
    {"Il se rend d\xC3\xA9j\xC3\xA0", "Already surrendering"},
    {"Trop loin", "Too far"},
    {"Laissez-lui le temps de r\xC3\xA9pondre", "Give him time to answer"},
    {"Police ! Mains en l'air, ne bougez plus !", "Police! Hands up, don't move!"},
    {"Il se rend : menottez-le", "He surrenders: cuff him"},
    {"Il refuse de se rendre", "He refuses to surrender"},
    {"Il baisse les mains et repart", "He lowers his hands and walks away"},
    {"Approchez-vous", "Get closer"},
    {"Descendez de voiture", "Get out of the car"},
    {"Arr\xC3\xAAtez-le ou obtenez sa reddition d'abord", "Stop him or get him to surrender first"},
    {"Faites-le descendre du v\xC3\xA9hicule", "Get him out of the vehicle"},
    {"Maximum atteint (3 personnes gard\xC3\xA9" "es)", "Limit reached (3 people in custody)"},
    {"Menottage en cours", "Cuffing in progress"},
    {"Pose des menottes...", "Putting the handcuffs on..."},
    {"Mains dans le dos", "Hands behind your back"},
    {"Il refuse les menottes et s'enfuit !", "He resists the cuffs and runs!"},
    {"Il sort une arme !", "He pulls a gun!"},
    {"Menottage interrompu", "Cuffing interrupted"},
    {"Menott\xC3\xA9. Arrestation n\xC2\xB0 %d", "Cuffed. Arrest no. %d"},
    {"C'est bon, c'est bon, je me laisse faire", "Alright, alright, I'm not resisting"},
    {"Vous faites une erreur !", "You're making a mistake!"},
    {"Aucune personne menott\xC3\xA9" "e pr\xC3\xA8s de vous", "No handcuffed person near you"},
    {"Elle est d\xC3\xA9j\xC3\xA0 en voiture", "Already in a car"},
    {"Suivez-moi", "Follow me"},
    {"Restez l\xC3\xA0", "Stay there"},
    {"La personne menott\xC3\xA9" "e ne vous suit plus", "The handcuffed person stopped following you"},
    {"Commissariat le plus proche : %s, \xC3\xA0 %d m (point sur la carte)", "Nearest police station: %s, %d m away (marked on the map)"},
    {"Remis au commissariat : %s", "Handed over at the station: %s"},
    {"La personne menott\xC3\xA9" "e, trop loin de vous, a \xC3\xA9t\xC3\xA9 rel\xC3\xA2" "ch\xC3\xA9" "e", "The handcuffed person, too far from you, was released"},
    {"La personne gard\xC3\xA9" "e est morte", "The person in custody has died"},
    {"Votre voiture de service est trop loin", "Your service car is too far"},
    {"Plus de place \xC3\xA0 l'arri\xC3\xA8re", "No room left in the back"},
    {"Montez \xC3\xA0 l'arri\xC3\xA8re", "Get in the back"},
    {"Suspect \xC3\xA0 bord. Demandez un transport ou gardez-le avec vous", "Suspect on board. Request a transport or keep him with you"},
    {"Impossible de le faire monter dans la voiture", "Could not get him into the car"},
    {"Aucune personne \xC3\xA0 transporter", "Nobody to transport"},
    {"Un transport est d\xC3\xA9j\xC3\xA0 en route", "A transport is already on its way"},
    {"Aucune voiture de police connue", "No known police car"},
    {"Aucune route pour l'unit\xC3\xA9 de transport", "No road for the transport unit"},
    {"Unit\xC3\xA9 de transport indisponible", "Transport unit unavailable"},
    {"Unit\xC3\xA9 de transport en route", "Transport unit on its way"},
    {"Central, une unit\xC3\xA9 de transport pour un interpell\xC3\xA9", "Dispatch, one transport unit for a detainee"},
    {"L'unit\xC3\xA9 de transport prend le suspect en charge", "The transport unit takes custody of the suspect"},
    {"Suspect embarqu\xC3\xA9, retour au poste", "Suspect loaded, heading back to the station"},
    {"Suspect emmen\xC3\xA9 au poste", "Suspect taken to the station"},
    {"Le transport n'a pas pu arriver : r\xC3\xA9" "essayez", "The transport could not get here: try again"},
    {"Aucun transport en route", "No transport on its way"},
    {"Transport annul\xC3\xA9", "Transport cancelled"},
    {"Vous \xC3\xAAtes libre. Filez", "You're free to go. Move along"},
    {"Personne rel\xC3\xA2" "ch\xC3\xA9" "e", "Person released"},
    {"Syst\xC3\xA8me justice coup\xC3\xA9", "Justice system is off"},
    {"Patientez avant un nouvel appel", "Wait before calling again"},
    {"Patrouille en renfort : en route", "Backup patrol: on its way"},
    {"Central, je demande une patrouille en renfort", "Dispatch, requesting a backup patrol"},
    {"Aucune unit\xC3\xA9 disponible pour l'instant", "No unit available right now"},
    {"Aucun bless\xC3\xA9 pr\xC3\xA8s de vous", "No injured person near you"},
    {"Ambulance en route", "Ambulance on its way"},
    {"Central, une ambulance \xC3\xA0 ma position", "Dispatch, an ambulance to my position"},
    {"Ambulance indisponible pour l'instant", "Ambulance unavailable right now"},
    {"En garde : %d", "In custody: %d"},
    {"transport en route", "transport on its way"},
    {"transport sur place", "transport on scene"},
    {"Action impossible", "Action not possible"},
*/
