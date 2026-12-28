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
// POLICE PATROUILLE : module PIETON (pt). Le controle d'une personne a pied : ordre d'arret, identite, palpation,
// ethylotest, question, puis le verdict (laisser partir, avertissement, amende de 25 a 500 $). Devant l'amende, le PNJ
// choisit : il paie, ou il sort une arme et braque le policier ; il devient alors un suspect du systeme justice.
// Ce module ne cree aucune entite ; il tient un seul pieton a la fois, par g_pcSujet (tenu == PC_T_PIETON).
// ====================================================================================================================
enum { PT_RIEN = 0, PT_ORDRE = 1, PT_TENU = 2, PT_OCCUPE = 3, PT_PAIE = 4 };
int g_ptEtat = PT_RIEN;
Ped g_ptPed{};                 // copie de la personne tenue
ULONGLONG g_ptT = 0;           // debut de l'etat en cours
ULONGLONG g_ptFinT = 0;        // fin du controle minute, ou depart apres le paiement
ULONGLONG g_ptMainsT = 0;      // dernier ordre de rester la
ULONGLONG g_ptLoinT = 0;       // depuis quand le joueur est trop loin (0 : il est pres)
ULONGLONG g_ptPasT = 0;        // dernier passage de la veille (toutes les 250 ms)
ULONGLONG g_ptActionT = 0;     // derniere action du policier (duree maximale du controle)
ULONGLONG g_ptReponseT = 0;    // moment ou le PNJ repond a la question (0 : rien en attente)
const char* g_ptReponse = nullptr;      // sa reponse (chaine litterale)
const char* g_ptReponseAvis = nullptr;  // un bandeau qui accompagne la reponse (chaine litterale), ou nul
unsigned g_ptVerite = 0;       // pcVerite() prise une fois a l'arret
int g_ptQuoi = 0;              // le controle minute en cours (code PC_PT_*)
int g_ptMontant = 0;
int g_ptQuestion = 0;          // nombre de questions deja posees
bool g_ptPaye = false;         // PT_PAIE : l'amende est reglee, il repart a g_ptFinT
bool g_ptDejaTouche = false;   // le joueur l'avait deja blesse avant le controle
Vector3 g_ptOu{};              // la ou il a ete arrete
char g_ptNom[48] = "";
int g_ptAge = 0;
char g_ptLigne[96] = "";       // la ligne d'aide, deja traduite
const float PT_PRES = 4.f, PT_VERDICT = 5.f, PT_LOIN = 25.f, PT_PERDU = 60.f;
const ULONGLONG PT_DUREE_MAX = 240000;
const char* const PT_OBJETS[6] = {"t\xC3\xA9l\xC3\xA9phone", "portefeuille", "cl\xC3\xA9s", "cigarettes", "ticket de bus", "briquet"};

bool ptTenu() { return g_pcSujet.tenu == PC_T_PIETON && g_ptEtat >= PT_TENU; }
void ptInterne() {  // remise a zero du module, sans toucher ni a la personne ni au sujet commun
    g_ptEtat = PT_RIEN, g_ptPed = Ped{}, g_ptQuoi = 0, g_ptPaye = false;
    g_ptReponseT = 0, g_ptReponse = nullptr, g_ptReponseAvis = nullptr;
    g_ptLoinT = 0, g_ptLigne[0] = 0;
    pcFicheVider();
}
void ptOublier() {  // la personne n'est plus tenue ; elle n'est pas touchee (fuite, attaque, mort)
    ptInterne();
    pcSujetLacher();
}
void ptRelacher() {  // elle repart libre, a pied
    pcLiberer(g_ptPed);
    ptOublier();
}
void ptRendre(Ped e) {  // elle n'est plus un controle calme : elle retrouve ses reactions, sans nouvel ordre
    if (!pcExiste(e)) return;
    bloquer(e, false);
    if (pcFautifDe(e) == 0) relacher(e);  // un suspect du systeme justice reste a lui
}
void ptAide() {  // la ligne d'aide en bas a gauche
    const bool connu = g_pcSujet.identite && !(g_pcSujet.faits & PC_F_FAUX_PAPIERS);
    snprintf(g_ptLigne, sizeof(g_ptLigne), T("Contr\xC3\xB4le : %s - roue (G) pour la suite"), connu ? g_ptNom : T("inconnu"));
}
void ptEnFuite(Ped e, const char* motif) {  // MOTIF : chaine litterale
    ptOublier();
    relacher(e);  // rendu au jeu AVANT : le systeme justice le reprend lui-meme et le rendra a la fin de l'affaire
    pcFuir(e, motif);
}
void ptBraquage(Ped e, const char* motif) {  // MOTIF : chaine litterale ; l'etat est remis a zero AVANT (pcBraquer peut rendre la main)
    ptOublier();
    relacher(e);
    const Ped qui = pcBraquer(e, motif);
    if (!cfg.actif && pcExiste(qui)) relacher(qui);
}
// Ce qui empeche une action : nul si elle est possible, "" pour un code inconnu, sinon la raison (chaine litterale).
const char* ptEmpechement(int code) {
    switch (code) {
    case PC_PT_HALTE:
        if (g_pcSujet.tenu != PC_T_LIBRE) return "D\xC3\xA9j\xC3\xA0 en contr\xC3\xB4le";
        if (g_pcSujet.genre != PC_S_PIETON || !g_pcSujet.ped.valid()) return "Personne devant vous";
        if (g_pcSujet.menotte) return "Personne d\xC3\xA9j\xC3\xA0 menott\xC3\xA9" "e";
        if (g_pcSujet.d > (pcEnAuto(pcMoi()) ? 23.f : 12.f)) return "Approchez-vous";  // depuis la voiture aussi (22/12)
        return nullptr;
    case PC_PT_IDENTITE:
    case PC_PT_FOUILLE:
    case PC_PT_ALCOOL:
    case PC_PT_QUESTION:
        if (!ptTenu()) return "Ordonnez d'abord l'arr\xC3\xAAt";
        if (g_ptEtat != PT_TENU) return "Contr\xC3\xB4le en cours";
        if (code == PC_PT_QUESTION && g_ptReponseT) return "Contr\xC3\xB4le en cours";
        if (g_pcSujet.d > PT_PRES) return "Approchez-vous";
        if ((code == PC_PT_IDENTITE && g_pcSujet.identite) || (code == PC_PT_FOUILLE && g_pcSujet.fouille) ||
            (code == PC_PT_ALCOOL && g_pcSujet.alcool))
            return "D\xC3\xA9j\xC3\xA0 fait";
        return nullptr;
    case PC_PT_LIBERER:
    case PC_PT_AVERTIR:
    case PC_PT_AMENDE:
        if (!ptTenu()) return "Ordonnez d'abord l'arr\xC3\xAAt";
        if (g_ptEtat != PT_TENU) return "Contr\xC3\xB4le en cours";
        if (g_pcSujet.d > (code == PC_PT_LIBERER ? PT_LOIN : PT_VERDICT)) return "Approchez-vous";
        if (code == PC_PT_AMENDE) {
            if (g_pcSujet.amendes >= 1) return "D\xC3\xA9j\xC3\xA0 verbalis\xC3\xA9";
        }
        return nullptr;
    }
    return "";
}
int ptDispo(int code, const char** pourquoi) {
    const char* non = ptEmpechement(code);
    if (!non) return 1;
    if (pourquoi && non[0]) *pourquoi = non;
    return 0;
}

// ---- les resultats des controles minutes ---------------------------------------------------------------------------
void ptResultatIdentite(Ped e) {
    const unsigned rev = g_ptVerite & (PC_F_MANDAT | PC_F_PERMIS | PC_F_FAUX_PAPIERS);
    g_pcSujet.identite = true, g_pcSujet.faits |= rev;
    const int passe = static_cast<int>(hasard(e, e, 151) % 4u) + (pcGrave(g_ptVerite) ? 3 : 0);
    pcFicheTitre("FICHIER CENTRAL", 0);
    if (rev & PC_F_FAUX_PAPIERS) pcFicheLigne(PC_ROUGE, "Papiers : FAUX, identit\xC3\xA9 inconnue");
    else pcFicheLigne(PC_BLANC, "Nom : %s", g_ptNom);
    pcFicheLigne(PC_BLANC, "\xC3\x82ge : %d ans", g_ptAge);
    if (rev & PC_F_PERMIS) pcFicheLigne(PC_ROUGE, "Permis : suspendu");
    else pcFicheLigne(PC_VERT, "Permis : valide");
    if (rev & PC_F_MANDAT) pcFicheLigne(PC_ROUGE, "MANDAT D'ARR\xC3\x8AT en cours");
    else pcFicheLigne(PC_VERT, "Mandat : aucun");
    pcFicheLigne(PC_GRIS, "Ant\xC3\xA9" "c\xC3\xA9" "dents : %d", passe);
    if (rev & PC_F_MANDAT) pcBandeauDire(5000, PC_ROUGE, "Mandat d'arr\xC3\xAAt : arr\xC3\xAAtez cette personne");
    logf("pieton : identite de %s : %s, %d ans, faits reveles %u, antecedents %d", nom(e), g_ptNom, g_ptAge, rev, passe);
}
void ptResultatFouille(Ped e) {
    const unsigned rev = g_ptVerite & (PC_F_ARME | PC_F_COUTEAU | PC_F_DROGUE);
    g_pcSujet.fouille = true, g_pcSujet.faits |= rev;
    pcFicheTitre("PALPATION", 0);
    const unsigned bits[3] = {PC_F_ARME, PC_F_COUTEAU, PC_F_DROGUE};
    for (const unsigned b : bits)
        if (rev & b) pcFicheLigne(PC_ROUGE, "Trouv\xC3\xA9 : %s", T(pcFaitNom(b)));
    if (!rev) pcFicheLigne(PC_VERT, "Rien d'ill\xC3\xA9gal");
    const unsigned h = hasard(e, e, 152);
    const unsigned un = h % 6u, deux = (un + 1u + (h / 12u) % 5u) % 6u;  // deux objets differents
    pcFicheLigne(PC_GRIS, "Sur lui : %s", T(PT_OBJETS[un]));
    if ((h / 6u) % 2u) pcFicheLigne(PC_GRIS, "Sur lui : %s", T(PT_OBJETS[deux]));
    if (rev & PC_F_ARME) pcBandeauDire(5000, PC_ROUGE, "Arme \xC3\xA0 feu : arr\xC3\xAAtez cette personne");
    logf("pieton : palpation de %s : faits reveles %u", nom(e), rev);
}
void ptResultatAlcool(Ped e) {
    const float h = static_cast<float>(hasard(e, e, 153));
    const float taux = (g_ptVerite & PC_F_IVRE) ? 0.9f + h / 100.f : h / 400.f;  // g/L
    const bool positif = taux > 0.5f;
    g_pcSujet.alcool = true;
    if (positif) g_pcSujet.faits |= PC_F_IVRE;
    pcDire("\xC3\x89thylotest : %.2f g/L (limite 0,50)", static_cast<double>(taux));
    pcFicheTitre("\xC3\x89THYLOTEST", 8000);
    if (positif) pcFicheLigne(PC_ROUGE, "%.2f g/L : POSITIF", static_cast<double>(taux));
    else pcFicheLigne(PC_VERT, "%.2f g/L : n\xC3\xA9gatif", static_cast<double>(taux));
    logf("pieton : ethylotest de %s : %.2f g/L, %s", nom(e), static_cast<double>(taux), positif ? "positif" : "negatif");
}
void ptQuestionner(Ped e, ULONGLONG t) {  // une question tout de suite, la reponse 2,5 s plus tard
    const int q = g_ptQuestion % 3;
    g_ptQuestion++;
    const bool menteur = hasard(e, e, 154u + static_cast<unsigned>(q)) < 60u;
    const char* question = "D'o\xC3\xB9 venez-vous ?";
    g_ptReponse = nullptr, g_ptReponseAvis = nullptr;
    if (q == 0) {
        const unsigned h = hasard(e, e, 157) % 3u;
        g_ptReponse = h == 0u ? "Je rentre du travail" : h == 1u ? "Je vais voir un ami" : "Je me prom\xC3\xA8ne, c'est interdit ?";
    } else if (q == 1) {
        question = "Avez-vous quelque chose d'ill\xC3\xA9gal sur vous ?";
        const bool coupable = (g_ptVerite & (PC_F_ARME | PC_F_COUTEAU | PC_F_DROGUE)) != 0;
        if (!coupable) g_ptReponse = "Non, rien, fouillez si vous voulez";
        else if (!menteur) {
            g_ptReponse = "Bon... oui, j'ai quelque chose sur moi";
            g_pcSujet.faits |= PC_F_NERVEUX;
        } else {
            g_ptReponse = "Non, rien du tout";
            if (g_ptVerite & PC_F_NERVEUX) g_ptReponseAvis = "Il \xC3\xA9vite votre regard";
        }
    } else {
        question = "Avez-vous bu ce soir ?";
        if (!(g_ptVerite & PC_F_IVRE)) g_ptReponse = "Non, je ne bois pas";
        else if (!menteur) g_ptReponse = "Deux ou trois verres...";
        else g_ptReponse = "Pas une goutte", g_ptReponseAvis = "Il sent l'alcool";
    }
    g_pcSujet.question = true;
    g_ptReponseT = t + 2500;
    pcParole(2500, question);
    logf("pieton : question %d a %s (menteur %d)", q + 1, nom(e), menteur ? 1 : 0);
}

// ---- les actions de la roue ----------------------------------------------------------------------------------------
bool ptHalte(ULONGLONG t) {
    const Ped moi = pcMoi();
    const Ped e = g_pcSujet.ped;
    if (!pcAdmis(e, moi) || pcEnAuto(e)) {
        pcDire("Personne devant vous");
        logf("pieton : halte refusee : la personne n'est plus admise ou est en voiture");
        return false;
    }
    if (ENTITY::IS_ENTITY_A_MISSION_ENTITY(e) != FALSE) {  // personnage d'une mission ou du mod : on n'y touche pas
        pcDire("Personne devant vous");
        logf("pieton : halte refusee : %s appartient a une mission ou au mod", nom(e));
        return false;
    }
    if (pcFautifDe(e) != 0) {
        pcDire("Suspect recherch\xC3\xA9 : utilisez ARR\xC3\x8ATER");
        logf("pieton : halte refusee : %s est un suspect recherche", nom(e));
        return false;
    }
    ptInterne();
    g_pcSujet.tenu = PC_T_PIETON, g_pcSujet.depuis = t;
    g_pcControles++;
    g_ptPed = e;
    g_ptVerite = pcVerite(e, Vehicle{});
    pcIdentite(e, g_ptNom, sizeof(g_ptNom), &g_ptAge);
    g_ptDejaTouche = ENTITY::HAS_ENTITY_BEEN_DAMAGED_BY_ENTITY(e, moi, TRUE, TRUE) != FALSE;
    g_ptOu = ouEst(e);
    g_ptQuestion = 0, g_ptMontant = 0, g_ptMainsT = t, g_ptActionT = t, g_ptPasT = t;
    g_ptEtat = PT_ORDRE, g_ptT = t;
    pcPrendre(e);
    pcParole(2500, "Police ! Arr\xC3\xAAtez-vous, contr\xC3\xB4le");
    bloquer(e, true);
    TASK::CLEAR_PED_TASKS(e, TRUE, FALSE);
    perimTourner(e, ouEst(moi));
    logf("pieton : halte a %s, a %.1f m, verite %u", nom(e), static_cast<double>(g_pcSujet.d), g_ptVerite);
    return true;
}
void ptMinuter(int code, ULONGLONG t, int ms) {  // un controle minute commence
    g_ptEtat = PT_OCCUPE, g_ptQuoi = code, g_ptT = t, g_ptFinT = t + static_cast<ULONGLONG>(ms), g_ptActionT = t;
    if (code == PC_PT_FOUILLE) pcAnimer("palpation", ms);
    else if (code == PC_PT_ALCOOL) pcAnimer("alcool", ms);
    else if (code == PC_PT_IDENTITE) pcAnimer("papiers", ms);
    if (code == PC_PT_IDENTITE) pcVoix(g_ptPed, {"can_i_help_you", "whats_your_problem", "what_the_hell", "whats_up"});
    else if (code == PC_PT_ALCOOL) pcVoix(g_ptPed, {"generic_not_impressed", "whatever", "insult_response_dismissive"});
    else if (code == PC_PT_FOUILLE) pcVoix(g_ptPed, {"what_the_hell", "whats_your_problem", "had_enough"});
}
bool ptAction(int code) {
    const ULONGLONG t = GetTickCount64();
    // la distance au sujet, relevee a l'instant (le dernier releve peut dater de 250 ms)
    if (g_pcSujet.genre == PC_S_PIETON && pcExiste(g_pcSujet.ped)) g_pcSujet.d = dist(ouEst(pcMoi()), ouEst(g_pcSujet.ped));
    const char* non = ptEmpechement(code);
    if (non) {
        if (non[0]) pcDire(non);
        logf("pieton : action %d refusee : %s", code, non[0] ? non : "code inconnu");
        return false;
    }
    if (code == PC_PT_HALTE) return ptHalte(t);
    const Ped e = g_ptPed;
    const Ped moi = pcMoi();
    if (!vivant(e) || g_pcSujet.ped != e) {  // la veille fera le menage au prochain passage
        logf("pieton : action %d refusee : la personne n'est plus la", code);
        return false;
    }
    g_ptActionT = t;
    switch (code) {
    case PC_PT_IDENTITE:
        pcParole(2500, "Vos papiers, s'il vous pla\xC3\xAEt");
        pcBandeauDire(3000, PC_JAUNE, "V\xC3\xA9rification d'identit\xC3\xA9...");
        if (essai(L"pt_sc_papiers") < 0) logf("pieton : repli : geste des papiers banni, la personne reste immobile");
        pcScenario(e, PC_SC_PAIEMENT, ouEst(moi), L"pt_sc_papiers");
        ptMinuter(code, t, 3000);
        logf("pieton : verification d'identite de %s", nom(e));
        return true;
    case PC_PT_FOUILLE:
        pcParole(2000, "Mains \xC3\xA9" "cart\xC3\xA9" "es, je vais vous fouiller");
        if (g_ptVerite & (PC_F_ARME | PC_F_COUTEAU | PC_F_DROGUE)) {
            const int r = pcReaction(e, g_ptVerite, 122);
            logf("pieton : palpation de %s : tirage %u, reaction %d", nom(e), hasard(e, e, 122), r);
            if (r == PC_R_FUIT) {
                pcParole(2000, "Il prend la fuite !");
                ptEnFuite(e, "refus d'obtemp\xC3\xA9rer");
                return true;
            }
            if (r == PC_R_ATTAQUE) {
                pcParole(2000, "Attention, il sort une arme !");
                ptBraquage(e, "port d'arme");
                return true;
            }
        }
        pcBandeauDire(3500, PC_JAUNE, "Palpation en cours...");
        mainsEnLair(e, moi);
        ptMinuter(code, t, 3500);
        return true;
    case PC_PT_ALCOOL:
        pcParole(2000, "Soufflez ici");
        pcBandeauDire(3000, PC_JAUNE, "\xC3\x89thylotest...");
        ptMinuter(code, t, 3000);
        logf("pieton : ethylotest de %s", nom(e));
        return true;
    case PC_PT_QUESTION:
        ptQuestionner(e, t);
        return true;
    case PC_PT_LIBERER:
        pcParole(2500, "Vous pouvez y aller. Bonne journ\xC3\xA9" "e");
        logf("pieton : %s est laisse libre", nom(e));
        ptRelacher();
        return true;
    case PC_PT_AVERTIR:
        pcParole(3000, "C'est un avertissement. La prochaine fois, ce sera une amende");
        logf("pieton : avertissement a %s", nom(e));
        ptRelacher();
        return true;
    case PC_PT_AMENDE:
        g_ptMontant = pcMontant(g_pcSujet.faits & ~PC_F_NERVEUX);
        pcParole(3000, "Vous \xC3\xAAtes verbalis\xC3\xA9 : amende de %d $", g_ptMontant);
        pcBandeauDire(3000, PC_JAUNE, "R\xC3\xA9" "daction de l'amende : %d $", g_ptMontant);
        g_ptEtat = PT_PAIE, g_ptT = t, g_ptPaye = false;
        logf("pieton : amende de %d $ annoncee a %s (faits %u)", g_ptMontant, nom(e), g_pcSujet.faits);
        return true;
    }
    return false;
}

// ---- la veille : quatre fois par seconde tant qu'une personne est tenue ---------------------------------------------
void ptTick(ULONGLONG t) {
    if (g_ptEtat == PT_RIEN || t - g_ptPasT < 250) return;
    g_ptPasT = t;
    const Ped e = g_ptPed;
    const Ped moi = pcMoi();
    if (g_pcSujet.tenu != PC_T_PIETON || g_pcSujet.ped != e) {  // un autre module l'a prise : on ne touche a rien
        logf("pieton : la personne est reprise par un autre module, controle clos");
        ptInterne();
        return;
    }
    if (!pcExiste(e)) {
        logf("pieton : la personne controlee a disparu");
        ptOublier();
        return;
    }
    if (!vivant(e)) {
        pcDire("La personne contr\xC3\xB4l\xC3\xA9" "e est \xC3\xA0 terre");
        ptOublier();
        return;
    }
    if (pcEnAuto(e)) {
        logf("pieton : %s est monte en voiture, controle clos", nom(e));
        ptOublier();
        ptRendre(e);
        return;
    }
    const bool touche = !g_ptDejaTouche && ENTITY::HAS_ENTITY_BEEN_DAMAGED_BY_ENTITY(e, moi, TRUE, TRUE) != FALSE;
    if (touche || PED::IS_PED_IN_COMBAT(e, moi) != FALSE) {
        logf("pieton : %s n'est plus un controle calme (%s), controle clos", nom(e), touche ? "blesse par vous" : "il se bat");
        ptOublier();
        ptRendre(e);
        return;
    }
    // le joueur s'eloigne : le controle est abandonne
    const float d = dist(ouEst(moi), ouEst(e));
    g_pcSujet.d = d;
    if (d > PT_LOIN) {
        if (!g_ptLoinT) g_ptLoinT = t;
    } else g_ptLoinT = 0;
    if (d > PT_PERDU || (g_ptLoinT && (t - g_ptLoinT > 6000 || pcEnAuto(moi)))) {
        pcDire("Contr\xC3\xB4le abandonn\xC3\xA9 : la personne repart");
        logf("pieton : controle abandonne, joueur a %.0f m", static_cast<double>(d));
        ptRelacher();
        return;
    }
    // la reponse a une question
    if (g_ptReponseT && t >= g_ptReponseT) {
        g_ptReponseT = 0;
        if (g_ptReponse) pcParole(3500, g_ptReponse);
        if (g_ptReponseAvis) pcBandeauDire(4000, PC_JAUNE, g_ptReponseAvis);
        g_ptReponse = nullptr, g_ptReponseAvis = nullptr;
    }
    switch (g_ptEtat) {
    case PT_ORDRE: {
        if (t - g_ptT < 1200) break;
        const int r = pcReaction(e, g_ptVerite, 121);
        logf("pieton : reaction de %s a l'ordre : tirage %u, reaction %d", nom(e), hasard(e, e, 121), r);
        if (r == PC_R_FUIT) {
            pcParole(2000, "Il prend la fuite !");
            ptEnFuite(e, "refus d'obtemp\xC3\xA9rer");
            return;
        }
        if (r == PC_R_ATTAQUE) {
            pcParole(2000, "Attention, il sort une arme !");
            ptBraquage(e, "braquage d'un policier");
            return;
        }
        pcFiger(e, moi);
        g_ptEtat = PT_TENU, g_ptT = t, g_ptMainsT = t, g_ptActionT = t, g_ptOu = ouEst(e);
        if (hasard(e, e, 150) < 50u) pcParole(2500, "Oui, monsieur l'agent ?");
        else pcParole(2500, "J'ai rien fait !");
        if (g_ptVerite & PC_F_NERVEUX) {
            pcBandeauDire(4000, PC_JAUNE, "La personne semble nerveuse");
            g_pcSujet.faits |= PC_F_NERVEUX;
        }
        break;
    }
    case PT_TENU:
        if (t - g_ptActionT > PT_DUREE_MAX) {
            pcDire("Fin du contr\xC3\xB4le");
            logf("pieton : controle clos apres 4 minutes sans action");
            ptRelacher();
            return;
        }
        if (t - g_ptMainsT >= 5000) {  // le garder la, sans annuler l'ordre de rester immobile
            g_ptMainsT = t;
            if (essai(L"pc_immobile") < 0) mainsEnLair(e, moi);
            else if (dist(ouEst(e), g_ptOu) > 2.f) {
                logf("pieton : %s s'est deplace, ordre de rester la redonne", nom(e));
                pcFiger(e, moi);
                g_ptOu = ouEst(e);
            }
        }
        break;
    case PT_OCCUPE:
        if (d > 5.f) {
            g_ptEtat = PT_TENU, g_ptT = t, g_ptQuoi = 0, g_ptMainsT = t;
            g_pcBandeau.fin = 0;
            pcFiger(e, moi);
            pcDire("Restez pr\xC3\xA8s de la personne");
            logf("pieton : controle minute annule, joueur a %.1f m", static_cast<double>(d));
            break;
        }
        if (t < g_ptFinT) break;
        if (g_ptQuoi == PC_PT_IDENTITE) ptResultatIdentite(e);
        else if (g_ptQuoi == PC_PT_FOUILLE) ptResultatFouille(e);
        else if (g_ptQuoi == PC_PT_ALCOOL) ptResultatAlcool(e);
        pcFiger(e, moi);
        g_ptEtat = PT_TENU, g_ptT = t, g_ptQuoi = 0, g_ptMainsT = t, g_ptActionT = t, g_ptOu = ouEst(e);
        break;
    case PT_PAIE:
        if (g_ptPaye) {
            if (t < g_ptFinT) break;
            logf("pieton : %s repart apres avoir paye", nom(e));
            ptRelacher();
            return;
        }
        if (t - g_ptT < 3000) break;
        if (pcPaie(e, g_ptVerite, g_ptMontant)) {
            logf("pieton : amende %d $ : payee (tirage %u)", g_ptMontant, hasard(e, e, 123));
            pcScenario(e, PC_SC_PAIEMENT, ouEst(moi), L"pt_sc_papiers");
            pcParole(2500, "D'accord, d'accord... je paie");
            const int recu = carGain(g_ptMontant);  // (28/12) ce qui vous revient vraiment, a la paie de votre grade
            pcEncaisser(g_ptMontant);
            g_pcSujet.amendes++;
            pcDire("Amende pay\xC3\xA9" "e : + %d $", recu);
            g_ptPaye = true, g_ptFinT = t + 2500;
        } else {
            logf("pieton : amende %d $ : refusee, il braque le policier (tirage %u)", g_ptMontant, hasard(e, e, 123));
            pcParole(2500, "Tu vas rien avoir du tout ! Donne-moi ton fric !");
            pcBandeauDire(4000, PC_ROUGE, "Il vous braque !");
            ptBraquage(e, "braquage d'un policier");
            return;
        }
        break;
    }
    if (g_ptEtat >= PT_TENU) ptAide();
}
void ptDessin() {
    if (!cfg.avis || g_ptEtat < PT_TENU || !g_ptLigne[0]) return;
    stPastille(g_ptLigne, 0.010f, 0.862f, 0.016f, PC_BLANC);
}
void ptRaz() {  // tout l'etat du module
    ptInterne();
    g_ptT = 0, g_ptFinT = 0, g_ptMainsT = 0, g_ptPasT = 0, g_ptActionT = 0;
    g_ptVerite = 0, g_ptMontant = 0, g_ptQuestion = 0, g_ptAge = 0;
    g_ptDejaTouche = false;
    g_ptOu = Vector3{};
    g_ptNom[0] = 0;
}
void ptDebut() { ptRaz(); }
void ptFin() {
    if (g_ptEtat != PT_RIEN && g_pcSujet.tenu == PC_T_PIETON && g_pcSujet.ped == g_ptPed) {
        logf("pieton : fin de service, %s est relache", pcExiste(g_ptPed) ? nom(g_ptPed) : "?");
        ptRelacher();
    }
    ptRaz();
}

/* MOTS_EN - a coller dans MOTS_EN de plugin.cpp
    {"D\xC3\xA9j\xC3\xA0 en contr\xC3\xB4le", "Already on a stop"},
    {"Descendez de voiture", "Get out of the car"},
    {"Personne devant vous", "Nobody in front of you"},
    {"Personne d\xC3\xA9j\xC3\xA0 menott\xC3\xA9" "e", "Person already cuffed"},
    {"Approchez-vous", "Get closer"},
    {"Ordonnez d'abord l'arr\xC3\xAAt", "Order the stop first"},
    {"Contr\xC3\xB4le en cours", "Check in progress"},
    {"D\xC3\xA9j\xC3\xA0 fait", "Already done"},
    {"Faits trop graves : arr\xC3\xAAtez-le", "Too serious: arrest him"},
    {"D\xC3\xA9j\xC3\xA0 verbalis\xC3\xA9", "Already fined"},
    {"Suspect recherch\xC3\xA9 : utilisez ARR\xC3\x8ATER", "Wanted suspect: use ARREST"},
    {"Police ! Arr\xC3\xAAtez-vous, contr\xC3\xB4le", "Police! Stop right there"},
    {"Oui, monsieur l'agent ?", "Yes, officer?"},
    {"J'ai rien fait !", "I didn't do anything!"},
    {"La personne semble nerveuse", "The person seems nervous"},
    {"Il prend la fuite !", "He's running!"},
    {"Attention, il sort une arme !", "Watch out, he's pulling a weapon!"},
    {"La personne contr\xC3\xB4l\xC3\xA9" "e est \xC3\xA0 terre", "The person you stopped is down"},
    {"Contr\xC3\xB4le abandonn\xC3\xA9 : la personne repart", "Stop abandoned: the person walks away"},
    {"Fin du contr\xC3\xB4le", "End of the stop"},
    {"Contr\xC3\xB4le : %s - roue (G) pour la suite", "Stop: %s - wheel (G) for what's next"},
    {"inconnu", "unknown"},
    {"Restez pr\xC3\xA8s de la personne", "Stay close to the person"},
    {"Vos papiers, s'il vous pla\xC3\xAEt", "Your ID, please"},
    {"V\xC3\xA9rification d'identit\xC3\xA9...", "Checking identity..."},
    {"FICHIER CENTRAL", "CENTRAL RECORDS"},
    {"Papiers : FAUX, identit\xC3\xA9 inconnue", "Papers: FORGED, identity unknown"},
    {"Nom : %s", "Name: %s"},
    {"\xC3\x82ge : %d ans", "Age: %d"},
    {"Permis : suspendu", "Licence: suspended"},
    {"Permis : valide", "Licence: valid"},
    {"MANDAT D'ARR\xC3\x8AT en cours", "Outstanding ARREST WARRANT"},
    {"Mandat : aucun", "Warrant: none"},
    {"Ant\xC3\xA9" "c\xC3\xA9" "dents : %d", "Priors: %d"},
    {"Mandat d'arr\xC3\xAAt : arr\xC3\xAAtez cette personne", "Arrest warrant: arrest this person"},
    {"Mains \xC3\xA9" "cart\xC3\xA9" "es, je vais vous fouiller", "Hands apart, I'm going to frisk you"},
    {"Palpation en cours...", "Frisk in progress..."},
    {"PALPATION", "FRISK"},
    {"Trouv\xC3\xA9 : %s", "Found: %s"},
    {"Rien d'ill\xC3\xA9gal", "Nothing illegal"},
    {"Sur lui : %s", "On him: %s"},
    {"t\xC3\xA9l\xC3\xA9phone", "phone"},
    {"portefeuille", "wallet"},
    {"cl\xC3\xA9s", "keys"},
    {"cigarettes", "cigarettes"},
    {"ticket de bus", "bus ticket"},
    {"briquet", "lighter"},
    {"Arme \xC3\xA0 feu : arr\xC3\xAAtez cette personne", "Firearm: arrest this person"},
    {"Soufflez ici", "Blow here"},
    {"\xC3\x89thylotest...", "Breath test..."},
    {"\xC3\x89thylotest : %.2f g/L (limite 0,50)", "Breath test: %.2f g/L (limit 0.50)"},
    {"\xC3\x89THYLOTEST", "BREATH TEST"},
    {"%.2f g/L : POSITIF", "%.2f g/L: POSITIVE"},
    {"%.2f g/L : n\xC3\xA9gatif", "%.2f g/L: negative"},
    {"D'o\xC3\xB9 venez-vous ?", "Where are you coming from?"},
    {"Avez-vous quelque chose d'ill\xC3\xA9gal sur vous ?", "Do you have anything illegal on you?"},
    {"Avez-vous bu ce soir ?", "Have you been drinking tonight?"},
    {"Je rentre du travail", "I'm coming home from work"},
    {"Je vais voir un ami", "I'm going to see a friend"},
    {"Je me prom\xC3\xA8ne, c'est interdit ?", "I'm taking a walk, is that illegal?"},
    {"Non, rien, fouillez si vous voulez", "No, nothing, search me if you want"},
    {"Bon... oui, j'ai quelque chose sur moi", "Well... yes, I've got something on me"},
    {"Non, rien du tout", "No, nothing at all"},
    {"Il \xC3\xA9vite votre regard", "He avoids your eyes"},
    {"Non, je ne bois pas", "No, I don't drink"},
    {"Deux ou trois verres...", "Two or three drinks..."},
    {"Pas une goutte", "Not a drop"},
    {"Il sent l'alcool", "He smells of alcohol"},
    {"Vous pouvez y aller. Bonne journ\xC3\xA9" "e", "You're free to go. Have a nice day"},
    {"C'est un avertissement. La prochaine fois, ce sera une amende", "This is a warning. Next time it will be a fine"},
    {"Vous \xC3\xAAtes verbalis\xC3\xA9 : amende de %d $", "You are being fined: $%d"},
    {"R\xC3\xA9" "daction de l'amende : %d $", "Writing the ticket: $%d"},
    {"D'accord, d'accord... je paie", "Okay, okay... I'll pay"},
    {"Amende pay\xC3\xA9" "e : + %d $", "Fine paid: + $%d"},
    {"Tu vas rien avoir du tout ! Donne-moi ton fric !", "You're getting nothing! Give me your money!"},
    {"Il vous braque !", "He's pulling a gun on you!"},
*/
