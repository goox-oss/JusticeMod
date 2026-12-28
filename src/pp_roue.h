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

// =====================================================================================================================
// MODULE ROUE (rp) : la roue du policier, la ligne d'etat du service et le profil de carriere.
// La roue ne fait rien elle-meme : la touche pose un code dans g_rpDemande, rpTick le passe a pcAction() sur la fibre
// du script. g_roue (de plugin.cpp) dit que la roue est ouverte ; tant qu'elle l'est, la recherche du sujet est figee.
// =====================================================================================================================
struct RpPart { const char* nom; const char* aide; int code; int page; int icone; };  // code : l'action ; page >= 0 : ouvre une page
enum { RP_RACINE, RP_PIETON, RP_AUTO, RP_GARDE, RP_VEHICULE, RP_RENFORTS, RP_NB_PAGES };
const int RP_CONTEXTE = 99;  // page choisie au moment du clic, selon le sujet
const int RP_MAX_PARTS = 10;
enum {
    RP_I_PERSONNE, RP_I_MENOTTES, RP_I_VOITURE, RP_I_BARRIERE, RP_I_CONE, RP_I_RADIO, RP_I_AMENDE, RP_I_INSIGNE, RP_I_SORTIE,
    RP_I_LOUPE, RP_I_MAIN, RP_I_PLAQUE, RP_I_CLE, RP_I_GYRO, RP_I_AMBULANCE, RP_I_FLECHE, RP_I_HERSE, RP_I_BALLON,
};
// (22/12) roue simplifiee : 6 entrees a la racine, chaque page dans l'ordre ou l'on s'en sert, plus de doublons.
const RpPart RP_PAGE_RACINE[] = {
    {"CONTR\xC3\x94LER", "Contr\xC3\xB4ler la personne ou le v\xC3\xA9hicule devant vous", 0, RP_CONTEXTE, RP_I_PERSONNE},
    {"ARR\xC3\x8ATER", "Reddition, menottes, garde", 0, RP_GARDE, RP_I_MENOTTES},
    {"V\xC3\x89HICULE", "Votre voiture de service", 0, RP_VEHICULE, RP_I_VOITURE},
    {"RENFORTS", "Patrouille, ambulance, 911", 0, RP_RENFORTS, RP_I_RADIO},
    {"FIN DE SERVICE", "Redevenir vous-m\xC3\xAAme", PC_RP_FIN_SERVICE, -1, RP_I_SORTIE},
};
const RpPart RP_PAGE_PIETON[] = {  // dans l'ordre d'un controle
    {"HALTE", "Ordonner \xC3\xA0 la personne de s'arr\xC3\xAAter", PC_PT_HALTE, -1, RP_I_MAIN},
    {"IDENTIT\xC3\x89", "Papiers et fichier central", PC_PT_IDENTITE, -1, RP_I_LOUPE},
    {"FOUILLE", "Palpation de s\xC3\xA9" "curit\xC3\xA9", PC_PT_FOUILLE, -1, RP_I_PERSONNE},
    {"ALCOOTEST", "Faire souffler", PC_PT_ALCOOL, -1, RP_I_BALLON},
    {"QUESTION", "Poser une question", PC_PT_QUESTION, -1, RP_I_RADIO},
    {"AMENDE", "Dresser une amende de 25 \xC3\xA0 5000 $", PC_PT_AMENDE, -1, RP_I_AMENDE},
    {"ARR\xC3\x8ATER", "Reddition, menottes, garde", 0, RP_GARDE, RP_I_MENOTTES},
    {"LAISSER PARTIR", "Fin du contr\xC3\xB4le", PC_PT_LIBERER, -1, RP_I_SORTIE},
};
const RpPart RP_PAGE_AUTO[] = {  // dans l'ordre d'un controle
    {"INTERCEPTER", "Faire ranger le v\xC3\xA9hicule", PC_CA_INTERCEPTER, -1, RP_I_GYRO},
    {"PLAQUE", "V\xC3\xA9rifier la plaque", PC_CA_PLAQUE, -1, RP_I_PLAQUE},
    {"PAPIERS", "Permis du conducteur", PC_CA_PAPIERS, -1, RP_I_LOUPE},
    {"DESCENDEZ", "Faire descendre le conducteur", PC_CA_SORTIR, -1, RP_I_MAIN},
    {"FOUILLE", "Fouiller le v\xC3\xA9hicule et le conducteur", PC_CA_FOUILLE, -1, RP_I_CLE},
    {"ALCOOTEST", "Faire souffler le conducteur", PC_CA_ALCOOL, -1, RP_I_BALLON},
    {"AMENDE", "Dresser une amende de 25 \xC3\xA0 5000 $", PC_CA_AMENDE, -1, RP_I_AMENDE},
    {"ARR\xC3\x8ATER", "Reddition, menottes, garde", 0, RP_GARDE, RP_I_MENOTTES},
    {"LAISSER PARTIR", "Fin du contr\xC3\xB4le : il remonte et repart", PC_CA_LIBERER, -1, RP_I_SORTIE},
};
const RpPart RP_PAGE_GARDE[] = {
    {"REDDITION", "Sommation : mains en l'air", PC_AR_REDDITION, -1, RP_I_MAIN},
    {"MENOTTER", "Passer les menottes", PC_AR_MENOTTER, -1, RP_I_MENOTTES},
    {"SUIVEZ / RESTEZ", "La personne vous suit ou attend", PC_AR_SUIVRE, -1, RP_I_FLECHE},
    {"EMBARQUER", "\xC3\x80 l'arri\xC3\xA8re de votre voiture", PC_AR_EMBARQUER, -1, RP_I_VOITURE},
    {"TRANSPORT", "Une unit\xC3\xA9 vient chercher le suspect", PC_AR_TRANSPORT, -1, RP_I_RADIO},
    {"REL\xC3\x82" "CHER", "Retirer les menottes", PC_AR_LIBERER, -1, RP_I_CLE},
};
const RpPart RP_PAGE_VEHICULE[] = {
    {"GYROPHARES", "Feux seuls, sans le son", PC_VS_GYRO, -1, RP_I_GYRO},
    {"SIR\xC3\x88NE", "Feux et sir\xC3\xA8ne", PC_VS_SIRENE, -1, RP_I_GYRO},
    {"VERROU", "Verrouiller / d\xC3\xA9verrouiller", PC_VS_VERROU, -1, RP_I_CLE},
    {"RAPPELER", "Faire venir votre voiture", PC_VS_RAPPELER, -1, RP_I_VOITURE},
    {"NOUVELLE VOITURE", "Remplacer une voiture perdue", PC_VS_REMPLACER, -1, RP_I_VOITURE},
    {"FUSIL \xC3\x80 POMPE", "Le prendre dans le coffre de votre voiture", PC_VS_FUSIL, -1, RP_I_CLE},
};
const RpPart RP_PAGE_RENFORTS[] = {
    {"PATROUILLE", "Une patrouille vous rejoint", PC_AR_PATROUILLE, -1, RP_I_VOITURE},
    {"CO\xC3\x89QUIPIER", "Un agent vous accompagne, ou le renvoyer", PC_PL_COEQUIPIER, -1, RP_I_PERSONNE},
    {"AMBULANCE", "Pour un bless\xC3\xA9 pr\xC3\xA8s de vous", PC_AR_AMBULANCE, -1, RP_I_AMBULANCE},
    {"911", "Signaler un suspect au central", PC_RP_911, -1, RP_I_RADIO},
    {"ANNULER", "Annuler le transport", PC_AR_ANNULER, -1, RP_I_SORTIE},
};
struct RpPage { const RpPart* parts; int n; const char* titre; };
const RpPage RP_PAGES[RP_NB_PAGES] = {  // dans l'ordre de l'enum des pages ; de 3 a 10 parts par page
    {RP_PAGE_RACINE, static_cast<int>(std::size(RP_PAGE_RACINE)), "POLICE"},
    {RP_PAGE_PIETON, static_cast<int>(std::size(RP_PAGE_PIETON)), "CONTR\xC3\x94LE PI\xC3\x89TON"},
    {RP_PAGE_AUTO, static_cast<int>(std::size(RP_PAGE_AUTO)), "CONTR\xC3\x94LE ROUTIER"},
    {RP_PAGE_GARDE, static_cast<int>(std::size(RP_PAGE_GARDE)), "ARRESTATION"},
    {RP_PAGE_VEHICULE, static_cast<int>(std::size(RP_PAGE_VEHICULE)), "V\xC3\x89HICULE"},
    {RP_PAGE_RENFORTS, static_cast<int>(std::size(RP_PAGE_RENFORTS)), "RENFORTS"},
};

// ---- le grade : fonctions pures ----
const int RP_NB_GRADES = 8;
// (28/12) les grades viennent de la carriere (plugin.cpp) : l'experience remplace "3 points par arrestation, 1 par amende"
const int* const RP_SEUILS = CAR_SEUILS;
const char* const* const RP_GRADES = CAR_GRADES;
int rpPoints() { return g_profil.xp; }
int rpGrade(int points) {  // l'indice du grade
    int g = 0;
    for (int i = 1; i < RP_NB_GRADES; i++)
        if (points >= RP_SEUILS[i]) g = i;
    return g;
}
int rpProchain(int points) {  // le seuil du grade suivant, -1 au grade maximal
    const int g = rpGrade(points);
    return g + 1 < RP_NB_GRADES ? RP_SEUILS[g + 1] : -1;
}

// ---- l'etat ----
const float RP_R0 = 0.115f, RP_R1 = 0.285f, RP_ECART = 0.026f, RP_TOUR = 6.2831853f;
int g_rpPage = RP_RACINE, g_rpChoix = 0;
volatile int g_rpDemande = 0;        // code d'action pose par la touche, pris par rpTick
volatile int g_rpDemandePage = -1;   // page demandee de l'exterieur (-1 : aucune)
bool g_rpOuvertAvant = false;
int g_rpDispo[RP_MAX_PARTS] = {};
const char* g_rpPourquoi[RP_MAX_PARTS] = {};
ULONGLONG g_rpDispoT = 0;
float g_rpK = 0.5625f;               // hauteur / largeur de la fenetre
ULONGLONG g_rpKT = 0;
bool g_rpProfil = false;
ULONGLONG g_rpProfilFin = 0;
bool g_rpSourisPrete = false;        // les valeurs precedentes de la souris sont bonnes
bool g_rpSourisActive = false;       // la souris a bouge depuis l'ouverture : elle choisit, et son pointeur est dessine
float g_rpSourisX = 0.5f, g_rpSourisY = 0.5f;      // derniere position lue (pointeur)
float g_rpSourisAx = 0.5f, g_rpSourisAy = 0.5f;    // position au dernier mouvement compte
uint32_t g_rpSourisBoutons = 0;
int32_t g_rpSourisMolette = 0;
bool g_rpStickLibre = false;         // le stick droit est revenu au centre depuis l'ouverture ou le changement de page
char g_rpStatut[160] = "";
ULONGLONG g_rpStatutT = 0;
bool g_rpRechercheDit = false;

int rpNb() { return RP_PAGES[std::clamp(g_rpPage, 0, RP_NB_PAGES - 1)].n; }
const RpPart& rpPartDe(int i) {
    const RpPage& p = RP_PAGES[std::clamp(g_rpPage, 0, RP_NB_PAGES - 1)];
    return p.parts[std::clamp(i, 0, p.n - 1)];
}
void rpBorner() {  // page et choix toujours dans les bornes
    g_rpPage = std::clamp(g_rpPage, 0, RP_NB_PAGES - 1);
    g_rpChoix = std::clamp(g_rpChoix, 0, rpNb() - 1);
}
int rpPageOuverture() {  // la page selon ce que le policier a devant lui
    if (g_pcAutre.genre != PC_S_RIEN && !g_pcSujet.menotte) {  // un autre sujet devant, loin du controle en cours : on bascule
        g_pcBascule = true;
        return g_pcAutre.genre == PC_S_VEHICULE ? RP_AUTO : RP_PIETON;
    }
    if (g_pcSujet.menotte) return RP_GARDE;
    if (g_pcSujet.tenu == PC_T_PIETON) return RP_PIETON;
    if (g_pcSujet.tenu == PC_T_AUTO) return RP_AUTO;
    if (g_pcSujet.genre == PC_S_PIETON && g_pcSujet.d <= (g_pcMoiAuVolant ? 23.f : 12.f)) return RP_PIETON;
    if (g_pcSujet.genre == PC_S_VEHICULE) return RP_AUTO;
    return RP_RACINE;
}
void rpAllerPage(int page) {
    g_rpPage = std::clamp(page, 0, RP_NB_PAGES - 1);
    g_rpChoix = 0;
    g_rpDispoT = 0;  // releve des disponibilites a la prochaine image
    g_rpStickLibre = false;
    for (int i = 0; i < RP_MAX_PARTS; i++) g_rpDispo[i] = 1, g_rpPourquoi[i] = nullptr;
}
void rpOuvrir() {
    rpAllerPage(rpPageOuverture());
    g_rpOuvertAvant = false;
    g_roue = true;
    logf("roue : ouverte, page %d (sujet genre %d, tenu %d, menotte %d)", g_rpPage, g_pcSujet.genre, g_pcSujet.tenu, g_pcSujet.menotte ? 1 : 0);
}
void rpFermer(const char* pourquoi) {
    if (g_roue) logf("roue : fermee (%s), page %d", pourquoi, g_rpPage);
    g_roue = false;
}
void rpRetour() {  // Echap, Rond, clic droit
    if (g_rpPage != RP_RACINE) rpAllerPage(RP_RACINE);
    else rpFermer("retour");
}
void rpTourner(int pas) {
    const int n = rpNb();
    g_rpChoix = ((g_rpChoix + pas) % n + n) % n;
}
// Valider la part choisie : drapeaux seulement (appelee par la touche et par rpTick pour le clic).
void rpValider() {
    rpBorner();
    const RpPart& p = rpPartDe(g_rpChoix);
    if (p.page >= 0) {
        int page = p.page;
        if (page == RP_CONTEXTE) {
            if (g_pcSujet.genre == PC_S_RIEN) {
                logf("roue : %s refuse : personne ni vehicule devant le policier", p.nom);
                return;
            }
            page = g_pcSujet.menotte ? RP_GARDE : g_pcSujet.genre == PC_S_VEHICULE ? RP_AUTO : RP_PIETON;
        }
        logf("roue : page %d -> %d", g_rpPage, page);
        rpAllerPage(page);
        return;
    }
    if (g_rpDispo[g_rpChoix] == 0) {
        logf("roue : %s (%d) refuse : %s", p.nom, p.code, g_rpPourquoi[g_rpChoix] ? g_rpPourquoi[g_rpChoix] : "indisponible");
        return;
    }
    logf("roue : valide %s (%d)", p.nom, p.code);
    g_pcSujetT = GetTickCount64();  // (26/12 20:00, controle par 10 agents) le sujet valide dans la roue n'est pas recherche de nouveau avant l'action
    g_rpDemande = p.code;
    rpFermer("action");
}

// ---- les touches (contexte du gestionnaire de touches : drapeaux et getPadState seulement) ----
bool rpTouche(DWORD key, BOOL avant) {
    VhPad pad{};
    getPadState(&pad);
    const bool gachettes = (pad.buttons & 0x0300) == 0x0300;  // L1 et R1 tenus
    const bool neuf = avant == FALSE;                         // un appui, pas une repetition
    const int k = static_cast<int>(key);
    if ((k == 'G' && neuf) || (k == VK_GAMEPAD_DPAD_RIGHT && neuf && gachettes)) {
        if (g_roue) rpFermer("touche");
        else rpOuvrir();
        return true;
    }
    if (!g_roue) return false;
    rpBorner();
    switch (k) {
    case VK_LEFT: case VK_GAMEPAD_DPAD_LEFT: rpTourner(-1); break;
    case VK_RIGHT: case VK_GAMEPAD_DPAD_RIGHT: rpTourner(1); break;
    case VK_RETURN: case VK_SPACE: case VK_GAMEPAD_A: if (neuf) rpValider(); break;
    case VK_ESCAPE: case VK_BACK: case VK_GAMEPAD_B: if (neuf) rpRetour(); break;
    default:
        if (neuf && k >= '0' && k <= '9') {
            const int i = k == '0' ? 9 : k - '1';
            if (i < rpNb()) g_rpChoix = i, rpValider();
        }
        break;
    }
    return true;  // roue ouverte : elle prend toutes les touches
}

// ---- le tick (fibre du script) ----
int rpChoixAngle(float a, int n) {  // l'indice de la part pour un angle (0 : en haut, sens horaire)
    if (a < 0.f) a += RP_TOUR;
    const float pas = RP_TOUR / static_cast<float>(n);
    return static_cast<int>((a + pas * 0.5f) / pas) % n;
}
void rpDispoRelever() {
    const int n = rpNb();
    for (int i = 0; i < RP_MAX_PARTS; i++) {
        g_rpDispo[i] = 1, g_rpPourquoi[i] = nullptr;
        if (i >= n) continue;
        const RpPart& p = rpPartDe(i);
        if (p.page >= 0) {
            if (p.page == RP_CONTEXTE && g_pcSujet.genre == PC_S_RIEN)
                g_rpDispo[i] = 0, g_rpPourquoi[i] = "Personne ni v\xC3\xA9hicule devant vous";
            continue;
        }
        const char* pq = nullptr;
        g_rpDispo[i] = pcDispo(p.code, &pq) != 0 ? 1 : 0;
        g_rpPourquoi[i] = g_rpDispo[i] ? nullptr : pq;
    }
}
void rpStick() {
    VhPad p{};
    if (!getPadState(&p)) return;  // pas de manette
    const float sx = static_cast<float>(p.thumbRX) / 32767.f, sy = static_cast<float>(p.thumbRY) / 32767.f;
    if (sx * sx + sy * sy <= 0.30f) { g_rpStickLibre = true; return; }  // zone morte : le dernier choix reste
    if (!g_rpStickLibre) return;                                       // stick encore pousse depuis l'ouverture
    g_rpChoix = rpChoixAngle(std::atan2(sx, sy), rpNb());
}
void rpSouris() {
    VhMouse m{};
    m.size = sizeof(m);
    if (!getMouseState(&m) || !m.inside) return;
    if (!g_rpSourisPrete) {  // premiere lecture depuis l'ouverture : pas de vieux clic, pas de faux mouvement
        g_rpSourisPrete = true;
        g_rpSourisX = g_rpSourisAx = m.x, g_rpSourisY = g_rpSourisAy = m.y;
        g_rpSourisBoutons = m.buttons, g_rpSourisMolette = m.wheel;
        return;
    }
    g_rpSourisX = m.x, g_rpSourisY = m.y;
    if (std::fabs(m.x - g_rpSourisAx) + std::fabs(m.y - g_rpSourisAy) > 0.004f) {  // elle a bouge : elle choisit
        g_rpSourisAx = m.x, g_rpSourisAy = m.y;
        g_rpSourisActive = true;
        const float dx = (m.x - 0.5f) / g_rpK, dy = m.y - 0.5f;
        if (std::sqrt(dx * dx + dy * dy) > RP_R0 * 0.6f) g_rpChoix = rpChoixAngle(std::atan2(dx, -dy), rpNb());
    }
    const int crans = (m.wheel - g_rpSourisMolette) / 120;
    if (crans != 0) {
        g_rpSourisMolette += crans * 120;
        rpTourner(-crans);  // molette vers le bas : part suivante
    }
    const bool gauche = (m.buttons & 1u) != 0 && (g_rpSourisBoutons & 1u) == 0;
    const bool droite = (m.buttons & 2u) != 0 && (g_rpSourisBoutons & 2u) == 0;
    g_rpSourisBoutons = m.buttons;
    if (gauche) rpValider();
    else if (droite) rpRetour();
}
void rpStatutEcrire(ULONGLONG t) {
    const int sec = static_cast<int>((t - g_service.debut) / 1000);
    char duree[48], etat[96];
    snprintf(duree, sizeof(duree), T("EN SERVICE %02d:%02d"), sec / 60, sec % 60);
    if (g_pcSujet.tenu == PC_T_AUTO) snprintf(etat, sizeof(etat), "%s", T("Contr\xC3\xB4le routier en cours"));
    else if (g_pcSujet.tenu == PC_T_PIETON) snprintf(etat, sizeof(etat), "%s", T("Contr\xC3\xB4le en cours"));
    else if (arNombre() > 0) snprintf(etat, sizeof(etat), T("Garde \xC3\xA0 vue : %d"), arNombre());
    else {
        bool suspect = false;
        if (cfg.actif && !g_fautifs.empty()) {
            const Vector3 ici = ouEst(pcMoi());
            for (const Fautif& f : g_fautifs)
                if (pcExiste(f.e) && dist(ouEst(f.e), ici) <= 150.f) { suspect = true; break; }
        }
        snprintf(etat, sizeof(etat), "%s", T(suspect ? "Suspect recherch\xC3\xA9 \xC3\xA0 proximit\xC3\xA9" : "Disponible"));
    }
    snprintf(g_rpStatut, sizeof(g_rpStatut), "%s  |  %s  |  %s  |  %d $", duree, T(RP_GRADES[rpGrade(rpPoints())]), etat, g_pcGainsService);
}
// Roue ouverte : le personnage ne doit ni marcher, ni sauter, ni tirer, ni conduire pendant que vous choisissez. Les
// commandes du jeu sont neutralisees image par image (elles reviennent toutes seules a la fermeture).
void rpBloquerJoueur() {
    static const char* const NOMS[] = {
        "input_move_lr", "input_move_ud", "input_move_up_only", "input_move_down_only", "input_move_left_only", "input_move_right_only",
        "input_look_lr", "input_look_ud", "input_look_up_only", "input_look_down_only", "input_look_left_only", "input_look_right_only",
        "input_jump", "input_sprint", "input_enter", "input_attack", "input_attack2", "input_aim", "input_cover", "input_reload", "input_duck",
        "input_crouch", "input_melee_attack_light", "input_melee_attack_heavy", "input_melee_block", "input_pickup", "input_select_weapon",
        "input_weapon_wheel_ud", "input_weapon_wheel_lr", "input_look_behind", "input_phone_up", "input_character_wheel", "input_interaction_menu",
        "input_veh_move_lr", "input_veh_move_ud", "input_veh_accelerate", "input_veh_brake", "input_veh_exit", "input_veh_handbrake", "input_veh_horn",
        "input_veh_attack", "input_veh_attack2", "input_veh_aim", "input_veh_look_lr", "input_veh_look_ud", "input_veh_look_behind", "input_veh_duck",
        "input_veh_cin_cam", "input_veh_change_view", "input_veh_next_radio", "input_veh_prev_radio", "input_veh_radio_wheel",
    };
    static uint32_t cles[std::size(NOMS)] = {};
    if (!cles[0])
        for (size_t i = 0; i < std::size(NOMS); i++) cles[i] = hachage(NOMS[i]);
    if (essai(L"rp_bloquer_commandes") < 0) return;
    essaiDebut(L"rp_bloquer_commandes");
    for (int pad = 0; pad < 3; pad++)  // (22/12) les trois jeux de commandes, et les actions liees aussi (TRUE)
        for (const uint32_t c : cles) PAD::DISABLE_CONTROL_ACTION(pad, c, TRUE);
    essaiFin(L"rp_bloquer_commandes");
}
// A pied, le personnage est en plus fige sur place tant que la roue est ouverte : meme si le jeu laisse passer une
// commande, il ne se deplace pas et ne saute pas. Jamais en voiture (elle s'arreterait net).
Ped g_rpFige{};
void rpFiger(bool oui) {
    const Ped moi = pcMoi();
    if (oui && !g_rpFige.valid() && vivant(moi) && !pcEnAuto(moi)) {
        ENTITY::FREEZE_ENTITY_POSITION(moi, TRUE);
        g_rpFige = moi;
    } else if (g_rpFige.valid() && (!oui || pcEnAuto(g_rpFige))) {
        if (ENTITY::DOES_ENTITY_EXIST(g_rpFige)) ENTITY::FREEZE_ENTITY_POSITION(g_rpFige, FALSE);
        g_rpFige = Ped{};
    }
}
// Roue ouverte : le jeu tourne au ralenti (un cinquieme de sa vitesse), pour laisser le temps de choisir quand la
// situation degenere. Vitesse normale des que la roue se ferme, quelle qu'en soit la raison.
bool g_rpRalenti = false;
void rpRalentir(bool oui) {
    if (oui == g_rpRalenti) return;
    g_rpRalenti = oui;
    if (essai(L"rp_ralenti") < 0) return;
    essaiDebut(L"rp_ralenti");
    MISC::SET_TIME_SCALE(oui ? 0.2f : 1.f);
    essaiFin(L"rp_ralenti");
    logf("roue : ralenti %s", oui ? "en marche" : "arrete");
}
void rpTick(ULONGLONG t) {
    rpRalentir(g_roue);
    rpFiger(g_roue);
    if (g_roue && !vivant(pcMoi())) rpFermer("policier a terre");  // (22/12) sinon ralenti et commandes bloquees restaient pendant la mort
    if (g_roue) rpBloquerJoueur();
    const int code = g_rpDemande;
    if (code) {
        g_rpDemande = 0;
        const bool ok = pcAction(code);
        logf("roue : action %d -> %d", code, ok ? 1 : 0);
    }
    const int page = g_rpDemandePage;
    if (page >= 0) {
        g_rpDemandePage = -1;
        if (g_roue && page < RP_NB_PAGES) rpAllerPage(page);
    }
    if (g_rpProfil && t >= g_rpProfilFin) g_rpProfil = false;
    if (t - g_rpKT >= 1000) {  // proportions de la fenetre du jeu, quand elle est devant
        g_rpKT = t;
        VhMouse m{};
        m.size = sizeof(m);
        RECT r{};
        const HWND w = getMouseState(&m) ? GetForegroundWindow() : nullptr;
        if (w && GetClientRect(w, &r) && r.right > 0 && r.bottom > 0) {
            const float k = std::clamp(static_cast<float>(r.bottom) / static_cast<float>(r.right), 0.3f, 1.0f);
            if (std::fabs(k - g_rpK) > 0.002f) logf("roue : fenetre %ld x %ld, proportion %.4f", r.right, r.bottom, k);
            g_rpK = k;
        }
    }
    if (t - g_rpStatutT >= 500) {
        g_rpStatutT = t;
        rpStatutEcrire(t);
        if (!g_rpRechercheDit) {
            const int etoiles = PLAYER::GET_PLAYER_WANTED_LEVEL(pcMoi());
            if (etoiles > 0) {
                g_rpRechercheDit = true;
                logf("roue : attention, l'agent a %d etoile(s)", etoiles);
                pcDire("Attention : vous \xC3\xAAtes recherch\xC3\xA9 malgr\xC3\xA9 l'uniforme");
            }
        }
    }
    if (!g_roue) { g_rpOuvertAvant = false; return; }
    if (!g_rpOuvertAvant) {  // la roue vient de s'ouvrir
        g_rpOuvertAvant = true;
        g_rpSourisPrete = false, g_rpSourisActive = false, g_rpStickLibre = false;
        g_rpDispoT = 0;
    }
    rpBorner();
    if (!g_rpDispoT || t - g_rpDispoT >= 250) g_rpDispoT = t, rpDispoRelever();
    rpStick();
    rpSouris();
}

// ---- le dessin (fibre de l'affichage) ----
float rpX(float u) { return 0.5f + u * g_rpK; }  // unites de hauteur autour du centre -> ecran
float rpY(float v) { return 0.5f + v; }
void rpDisque(float x, float y, float r, uint32_t c, int n = 14) {  // x, y a l'ecran ; r en unites de hauteur
    float xy[64];
    n = std::clamp(n, 3, 32);
    for (int i = 0; i < n; i++) {
        const float a = RP_TOUR * static_cast<float>(i) / static_cast<float>(n);
        xy[2 * i] = x + r * g_rpK * std::cos(a), xy[2 * i + 1] = y + r * std::sin(a);
    }
    drawPoly(xy, n, c);
}
void rpAnneau(float x, float y, float rExt, float rInt, uint32_t c) {
    // Un seul contour : le cercle exterieur puis le cercle interieur, chacun referme sur son premier point ; les deux
    // traits de liaison se superposent et le remplissage pair-impair laisse le trou vide.
    float xy[68];
    for (int i = 0; i <= 16; i++) {
        const float a = RP_TOUR * static_cast<float>(i % 16) / 16.f;
        const float ca = std::cos(a), sa = std::sin(a);
        xy[2 * i] = x + rExt * g_rpK * ca, xy[2 * i + 1] = y + rExt * sa;
        xy[2 * (17 + i)] = x + rInt * g_rpK * ca, xy[2 * (17 + i) + 1] = y + rInt * sa;
    }
    drawPoly(xy, 34, c);
}
void rpBarre(float x1, float y1, float x2, float y2, float largeur, uint32_t c) { drawLine(x1, y1, x2, y2, largeur, c); }
// Un pinceau : les icones sont decrites dans une boite -1..1 (y vers le bas), posee en (cx, cy) a l'echelle s.
struct RpPinceau {
    float cx, cy, s;
    float px(float ix) const { return cx + ix * s * g_rpK; }
    float py(float iy) const { return cy + iy * s; }
    void poly(const float* p, int n, uint32_t c) const {  // p : n paires x, y
        float xy[32];
        n = std::clamp(n, 3, 16);
        for (int i = 0; i < n; i++) xy[2 * i] = px(p[2 * i]), xy[2 * i + 1] = py(p[2 * i + 1]);
        drawPoly(xy, n, c);
    }
    void rect(float x0, float y0, float x1, float y1, uint32_t c) const { drawRect(px(x0), py(y0), (x1 - x0) * s * g_rpK, (y1 - y0) * s, c); }
    void trait(float x0, float y0, float x1, float y1, float l, uint32_t c) const { rpBarre(px(x0), py(y0), px(x1), py(y1), l * s, c); }
    void disque(float ix, float iy, float r, uint32_t c) const { rpDisque(px(ix), py(iy), r * s, c); }
    void anneau(float ix, float iy, float rExt, float rInt, uint32_t c) const { rpAnneau(px(ix), py(iy), rExt * s, rInt * s, c); }
};
void rpIcone(int icone, float cx, float cy, float s, uint32_t couleur) {
    const RpPinceau p{cx, cy, s};
    const bool vif = couleur == PC_BLANC;       // part disponible : les couleurs d'accent sont permises
    const uint32_t c = couleur, noir = 0x101418FF;
    const uint32_t rouge = vif ? 0xE0483CFF : c, bleu = vif ? 0x3C8CFFFF : c, orange = vif ? 0xFF7A1AFF : c, or_ = vif ? PC_JAUNE : c;
    switch (icone) {
    case RP_I_PERSONNE: {
        const float torse[8] = {-0.42f, -0.28f, 0.42f, -0.28f, 0.28f, 0.30f, -0.28f, 0.30f};
        p.disque(0.f, -0.62f, 0.26f, c);
        p.poly(torse, 4, c);
        p.trait(-0.42f, -0.25f, -0.62f, 0.25f, 0.16f, c);
        p.trait(0.42f, -0.25f, 0.62f, 0.25f, 0.16f, c);
        p.trait(-0.16f, 0.30f, -0.22f, 0.95f, 0.18f, c);
        p.trait(0.16f, 0.30f, 0.22f, 0.95f, 0.18f, c);
        break;
    }
    case RP_I_MENOTTES:
        p.anneau(-0.55f, 0.10f, 0.42f, 0.26f, c);
        p.anneau(0.55f, 0.10f, 0.42f, 0.26f, c);
        p.disque(-0.11f, 0.10f, 0.07f, c);
        p.disque(0.f, 0.10f, 0.07f, c);
        p.disque(0.11f, 0.10f, 0.07f, c);
        break;
    case RP_I_VOITURE: {
        const float caisse[16] = {-0.95f, 0.35f, -0.95f, 0.f, -0.55f, -0.05f, -0.35f, -0.45f, 0.35f, -0.45f, 0.60f, -0.05f, 0.95f, 0.05f, 0.95f, 0.35f};
        p.poly(caisse, 8, c);
        p.disque(-0.55f, 0.40f, 0.21f, noir);
        p.disque(0.55f, 0.40f, 0.21f, noir);
        p.disque(-0.55f, 0.40f, 0.10f, c);
        p.disque(0.55f, 0.40f, 0.10f, c);
        p.rect(-0.22f, -0.63f, 0.f, -0.47f, rouge);
        p.rect(0.f, -0.63f, 0.22f, -0.47f, bleu);
        break;
    }
    case RP_I_BARRIERE:
        p.rect(-0.95f, -0.35f, 0.95f, 0.05f, c);
        for (int k = 0; k < 3; k++) {
            const float x0 = -0.60f + 0.60f * static_cast<float>(k);
            const float bande[8] = {x0, -0.35f, x0 + 0.25f, -0.35f, x0 + 0.05f, 0.05f, x0 - 0.20f, 0.05f};
            p.poly(bande, 4, vif ? rouge : noir);
        }
        p.trait(-0.70f, 0.05f, -0.70f, 0.85f, 0.14f, c);
        p.trait(0.70f, 0.05f, 0.70f, 0.85f, 0.14f, c);
        break;
    case RP_I_CONE: {
        const float corps[8] = {-0.14f, -0.85f, 0.14f, -0.85f, 0.50f, 0.55f, -0.50f, 0.55f};
        const float bande[8] = {-0.27f, -0.30f, 0.27f, -0.30f, 0.36f, 0.05f, -0.36f, 0.05f};
        p.poly(corps, 4, orange);
        p.rect(-0.80f, 0.55f, 0.80f, 0.80f, orange);
        p.poly(bande, 4, vif ? PC_BLANC : noir);
        break;
    }
    case RP_I_RADIO:
        p.rect(-0.40f, -0.35f, 0.40f, 0.90f, c);
        p.trait(0.22f, -0.35f, 0.22f, -0.95f, 0.13f, c);
        p.trait(-0.22f, 0.15f, 0.22f, 0.15f, 0.08f, noir);
        p.trait(-0.22f, 0.40f, 0.22f, 0.40f, 0.08f, noir);
        p.trait(-0.22f, 0.65f, 0.22f, 0.65f, 0.08f, noir);
        break;
    case RP_I_AMENDE: {
        const float feuille[8] = {-0.45f, -0.85f, 0.65f, -0.65f, 0.40f, 0.85f, -0.70f, 0.65f};
        p.poly(feuille, 4, c);
        p.trait(-0.38f, -0.45f, 0.38f, -0.31f, 0.09f, noir);
        p.trait(-0.44f, -0.10f, 0.32f, 0.04f, 0.09f, noir);
        p.trait(-0.50f, 0.25f, 0.10f, 0.36f, 0.09f, noir);
        break;
    }
    case RP_I_INSIGNE: {
        const float ecu[12] = {0.f, -0.95f, 0.75f, -0.60f, 0.70f, 0.20f, 0.f, 0.95f, -0.70f, 0.20f, -0.75f, -0.60f};
        p.poly(ecu, 6, or_);
        p.disque(0.f, -0.12f, 0.24f, noir);
        break;
    }
    case RP_I_SORTIE: {
        const float pointe[6] = {0.50f, -0.36f, 0.95f, 0.f, 0.50f, 0.36f};
        p.trait(-0.70f, -0.85f, -0.70f, 0.85f, 0.14f, c);
        p.trait(-0.76f, -0.80f, 0.15f, -0.80f, 0.14f, c);
        p.trait(-0.76f, 0.80f, 0.15f, 0.80f, 0.14f, c);
        p.trait(-0.30f, 0.f, 0.55f, 0.f, 0.16f, c);
        p.poly(pointe, 3, c);
        break;
    }
    case RP_I_LOUPE:
        p.anneau(-0.20f, -0.20f, 0.58f, 0.40f, c);
        p.trait(0.22f, 0.22f, 0.88f, 0.88f, 0.22f, c);
        break;
    case RP_I_MAIN:
        p.rect(-0.40f, -0.10f, 0.40f, 0.80f, c);
        p.trait(-0.31f, -0.05f, -0.31f, -0.70f, 0.15f, c);
        p.trait(-0.10f, -0.05f, -0.10f, -0.90f, 0.15f, c);
        p.trait(0.11f, -0.05f, 0.11f, -0.85f, 0.15f, c);
        p.trait(0.32f, -0.05f, 0.32f, -0.60f, 0.15f, c);
        p.trait(-0.38f, 0.40f, -0.78f, 0.f, 0.16f, c);
        break;
    case RP_I_PLAQUE:
        p.trait(-0.95f, -0.45f, 0.95f, -0.45f, 0.10f, c);
        p.trait(-0.95f, 0.45f, 0.95f, 0.45f, 0.10f, c);
        p.trait(-0.90f, -0.45f, -0.90f, 0.45f, 0.10f, c);
        p.trait(0.90f, -0.45f, 0.90f, 0.45f, 0.10f, c);
        p.trait(-0.58f, 0.f, -0.26f, 0.f, 0.20f, c);
        p.trait(-0.16f, 0.f, 0.16f, 0.f, 0.20f, c);
        p.trait(0.26f, 0.f, 0.58f, 0.f, 0.20f, c);
        break;
    case RP_I_CLE:
        p.anneau(-0.52f, 0.f, 0.42f, 0.22f, c);
        p.trait(-0.12f, 0.f, 0.92f, 0.f, 0.16f, c);
        p.trait(0.55f, 0.f, 0.55f, 0.38f, 0.14f, c);
        p.trait(0.82f, 0.f, 0.82f, 0.38f, 0.14f, c);
        break;
    case RP_I_GYRO: {
        float dome[18];
        for (int k = 0; k < 9; k++) {
            const float a = 3.1415927f * static_cast<float>(k) / 8.f;
            dome[2 * k] = -0.50f * std::cos(a), dome[2 * k + 1] = 0.35f - 0.50f * std::sin(a);
        }
        p.poly(dome, 9, bleu);
        p.rect(-0.65f, 0.35f, 0.65f, 0.62f, c);
        p.trait(0.f, -0.35f, 0.f, -0.92f, 0.12f, c);
        p.trait(-0.50f, -0.15f, -0.88f, -0.58f, 0.12f, c);
        p.trait(0.50f, -0.15f, 0.88f, -0.58f, 0.12f, c);
        break;
    }
    case RP_I_AMBULANCE:
        p.rect(-0.26f, -0.82f, 0.26f, 0.82f, rouge);
        p.rect(-0.82f, -0.26f, 0.82f, 0.26f, rouge);
        break;
    case RP_I_FLECHE: {
        const float f[14] = {-0.90f, -0.22f, 0.20f, -0.22f, 0.20f, -0.60f, 0.95f, 0.f, 0.20f, 0.60f, 0.20f, 0.22f, -0.90f, 0.22f};
        p.poly(f, 7, c);
        break;
    }
    case RP_I_HERSE:
        p.trait(-0.95f, 0.50f, 0.95f, 0.50f, 0.16f, c);
        for (int k = 0; k < 5; k++) {
            const float x0 = -0.80f + 0.40f * static_cast<float>(k);
            const float dent[6] = {x0 - 0.15f, 0.45f, x0, -0.35f, x0 + 0.15f, 0.45f};
            p.poly(dent, 3, c);
        }
        break;
    case RP_I_BALLON:
        p.rect(-0.65f, -0.05f, 0.05f, 0.75f, c);
        p.trait(0.05f, 0.15f, 0.52f, -0.32f, 0.14f, c);
        p.anneau(0.62f, -0.55f, 0.32f, 0.17f, c);
        break;
    default: break;
    }
}
float rpTaille(const char* s, float h, float largeurMax) {  // la hauteur de texte qui tient dans la largeur (jamais sous 62 %)
    const float w = getTextWidth(s, h);
    return w > largeurMax && w > 0.f ? std::max(h * largeurMax / w, h * 0.62f) : h;
}
void rpDessinPart(int i, int n, bool choisi, bool dispo, const RpPart& part) {
    const float pas = RP_TOUR / static_cast<float>(n);
    const float a0 = static_cast<float>(i) * pas - pas * 0.5f + RP_ECART, a1 = static_cast<float>(i) * pas + pas * 0.5f - RP_ECART;
    float xy[44];
    for (int k = 0; k <= 10; k++) {
        const float a = a0 + (a1 - a0) * static_cast<float>(k) / 10.f, b = a1 - (a1 - a0) * static_cast<float>(k) / 10.f;
        xy[2 * k] = rpX(RP_R1 * std::sin(a)), xy[2 * k + 1] = rpY(-RP_R1 * std::cos(a));                 // arc exterieur, aller
        xy[2 * (11 + k)] = rpX(RP_R0 * std::sin(b)), xy[2 * (11 + k) + 1] = rpY(-RP_R0 * std::cos(b));   // arc interieur, retour
    }
    drawPoly(xy, 22, choisi ? (dispo ? 0x2D7DFFEAu : 0x4A5262E4u) : (dispo ? 0x0C1424E8u : 0x0A0F1A9Cu));
    // (27/12 soir) un filet clair sur l'arc exterieur de chaque part ; la part choisie garde son arc or, plus epais
    for (int k = 0; k < 10; k++) rpBarre(xy[2 * k], xy[2 * k + 1], xy[2 * k + 2], xy[2 * k + 3], choisi ? 0.0034f : 0.0012f, choisi ? PC_JAUNE : 0xFFFFFF30u);
    if (!choisi)
        for (int k = 11; k < 21; k++) rpBarre(xy[2 * k], xy[2 * k + 1], xy[2 * k + 2], xy[2 * k + 3], 0.0010f, 0xFFFFFF18u);
    const float am = static_cast<float>(i) * pas, rm = (RP_R0 + RP_R1) * 0.5f - 0.012f;
    const float x = rpX(rm * std::sin(am)), y = rpY(-rm * std::cos(am));
    rpIcone(part.icone, x, y - 0.010f, 0.030f, dispo ? PC_BLANC : PC_SOMBRE);
    const char* nomT = T(part.nom);
    const float place = std::max((rm * pas - 0.030f) * g_rpK, 0.050f);  // largeur de la part a ce rayon
    drawText(nomT, x, y + 0.026f, rpTaille(nomT, 0.0155f, place), dispo ? PC_BLANC : PC_SOMBRE, 1);
    const char chiffre[2] = {static_cast<char>(i == 9 ? '0' : '1' + i), 0};
    const float rc = RP_R0 + 0.017f;
    drawText(chiffre, rpX(rc * std::sin(am)), rpY(-rc * std::cos(am)) - 0.007f, 0.012f, PC_SOMBRE, 1);
}
void rpDessinRoue() {
    blockGameInput(VH_BLOCK_KEYBOARD | VH_BLOCK_PAD_NAV | VH_BLOCK_MOUSE);
    const int pg = std::clamp(g_rpPage, 0, RP_NB_PAGES - 1);
    const RpPage& page = RP_PAGES[pg];
    const int n = page.n, choix = std::clamp(g_rpChoix, 0, n - 1);
    if (stBeau()) drawBlur(0.f, 0.f, 1.f, 1.f, 0.006f, 0x04070E5C);  // (27/12 soir) le jeu s'estompe derriere la roue
    for (int i = 0; i < n; i++) rpDessinPart(i, n, i == choix, g_rpDispo[i] != 0, page.parts[i]);
    // le moyeu : page, part choisie, aide ou motif du refus, sujet
    if (stBeau()) rpDisque(0.5f, 0.5f, RP_R0 - 0.0095f, 0x2D7DFF70, 40);  // un anneau bleu autour du moyeu
    rpDisque(0.5f, 0.5f, RP_R0 - 0.012f, 0x0A1120F6, 40);
    const RpPart& part = page.parts[choix];
    const bool dispo = g_rpDispo[choix] != 0;
    const float large = 0.185f * g_rpK;
    stTitre(T(page.titre), 0.5f, rpY(-0.064f), 0.0145f, PC_BLEU, 1);
    const char* nomT = T(part.nom);
    drawText(nomT, 0.5f, rpY(-0.036f), rpTaille(nomT, 0.024f, large), dispo ? PC_JAUNE : PC_SOMBRE, 1);
    const char* aide = T(dispo ? part.aide : g_rpPourquoi[choix] ? g_rpPourquoi[choix] : "Indisponible");
    const uint32_t ca = dispo ? PC_GRIS : PC_ROUGE;
    const float ha = rpTaille(aide, 0.0145f, large);
    if (getTextWidth(aide, ha) <= large * 1.03f) drawText(aide, 0.5f, rpY(0.002f), ha, ca, 1);
    else {  // trop long pour le moyeu : sur un bandeau sous la roue
        const float w = getTextWidth(aide, 0.0145f);
        stPanneau(0.5f - w * 0.5f - 0.010f, rpY(RP_R1 + 0.005f), w + 0.020f, 0.026f, 0.006f);
        drawText(aide, 0.5f, rpY(RP_R1 + 0.010f), 0.0145f, ca, 1);
    }
    if (pg == RP_PIETON || pg == RP_AUTO || pg == RP_GARDE) {
        char b[64];
        if (g_pcSujet.genre != PC_S_RIEN) snprintf(b, sizeof(b), T("Sujet \xC3\xA0 %.0f m"), static_cast<double>(g_pcSujet.d));
        else snprintf(b, sizeof(b), "%s", T("Aucun sujet"));
        drawText(b, 0.5f, rpY(0.034f), 0.013f, PC_SOMBRE, 1);
    }
    // le pied : les touches, puis le resume de carriere
    ecrire(getPadKind() == VH_PAD_XBOX ? "Fl\xC3\xA8" "ches ou stick droit : choisir   Entr\xC3\xA9" "e / A : valider   \xC3\x89" "chap / B : retour"
                                       : "Fl\xC3\xA8" "ches ou stick droit : choisir   Entr\xC3\xA9" "e / Croix : valider   \xC3\x89" "chap / Rond : retour", 0.5f, rpY(RP_R1 + 0.038f), 0.0135f, PC_GRIS, 1);
    char pied[200];
    snprintf(pied, sizeof(pied), T("%s  -  %d $  -  %d amende(s)  -  %d arrestation(s)"), T(RP_GRADES[rpGrade(rpPoints())]), g_profil.argent, g_profil.amendes, g_profil.arrets);
    drawText(pied, 0.5f, rpY(RP_R1 + 0.058f), 0.0135f, PC_SOMBRE, 1);
    if (g_rpSourisActive) {  // notre pointeur (les deux triangles de ViceMenu)
        const float x = g_rpSourisX, y = g_rpSourisY;
        const float bord[6] = {x - 0.002f, y - 0.004f, x - 0.002f, y + 0.034f, x + 0.019f, y + 0.024f};
        const float fond[6] = {x, y, x, y + 0.028f, x + 0.015f, y + 0.021f};
        drawPoly(bord, 3, 0x000000E0);
        drawPoly(fond, 3, PC_BLANC);
    }
}
void rpDessinProfil() {
    const float x = 0.035f, y = 0.20f, w = 0.27f, h = 0.027f;
    const int pts = rpPoints(), g = rpGrade(pts), suivant = rpProchain(pts);
    stPanneau(x, y, w, 0.046f + h * 8.f + 0.032f);
    stLisere(x, y, w);
    if (!stBeau()) drawRect(x, y, w, 0.036f, PC_BLEU);
    else drawRect(x + 0.008f, y + 0.0385f, w - 0.016f, 0.0011f, 0xFFFFFF22);
    stTitre(T("PROFIL DE CARRI\xC3\x88RE"), x + 0.010f, y + 0.010f, 0.022f, PC_BLANC, 0);
    rpIcone(RP_I_INSIGNE, x + w - 0.018f, y + 0.018f, 0.013f, PC_BLANC);
    char b[160];
    float ly = y + 0.046f;
    snprintf(b, sizeof(b), T("Grade : %s"), T(RP_GRADES[g]));
    drawText(b, x + 0.008f, ly, 0.019f, PC_JAUNE, 0);
    ly += h;
    if (suivant > 0) snprintf(b, sizeof(b), T("Points : %d (prochain grade \xC3\xA0 %d)"), pts, suivant);
    else snprintf(b, sizeof(b), T("Points : %d (grade maximal)"), pts);
    drawText(b, x + 0.008f, ly, 0.018f, PC_BLANC, 0);
    ly += h;
    const float part = suivant > 0 ? std::clamp(static_cast<float>(pts - RP_SEUILS[g]) / static_cast<float>(suivant - RP_SEUILS[g]), 0.f, 1.f) : 1.f;
    drawGradient(x + 0.008f, ly + 0.004f, w - 0.016f, 0.010f, 0x1E2738FF, 0x2A3550FF, 0, 0.005f, 0.f);  // la jauge, arrondie
    if (part > 0.02f) drawGradient(x + 0.008f, ly + 0.004f, (w - 0.016f) * part, 0.010f, 0xFFE08AFF, PC_JAUNE, 0, 0.005f, 0.f);
    ly += 0.024f;
    snprintf(b, sizeof(b), T("Services : %d"), g_profil.services);
    drawText(b, x + 0.008f, ly, 0.018f, PC_GRIS, 0);
    ly += h;
    snprintf(b, sizeof(b), T("Arrestations : %d"), g_profil.arrets);
    drawText(b, x + 0.008f, ly, 0.018f, PC_GRIS, 0);
    ly += h;
    snprintf(b, sizeof(b), T("Amendes : %d"), g_profil.amendes);
    drawText(b, x + 0.008f, ly, 0.018f, PC_GRIS, 0);
    ly += h;
    snprintf(b, sizeof(b), T("Argent des amendes : %d $"), g_profil.argent);
    drawText(b, x + 0.008f, ly, 0.018f, PC_VERT, 0);
    ly += h;
    snprintf(b, sizeof(b), T("Contr\xC3\xB4les ce service : %d"), g_pcControles);
    drawText(b, x + 0.008f, ly, 0.018f, PC_GRIS, 0);
    ly += h;
    snprintf(b, sizeof(b), T("\xC3\x80 verser en fin de service : %d $"), g_pcAVerser);
    drawText(b, x + 0.008f, ly, 0.018f, PC_GRIS, 0);
}
void rpDessin() {
    if (cfg.avis && g_rpStatut[0]) {  // la ligne d'etat du service, en bas au centre
        const float w = getTextWidth(g_rpStatut, 0.017f) + 0.03f;
        stPanneau(0.5f - w * 0.5f, 0.953f, w, 0.031f, 0.007f);
        drawText(g_rpStatut, 0.5f, 0.960f, 0.017f, PC_GRIS, 1);
    }
    if (g_roue) rpDessinRoue();
    else if (g_rpProfil) rpDessinProfil();
}

// ---- les six points d'entree ----
void rpDebut() {
    g_roue = false;
    g_rpDemande = 0, g_rpDemandePage = -1;
    g_rpOuvertAvant = false;
    rpAllerPage(RP_RACINE);
    g_rpKT = 0, g_rpStatutT = 0;
    g_rpProfil = false, g_rpProfilFin = 0;
    g_rpSourisPrete = false, g_rpSourisActive = false, g_rpSourisBoutons = 0, g_rpSourisMolette = 0;
    g_rpStickLibre = false;
    g_rpStatut[0] = 0;
    g_rpRechercheDit = false;
    logf("roue : prete (grade %s, %d point(s))", RP_GRADES[rpGrade(rpPoints())], rpPoints());
}
void rpFin() {
    rpFermer("fin de service");
    rpRalentir(false);
    rpFiger(false);
    g_rpProfil = false;
    g_rpDemande = 0, g_rpDemandePage = -1;
    g_rpOuvertAvant = false, g_rpSourisActive = false;
    g_rpStatut[0] = 0;
}
bool rpAction(int code) {
    switch (code) {
    case PC_RP_FIN_SERVICE:
        logf("roue : fin de service demandee");
        g_demandeService = true;
        return true;
    case PC_RP_911:
        if (!cfg.actif) { pcDire("Syst\xC3\xA8me justice coup\xC3\xA9"); return false; }
        appeler911();
        return true;
    case PC_RP_ETOILE: {  // (22/12) le policier designe la personne devant lui comme recherchee, meme innocente
        const char* non = nullptr;
        if (!rpDispo(code, &non)) { pcDire("%s", T(non ? non : "Action impossible")); return false; }
        const Ped e = g_pcSujet.ped;
        if (g_pcSujet.tenu == PC_T_PIETON) pcAction(PC_PT_LIBERER);  // un controle en cours est d'abord leve
        else if (g_pcSujet.tenu == PC_T_AUTO) pcAction(PC_CA_LIBERER);
        if (g_pcSujet.tenu != PC_T_LIBRE) { pcDire("Action en cours"); return false; }
        for (Fautif& f : g_fautifs)
            if (f.e == e) {
                f.plus++;
                logf("roue : etoile : une etoile de plus pour %s (fiche %d, %d ajoutee(s))", nom(e), f.id, f.plus);
                pcParole(2500, "Central, on monte d'un cran sur ce suspect");
                return true;
            }
        relacher(e);
        const int id = pcSuspect(e, "d\xC3\xA9sign\xC3\xA9 par un policier", 1);
        logf("roue : etoile : %s designe comme recherche, fiche %d", nom(e), id);
        if (!id) { pcDire("Action impossible"); return false; }
        pcParole(2500, "Central, individu recherch\xC3\xA9 devant moi");
        return true;
    }
    case PC_RP_PROFIL:
        g_rpProfil = true;
        g_rpProfilFin = GetTickCount64() + 12000;
        return true;
    default: break;
    }
    return false;
}
int rpDispo(int code, const char** pourquoi) {
    switch (code) {
    case PC_RP_911:
        if (cfg.actif) return 1;
        if (pourquoi) *pourquoi = "Syst\xC3\xA8me justice coup\xC3\xA9";
        return 0;
    case PC_RP_ETOILE: {
        const char* non = nullptr;
        const Ped e = g_pcSujet.ped;
        if (!cfg.actif) non = "Syst\xC3\xA8me justice coup\xC3\xA9";
        else if (!e.valid() || !vivant(e) || serviceEstMoi(e)) non = "Personne devant vous";
        else if (g_pcSujet.d > 30.f) non = "Trop loin";
        else if (g_pcSujet.menotte) non = "D\xC3\xA9j\xC3\xA0 menott\xC3\xA9";
        else if (policier(e) || (g_pcSujet.tenu == PC_T_LIBRE && ENTITY::IS_ENTITY_A_MISSION_ENTITY(e) != FALSE)) non = "Personne devant vous";  // une personne en cours de controle est prise en charge par le mod : admise
        if (non && pourquoi) *pourquoi = non;
        return non ? 0 : 1;
    }
    case PC_RP_FIN_SERVICE: case PC_RP_PROFIL: return 1;
    default: break;
    }
    return 0;
}

/* MOTS_EN - a coller dans MOTS_EN de plugin.cpp
    {"CONTR\xC3\x94LER", "CHECK"},
    {"Contr\xC3\xB4ler la personne ou le v\xC3\xA9hicule devant vous", "Check the person or vehicle in front of you"},
    {"ARR\xC3\x8ATER", "ARREST"},
    {"Reddition, menottes, garde", "Surrender, handcuffs, custody"},
    {"V\xC3\x89HICULE", "VEHICLE"},
    {"Votre voiture de service", "Your patrol car"},
    {"BARRAGE", "ROADBLOCK"},
    {"Poser un barrage, unit\xC3\xA9 par unit\xC3\xA9", "Set up a roadblock, unit by unit"},
    {"CIRCULATION", "TRAFFIC"},
    {"Arr\xC3\xAAter ou laisser passer les voitures", "Stop the cars or let them through"},
    {"RENFORTS", "BACKUP"},
    {"Patrouille, transport, ambulance", "Patrol, transport, ambulance"},
    {"PROFIL", "PROFILE"},
    {"Votre carri\xC3\xA8re", "Your career"},
    {"FIN DE SERVICE", "END OF DUTY"},
    {"Redevenir vous-m\xC3\xAAme", "Become yourself again"},
    {"HALTE", "HALT"},
    {"Ordonner \xC3\xA0 la personne de s'arr\xC3\xAAter", "Order the person to stop"},
    {"IDENTIT\xC3\x89", "IDENTITY"},
    {"Papiers et fichier central", "Papers and central records"},
    {"FOUILLE", "SEARCH"},
    {"Palpation de s\xC3\xA9" "curit\xC3\xA9", "Pat-down"},
    {"ALCOOTEST", "BREATH TEST"},
    {"Faire souffler", "Breathalyse"},
    {"QUESTION", "QUESTION"},
    {"Poser une question", "Ask a question"},
    {"AVERTIR", "WARN"},
    {"Avertissement, puis laisser partir", "Warning, then let go"},
    {"AMENDE", "FINE"},
    {"Dresser une amende de 25 \xC3\xA0 5000 $", "Write a fine of $25 to $5,000"},
    {"LAISSER PARTIR", "LET GO"},
    {"Fin du contr\xC3\xB4le", "End of the check"},
    {"INTERCEPTER", "PULL OVER"},
    {"Faire ranger le v\xC3\xA9hicule", "Make the vehicle pull over"},
    {"PLAQUE", "PLATE"},
    {"V\xC3\xA9rifier la plaque", "Run the plate"},
    {"PAPIERS", "PAPERS"},
    {"Permis du conducteur", "Driver's licence"},
    {"DESCENDEZ", "STEP OUT"},
    {"Faire descendre le conducteur", "Order the driver out"},
    {"REMONTEZ", "GET BACK IN"},
    {"Le conducteur remonte", "The driver gets back in"},
    {"Fouiller le v\xC3\xA9hicule", "Search the vehicle"},
    {"Faire souffler le conducteur", "Breathalyse the driver"},
    {"Avertissement, puis laisser repartir", "Warning, then let drive off"},
    {"REDDITION", "SURRENDER"},
    {"Sommation : mains en l'air", "Challenge: hands up"},
    {"MENOTTER", "HANDCUFF"},
    {"Passer les menottes", "Put the handcuffs on"},
    {"SUIVEZ / RESTEZ", "FOLLOW / STAY"},
    {"La personne vous suit ou attend", "The person follows you or waits"},
    {"EMBARQUER", "LOAD UP"},
    {"\xC3\x80 l'arri\xC3\xA8re de votre voiture", "Into the back of your car"},
    {"TRANSPORT", "TRANSPORT"},
    {"Une unit\xC3\xA9 vient chercher le suspect", "A unit comes to pick up the suspect"},
    {"REL\xC3\x82" "CHER", "RELEASE"},
    {"Retirer les menottes", "Take the handcuffs off"},
    {"RAPPELER", "RECALL"},
    {"Faire venir votre voiture", "Have your car brought to you"},
    {"VERROU", "LOCK"},
    {"Verrouiller / d\xC3\xA9verrouiller", "Lock / unlock"},
    {"GYROPHARES", "LIGHTS"},
    {"Feux seuls", "Lights only"},
    {"SIR\xC3\x88NE", "SIREN"},
    {"Feux et sir\xC3\xA8ne", "Lights and siren"},
    {"NOUVELLE VOITURE", "NEW CAR"},
    {"Remplacer une voiture perdue", "Replace a lost car"},
    {"PRIORIT\xC3\x89", "PRIORITY"},
    {"Les voitures se rangent devant la sir\xC3\xA8ne", "Cars pull aside for the siren"},
    {"UNIT\xC3\x89", "UNIT"},
    {"Poser une voiture de police en travers", "Park a police car across the road"},
    {"C\xC3\x94NES", "CONES"},
    {"Trois c\xC3\xB4nes devant vous", "Three cones in front of you"},
    {"BARRI\xC3\x88RE", "BARRIER"},
    {"Une barri\xC3\xA8re devant vous", "A barrier in front of you"},
    {"HERSE", "SPIKE STRIP"},
    {"Cr\xC3\xA8ve les pneus", "Bursts the tyres"},
    {"RETIRER", "REMOVE"},
    {"Retirer le dernier \xC3\xA9l\xC3\xA9ment", "Remove the last item"},
    {"LEVER", "CLEAR"},
    {"Tout retirer", "Remove everything"},
    {"STOP", "STOP"},
    {"Arr\xC3\xAAter les voitures autour de vous", "Stop the cars around you"},
    {"CIRCULEZ", "MOVE ALONG"},
    {"Tout le monde repart", "Everyone drives off"},
    {"UN PAR UN", "ONE BY ONE"},
    {"Laisser passer une seule voiture", "Let a single car through"},
    {"PATROUILLE", "PATROL"},
    {"Une patrouille vous rejoint", "A patrol joins you"},
    {"AMBULANCE", "AMBULANCE"},
    {"Pour un bless\xC3\xA9 pr\xC3\xA8s de vous", "For a casualty near you"},
    {"ANNULER", "CANCEL"},
    {"Annuler le transport", "Cancel the transport"},
    {"911", "911"},
    {"Signaler un suspect au central", "Report a suspect to dispatch"},
    {"POLICE", "POLICE"},
    {"CONTR\xC3\x94LE PI\xC3\x89TON", "PEDESTRIAN CHECK"},
    {"CONTR\xC3\x94LE ROUTIER", "TRAFFIC STOP"},
    {"ARRESTATION", "ARREST"},
    {"Personne ni v\xC3\xA9hicule devant vous", "No person or vehicle in front of you"},
    {"Syst\xC3\xA8me justice coup\xC3\xA9", "Justice system switched off"},
    {"Indisponible", "Unavailable"},
    {"EN SERVICE %02d:%02d", "ON DUTY %02d:%02d"},
    {"Contr\xC3\xB4le routier en cours", "Traffic stop in progress"},
    {"Contr\xC3\xB4le en cours", "Check in progress"},
    {"Garde \xC3\xA0 vue : %d", "In custody: %d"},
    {"Barrage : %d unit\xC3\xA9(s)", "Roadblock: %d unit(s)"},
    {"Suspect recherch\xC3\xA9 \xC3\xA0 proximit\xC3\xA9", "Wanted suspect nearby"},
    {"Disponible", "Available"},
    {"Attention : vous \xC3\xAAtes recherch\xC3\xA9 malgr\xC3\xA9 l'uniforme", "Warning: you are wanted despite the uniform"},
    {"Recrue", "Rookie"},
    {"Agent", "Officer"},
    {"Agent de 1re classe", "Officer first class"},
    {"Brigadier", "Corporal"},
    {"Sergent", "Sergeant"},
    {"Lieutenant", "Lieutenant"},
    {"Capitaine", "Captain"},
    {"Commandant", "Commander"},
    {"Sujet \xC3\xA0 %.0f m", "Subject at %.0f m"},
    {"Aucun sujet", "No subject"},
    {"Fl\xC3\xA8" "ches ou stick droit : choisir   Entr\xC3\xA9" "e / Croix : valider   \xC3\x89" "chap / Rond : retour", "Arrows or right stick: choose   Enter / Cross: confirm   Esc / Circle: back"},
    {"%s  -  %d $  -  %d amende(s)  -  %d arrestation(s)", "%s  -  $%d  -  %d fine(s)  -  %d arrest(s)"},
    {"PROFIL DE CARRI\xC3\x88RE", "CAREER PROFILE"},
    {"Grade : %s", "Rank: %s"},
    {"Points : %d (prochain grade \xC3\xA0 %d)", "Points: %d (next rank at %d)"},
    {"Points : %d (grade maximal)", "Points: %d (top rank)"},
    {"Services : %d", "Shifts: %d"},
    {"Arrestations : %d", "Arrests: %d"},
    {"Amendes : %d", "Fines: %d"},
    {"Argent des amendes : %d $", "Money from fines: $%d"},
    {"Contr\xC3\xB4les ce service : %d", "Checks this shift: %d"},
    {"\xC3\x80 verser en fin de service : %d $", "To be paid at end of duty: $%d"},
*/
