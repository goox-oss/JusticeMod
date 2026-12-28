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
// ---- CONTROLE ROUTIER (ca) : intercepter une voiture, la faire se ranger, controler le conducteur et le vehicule ----
// Un seul controle a la fois. Le module ne cree aucune entite : il retient la voiture et son conducteur (pcPrendre) et les
// rend au jeu (relacher) a la fin, quelle que soit l'issue.
// ====================================================================================================================
enum { CA_RIEN = 0, CA_SIGNAL = 1, CA_RANGE = 2, CA_ARRETE = 3, CA_SORT = 4, CA_DEHORS = 5, CA_REMONTE = 6, CA_OCCUPE = 7, CA_PAIE = 8 };
int g_caEtat = CA_RIEN;
int g_caRetour = CA_RIEN;        // CA_OCCUPE / CA_PAIE : l'etat ou revenir
int g_caQuoi = 0;                // CA_OCCUPE : le controle en cours (code PC_CA_*)
Vehicle g_caVeh{};
Vehicle caVehTenu() { return g_caEtat != CA_RIEN ? g_caVeh : Vehicle{}; }
Ped g_caCond{};
unsigned g_caVerite = 0;         // pcVerite(cond, veh)
ULONGLONG g_caT = 0;             // entree dans l'etat courant
ULONGLONG g_caFinT = 0;          // fin du controle minute
ULONGLONG g_caOrdreT = 0;        // dernier ordre d'arret
ULONGLONG g_caLoinT = 0;         // depuis quand le joueur est a plus de 40 m
ULONGLONG g_caArretT = 0;        // debut de l'immobilisation en cours
ULONGLONG g_caActT = 0;          // derniere action du joueur sur ce controle
ULONGLONG g_caTickT = 0;
ULONGLONG g_caMainsT = 0;        // repli : dernier "mains en l'air" du conducteur descendu
float g_caVitesse0 = 0.f;        // vitesse a l'interception
float g_caVitArret = 0.f;        // vitesse au premier ordre d'arret
Vector3 g_caBut{};               // le point ou la voiture se range, puis celui ou elle s'est arretee
bool g_caBord = false;           // (27/12 soir) CA_RANGE : g_caBut est un vrai point du bord de la route
bool g_caBordLent = false;       // il est tout pres du point : l'allure a ete reduite
Vector3 g_caBordDir{};           // le sens de la route a cet endroit
bool g_caDur = false;            // les ordres seuls ne l'arretent pas : vitesse forcee a zero
bool g_caPartira = false;        // il redemarrera quand le policier arrivera a la portiere
bool g_caAttaquera = false;      // il sortira une arme quand le policier arrivera a la portiere
bool g_caPorteVue = false;       // l'arrivee a la portiere a deja ete jouee
bool g_caArretDit = false;       // la vitesse 2 s apres l'ordre d'arret est au journal
bool g_caCoffre = false;         // le coffre a ete ouvert pour la fouille
bool g_caForce = false;          // CA_REMONTE : le conducteur a deja ete assis de force
bool g_caDejaTouche = false;     // le conducteur avait deja ete blesse par le joueur avant l'interception
const char* g_caMotif = nullptr; // CA_SORT : il descend pour braquer le policier (le motif), nul : il obeit
int g_caMontant = 0;
char g_caNom[48] = "";
int g_caAge = 0;
char g_caPlaque[12] = "";
char g_caLigne[96] = "";
Vehicle g_caPlaqueVeh{};         // verification de plaque en cours (ne prend pas le sujet)
Vehicle g_caPlaqueVue{};         // derniere plaque verifiee sur un vehicule non tenu
ULONGLONG g_caPlaqueFinT = 0;

// (27/12, demande du joueur) TYPES DE CONDUCTEURS : peureux, tete brulee, ivre, tetu, pro. Le type est tire une fois a
// l'interception (caTypeTirer) et decide du deroulement ; l'attitude affichee par pp_plus.h (PL_*) en decoule.
// [police] types_conducteurs=0 : le controle d'avant. Les parts suivent le reglage "Frequence des evenements".
enum { CA_T_NORMAL = 0, CA_T_PEUREUX, CA_T_TETE, CA_T_IVRE, CA_T_TETU, CA_T_PRO };
const char* const CA_TYPES[] = {"ordinaire", "peureux", "tete brulee", "ivre", "tetu", "pro"};
int g_caType = CA_T_NORMAL;
int g_caRefusDoc = 0, g_caRefusSort = 0;  // tetu : refus restants, pour les papiers et l'alcool, pour descendre
float g_caPorteD = 4.f;          // pro : a quelle distance de vous il part
ULONGLONG g_caDelai = 1500;      // CA_SIGNAL : le temps qu'il met a reagir
bool g_caCourra = false;         // pro : il part en courant (sinon il redemarre)
bool g_caFuitPied = false;       // CA_SORT : il descend pour s'enfuir a pied
bool g_caTetuDit = false;
struct CaTypeMem { Ped e; int type; };
std::deque<CaTypeMem> g_caTypes;  // les 12 derniers : survit a caRaz(), lu par pp_plus.h et pp_ia.h
int caTypeDe(Ped e) {
    for (const CaTypeMem& m : g_caTypes)
        if (m.e == e) return m.type;
    return CA_T_NORMAL;
}
// Le conducteur ivre du trafic : un conducteur deja present qui roule mal. Il n'est ni retenu ni fiche tant qu'il ne fuit pas.
struct CaIvre {
    Ped c;
    Vehicle v;
    ULONGLONG debut = 0, vu = 0, vitT = 0, arretT = 0, ditT = 0;
    float cap = 0.f, ecart = 0.f;
} g_caIvre;
bool caIvreActif() { return g_caIvre.c.valid(); }
bool caIvreEst(Ped e) { return g_caIvre.c.valid() && g_caIvre.c == e; }
bool caIvreForce(Ped e) { return caIvreEst(e) || caTypeDe(e) == CA_T_IVRE; }
struct CaZig { Vehicle v; float force = 0.f; ULONGLONG t = 0, lentT = 0; bool pose = false, non = false; } g_caZig;  // la voiture dont le volant est devie

bool caTenu() { return g_pcSujet.tenu == PC_T_AUTO && g_caEtat >= CA_ARRETE; }
bool caPret() { return caTenu() && (g_caEtat == CA_ARRETE || g_caEtat == CA_DEHORS); }  // tenu, et rien en cours

void caRaz() {  // remise a zero interne : aucune entite n'est touchee
    g_caEtat = CA_RIEN, g_caRetour = CA_RIEN, g_caQuoi = 0;
    g_caVeh = Vehicle{}, g_caCond = Ped{}, g_caVerite = 0;
    g_caT = 0, g_caFinT = 0, g_caOrdreT = 0, g_caLoinT = 0, g_caArretT = 0, g_caActT = 0, g_caTickT = 0, g_caMainsT = 0;
    g_caVitesse0 = 0.f, g_caVitArret = 0.f, g_caBut = Vector3{};
    g_caBord = false, g_caBordLent = false, g_caBordDir = Vector3{};
    g_caDur = false, g_caPartira = false, g_caAttaquera = false, g_caPorteVue = false, g_caArretDit = false;
    g_caCoffre = false, g_caForce = false, g_caDejaTouche = false;
    g_caMotif = nullptr, g_caMontant = 0, g_caAge = 0;
    g_caType = CA_T_NORMAL, g_caRefusDoc = 0, g_caRefusSort = 0, g_caPorteD = 4.f, g_caDelai = 1500;
    g_caCourra = false, g_caFuitPied = false, g_caTetuDit = false;
    g_caNom[0] = 0, g_caPlaque[0] = 0, g_caLigne[0] = 0;
}
void caOublier() {  // le controle est fini pour le module : etat interne, fiche et sujet ; aucune entite n'est touchee
    caRaz();
    pcFicheVider();
    pcSujetLacher();
}
void caVolantDroit(Vehicle v) {  // la deviation du volant est retiree (sans effet si cette voiture n'en a pas)
    if (!g_caZig.v.valid() || !(g_caZig.v == v)) return;
    if (g_caZig.pose && pcExiste(v) && essai(L"ca_ivre_volant") >= 0) {
        essaiDebut(L"ca_ivre_volant");
        VEHICLE::SET_VEHICLE_STEER_BIAS(v, 0.f);
        essaiFin(L"ca_ivre_volant");
    }
    g_caZig = CaZig{};
}
void caZigzag(Vehicle v, ULONGLONG t) {  // a chaque image : il devie d'un cote puis de l'autre
    if (!cfg.ivreZigzag || !pcExiste(v) || essai(L"ca_ivre_volant") < 0) return;
    CaZig& z = g_caZig;
    if (!(z.v == v)) caVolantDroit(z.v), z = CaZig{}, z.v = v;
    if (z.non) return;
    if (pcVitesse(v) >= 1.f) z.lentT = 0;
    else if (!z.lentT) z.lentT = t;
    else if (t - z.lentT > 3000) {  // l'effet de cette fonction n'est pas connu : si elle l'immobilise, on s'en passe
        logf("conducteur ivre : a l'arret depuis 3 s, le volant n'est plus devie");
        caVolantDroit(v);
        z.v = v, z.non = true;
        return;
    }
    if (t >= z.t) {
        const float f = static_cast<float>(auSort(50, 100)) * 0.001f;
        z.force = z.force > 0.f ? -f : f, z.t = t + auSort(800, 1800);
    }
    essaiDebut(L"ca_ivre_volant");
    VEHICLE::SET_VEHICLE_STEER_BIAS(v, z.force);
    essaiFin(L"ca_ivre_volant");
    z.pose = true;
}
// Le conducteur ivre n'est plus suivi. RENDRE : il reprend une conduite ordinaire.
void caIvreFin(const char* pourquoi, bool rendre, ULONGLONG t) {
    if (!g_caIvre.c.valid()) return;
    const Ped c = g_caIvre.c;
    const Vehicle v = g_caIvre.v;
    logf("conducteur ivre : fin (%s) apres %.0f s", pourquoi, (t - g_caIvre.debut) / 1000.f);
    g_caIvre = CaIvre{};
    caVolantDroit(v);
    if (!vivant(c)) return;
    if (pcFautifDe(c) == 0) PED::SET_PED_KEEP_TASK(c, FALSE);  // un fuyard garde sa mission de fuite
    if (rendre && pcExiste(v) && pcAutoDe(c) == v && !occupe(c) && !arEstGarde(c) && !pcSujetEst(c)) TASK::TASK_VEHICLE_DRIVE_WANDER(c, v, 13.f, 0x104087u, FALSE);
}
void caEtatMettre(int e, ULONGLONG t) {
    if (e != CA_SIGNAL) caVolantDroit(g_caVeh);
    logf("controle routier : etat %d -> %d (distance %.0f m, vitesse %.1f)", g_caEtat, e, g_pcSujet.d, pcVitesse(g_caVeh));
    g_caEtat = e, g_caT = t;
}

// ---- les quatre fonctions du jeu jamais essayees, chacune sous sa cle ----
void caWarnings(Vehicle v, bool oui) {  // feux de detresse (arguments non verifies : on regarde ce que ca donne en jeu)
    if (!pcExiste(v)) return;
    if (essai(L"ca_warnings") < 0) { logf("controle routier : feux de detresse bannis, on s'en passe"); return; }
    essaiDebut(L"ca_warnings");
    VEHICLE::SET_VEHICLE_INDICATOR_LIGHTS(v, oui ? TRUE : FALSE, oui ? TRUE : FALSE);
    essaiFin(L"ca_warnings");
    logf("controle routier : feux de detresse %s", oui ? "allumes" : "eteints");
}
void caMoteur(Vehicle v, bool oui) {
    if (!pcExiste(v)) return;
    if (essai(L"vs_moteur") < 0) { logf("controle routier : coupure du moteur bannie, on s'en passe"); return; }
    essaiDebut(L"vs_moteur");
    VEHICLE::SET_VEHICLE_ENGINE_ON(v, oui ? TRUE : FALSE, TRUE, FALSE);
    essaiFin(L"vs_moteur");
    logf("controle routier : moteur %s", oui ? "en marche" : "coupe");
}
// (23/12) Les deux plantages en controle routier (00:00:18 et 01:10:10) ont suivi de 21 s et de 3 s l'ouverture puis la
// fermeture du coffre, et le second est dans la physique du jeu (insertion d'un objet dans la grille de collision, sur un
// fil de travail). Piste : la porte n. 5 ou la fermeture de toutes les portes abiment la physique de la voiture. Le coffre
// n'est donc plus ouvert (cle ini coffre_ouvert=1 pour le remettre) : la fouille se fait sans toucher aux portes.
void caCoffreOuvrir(Vehicle v) {
    if (!pcExiste(v)) return;
    if (!cfg.coffre) { logf("controle routier : fouille sans ouvrir le coffre (coffre_ouvert=0)"); return; }
    if (essai(L"ca_coffre") < 0) { logf("controle routier : ouverture du coffre bannie, fouille sans l'ouvrir"); return; }
    essaiDebut(L"ca_coffre");
    VEHICLE::SET_VEHICLE_DOOR_OPEN(v, 5, FALSE, FALSE);
    essaiFin(L"ca_coffre");
    g_caCoffre = true;
    logf("controle routier : coffre ouvert");
}
void caCoffreFermer(Vehicle v) {
    if (!pcExiste(v)) return;
    if (essai(L"ca_coffre_ferme") < 0) { logf("controle routier : fermeture des portes bannie, le coffre reste ouvert"); return; }
    essaiDebut(L"ca_coffre_ferme");
    VEHICLE::SET_VEHICLE_DOOR_SHUT(v, 5, FALSE);  // (27/12) le coffre seul, plus toutes les portes (piste du plantage du 23/12)
    essaiFin(L"ca_coffre_ferme");
    logf("controle routier : coffre referme");
}
// La voiture redevient une voiture ordinaire du jeu : plus de feux de detresse, plus d'ordre d'arret, plus retenue.
void caRendreVeh(Vehicle v) {
    caVolantDroit(v);
    if (!pcExiste(v)) return;
    if (g_caCoffre) caCoffreFermer(v), g_caCoffre = false;
    caWarnings(v, false);
    pcRepartir(Ped{}, v);  // sans conducteur : ne fait que lever l'ordre d'arret
    relacher(v);
}

// La plaque de ce vehicule. (27/12 soir) La vraie, celle que l'on voit et que le radar affiche, quand elle se lit ; sinon une
// plaque inventee mais stable : "KTR 4821".
void caPlaque(Vehicle v, char* out, size_t n) {
    if (pcPlaqueVraie(v, out, n)) return;
    static const char LETTRES[] = "ABCDEFGHJKLMNPQRSTUVWXYZ";  // sans I ni O
    snprintf(out, n, "%c%c%c %u%u%u%u", LETTRES[hasard(v, v, 170) % 24], LETTRES[hasard(v, v, 171) % 24], LETTRES[hasard(v, v, 172) % 24],
             hasard(v, v, 173) % 10, hasard(v, v, 174) % 10, hasard(v, v, 175) % 10, hasard(v, v, 176) % 10);
}
const char* caModele(Vehicle v) {  // le nom du modele dans la liste de ViceHook, nul s'il n'y est pas
    const uint64_t cle = modele(v);
    if (!cle) return nullptr;
    for (int g = 0; g < kVehicles.count; g++)
        for (int i = 0; i < kVehicles.groups[g].count; i++)
            if (kVehicles.groups[g].models[i].key == cle) return kVehicles.groups[g].models[i].name;
    return nullptr;
}
bool caAPied(Ped moi) { return !pcEnAuto(moi); }
float caDistVeh() { return pcExiste(g_caVeh) ? dist(ouEst(pcMoi()), ouEst(g_caVeh)) : 1e9f; }
float caDistCond() { return pcExiste(g_caCond) ? dist(ouEst(pcMoi()), ouEst(g_caCond)) : 1e9f; }

// ---- issues ----
// Le controle se termine normalement : le conducteur remonte s'il est dehors, la voiture repart, tout est rendu au jeu.
void caRelacher(const char* raison) {
    const Ped c = g_caCond;
    const Vehicle v = g_caVeh;
    const bool la = pcExiste(v), vit = c.valid() && vivant(c);
    const bool dehors = vit && la && !(pcAutoDe(c) == v);
    logf("controle routier : fin du controle (%s), conducteur %s, plaque %s", raison, !vit ? "absent" : dehors ? "dehors" : "au volant", g_caPlaque);
    caVolantDroit(v);
    if (la) {
        if (g_caCoffre) caCoffreFermer(v), g_caCoffre = false;
        caWarnings(v, false);
        if (g_pcSujet.sorti) caMoteur(v, true);
    }
    if (vit && dehors) {
        pcRepartir(Ped{}, v);  // leve l'ordre d'arret
        TASK::CLEAR_PED_TASKS(c, TRUE, FALSE);
        if (essai(L"monter_en_voiture") >= 0) {
            essaiDebut(L"monter_en_voiture");
            TASK::TASK_ENTER_VEHICLE(c, v, 15000, -1, 1.5f, 1);
            essaiFin(L"monter_en_voiture");
            PED::SET_PED_KEEP_TASK(c, TRUE);
            bloquer(c, false);
        } else {
            logf("controle routier : repli, conducteur assis d'office (monter_en_voiture banni)");
            PED::SET_PED_INTO_VEHICLE(c, v, -1);
            pcRepartir(c, v);
        }
        relacher(c);
    } else if (vit) {
        PED::SET_PED_KEEP_TASK(c, FALSE);  // (27/12 soir) il redevient un conducteur ordinaire du trafic
        if (la) pcRepartir(c, v);
        else bloquer(c, false);
        relacher(c);
    } else {
        if (la) pcRepartir(Ped{}, v);
        if (c.valid()) relacher(c);  // mort pendant le controle : lui aussi est rendu au jeu
    }
    if (la) relacher(v);
    caOublier();
}
// Delit de fuite : il part a fond, il devient un suspect du systeme justice qui se charge de la suite.
void caFuite(bool annonce) {
    const Ped c = g_caCond;
    const Vehicle v = g_caVeh;
    logf("controle routier : delit de fuite de %s, plaque %s, etat %d", nom(c), g_caPlaque, g_caEtat);
    if (annonce) pcParole(2500, "Central, refus d'obtemp\xC3\xA9rer, je prends en chasse");
    pcBandeauDire(5000, PC_ROUGE, "D\xC3\xA9lit de fuite : poursuite !");
    if (g_caCoffre) caCoffreFermer(v), g_caCoffre = false;
    caVolantDroit(v);
    caWarnings(v, false);
    pcRepartir(Ped{}, v);  // leve l'ordre d'arret
    caOublier();
    if (!vivant(c)) { relacher(v); return; }
    if (pcAutoDe(c) == v) {
        relacher(c), relacher(v);  // rendus au jeu AVANT la fiche : le systeme justice reprend le conducteur lui-meme
        bloquer(c, true);
        fuirEnVoiture(c, v);  // (26/12 soir) une vraie fuite, plus une promenade
        PED::SET_PED_KEEP_TASK(c, TRUE);
        const int id = pcSuspect(c, "d\xC3\xA9lit de fuite", 1);
        if (Fautif* f = fautifDe(id)) f->sirT = GetTickCount64();  // son ordre de fuite est deja donne : suiviVitesses() ne le double pas
        logf("controle routier : fuite en voiture, fiche %d", id);
    } else {  // il n'est pas au volant : il s'enfuit a pied
        relacher(c);
        pcFuir(c, "d\xC3\xA9lit de fuite");
        relacher(v);
    }
}
// Il braque le policier. Le module lache tout AVANT (pcBraquer peut rendre la main au jeu et change la poignee).
void caBraquage(const char* motif, bool crier) {
    const Ped c = g_caCond;
    const Vehicle v = g_caVeh;
    logf("controle routier : %s braque le policier (%s), plaque %s", nom(c), motif, g_caPlaque);
    const bool coffre = g_caCoffre;
    caOublier();
    g_caCoffre = coffre;
    if (crier) pcParole(2000, "Attention, il sort une arme !");
    pcBandeauDire(5000, PC_ROUGE, "Il vous braque !");
    caRendreVeh(v);
    relacher(c);
    const Ped q = pcBraquer(c, motif);
    if (!cfg.actif && q.valid()) relacher(q);  // mod justice coupe : il attaque quand meme, sans fiche
}
void caFuiteAPied(const char* motif) {
    const Ped c = g_caCond;
    const Vehicle v = g_caVeh;
    logf("controle routier : %s s'enfuit a pied (%s), plaque %s", nom(c), motif, g_caPlaque);
    const bool coffre = g_caCoffre;
    caOublier();
    g_caCoffre = coffre;
    pcBandeauDire(5000, PC_ROUGE, "Il s'enfuit \xC3\xA0 pied !");
    caRendreVeh(v);
    relacher(c);
    pcFuir(c, motif);
}
// Il descend de voiture : pour obeir (motif nul) ou pour braquer le policier une seconde et demie plus tard.
void caDescendre(const char* motif, ULONGLONG t) {
    TASK::TASK_LEAVE_VEHICLE(g_caCond, g_caVeh, 0, Entity{}, 0, 0);
    g_caMotif = motif, g_caFuitPied = false;
    caEtatMettre(CA_SORT, t);
}
void caSortirCourir(ULONGLONG t) { caDescendre(nullptr, t), g_caFuitPied = true; }  // il descend et part en courant (suite dans CA_SORT)
// Le stress l'emporte (pp_plus.h). Assis, il descend d'abord : ni ordre de combat ni fuite a pied a quelqu'un au volant.
void caCraquer(bool attaque, ULONGLONG t) {
    const bool assis = pcExiste(g_caVeh) && pcAutoDe(g_caCond) == g_caVeh;
    if (attaque && assis) caDescendre("port d'arme", t);
    else if (attaque) caBraquage("port d'arme", true);
    else if (assis) caSortirCourir(t);
    else caFuiteAPied("refus d'obtemp\xC3\xA9rer");
}
void caIvresse(Ped c) {  // sa demarche ivre ; arguments deduits du nom de la fonction, effet relu au journal
    if (!vivant(c) || essai(L"ca_ivresse") < 0) return;
    essaiDebut(L"ca_ivresse");
    PED::_SET_PED_DRUNKNESS(c, TRUE, 0.7f);
    const bool lu = PED::_IS_PED_DRUNK(c) != FALSE;
    const float k = PED::_GET_PED_DRUNKNESS(c);
    essaiFin(L"ca_ivresse");
    logf("controle routier : ivresse posee : relue %d, %.2f", lu ? 1 : 0, k);
}
void caFigerDehors(Ped c, Ped moi) {  // il est descendu : fige, ou les mains en l'air s'il est peureux
    if (g_caType == CA_T_PEUREUX && essai(L"mains_en_l_air") >= 0) bloquer(c, true), mainsEnLair(c, moi);
    else pcFiger(c, moi);
    if (g_caType == CA_T_IVRE) caIvresse(c);
}
// Le type du conducteur, tire une seule fois, a l'interception. Stable pour une meme personne et un meme reglage.
void caTypeTirer(Ped c, Ped moi, ULONGLONG t) {
    const bool coupable = (g_caVerite & (PC_F_VOLE | PC_F_MANDAT | PC_F_DROGUE)) != 0;
    const unsigned h = hasard(c, c, 190);
    if (!cfg.typesCond) g_caType = caIvreEst(c) ? CA_T_IVRE : CA_T_NORMAL;
    else if ((g_caVerite & PC_F_IVRE) || caIvreEst(c)) g_caType = CA_T_IVRE;
    else {
        unsigned s = 0;
        auto dans = [&](int part) { s += static_cast<unsigned>(part); return h < s; };
        g_caType = dans(coupable ? selonFrequence(15, 25, 35) : selonFrequence(1, 4, 8)) ? CA_T_PRO
                 : dans(selonFrequence(2, 6, 12) + (coupable ? selonFrequence(5, 10, 15) : 0)) ? CA_T_TETE
                 : dans(selonFrequence(0, 4, 8)) ? CA_T_IVRE
                 : dans(coupable ? selonFrequence(4, 7, 9) : selonFrequence(8, 14, 18)) ? CA_T_TETU
                 : dans(coupable ? 0 : selonFrequence(10, 15, 18)) ? CA_T_PEUREUX : CA_T_NORMAL;
    }
    if (g_caType == CA_T_IVRE) g_caVerite |= PC_F_IVRE;
    switch (g_caType) {
    case CA_T_PEUREUX: g_caDelai = 500; break;
    case CA_T_TETE: g_caDelai = 700; break;
    case CA_T_IVRE: g_caDelai = 3500; break;
    case CA_T_TETU:
        g_caDelai = pcEnAuto(moi) ? auSort(7000, 11000) : 2500;  // a pied, vous ne pourriez pas le suivre
        g_caRefusDoc = 1, g_caRefusSort = 1 + static_cast<int>(hasard(c, c, 191) < 50u);
        break;
    case CA_T_PRO: g_caPorteD = 5.f + static_cast<float>(hasard(c, c, 192) % 5u), g_caCourra = hasard(c, c, 193) < 50u; break;
    default: break;
    }
    g_caTypes.erase(std::remove_if(g_caTypes.begin(), g_caTypes.end(), [c](const CaTypeMem& m) { return m.e == c; }), g_caTypes.end());
    g_caTypes.push_front({c, g_caType});
    if (g_caTypes.size() > 12) g_caTypes.pop_back();
    if (caIvreEst(c)) g_pcSujet.faits |= PC_F_VITESSE, caIvreFin("intercepte", false, t);
    logf("controle routier : type de conducteur : %s (tirage %u, frequence %d, verite %u)", CA_TYPES[g_caType], h, cfg.frequence, g_caVerite);
}
bool caRefuse(int code, ULONGLONG t) {  // le tetu : un nombre de refus fini, puis il cede
    if (g_caType != CA_T_TETU) return false;
    int& reste = code == PC_CA_SORTIR ? g_caRefusSort : g_caRefusDoc;
    if (reste <= 0) return false;
    reste--, g_caActT = t;
    pcBandeauDire(3000, PC_JAUNE, "Il refuse : insistez");
    pcVoix(g_caCond, {"whats_your_problem", "generic_not_impressed", "had_enough"});
    logf("controle routier : tetu : refus (action %d), encore %d", code, reste);
    return true;
}
// La voiture est immobilisee : debut de la retenue (ordre d'arret redonne chaque seconde par caTick).
void caArreter(ULONGLONG t, bool annoncer) {
    g_caVitArret = pcVitesse(g_caVeh);
    g_caBut = ouEst(g_caVeh);
    pcStopper(g_caCond, g_caVeh, false);
    g_caOrdreT = t, g_caArretT = t, g_caDur = false, g_caArretDit = false;
    caWarnings(g_caVeh, true);
    caEtatMettre(CA_ARRETE, t);
    if (annoncer) pcDire("V\xC3\xA9hicule immobilis\xC3\xA9. Approchez-vous du conducteur");
}
void caOccuper(int quoi, int ms, ULONGLONG t) {  // un controle minute ; le resultat tombe dans caResultat()
    g_caQuoi = quoi, g_caFinT = t + static_cast<ULONGLONG>(ms), g_caRetour = g_caEtat, g_caActT = t;
    caEtatMettre(CA_OCCUPE, t);
    // (27/12) fouille du vehicule : plus de geste penche (demande du joueur), le coffre s'ouvre puis se referme
    if (quoi == PC_CA_ALCOOL) pcAnimer("alcool", ms);
    else if (quoi == PC_CA_PAPIERS) pcAnimer("papiers", ms);
    if (quoi == PC_CA_PAPIERS) pcVitre(g_caVeh, true), pcVoix(g_caCond, {"can_i_help_you", "whats_your_problem", "what_the_hell", "whats_up"});
    else if (quoi == PC_CA_ALCOOL) pcVoix(g_caCond, {"generic_not_impressed", "whatever", "insult_response_dismissive"});
    else if (quoi == PC_CA_FOUILLE) pcVoix(g_caCond, {"what_the_hell", "whats_your_problem", "had_enough"});
    else if (quoi == PC_CA_LIBERER) pcVitre(Vehicle{}, false);
}

// ---- verification de plaque : possible avant l'interception, ne prend pas le sujet ----
void caPlaqueResultat(ULONGLONG t) {
    const Vehicle v = g_caPlaqueVeh;
    g_caPlaqueVeh = Vehicle{}, g_caPlaqueFinT = 0;
    if (!pcExiste(v)) { logf("controle routier : plaque : le vehicule a disparu avant le resultat"); return; }
    const bool tenu = g_caEtat != CA_RIEN && g_pcSujet.tenu == PC_T_AUTO && g_caVeh == v;
    const unsigned f = pcVerite(Ped{}, v);
    const bool vole = (f & PC_F_VOLE) != 0, sansAssurance = (f & PC_F_ASSURANCE) != 0;
    char pl[12];
    caPlaque(v, pl, sizeof(pl));
    const Ped cond = tenu ? g_caCond : pcSiege(v, -1);
    char qui[48];
    if (!vole && cond.valid() && pcExiste(cond)) pcIdentite(cond, qui, sizeof(qui), nullptr);
    else {  // vole, ou vide : un autre nom, propre au vehicule
        const unsigned h = hasard(v, v, 179);
        snprintf(qui, sizeof(qui), "%s %s", PC_PRENOMS_H[h % 12], PC_NOMS[(h / 6) % 16]);
    }
    const char* mod = caModele(v);
    pcFicheTitre("FICHIER DES IMMATRICULATIONS", tenu ? 0 : 12000);
    pcFicheLigne(PC_BLANC, "Plaque : %s", pl);
    pcFicheLigne(PC_BLANC, "Mod\xC3\xA8le : %s", mod ? mod : T("mod\xC3\xA8le inconnu"));
    if (vole) pcFicheLigne(PC_ROUGE, "V\xC3\x89HICULE VOL\xC3\x89");
    else pcFicheLigne(PC_VERT, "Vol : non signal\xC3\xA9");
    if (sansAssurance) pcFicheLigne(PC_ROUGE, "Assurance : expir\xC3\xA9" "e");
    else pcFicheLigne(PC_VERT, "Assurance : valide");
    pcFicheLigne(PC_GRIS, "Propri\xC3\xA9taire : %s", qui);
    g_caPlaqueVue = v;
    if (tenu) {
        g_pcSujet.plaque = true;
        g_pcSujet.faits |= f & (PC_F_VOLE | PC_F_ASSURANCE);
        g_caActT = t;
    }
    if (vole) pcBandeauDire(5000, PC_ROUGE, "V\xC3\xA9hicule vol\xC3\xA9 : arr\xC3\xAAtez le conducteur");
    logf("controle routier : plaque %s (%s) : vol %d, assurance expiree %d, proprietaire %s, %s", pl, mod ? mod : "?", vole ? 1 : 0, sansAssurance ? 1 : 0, qui,
         tenu ? "vehicule tenu" : "vehicule libre");
}

// ---- resultats des controles minutes ----
void caResultat(int quoi, ULONGLONG t) {
    const Ped c = g_caCond;
    const Vehicle v = g_caVeh;
    switch (quoi) {
    case PC_CA_PAPIERS: {
        const unsigned f = g_caVerite & (PC_F_MANDAT | PC_F_PERMIS | PC_F_FAUX_PAPIERS);
        g_pcSujet.identite = true, g_pcSujet.faits |= f;
        pcFicheTitre("FICHIER CENTRAL", 0);
        if (f & PC_F_FAUX_PAPIERS) pcFicheLigne(PC_ROUGE, "Papiers : FAUX, identit\xC3\xA9 inconnue");
        else pcFicheLigne(PC_BLANC, "Nom : %s", g_caNom);
        pcFicheLigne(PC_BLANC, "\xC3\x82ge : %d ans", g_caAge);
        if (f & PC_F_PERMIS) pcFicheLigne(PC_ROUGE, "Permis : suspendu");
        else pcFicheLigne(PC_VERT, "Permis : valide");
        if (f & PC_F_MANDAT) pcFicheLigne(PC_ROUGE, "MANDAT D'ARR\xC3\x8AT en cours");
        else pcFicheLigne(PC_VERT, "Mandat : aucun");
        if (f & PC_F_MANDAT) pcBandeauDire(5000, PC_ROUGE, "Mandat d'arr\xC3\xAAt : arr\xC3\xAAtez le conducteur");
        logf("controle routier : papiers de %s (%d ans) : faux %d, permis suspendu %d, mandat %d", g_caNom, g_caAge, (f & PC_F_FAUX_PAPIERS) ? 1 : 0,
             (f & PC_F_PERMIS) ? 1 : 0, (f & PC_F_MANDAT) ? 1 : 0);
        break;
    }
    case PC_CA_ALCOOL: {
        const bool ivre = (g_caVerite & PC_F_IVRE) != 0;
        const float h = static_cast<float>(hasard(c, c, 182));
        const float taux = ivre ? 0.55f + h * 0.015f : h * 0.004f;
        g_pcSujet.alcool = true;
        if (ivre) g_pcSujet.faits |= PC_F_IVRE;
        pcFicheTitre("\xC3\x89THYLOTEST", 0);
        if (ivre) pcFicheLigne(PC_ROUGE, "%.2f g/L : POSITIF", taux);
        else pcFicheLigne(PC_VERT, "%.2f g/L : n\xC3\xA9gatif", taux);
        logf("controle routier : ethylotest %.2f g/L (%s)", taux, ivre ? "positif" : "negatif");
        break;
    }
    case PC_CA_FOUILLE: {
        static const char* const DANS[4] = {"roue de secours", "sac de sport", "outils", "courses"};
        unsigned f = g_caVerite & (PC_F_ARME | PC_F_COUTEAU | PC_F_DROGUE);  // (22/12) le conducteur est palpe en meme temps
        if (pcExiste(g_caCond) && WEAPON::IS_PED_ARMED(g_caCond, 6)) f |= PC_F_ARME;
        if (g_caCoffre) caCoffreFermer(v), g_caCoffre = false;
        g_pcSujet.fouilleAuto = true, g_pcSujet.fouille = true, g_pcSujet.faits |= f;
        pcFicheTitre("FOUILLE : V\xC3\x89HICULE ET CONDUCTEUR", 0);
        if (f & PC_F_ARME) pcFicheLigne(PC_ROUGE, "Trouv\xC3\xA9 : %s", T(pcFaitNom(PC_F_ARME)));
        if (f & PC_F_COUTEAU) pcFicheLigne(PC_ROUGE, "Trouv\xC3\xA9 : %s", T(pcFaitNom(PC_F_COUTEAU)));
        if (f & PC_F_DROGUE) pcFicheLigne(PC_ROUGE, "Trouv\xC3\xA9 : %s", T(pcFaitNom(PC_F_DROGUE)));
        if (!f) pcFicheLigne(PC_VERT, "Rien d'ill\xC3\xA9gal");
        pcFicheLigne(PC_GRIS, "Dans le coffre : %s", T(DANS[hasard(v, v, 181) % 4]));
        if (pcExiste(g_caCond)) pcFicheLigne(PC_GRIS, "Sur lui : %s", T(PT_OBJETS[hasard(g_caCond, g_caCond, 152) % 6u]));
        if (f & PC_F_ARME) pcBandeauDire(5000, PC_ROUGE, "Arme \xC3\xA0 feu : arr\xC3\xAAtez cette personne");
        logf("controle routier : fouille du vehicule : arme %d, stupefiants %d", (f & PC_F_ARME) ? 1 : 0, (f & PC_F_DROGUE) ? 1 : 0);
        break;
    }
    case PC_CA_LIBERER:  // deux secondes et demie apres le paiement de l'amende
        caRelacher("amende payee");
        return;
    default:
        break;
    }
    g_caActT = t;
}
// L'amende a ete annoncee il y a trois secondes : il paie, ou il refuse (fuite ou braquage).
void caPaiement(ULONGLONG t) {
    const Ped c = g_caCond;
    const int montant = g_caMontant;
    const bool paie = g_caType == CA_T_PEUREUX || pcPaie(c, g_caVerite, montant);  // un peureux paie toujours
    const bool auVolant = pcAutoDe(c) == g_caVeh;
    logf("controle routier : amende de %d $ : %s (conducteur %s)", montant, paie ? "il paie" : "il refuse", auVolant ? "au volant" : "dehors");
    if (paie) {
        pcParole(2500, "Tenez... voil\xC3\xA0");
        const int recu = carGain(montant);  // (28/12) ce qui vous revient vraiment, a la paie de votre grade
        pcEncaisser(montant);
        g_pcSujet.amendes++;
        pcDire("Amende pay\xC3\xA9" "e : + %d $", recu);
        g_caEtat = g_caRetour;
        caOccuper(PC_CA_LIBERER, 2500, t);
        return;
    }
    pcParole(2000, "Jamais de la vie !");
    if (!auVolant) { caBraquage("braquage d'un policier", false); return; }
    const unsigned h = hasard(c, c, 180);
    logf("controle routier : refus au volant, tirage %u (%s)", h, h < 50u ? "fuite" : "braquage");
    if (h < 50u) caFuite(false);
    else caDescendre("braquage d'un policier", t);
}
// ---- le bord de la route (27/12 soir, demande du joueur : "il s'arrete au milieu de la voie") ----------------------------
// Le jeu donne un point au bord de la route, dans le sens de la voiture. Le sol est ensuite sonde en travers, depuis la voie
// jusqu'a 2,5 m apres ce point : une marche de plus de 7 cm en 50 cm est un trottoir (ou un fosse), et la voiture s'arrete avant ; sans
// marche, elle prend l'accotement. Une voiture garee a cet endroit : le point suivant est essaye. Tout se fait dans la meme
// image, une seule fois par interception. Rien de trouve : l'ancien point (16 m devant, 2,8 m a droite).
// [policier] bord_de_route=0 coupe. Cles d'essai : ca_bord_route, ca_bord_sol. Journal : "bord de route :".
int caSol(float x, float y, float z, Vehicle sauf, float* sol) {  // 1 le sol, 2 autre chose est pose la, 0 rien ou sonde impossible
    const Vector3 haut{x, y, z + 1.6f}, bas{x, y, z - 3.f};
    VhRayHit h{};
    if (raycast(&haut, &bas, VH_RAY_ALL, sauf, VH_RAY_GLASS_STOPS, &h) != 1) return 0;
    *sol = h.pos.z;
    return h.entity.valid() ? 2 : 1;
}
bool caBordPoint(Vehicle v, float avance, Vector3* but, Vector3* dir) {
    const Vector3 o = ouEst(v), f = ENTITY::GET_ENTITY_FORWARD_VECTOR(v);
    const float fn = std::max(std::sqrt(f.x * f.x + f.y * f.y), 0.01f), ax = f.x / fn, ay = f.y / fn;
    const Vector3 q{o.x + ax * avance, o.y + ay * avance, o.z + f.z * avance};
    alignas(16) Vector3 s[2][2] = {};  // les deux sorties ; l'ordre (point, cap) n'est pas documente : la position est reconnue a sa distance
    essaiDebut(L"ca_bord_route");
    const BOOL oui = vh::invoke<BOOL>(0xDDEDEFC91E014B73ull, q, capDeg(v) * 0.0174533f, reinterpret_cast<Any>(s[0]), reinterpret_cast<Any>(s[1]));  // PATH::_GET_POSITION_BY_SIDE_OF_ROAD_USING_HEADING
    essaiFin(L"ca_bord_route");
    const int rang = dist(s[0][0], o) < 80.f ? 0 : dist(s[1][0], o) < 80.f ? 1 : -1;
    if (!oui || rang < 0) {
        logf("bord de route : a %.0f m devant : le jeu ne donne rien (rendu %d ; %.1f %.1f %.1f / %.1f %.1f %.1f)", avance, oui ? 1 : 0, s[0][0].x, s[0][0].y, s[0][0].z, s[1][0].x, s[1][0].y, s[1][0].z);
        return false;
    }
    const Vector3 p = s[rang][0];
    // le sens de la route a cet endroit (en radians, comme le cap des voitures) ; la route est parfois decrite dans l'autre sens
    Vector3 n{};
    float cap = 0.f, dx = ax, dy = ay;
    if (route(p, 0.f, 0.f, &n, &cap) && dist(n, p) < 25.f) {
        dx = -std::sin(cap), dy = std::cos(cap);
        if (dx * ax + dy * ay < 0.f) dx = -dx, dy = -dy;
        if (dx * ax + dy * ay < 0.7f) { logf("bord de route : a %.0f m devant : la route tourne trop, ou c'est une autre rue", avance); return false; }
    }
    const float devant = (p.x - o.x) * ax + (p.y - o.y) * ay, droite = (p.x - o.x) * ay - (p.y - o.y) * ax;
    const float rx = dy, ry = -dx;  // la droite de la route
    float decal = -1.3f, marche = 99.f, sol = p.z, avant = 0.f;  // decal : du point du jeu au milieu de la voiture
    int lus = 0, trou = 0;
    const bool sonde = essai(L"ca_bord_sol") >= 0 && getHookFeature("raycast") == 1;
    if (sonde) {
        essaiDebut(L"ca_bord_sol");
        // depart sur la voie de la voiture (6 m au plus) : si le point du jeu etait deja sur le trottoir, la marche serait vue quand meme
        for (float e = std::clamp(-droite, -6.f, -2.5f); e < 2.6f && marche > 90.f; e += 0.5f) {
            float z = 0.f;
            const int r = caSol(p.x + rx * e, p.y + ry * e, p.z, v, &z);
            if (r == 2 && e < -2.5f) { trou++; continue; }  // une voiture sur la voie d'a cote
            if (r == 1 && (!lus || std::fabs(z - avant) <= 0.07f + 0.02f * static_cast<float>(trou))) { avant = sol = z, lus++, trou = 0; continue; }
            if (lus || r == 2) marche = e - 0.5f;  // la derniere mesure a plat
        }
        if (lus) decal = marche < 90.f ? std::min(marche - 1.2f, 1.3f) : 1.3f;  // 1,2 m : la demi-largeur de la voiture et une marge
        essaiFin(L"ca_bord_sol");
    }
    *but = Vector3{p.x + rx * decal, p.y + ry * decal, sol};
    *dir = Vector3{dx, dy, 0.f};
    bool pris = sonde && !lus && marche < 90.f;  // une voiture ou un objet couvre deja l'endroit
    if (sonde)
        for (int i = -1; i <= 1 && !pris; i++) {
            float z = 0.f;
            pris = caSol(but->x + dx * 2.f * static_cast<float>(i), but->y + dy * 2.f * static_cast<float>(i), sol, v, &z) == 2;
        }
    const float lateral = (but->x - o.x) * ay - (but->y - o.y) * ax;
    const bool bon = !pris && devant >= 6.f && devant <= avance + 15.f && lateral > -0.8f && lateral < 14.f && std::fabs(p.z - q.z) < 3.f;
    logf("bord de route : point du jeu a %.1f m devant, %.1f m a droite (sorties : %.2f / %.2f) ; %d mesures du sol, %s%.1f m ; arret vise a %.1f m a droite%s : %s", devant, droite, s[0][0].x, s[1][0].x, lus,
         marche < 90.f ? "trottoir ou obstacle apres " : "aucune marche jusqu'a ", marche < 90.f ? marche : 2.5f, lateral, pris ? ", place prise" : "", bon ? "retenu" : "refuse");
    return bon;
}
bool caBordChercher(Vehicle v, float plus, Vector3* but, Vector3* dir) {
    if (!GetPrivateProfileIntW(L"policier", L"bord_de_route", 1, g_ini.c_str()) || essai(L"ca_bord_route") < 0) return false;
    const float avance = std::clamp(10.f + pcVitesse(v) * 1.2f, 14.f, 36.f) + plus;  // de quoi ralentir
    return caBordPoint(v, avance, but, dir) || (essai(L"ca_bord_route") >= 0 && caBordPoint(v, avance + 9.f, but, dir));
}
// CA_SIGNAL, une seconde et demie apres l'ordre (plus ou moins selon son type) : le conducteur decide.
void caDecision(ULONGLONG t) {
    const Ped c = g_caCond;
    const Vehicle v = g_caVeh;
    int r = pcReaction(c, g_caVerite, 121);
    switch (g_caType) {
    case CA_T_TETE: r = PC_R_FUIT; break;
    case CA_T_PEUREUX:
    case CA_T_IVRE:
    case CA_T_PRO: r = PC_R_OBEIT; break;
    case CA_T_TETU: if (r == PC_R_FUIT) r = PC_R_OBEIT; break;  // il discute, il ne fuit pas
    default: break;
    }
    logf("controle routier : reaction a l'ordre d'arret : %s (verite %u)", r == PC_R_FUIT ? "fuite" : r == PC_R_ATTAQUE ? "s'arrete puis attaquera" : "obeit", g_caVerite);
    if (r == PC_R_FUIT) { caFuite(true); return; }
    g_caAttaquera = r == PC_R_ATTAQUE;
    if (cfg.typesCond) g_caPartira = g_caType == CA_T_PRO && !g_caCourra;
    else g_caPartira = r == PC_R_OBEIT && (g_caVerite & (PC_F_VOLE | PC_F_MANDAT | PC_F_DROGUE)) != 0 && hasard(c, c, 177) < 35u;
    bloquer(c, true);
    g_caBord = caBordChercher(v, g_caType == CA_T_IVRE ? 8.f : 0.f, &g_caBut, &g_caBordDir);
    if (g_caBord) {  // l'ordre du jeu s'arrete environ 2,5 m avant son but : il est donne 2,5 m plus loin
        const Vector3 loin{g_caBut.x + g_caBordDir.x * 2.5f, g_caBut.y + g_caBordDir.y * 2.5f, g_caBut.z};
        TASK::TASK_VEHICLE_DRIVE_TO_COORD(c, v, loin, std::clamp(pcVitesse(v) * 0.7f, 5.f, 9.f), 0, 0, 786603, 2.f, -1.f);
    } else {
        logf("bord de route : aucun point retenu, arret comme avant");
        g_caBut = ENTITY::GET_OFFSET_FROM_ENTITY_IN_WORLD_COORDS(v, Vector3{2.8f, g_caType == CA_T_IVRE ? 26.f : 16.f, 0.f});  // 16 m devant (26 s'il est ivre), 2,8 m a droite
        TASK::TASK_VEHICLE_DRIVE_TO_COORD(c, v, g_caBut, 5.f, 0, 0, 786603, 3.f, -1.f);
    }
    PED::SET_PED_KEEP_TASK(c, TRUE);
    caEtatMettre(CA_RANGE, t);
    if (g_caPartira) logf("controle routier : il redemarrera a l'arrivee du policier");
}
// Le policier arrive a pied a la portiere, une seule fois par controle.
void caPortiere(ULONGLONG t) {
    const Ped c = g_caCond;
    g_caPorteVue = true, g_caActT = t;
    logf("controle routier : le policier est a la portiere (attaquera %d, partira %d)", g_caAttaquera ? 1 : 0, g_caPartira ? 1 : 0);
    if (g_caAttaquera) { caDescendre("braquage d'un policier", t); return; }
    if (g_caType == CA_T_PRO && g_caCourra) {
        logf("controle routier : pro : il sort en courant a %.1f m", caDistVeh());
        pcBandeauDire(4000, PC_ROUGE, "Il descend et s'enfuit !");
        caSortirCourir(t);
        return;
    }
    if (g_caPartira) {
        pcParole(2000, "Il red\xC3\xA9marre !");
        caFuite(false);
        return;
    }
    if (g_caType == CA_T_PEUREUX) {
        pcBandeauDire(4000, PC_JAUNE, "Ses mains tremblent sur le volant");
        pcVoix(c, {"just_leave_me", "can_i_help_you"});
        return;
    }
    if (g_caType == CA_T_IVRE) { pcBandeauDire(4000, PC_JAUNE, "Il sent l'alcool"); return; }
    if (g_caType == CA_T_TETU) { pcParole(2500, "Pourquoi vous m'arr\xC3\xAAtez ? Je n'ai rien fait"); return; }
    if (hasard(c, c, 178) < 50u) pcParole(2500, "Bonjour monsieur l'agent, un probl\xC3\xA8me ?");
    else pcParole(2500, "J'allais trop vite ?");
    if (g_caVerite & PC_F_NERVEUX) {
        pcBandeauDire(4000, PC_JAUNE, "Le conducteur semble nerveux");
        g_pcSujet.faits |= PC_F_NERVEUX;
    }
}

// ---- les six points d'entree du module ----
void caDebut() {
    caRaz();
    g_caPlaqueVeh = Vehicle{}, g_caPlaqueVue = Vehicle{}, g_caPlaqueFinT = 0;
}

// Gyrophares allumes sans la sirene, au volant : la voiture juste devant est interceptee d'office (elle se range et reste
// a l'arret meme si vous descendez), sauf si son conducteur a quelque chose a se reprocher : il peut alors fuir. Avec la
// sirene, c'est la priorite de passage qui joue (les voitures s'ecartent). Une meme voiture n'est pas reprise avant 40 s.
Vehicle g_caAutoVeh{};
ULONGLONG g_caAutoT = 0, g_caAutoFinT = 0;
// ---- le conducteur ivre du trafic (27/12) : lance par evenements(), en service seulement ----
// Un conducteur deja present, a 40-120 m de vous, se met a rouler sans patience, a vitesse changeante, en deviant. Aucune
// voiture creee, aucune etoile : vous l'interceptez, ou il se calme au bout de 4 minutes.
bool caIvreLancer(ULONGLONG t) {
    if (!cfg.ivre || !serviceEnCours() || caIvreActif() || g_caEtat != CA_RIEN) return false;
    static std::vector<Vehicle> pres;
    pcVehiculesPres(g_ici, 120.f, pres);
    if (pres.empty()) return false;
    const size_t depuis = static_cast<size_t>(auSort(0, pres.size() - 1));
    for (size_t i = 0; i < pres.size(); i++) {
        const Vehicle v = pres[(depuis + i) % pres.size()];
        if (!pcExiste(v) || v == g_pcAuto || pcEstNotre(v) || dist(ouEst(v), g_ici) < 40.f || pcVitesse(v) < 4.f) continue;
        if (ENTITY::IS_ENTITY_A_MISSION_ENTITY(v) || _UNNAMED::VI_IS_LAW_VEHICLE(v)) continue;
        const Ped c = pcSiege(v, -1);
        if (!c.valid() || !vivant(c) || !PED::IS_PED_HUMAN(c) || PED::IS_PED_A_PLAYER(c) || policier(c) || occupe(c) || pcEstNotre(c) || arEstGarde(c) || pcSujetEst(c)) continue;
        if (ENTITY::IS_ENTITY_A_MISSION_ENTITY(c) || pcFautifDe(c) != 0 || !(pcAutoDe(c) == v)) continue;
        TASK::TASK_VEHICLE_DRIVE_WANDER(c, v, 15.f, 0x104082u, FALSE);  // la conduite ordinaire sans l'attente derriere une voiture ; il s'arrete devant un pieton
        PED::SET_PED_KEEP_TASK(c, TRUE);
        g_caIvre = CaIvre{};
        g_caIvre.c = c, g_caIvre.v = v, g_caIvre.debut = g_caIvre.vu = g_caIvre.ditT = t, g_caIvre.vitT = t + 1500, g_caIvre.cap = capDeg(v);
        dire("Conduite dangereuse signal\xC3\xA9" "e pr\xC3\xA8s de vous");
        logf("conducteur ivre : %s a %.0f m, %.0f km/h", nom(c), dist(ouEst(v), g_ici), pcVitesse(v) * 3.6f);
        return true;
    }
    return false;
}
void caIvreTick(ULONGLONG t) {
    CaIvre& q = g_caIvre;
    if (!q.c.valid()) return;
    if (t - q.vu >= 500) {
        q.vu = t;
        if (!pcExiste(q.v) || !vivant(q.c)) { caIvreFin("disparu ou mort", false, t); return; }
        if (!(pcAutoDe(q.c) == q.v)) { caIvreFin("il n'est plus au volant", false, t); return; }
        if (occupe(q.c) || arEstGarde(q.c) || pcSujetEst(q.c)) { caIvreFin("pris par une affaire", false, t); return; }
        if (!cfg.actif) { caIvreFin("mod coupe", true, t); return; }
        if (g_zoneScripteeVu() || (g_missionT && t - g_missionT < 20000)) { caIvreFin("mission", true, t); return; }
        if (dist(ouEst(q.v), g_ici) > 250.f) { caIvreFin("trop loin", true, t); return; }
        if (t - q.debut > 240000) { caIvreFin("quatre minutes", true, t); return; }
        const float vit = pcVitesse(q.v);
        if (vit >= 1.f) q.arretT = 0;
        else if (!q.arretT) q.arretT = t;
        else if (t - q.arretT > 15000) { caIvreFin("a l'arret depuis 15 s", true, t); return; }
        const float cap = capDeg(q.v);
        float e = std::fabs(cap - q.cap);
        if (e > 180.f) e = 360.f - e;
        q.cap = cap, q.ecart = std::max(q.ecart, e);
        if (t >= q.vitT) {
            q.vitT = t + auSort(1500, 3500);
            if (essai(L"ca_ivre_vitesse") >= 0) {
                essaiDebut(L"ca_ivre_vitesse");
                TASK::SET_DRIVE_TASK_CRUISE_SPEED(q.c, static_cast<float>(auSort(7, 19)));
                essaiFin(L"ca_ivre_vitesse");
            }
        }
        if (t - q.ditT >= 5000) q.ditT = t, logf("conducteur ivre : %.0f km/h, ecart de cap max %.0f deg", vit * 3.6f, q.ecart), q.ecart = 0.f;
    }
    caZigzag(q.v, t);
}
void caTick(ULONGLONG t) {
    caIvreTick(t);
    if (g_caEtat == CA_SIGNAL && g_caType == CA_T_IVRE && g_pcSujet.tenu == PC_T_AUTO) caZigzag(g_caVeh, t);
    if (g_caPlaqueVeh.valid() && t >= g_caPlaqueFinT) caPlaqueResultat(t);
    // (23/12) plus d'interception d'office : la sirene et les gyrophares font seulement s'ecarter les voitures ; une voiture
    // n'est arretee que par l'action INTERCEPTER de la roue. caGyroAuto() n'est plus appelee.
    if (g_caEtat == CA_RIEN || t - g_caTickT < 250) return;
    g_caTickT = t;
    const Ped c = g_caCond;
    const Vehicle v = g_caVeh;
    if (g_pcSujet.tenu != PC_T_AUTO) {  // un autre module a pris la personne (menottes) : on ne touche pas au conducteur
        logf("controle routier : le sujet a ete repris par un autre module (etat %d), la voiture est rendue au jeu", g_caEtat);
        caRendreVeh(v);
        caRaz();
        pcFicheVider();
        return;
    }
    const Ped moi = pcMoi();
    if (!pcExiste(v)) {
        logf("controle routier : le vehicule n'existe plus (etat %d), controle oublie", g_caEtat);
        if (c.valid() && vivant(c)) pcLiberer(c);
        caOublier();
        return;
    }
    if (!c.valid() || !vivant(c)) {
        pcDire("Le conducteur est \xC3\xA0 terre");
        caRendreVeh(v);
        if (c.valid()) relacher(c);
        caOublier();
        return;
    }
    if (PED::IS_PED_IN_COMBAT(c, moi) != FALSE || (!g_caDejaTouche && ENTITY::HAS_ENTITY_BEEN_DAMAGED_BY_ENTITY(c, moi, TRUE, TRUE) != FALSE)) {
        logf("controle routier : le conducteur se bat avec le policier ou a ete blesse par lui (etat %d), controle rompu", g_caEtat);
        bloquer(c, false);
        relacher(c);
        caRendreVeh(v);
        caOublier();
        return;
    }
    const bool auVolant = pcAutoDe(c) == v;
    const float d = dist(ouEst(moi), ouEst(v));
    const float vit = pcVitesse(v);
    g_pcSujet.d = d;

    // le joueur s'en va, ou ne fait plus rien
    if (d > 40.f) { if (!g_caLoinT) g_caLoinT = t; }
    else g_caLoinT = 0;
    if (d > 80.f || (g_caLoinT && t - g_caLoinT > 10000)) {
        pcDire("Contr\xC3\xB4le abandonn\xC3\xA9 : le v\xC3\xA9hicule repart");
        caRelacher("joueur trop loin");
        return;
    }
    if (g_caEtat >= CA_ARRETE && g_caMotif == nullptr && t - g_caActT > 300000) {
        pcDire("Fin du contr\xC3\xB4le");
        caRelacher("cinq minutes sans action");
        return;
    }

    // la retenue : l'ordre d'arret est redonne chaque seconde tant que le conducteur est au volant
    if ((g_caEtat == CA_ARRETE || g_caEtat == CA_OCCUPE || g_caEtat == CA_PAIE) && auVolant && t - g_caOrdreT >= 1000) {
        g_caOrdreT = t;
        pcStopper(c, v, g_caDur);
        if (vit < 0.5f) pcFreinMain(v, true);  // (27/12 soir) "il repart quand je sors de ma voiture" : le frein a main tient, desserre par pcRepartir()
        if (g_caEtat == CA_ARRETE) {
            const Ped s = pcSiege(v, -1);
            if (s.valid() && s != c) {
                logf("controle routier : un autre conducteur (%s) a pris le volant, controle oublie", nom(s));
                bloquer(c, false);
                relacher(c);
                caRendreVeh(v);
                caOublier();
                return;
            }
        }
    }
    // (27/12) aussi pour un peureux ; jamais pendant qu'il remonte : l'ordre effacerait sa montee
    if (g_caEtat >= CA_ARRETE && g_caEtat != CA_REMONTE && g_pcSujet.sorti && !auVolant && (essai(L"pc_immobile") < 0 || (g_caType == CA_T_PEUREUX && essai(L"mains_en_l_air") >= 0)) && t - g_caMainsT >= 6000) {
        g_caMainsT = t;  // repli de pcFiger : les mains en l'air ne durent que sept secondes
        mainsEnLair(c, moi);
    }

    switch (g_caEtat) {
    case CA_SIGNAL:
        if (g_caType == CA_T_TETU && !g_caTetuDit && t - g_caT >= 3500) g_caTetuDit = true, pcBandeauDire(3000, PC_JAUNE, "Il ne s'arr\xC3\xAAte pas");
        if (t - g_caT >= g_caDelai) caDecision(t);
        break;
    case CA_RANGE: {
        const Vector3 o = ouEst(v);
        const float reste = g_caBord ? (g_caBut.x - o.x) * g_caBordDir.x + (g_caBut.y - o.y) * g_caBordDir.y : dist(o, g_caBut);  // au bord : le long de la route ; negatif, il l'a depasse
        if (g_caBord && !g_caBordLent && reste < 12.f) {
            g_caBordLent = true;
            if (essai(L"ca_ivre_vitesse") >= 0) {
                essaiDebut(L"ca_ivre_vitesse");
                TASK::SET_DRIVE_TASK_CRUISE_SPEED(c, 3.5f);
                essaiFin(L"ca_ivre_vitesse");
            }
        }
        if (reste < (g_caBord ? 2.5f : 5.f) || t - g_caT > (g_caBord ? 10000u : 6000u) ||  // le point du bord peut etre a 53 m : 7 a 8 s de route
            (t - g_caT > 2000 && vit < 0.5f)) {
            logf("controle routier : rangee en %.1f s, a %.1f m du point vise, vitesse %.1f (au depart %.1f), %s", static_cast<float>(t - g_caT) / 1000.f,
                 dist(o, g_caBut), vit, g_caVitesse0, g_caBord ? "au bord de la route" : "point ordinaire");
            caArreter(t, true);
        }
        break;
    }
    case CA_ARRETE:
        if (!auVolant) {  // il est descendu de lui-meme
            logf("controle routier : le conducteur est descendu de lui-meme");
            caFigerDehors(c, moi);
            g_pcSujet.sorti = true, g_caMainsT = t;
            caEtatMettre(CA_DEHORS, t);
            break;
        }
        if (!g_caArretDit && t - g_caArretT >= 2000) {
            g_caArretDit = true;
            logf("controle routier : arret : vitesse %.1f -> %.1f", g_caVitArret, vit);
        }
        if (!g_caDur && t - g_caArretT >= 3000 && vit > 1.f) {
            g_caDur = true;
            logf("controle routier : les ordres seuls ne l'arretent pas (vitesse %.1f), arret force", vit);
        }
        if (t - g_caArretT >= 10000 && vit > 1.f && dist(ouEst(v), g_caBut) > 60.f) {
            logf("controle routier : impossible de l'immobiliser (vitesse %.1f, %.0f m du point d'arret) : delit de fuite", vit, dist(ouEst(v), g_caBut));
            caFuite(true);
            return;
        }
        if (!g_caPorteVue && caAPied(moi) && (g_caType == CA_T_PRO ? d < g_caPorteD && t - g_caArretT > 1500 : d < 4.f)) {
            caPortiere(t);
            if (g_caEtat == CA_RIEN) return;
        }
        break;
    case CA_SORT:
        if (g_caMotif) {  // il descend pour braquer ; jamais d'ordre de combat tant qu'il est assis
            if (!auVolant && t - g_caT >= 1500) { caBraquage(g_caMotif, true); return; }
            if (auVolant && t - g_caT > 4000) { logf("controle routier : il voulait vous braquer mais n'a pas pu sortir, il redemarre"); caFuite(true); return; }
            break;
        }
        if (g_caFuitPied) {  // il descend pour s'enfuir
            if (!auVolant) { caFuiteAPied("refus d'obtemp\xC3\xA9rer"); return; }
            if (t - g_caT > 4000) { logf("controle routier : il n'a pas pu sortir, il redemarre"); caFuite(true); return; }
            break;
        }
        if (!auVolant) {
            caFigerDehors(c, moi);
            g_pcSujet.sorti = true, g_caMainsT = t, g_caActT = t;
            caMoteur(v, false);
            logf("controle routier : conducteur descendu en %.1f s", static_cast<float>(t - g_caT) / 1000.f);
            caEtatMettre(CA_DEHORS, t);
        } else if (t - g_caT > 6000) {
            logf("controle routier : l'ordre de descendre n'a pas ete suivi en 6 s, retour a l'arret");
            pcDire("Le conducteur refuse de descendre");
            g_caArretT = t, g_caOrdreT = 0;
            caEtatMettre(CA_ARRETE, t);
        }
        break;
    case CA_REMONTE:
        if (auVolant) {
            g_pcSujet.sorti = false;
            g_caArretT = t, g_caOrdreT = 0, g_caArretDit = true, g_caBut = ouEst(v), g_caActT = t;
            logf("controle routier : conducteur remonte en %.1f s%s", static_cast<float>(t - g_caT) / 1000.f, g_caForce ? " (assis d'office)" : "");
            caMoteur(v, true);
            caEtatMettre(CA_ARRETE, t);
        } else if (!g_caForce && t - g_caT > 12000) {
            g_caForce = true;
            logf("controle routier : il ne remonte pas en 12 s, assis d'office");
            PED::SET_PED_INTO_VEHICLE(c, v, -1);
        } else if (g_caForce && t - g_caT > 16000) {
            logf("controle routier : impossible de le rasseoir, il reste dehors");
            caFigerDehors(c, moi);
            g_caMainsT = t;
            caEtatMettre(CA_DEHORS, t);
        }
        break;
    case CA_OCCUPE:
        if (t >= g_caFinT) {
            const int quoi = g_caQuoi;
            g_caQuoi = 0;
            caEtatMettre(g_caRetour, t);
            caResultat(quoi, t);
            if (g_caEtat == CA_RIEN) return;
        }
        break;
    case CA_PAIE:
        if (t >= g_caFinT) {
            caPaiement(t);
            if (g_caEtat == CA_RIEN) return;
        }
        break;
    default:
        break;
    }

    // la ligne d'aide en bas a gauche
    if (g_caEtat <= CA_RANGE) snprintf(g_caLigne, sizeof(g_caLigne), "%s", T("Interception : le v\xC3\xA9hicule se range"));
    else snprintf(g_caLigne, sizeof(g_caLigne), T("Contr\xC3\xB4le routier : %s - roue (G) pour la suite"), g_caPlaque);
}

void caDessin() {
    if (!cfg.avis || g_caEtat == CA_RIEN || !g_caLigne[0]) return;
    stPastille(g_caLigne, 0.010f, 0.862f, 0.016f, PC_BLANC);  // deja traduite par caTick
}

void caFin() {
    caIvreFin("fin de service", true, GetTickCount64());
    if (g_caEtat != CA_RIEN) {
        logf("controle routier : fin de service en plein controle (etat %d)", g_caEtat);
        if (g_pcSujet.tenu == PC_T_AUTO) caRelacher("fin de service");  // le conducteur dehors remonte de lui-meme, deja rendu au jeu
        else caRendreVeh(g_caVeh);
    }
    caRaz();
    g_caPlaqueVeh = Vehicle{}, g_caPlaqueVue = Vehicle{}, g_caPlaqueFinT = 0;
}

int caDispo(int code, const char** pourquoi) {
    const char* non = nullptr;
    const Ped moi = pcMoi();
    const PcSujet& s = g_pcSujet;
    switch (code) {
    case PC_CA_INTERCEPTER: {
        if (s.tenu != PC_T_LIBRE) { non = "D\xC3\xA9j\xC3\xA0 en contr\xC3\xB4le"; break; }
        if (s.genre != PC_S_VEHICULE || !s.veh.valid()) { non = "Aucun v\xC3\xA9hicule devant vous"; break; }
        if (!s.ped.valid() && !s.siegePris) { non = "V\xC3\xA9hicule sans conducteur"; break; }
        const Vehicle mienne = pcAutoDe(moi);
        if (mienne.valid()) {
            if (s.d > 75.f) non = "Trop loin";  // les gyrophares ne sont plus exiges (22/12)
        } else if (s.d > 15.f) non = "Trop loin";
        break;
    }
    case PC_CA_PLAQUE:
        if (s.genre != PC_S_VEHICULE || !s.veh.valid() || s.tenu == PC_T_PIETON) non = "Aucun v\xC3\xA9hicule devant vous";
        else if (g_caPlaqueVeh.valid() || (s.tenu == PC_T_AUTO && !caTenu() && g_caEtat != CA_RANGE)) non = "Action en cours";
        else if (s.tenu == PC_T_AUTO ? s.plaque : g_caPlaqueVue == s.veh) non = "D\xC3\xA9j\xC3\xA0 fait";
        else if ((s.tenu == PC_T_AUTO ? caDistVeh() : s.d) > 40.f) non = "Trop loin";
        break;
    case PC_CA_PAPIERS:
    case PC_CA_ALCOOL:
        if (!caTenu()) non = "Interceptez d'abord le v\xC3\xA9hicule";
        else if (!caPret()) non = "Action en cours";
        else if (code == PC_CA_PAPIERS ? s.identite : s.alcool) non = "D\xC3\xA9j\xC3\xA0 fait";
        else if (!caAPied(moi) || std::min(caDistVeh(), caDistCond()) > 4.f) non = "Descendez et approchez-vous";
        break;
    case PC_CA_SORTIR:
        if (!caTenu()) non = "Interceptez d'abord le v\xC3\xA9hicule";
        else if (s.sorti || g_caEtat == CA_DEHORS) non = "Le conducteur est d\xC3\xA9j\xC3\xA0 descendu";
        else if (g_caEtat != CA_ARRETE) non = "Action en cours";
        else if (caDistVeh() > 12.f) non = "Trop loin";
        break;
    case PC_CA_REMONTER:
        if (!caTenu()) non = "Interceptez d'abord le v\xC3\xA9hicule";
        else if (g_caEtat == CA_ARRETE) non = "Le conducteur est au volant";
        else if (g_caEtat != CA_DEHORS) non = "Action en cours";
        break;
    case PC_CA_FOUILLE:
        if (!caTenu()) non = "Interceptez d'abord le v\xC3\xA9hicule";
        else if (g_caEtat == CA_ARRETE) non = "Faites d'abord descendre le conducteur";
        else if (g_caEtat != CA_DEHORS) non = "Action en cours";
        else if (s.fouilleAuto) non = "D\xC3\xA9j\xC3\xA0 fait";
        else if (caDistVeh() > 5.f) non = "Approchez-vous du v\xC3\xA9hicule";
        break;
    case PC_CA_AVERTIR:
    case PC_CA_LIBERER:
        if (!caTenu()) non = "Interceptez d'abord le v\xC3\xA9hicule";
        else if (!caPret()) non = "Action en cours";
        break;
    case PC_CA_AMENDE:
        if (!caTenu()) non = "Interceptez d'abord le v\xC3\xA9hicule";
        else if (!caPret()) non = "Action en cours";
        else if (s.amendes >= 1) non = "D\xC3\xA9j\xC3\xA0 verbalis\xC3\xA9";
        else if (!caAPied(moi) || caDistCond() > 5.f) non = "Descendez et approchez-vous";
        break;
    default:
        return 0;  // code inconnu
    }
    if (!non) return 1;
    if (pourquoi) *pourquoi = non;
    return 0;
}

bool caAction(int code) {
    const ULONGLONG t = GetTickCount64();
    const char* non = nullptr;
    if (!caDispo(code, &non)) {
        logf("controle routier : action %d refusee (%s)", code, non ? non : "code inconnu");
        pcDire(non ? non : "Action impossible");
        return false;
    }
    const Ped moi = pcMoi();
    switch (code) {
    case PC_CA_INTERCEPTER: {
        const Vehicle v = g_pcSujet.veh;
        if (pcExiste(g_pcAuto) && pcAutoDe(moi) == g_pcAuto && !pcSireneAllumee(g_pcAuto)) vsFeux(true, false);  // gyrophares allumes d'office
        Ped c = pcSiege(v, -1);
        bool stoppee = false;  // arretee avant de connaitre son conducteur : a relacher si l'interception est refusee
        if (!c.valid()) c = g_pcSujet.ped;
        if (!c.valid() && pcExiste(v) && VEHICLE::IS_VEHICLE_SEAT_FREE(v, -1) == FALSE) {
            // (27/12 16h) siege occupe mais conducteur pas encore donne par le jeu : la voiture est arretee, ce qui le fait apparaitre
            if (ENTITY::IS_ENTITY_A_MISSION_ENTITY(v) != FALSE) {  // (27/12 soir) verifie AVANT de la toucher
                logf("controle routier : interception refusee, vehicule de mission");
                pcDire("Ce conducteur ne peut pas \xC3\xAAtre contr\xC3\xB4l\xC3\xA9");
                return false;
            }
            stoppee = true;
            pcStopper(Ped{}, v, false);
            for (int i = 0; i < 90 && !c.valid() && pcExiste(v); i++) {
                WAIT(0);
                c = pcSiege(v, -1);
            }
            logf("controle routier : conducteur %s apres l'ordre d'arret", c.valid() ? "trouve" : "toujours introuvable");
            if (!c.valid()) {
                pcRepartir(Ped{}, v);
                pcDire("Conducteur introuvable");
                return false;
            }
        }
        if (!pcExiste(v) || !pcAdmis(c, moi)) {
            if (stoppee) pcRepartir(Ped{}, v);
            logf("controle routier : interception refusee, conducteur non admis");
            pcDire("Ce conducteur ne peut pas \xC3\xAAtre contr\xC3\xB4l\xC3\xA9");
            return false;
        }
        if (stoppee) pcRepartir(Ped{}, v);  // l'ordre d'arret est leve dans tous les cas : sinon elle resterait clouee sur la voie au lieu d'aller au bord
        if (pcFautifDe(c) != 0) {  // (26/12 soir) dit avant le refus "mission" : un fuyard deja fiche est tenu par le mod
            logf("controle routier : interception refusee, le conducteur est deja un suspect recherche");
            pcDire("Suspect recherch\xC3\xA9 : poursuivez-le");
            return false;
        }
        if (ENTITY::IS_ENTITY_A_MISSION_ENTITY(v) != FALSE || ENTITY::IS_ENTITY_A_MISSION_ENTITY(c) != FALSE) {  // mission du jeu ou voiture du mod
            logf("controle routier : interception refusee, vehicule ou conducteur de mission");
            pcDire("Ce conducteur ne peut pas \xC3\xAAtre contr\xC3\xB4l\xC3\xA9");
            return false;
        }
        if (pcFautifDe(c) != 0) {
            logf("controle routier : interception refusee, le conducteur est deja un suspect recherche");
            pcDire("Suspect recherch\xC3\xA9 : poursuivez-le");
            return false;
        }
        const float d = dist(ouEst(moi), ouEst(v));
        caRaz();
        g_pcSujet.genre = PC_S_VEHICULE, g_pcSujet.veh = v, g_pcSujet.ped = c;
        g_pcSujet.tenu = PC_T_AUTO, g_pcSujet.depuis = t, g_pcSujet.d = d;
        g_pcControles++;
        g_caVeh = v, g_caCond = c;
        g_caVerite = pcVerite(c, v);
        pcIdentite(c, g_caNom, sizeof(g_caNom), &g_caAge);
        caPlaque(v, g_caPlaque, sizeof(g_caPlaque));
        if (g_caPlaqueVue == v) {  // plaque deja verifiee avant l'interception : le resultat est acquis
            g_pcSujet.plaque = true;
            g_pcSujet.faits |= g_caVerite & (PC_F_VOLE | PC_F_ASSURANCE);
        }
        g_caDejaTouche = ENTITY::HAS_ENTITY_BEEN_DAMAGED_BY_ENTITY(c, moi, TRUE, TRUE) != FALSE;
        pcPrendre(v);
        pcPrendre(c);
        g_caVitesse0 = pcVitesse(v);
        g_caBut = ouEst(v);
        g_caActT = t, g_caTickT = t;
        pcParole(2500, "Police ! Rangez-vous sur le c\xC3\xB4t\xC3\xA9");
        pcBandeauDire(3000, PC_JAUNE, "Interception en cours...");
        caTypeTirer(c, moi, t);
        bloquer(c, true), PED::SET_PED_KEEP_TASK(c, TRUE);  // (27/12 soir) des maintenant : le trafic du jeu ne reprend plus la main
        g_caEtat = CA_SIGNAL, g_caT = t;
        logf("controle routier : interception de %s, plaque %s, a %.0f m, vitesse %.1f, verite %u", nom(c), g_caPlaque, d, g_caVitesse0, g_caVerite);
        return true;
    }
    case PC_CA_PLAQUE:
        g_caPlaqueVeh = g_pcSujet.veh, g_caPlaqueFinT = t + 2500;
        if (g_pcSujet.tenu == PC_T_AUTO) g_caActT = t;
        pcParole(2500, "Central, v\xC3\xA9rification d'une plaque");
        pcBandeauDire(2500, PC_JAUNE, "V\xC3\xA9rification de la plaque...");
        logf("controle routier : verification de plaque lancee (%s)", g_pcSujet.tenu == PC_T_AUTO ? "vehicule tenu" : "vehicule libre");
        return true;
    case PC_CA_PAPIERS:
        if (caRefuse(code, t)) return true;
        pcParole(3000, "Permis et papiers du v\xC3\xA9hicule, s'il vous pla\xC3\xAEt");
        pcBandeauDire(3000, PC_JAUNE, "V\xC3\xA9rification du permis...");
        caOccuper(PC_CA_PAPIERS, 3000, t);
        return true;
    case PC_CA_ALCOOL:
        if (caRefuse(code, t)) return true;
        pcParole(3000, "Soufflez dans l'\xC3\xA9thylotest");
        pcBandeauDire(3000, PC_JAUNE, "\xC3\x89thylotest en cours...");
        caOccuper(PC_CA_ALCOOL, 3000, t);
        return true;
    case PC_CA_SORTIR: {
        if (caRefuse(code, t)) return true;
        g_caActT = t, g_caPorteVue = true;
        pcParole(2500, "Coupez le moteur et descendez du v\xC3\xA9hicule");
        if (g_caType == CA_T_PRO) {
            logf("controle routier : pro : il descend et part en courant");
            pcBandeauDire(4000, PC_ROUGE, "Il descend et s'enfuit !");
            caSortirCourir(t);
            return true;
        }
        int r = g_caAttaquera ? PC_R_ATTAQUE : pcReaction(g_caCond, g_caVerite, 125);
        if (!g_caAttaquera && (g_caType == CA_T_PEUREUX || g_caType == CA_T_IVRE)) r = PC_R_OBEIT;
        if (g_caType == CA_T_TETU && r == PC_R_FUIT) r = PC_R_OBEIT;
        logf("controle routier : reaction a l'ordre de descendre : %s", r == PC_R_FUIT ? "fuite" : r == PC_R_ATTAQUE ? "attaque" : "obeit");
        if (r == PC_R_FUIT) caFuite(true);
        else caDescendre(r == PC_R_ATTAQUE ? "braquage d'un policier" : nullptr, t);
        return true;
    }
    case PC_CA_REMONTER: {
        const Ped c = g_caCond;
        const Vehicle v = g_caVeh;
        g_caActT = t, g_caForce = false;
        pcParole(2000, "Remontez dans votre v\xC3\xA9hicule");
        bloquer(c, true);
        TASK::CLEAR_PED_TASKS(c, TRUE, FALSE);
        if (essai(L"monter_en_voiture") >= 0) {
            essaiDebut(L"monter_en_voiture");
            TASK::TASK_ENTER_VEHICLE(c, v, 15000, -1, 1.5f, 1);
            essaiFin(L"monter_en_voiture");
        } else {
            logf("controle routier : repli, conducteur assis d'office (monter_en_voiture banni)");
            PED::SET_PED_INTO_VEHICLE(c, v, -1);
            g_caForce = true;
        }
        caEtatMettre(CA_REMONTE, t);
        return true;
    }
    case PC_CA_FOUILLE: {
        g_caActT = t;
        caCoffreOuvrir(g_caVeh);
        if (g_caType != CA_T_PEUREUX && (g_caVerite & (PC_F_ARME | PC_F_COUTEAU | PC_F_DROGUE))) {  // il sait ce qu'on va trouver
            const int r = pcReaction(g_caCond, g_caVerite, 122);
            logf("controle routier : reaction a la fouille : %s", r == PC_R_FUIT ? "fuite" : r == PC_R_ATTAQUE ? "attaque" : "laisse faire");
            if (r == PC_R_FUIT) { caFuiteAPied("refus d'obtemp\xC3\xA9rer"); return true; }
            if (r == PC_R_ATTAQUE) { caBraquage("port d'arme", true); return true; }
        }
        pcBandeauDire(4000, PC_JAUNE, "Fouille du v\xC3\xA9hicule et du conducteur...");
        caOccuper(PC_CA_FOUILLE, 4000, t);
        return true;
    }
    case PC_CA_AVERTIR:
        pcParole(3000, "Simple avertissement pour cette fois. Soyez prudent");
        caRelacher("avertissement");
        return true;
    case PC_CA_LIBERER:
        pcParole(2500, "Vous pouvez repartir. Bonne route");
        caRelacher("libere");
        return true;
    case PC_CA_AMENDE:
        g_caMontant = pcMontant(g_pcSujet.faits & ~PC_F_NERVEUX);
        g_caActT = t;
        pcParole(3000, "Vous \xC3\xAAtes verbalis\xC3\xA9 : amende de %d $", g_caMontant);
        pcBandeauDire(3000, PC_JAUNE, "R\xC3\xA9" "daction de l'amende : %d $", g_caMontant);
        g_caRetour = g_caEtat, g_caFinT = t + 3000;
        caEtatMettre(CA_PAIE, t);
        logf("controle routier : amende de %d $ annoncee (faits %u)", g_caMontant, g_pcSujet.faits);
        return true;
    default:
        break;
    }
    return false;
}

/* MOTS_EN - a coller dans MOTS_EN de plugin.cpp
    {"Aucun v\xC3\xA9hicule devant vous", "No vehicle in front of you"},
    {"V\xC3\xA9hicule sans conducteur", "Vehicle has no driver"},
    {"Allumez vos gyrophares", "Turn on your emergency lights"},
    {"Trop loin", "Too far"},
    {"D\xC3\xA9j\xC3\xA0 en contr\xC3\xB4le", "Already conducting a stop"},
    {"D\xC3\xA9j\xC3\xA0 fait", "Already done"},
    {"Action en cours", "Action in progress"},
    {"Action impossible", "Action not possible"},
    {"Interceptez d'abord le v\xC3\xA9hicule", "Pull the vehicle over first"},
    {"Descendez et approchez-vous", "Get out and move closer"},
    {"Le conducteur est d\xC3\xA9j\xC3\xA0 descendu", "The driver is already out"},
    {"Le conducteur est au volant", "The driver is at the wheel"},
    {"Faites d'abord descendre le conducteur", "Order the driver out first"},
    {"Approchez-vous du v\xC3\xA9hicule", "Move closer to the vehicle"},
    {"Faits trop graves : arr\xC3\xAAtez-le", "Too serious for a fine: arrest him"},
    {"D\xC3\xA9j\xC3\xA0 verbalis\xC3\xA9", "Already fined"},
    {"Ce conducteur ne peut pas \xC3\xAAtre contr\xC3\xB4l\xC3\xA9", "This driver cannot be stopped"},
    {"Suspect recherch\xC3\xA9 : poursuivez-le", "Wanted suspect: pursue him"},
    {"Police ! Rangez-vous sur le c\xC3\xB4t\xC3\xA9", "Police! Pull over"},
    {"Interception en cours...", "Pulling the vehicle over..."},
    {"Central, refus d'obtemp\xC3\xA9rer, je prends en chasse", "Dispatch, driver failed to stop, I am in pursuit"},
    {"D\xC3\xA9lit de fuite : poursuite !", "Driver is fleeing: pursuit!"},
    {"V\xC3\xA9hicule immobilis\xC3\xA9. Approchez-vous du conducteur", "Vehicle stopped. Walk up to the driver"},
    {"Attention, il sort une arme !", "Watch out, he is pulling a gun!"},
    {"Il vous braque !", "He is holding you at gunpoint!"},
    {"Il s'enfuit \xC3\xA0 pied !", "He is running away!"},
    {"Il red\xC3\xA9marre !", "He is driving off!"},
    {"Bonjour monsieur l'agent, un probl\xC3\xA8me ?", "Hello officer, is there a problem?"},
    {"J'allais trop vite ?", "Was I going too fast?"},
    {"Le conducteur semble nerveux", "The driver seems nervous"},
    {"Central, v\xC3\xA9rification d'une plaque", "Dispatch, running a plate"},
    {"V\xC3\xA9rification de la plaque...", "Running the plate..."},
    {"FICHIER DES IMMATRICULATIONS", "VEHICLE REGISTRATION FILE"},
    {"Plaque : %s", "Plate: %s"},
    {"Mod\xC3\xA8le : %s", "Model: %s"},
    {"mod\xC3\xA8le inconnu", "unknown model"},
    {"Vol : non signal\xC3\xA9", "Theft: not reported"},
    {"V\xC3\x89HICULE VOL\xC3\x89", "STOLEN VEHICLE"},
    {"Assurance : valide", "Insurance: valid"},
    {"Assurance : expir\xC3\xA9" "e", "Insurance: expired"},
    {"Propri\xC3\xA9taire : %s", "Owner: %s"},
    {"V\xC3\xA9hicule vol\xC3\xA9 : arr\xC3\xAAtez le conducteur", "Stolen vehicle: arrest the driver"},
    {"Permis et papiers du v\xC3\xA9hicule, s'il vous pla\xC3\xAEt", "Licence and registration, please"},
    {"V\xC3\xA9rification du permis...", "Checking the licence..."},
    {"FICHIER CENTRAL", "CENTRAL RECORDS"},
    {"Nom : %s", "Name: %s"},
    {"Papiers : FAUX, identit\xC3\xA9 inconnue", "Papers: FORGED, identity unknown"},
    {"\xC3\x82ge : %d ans", "Age: %d"},
    {"Permis : valide", "Licence: valid"},
    {"Permis : suspendu", "Licence: suspended"},
    {"Mandat : aucun", "Warrant: none"},
    {"MANDAT D'ARR\xC3\x8AT en cours", "ACTIVE ARREST WARRANT"},
    {"Mandat d'arr\xC3\xAAt : arr\xC3\xAAtez le conducteur", "Arrest warrant: arrest the driver"},
    {"Soufflez dans l'\xC3\xA9thylotest", "Blow into the breathalyser"},
    {"\xC3\x89thylotest en cours...", "Breath test in progress..."},
    {"\xC3\x89THYLOTEST", "BREATH TEST"},
    {"%.2f g/L : POSITIF", "%.2f g/L: POSITIVE"},
    {"%.2f g/L : n\xC3\xA9gatif", "%.2f g/L: negative"},
    {"Coupez le moteur et descendez du v\xC3\xA9hicule", "Turn off the engine and step out of the vehicle"},
    {"Le conducteur refuse de descendre", "The driver refuses to get out"},
    {"Remontez dans votre v\xC3\xA9hicule", "Get back in your vehicle"},
    {"Fouille du v\xC3\xA9hicule...", "Searching the vehicle..."},
    {"FOUILLE DU V\xC3\x89HICULE", "VEHICLE SEARCH"},
    {"Trouv\xC3\xA9 : %s", "Found: %s"},
    {"Rien d'ill\xC3\xA9gal", "Nothing illegal"},
    {"Dans le coffre : %s", "In the boot: %s"},
    {"roue de secours", "spare wheel"},
    {"sac de sport", "gym bag"},
    {"outils", "tools"},
    {"courses", "groceries"},
    {"Vous pouvez repartir. Bonne route", "You are free to go. Drive safely"},
    {"Simple avertissement pour cette fois. Soyez prudent", "Just a warning this time. Drive carefully"},
    {"Vous \xC3\xAAtes verbalis\xC3\xA9 : amende de %d $", "You are being fined: $%d"},
    {"R\xC3\xA9" "daction de l'amende : %d $", "Writing the ticket: $%d"},
    {"Tenez... voil\xC3\xA0", "Here... take it"},
    {"Amende pay\xC3\xA9" "e : + %d $", "Fine paid: + $%d"},
    {"Jamais de la vie !", "Not a chance!"},
    {"Le conducteur est \xC3\xA0 terre", "The driver is down"},
    {"Contr\xC3\xB4le abandonn\xC3\xA9 : le v\xC3\xA9hicule repart", "Stop abandoned: the vehicle drives off"},
    {"Fin du contr\xC3\xB4le", "Traffic stop over"},
    {"Interception : le v\xC3\xA9hicule se range", "Traffic stop: the vehicle is pulling over"},
    {"Contr\xC3\xB4le routier : %s - roue (G) pour la suite", "Traffic stop: %s - wheel (G) for what comes next"},
*/
