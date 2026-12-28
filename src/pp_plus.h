// =====================================================================================================================
// ---- POLICE PATROUILLE : module PLUS (pl) ---------------------------------------------------------------------------
// (27/12) Quatre ajouts choisis par le joueur apres la lecture du mod Leonida Dispatch (GPL-3.0). Rien n'en est copie :
// seules les idees sont reprises et reecrites ici avec les fonctions du mod.
//   1. Trafic qui se range : gyrophares allumes, les voitures devant vous, dans votre sens, se rangent a droite et
//      repartent quand vous etes passe. [policier] trafic_se_range=0 coupe. Jamais la police, un suspect, une mission.
//   2. Personnalite et stress : chaque personne controlee a une attitude et un stress qui monte (sirene, arme sortie,
//      course vers elle, culpabilite) ou redescend (approche calme). Signe avant-coureur, puis fuite ou attaque.
//   3. Arme pointee : viser un passant une seconde lui fait lever les mains, ou il vous defie, selon son attitude.
//   4. Coequipier : un agent vous suit, monte a cote de vous, et se bat contre les suspects etoiles pres de vous.
// Cles d'essai : pl_range, pl_coequipier. Journal : "trafic range :", "attitude :", "stress :", "arme pointee :", "coequipier :".
// =====================================================================================================================

// ---- 1. trafic qui se range -----------------------------------------------------------------------------------------
struct PlRange { Vehicle v; Ped c; ULONGLONG t; };
std::vector<PlRange> g_plRanges;
void plTraficRendre(const char* pourquoi) {
    if (g_plRanges.empty()) return;
    for (const PlRange& r : g_plRanges)
        if (pcExiste(r.v) && vivant(r.c) && pcAutoDe(r.c) == r.v && !occupe(r.c) && !pcSujetEst(r.c) && !caIvreEst(r.c)) pcRepartir(r.c, r.v);
    logf("trafic range : %d voiture(s) rendue(s) au jeu (%s)", static_cast<int>(g_plRanges.size()), pourquoi);
    g_plRanges.clear();
}
void plTrafic(ULONGLONG t) {
    static ULONGLONG passeT = 0;
    if (t - passeT < 300) return;
    passeT = t;
    if (!GetPrivateProfileIntW(L"policier", L"trafic_se_range", 1, g_ini.c_str()) || essai(L"pl_range") < 0) { plTraficRendre("fonction coupee"); return; }
    const Ped moi = pcMoi();
    const Vehicle v = vivant(moi) ? pcAutoDe(moi) : Vehicle{};
    if (!pcExiste(v) || !(pcSiege(v, -1) == moi) || !pcSireneAllumee(v)) { plTraficRendre("gyrophares eteints ou policier a pied"); return; }
    const Vector3 ici = ouEst(v), av = ENTITY::GET_ENTITY_FORWARD_VECTOR(v);
    const float vit = pcVitesse(v);
    for (size_t i = g_plRanges.size(); i-- > 0;) {
        const PlRange r = g_plRanges[i];
        if (pcSujetEst(r.c) || caIvreEst(r.c)) {  // (27/12) controlee, ou suivie comme conducteur ivre : elle est oubliee SANS ordre, sinon elle repartait
            g_plRanges.erase(g_plRanges.begin() + static_cast<std::ptrdiff_t>(i));
            continue;
        }
        const bool la = pcExiste(r.v) && vivant(r.c) && pcAutoDe(r.c) == r.v;
        const Vector3 o = la ? ouEst(r.v) : ici;
        const float devant = (o.x - ici.x) * av.x + (o.y - ici.y) * av.y;
        if (la && devant > -8.f && t - r.t < 15000 && !occupe(r.c)) continue;
        if (la && !occupe(r.c)) pcRepartir(r.c, r.v);
        logf("trafic range : voiture rendue au jeu (%s)", !la ? "disparue" : devant <= -8.f ? "vous etes passe" : occupe(r.c) ? "prise par une affaire" : "15 s ecoulees");
        g_plRanges.erase(g_plRanges.begin() + static_cast<std::ptrdiff_t>(i));
    }
    // (27/12 20h45, demande du joueur : "que les vehicules s'ecartent pour les gyrophares aussi") Avec la sirene, le jeu
    // ecarte lui-meme tout le monde ; gyrophares seuls (son coupe), il ne le fait pas : le mod prend alors plus large
    // (la file d'a cote aussi), plus loin et plus de voitures a la fois.
    const bool seuls = g_vsGyro && !g_vsSon;
    const size_t maxi = seuls ? 8 : 4;
    const int parPasse = seuls ? 3 : 2;
    const float coteMax = seuls ? 5.6f : 3.2f;
    if (vit < 4.f || g_plRanges.size() >= maxi) return;
    const float loin = seuls ? std::clamp(30.f + vit * 3.5f, 40.f, 90.f) : std::clamp(20.f + vit * 3.f, 25.f, 70.f);
    static std::vector<Vehicle> pres;
    pcVehiculesPres(ici, loin + 5.f, pres);
    int ordres = 0;
    for (const Vehicle w : pres) {
        if (ordres >= parPasse || g_plRanges.size() >= maxi) break;
        if (!pcExiste(w) || w == v || w == g_pcAuto || pcEstNotre(w) || w == g_pcSujet.veh) continue;
        if (std::any_of(g_plRanges.begin(), g_plRanges.end(), [w](const PlRange& r) { return r.v == w; })) continue;
        const Vector3 o = ouEst(w);
        const float dx = o.x - ici.x, dy = o.y - ici.y;
        const float devant = dx * av.x + dy * av.y, cote = dx * av.y - dy * av.x;
        if (devant < 6.f || devant > loin || fabsf(cote) > coteMax || fabsf(o.z - ici.z) > 4.f) continue;
        const Vector3 aw = ENTITY::GET_ENTITY_FORWARD_VECTOR(w);
        if (aw.x * av.x + aw.y * av.y < 0.6f) continue;  // pas dans votre sens
        const float vw = pcVitesse(w);
        if (vw > vit + 2.f) continue;  // elle va plus vite que vous : elle ne gene pas
        const Ped c = pcSiege(w, -1);
        if (!c.valid() || !vivant(c) || c == moi || PED::IS_PED_A_PLAYER(c) || policier(c) || occupe(c) || pcEstNotre(c) || arEstGarde(c) || caIvreEst(c)) continue;
        if (ENTITY::IS_ENTITY_A_MISSION_ENTITY(w) || ENTITY::IS_ENTITY_A_MISSION_ENTITY(c)) continue;
        const float avance = 10.f + vw * 1.5f;
        const Vector3 but{o.x + aw.x * avance + aw.y * 3.5f, o.y + aw.y * avance - aw.x * 3.5f, o.z};
        essaiDebut(L"pl_range");
        TASK::TASK_VEHICLE_DRIVE_TO_COORD(c, w, but, std::max(vw * 0.6f, 4.f), 0, 0, 786603, 4.f, -1.f);
        essaiFin(L"pl_range");
        g_plRanges.push_back({w, c, t});
        ordres++;
        logf("trafic range : voiture a %.0f m devant vous (%.0f km/h, vous %.0f km/h) : elle se range a droite", static_cast<double>(devant), static_cast<double>(vw * 3.6f), static_cast<double>(vit * 3.6f));
    }
}

// ---- 2. personnalite et stress --------------------------------------------------------------------------------------
enum { PL_POLI = 0, PL_AGACE, PL_PANIQUE, PL_ARROGANT, PL_FATIGUE, PL_BAVARD, PL_IVRE };
const char* const PL_ATTITUDES[] = {"polie", "agac\xC3\xA9" "e", "paniqu\xC3\xA9" "e", "arrogante", "fatigu\xC3\xA9" "e", "bavarde", "ivre"};
int plPersona(Ped e, unsigned verite) {  // stable pour cette personne
    switch (caTypeDe(e)) {  // (27/12) un conducteur intercepte : son attitude decoule de son type
    case CA_T_PEUREUX: return PL_PANIQUE;
    case CA_T_TETE: return PL_ARROGANT;
    case CA_T_IVRE: return PL_IVRE;
    case CA_T_TETU: return PL_AGACE;
    case CA_T_PRO: return PL_POLI;
    default: break;
    }
    if (verite & PC_F_IVRE) return PL_IVRE;
    const unsigned h = hasard(e, e, 141);
    return h < 28 ? PL_POLI : h < 48 ? PL_AGACE : h < 62 ? PL_PANIQUE : h < 76 ? PL_ARROGANT : h < 88 ? PL_FATIGUE : PL_BAVARD;
}
struct PlEsprit { Ped e; int persona = 0; float stress = 0.f, base = 0.f, limite = 1000.f; bool lourd = false, signe = false; ULONGLONG t = 0; };
PlEsprit g_plEsprit;
float plStress() { return g_plEsprit.e.valid() ? g_plEsprit.stress : 0.f; }
void ptEnFuite(Ped e, const char* motif);
void plEsprit(ULONGLONG t) {
    if (!GetPrivateProfileIntW(L"policier", L"stress", 1, g_ini.c_str())) return;
    const Ped e = g_pcSujet.ped;
    const Ped moi = pcMoi();
    if (g_pcSujet.tenu == PC_T_LIBRE || !e.valid() || !vivant(e) || g_pcSujet.menotte || arEstGarde(e)) { g_plEsprit = PlEsprit{}; return; }
    PlEsprit& s = g_plEsprit;
    if (!(s.e == e)) {
        s = PlEsprit{};
        const unsigned verite = pcVerite(e, g_pcSujet.veh);
        s.e = e, s.persona = plPersona(e, verite), s.t = t;
        s.lourd = (verite & (PC_F_ARME | PC_F_MANDAT | PC_F_VOLE | PC_F_DROGUE)) != 0;
        static const float BASES[] = {8.f, 25.f, 45.f, 20.f, 10.f, 15.f, 30.f};
        s.base = BASES[s.persona] + (s.lourd ? 20.f : 0.f);
        s.stress = s.base;
        s.limite = s.lourd ? 70.f + static_cast<float>(hasard(e, e, 142) % 25) : s.persona == PL_PANIQUE ? 96.f : 1000.f;
        if (const int type = caTypeDe(e); type == CA_T_PEUREUX || type == CA_T_PRO) s.limite = 1000.f;  // un peureux obeit, un pro ne se trahit pas
        logf("attitude : %s est %s, stress de depart %.0f, limite %.0f%s", nom(e), PL_ATTITUDES[s.persona], static_cast<double>(s.stress), static_cast<double>(s.limite), s.lourd ? ", a quelque chose a se reprocher" : "");
        direNom("La personne semble %s", T(PL_ATTITUDES[s.persona]));
        switch (s.persona) {
        case PL_POLI: pcVoix(e, {"greet_friendly", "whats_up", "can_i_help_you"}); break;
        case PL_AGACE: pcVoix(e, {"whats_your_problem", "what_the_hell", "had_enough"}); break;
        case PL_ARROGANT: pcVoix(e, {"generic_not_impressed", "insult_response_dismissive", "whatever"}); break;
        default: break;
        }
        return;
    }
    if (t - s.t < 500) return;
    const float dt = static_cast<float>(t - s.t) / 1000.f;
    s.t = t;
    if (g_arRendu == e) return;  // il a les mains en l'air : fige
    const float d = dist(ouEst(e), ouEst(moi));
    float monte = 0.f;
    if (pcExiste(g_pcAuto) && pcSireneAllumee(g_pcAuto) && dist(ouEst(g_pcAuto), ouEst(e)) < 40.f) monte += 1.f;
    const bool arme = !pcEnAuto(moi) && WEAPON::IS_PED_ARMED(moi, 6) != FALSE;
    if (arme) monte += 1.5f;
    if (arme && pcVise() == e) monte += 4.f;
    if (d < 6.f && ENTITY::GET_ENTITY_SPEED(moi) > 3.f) monte += 2.f;
    if (s.lourd) monte += 1.2f;
    if (monte <= (s.lourd ? 1.2f : 0.f) && d < 8.f) monte -= 2.5f;  // approche calme
    if (monte > 0.f) monte *= s.persona == PL_PANIQUE ? 1.5f : s.persona == PL_POLI || s.persona == PL_FATIGUE ? 0.7f : 1.f;
    s.stress = std::clamp(s.stress + monte * dt, s.base * 0.5f, 100.f);
    if (!s.signe && s.limite < 500.f && s.stress >= s.limite * 0.75f) {
        s.signe = true;
        const bool porte = (pcVerite(e, g_pcSujet.veh) & PC_F_ARME) != 0;
        logf("stress : %s a %.0f sur %.0f : signe avant-coureur", nom(e), static_cast<double>(s.stress), static_cast<double>(s.limite));
        pcBandeauDire(4000, PC_JAUNE, porte ? "Sa main glisse vers sa ceinture..." : "Il jette des regards autour de lui...");
        pcVoix(e, {"im_leaving_wary", "just_leave_me", "quit_it"});
    }
    if (s.stress < s.limite) return;
    if (g_pcSujet.tenu == PC_T_AUTO && (!caTenu() || g_caFuitPied || g_caMotif)) return;  // (27/12) il se range encore, ou il descend deja
    const bool attaque = (pcVerite(e, g_pcSujet.veh) & PC_F_ARME) != 0 && hasard(e, e, 143) < 55;
    logf("stress : %s craque a %.0f (limite %.0f) : %s", nom(e), static_cast<double>(s.stress), static_cast<double>(s.limite), attaque ? "il attaque" : "il s'enfuit");
    if (g_pcSujet.tenu == PC_T_AUTO) {  // (27/12) assis, il descend d'abord : l'ordre de combat ou de fuite a pied vient ensuite
        s.limite = 1000.f;  // une seule fois ; remis a zero quand le sujet est lache
        caCraquer(attaque, t);
        return;
    }
    g_plEsprit = PlEsprit{};
    if (attaque) {
        pcParole(2000, "Attention, il sort une arme !");
        ptBraquage(e, "braquage d'un policier");
    } else {
        pcParole(2000, "Il prend la fuite !");
        ptEnFuite(e, "refus d'obtemp\xC3\xA9rer");
    }
}

// ---- 3. arme pointee ------------------------------------------------------------------------------------------------
void plArmePointee(ULONGLONG t) {
    static ULONGLONG passeT = 0, viseT = 0;
    static Ped vise{};
    static std::vector<std::pair<Ped, ULONGLONG>> faits;
    if (t - passeT < 250) return;
    passeT = t;
    if (!GetPrivateProfileIntW(L"policier", L"arme_pointee", 1, g_ini.c_str())) return;
    const Ped moi = pcMoi();
    if (!vivant(moi) || pcEnAuto(moi) || WEAPON::IS_PED_ARMED(moi, 6) == FALSE) { vise = Ped{}; return; }
    const Entity c = pcVise();
    if (!c.valid() || !pcEstPed(c)) { vise = Ped{}; return; }
    const Ped e = c;
    if (!(e == vise)) { vise = e, viseT = t; return; }
    if (t - viseT < 1000) return;
    faits.erase(std::remove_if(faits.begin(), faits.end(), [t](const auto& f) { return t >= f.second; }), faits.end());
    if (std::any_of(faits.begin(), faits.end(), [e](const auto& f) { return f.first == e; })) return;
    if (!pcAdmis(e, moi) || pcEnAuto(e) || arEstGarde(e) || g_arRendu == e || pcFautifDe(e) != 0) return;  // un suspect : la sommation de la roue
    if (ENTITY::IS_ENTITY_A_MISSION_ENTITY(e) || PED::IS_PED_IN_COMBAT(e, Entity{}) || PED::IS_PED_FLEEING(e) || PED::IS_PED_RAGDOLL(e)) return;
    if (dist(ouEst(e), ouEst(moi)) > 25.f) return;
    faits.emplace_back(e, t + 20000);
    const unsigned verite = pcVerite(e, Vehicle{});
    const int persona = plPersona(e, verite);
    static const int OBEIT[] = {90, 70, 85, 45, 80, 80, 55};
    const bool lourd = (verite & (PC_F_ARME | PC_F_MANDAT | PC_F_VOLE | PC_F_DROGUE)) != 0;
    const int chance = OBEIT[persona] - (lourd ? 25 : 0);
    const int tirage = static_cast<int>(hasard(e, e, 144));
    pcParole(2000, "Police ! Montrez vos mains !");
    if (tirage < chance) {
        logf("arme pointee : %s (%s) : chance %d, tirage %d : mains en l'air", nom(e), PL_ATTITUDES[persona], chance, tirage);
        arRenduDebut(e, t);
        pcDire("Il l\xC3\xA8ve les mains");
        return;
    }
    const bool tenuPieton = g_pcSujet.tenu == PC_T_PIETON && g_pcSujet.ped == e;
    const bool tenuAuto = g_pcSujet.tenu == PC_T_AUTO && g_pcSujet.ped == e;
    if (lourd && (verite & PC_F_ARME)) {
        logf("arme pointee : %s (%s) : chance %d, tirage %d : il sort une arme", nom(e), PL_ATTITUDES[persona], chance, tirage);
        pcBandeauDire(4000, PC_ROUGE, "Il sort une arme !");
        if (tenuAuto) caBraquage("port d'arme", false);
        else if (tenuPieton) ptBraquage(e, "braquage d'un policier");
        else pcBraquer(e, "braquage d'un policier");
    } else if (persona == PL_PANIQUE || lourd) {
        logf("arme pointee : %s (%s) : chance %d, tirage %d : il s'enfuit", nom(e), PL_ATTITUDES[persona], chance, tirage);
        if (tenuAuto) caFuiteAPied("refus d'obtemp\xC3\xA9rer");
        else if (tenuPieton) ptEnFuite(e, "refus d'obtemp\xC3\xA9rer");
        else pcFuir(e, "refus d'obtemp\xC3\xA9rer");
    } else {
        logf("arme pointee : %s (%s) : chance %d, tirage %d : il vous defie", nom(e), PL_ATTITUDES[persona], chance, tirage);
        pcDire("Il ne bouge pas et vous d\xC3\xA9" "fie");
        pcVoix(e, {"whats_your_problem", "what_the_hell", "generic_not_impressed"});
    }
}

// ---- 4. coequipier --------------------------------------------------------------------------------------------------
struct PlCoeq { Ped e; bool cree = false; int etat = 0; ULONGLONG ordreT = 0, loinT = 0, monteT = 0; Ped cible; };  // etat 1 suit, 2 monte, 3 combat
PlCoeq g_plCoeq;
bool plEstCoequipier(Ped e) { return g_plCoeq.e.valid() && g_plCoeq.e == e; }
void plCoeqFin(const char* pourquoi, bool dire) {
    if (!g_plCoeq.e.valid()) return;
    const Ped e = g_plCoeq.e;
    logf("coequipier : %s : fin (%s)", pcExiste(e) ? nom(e) : "disparu", pourquoi);
    if (vivant(e)) {
        bloquer(e, false);
        if (pcEnAuto(e)) TASK::TASK_LEAVE_VEHICLE(e, PED::GET_VEHICLE_PED_IS_USING(e, FALSE), 0, Entity{}, 0, 0);
        else pcLiberer(e);
    }
    pcOublier(e);
    g_plCoeq = PlCoeq{};
    if (dire) pcDire("Votre co\xC3\xA9quipier reprend sa patrouille");
}
bool plCoeqAppeler(ULONGLONG t) {
    if (essai(L"pl_coequipier") < 0) { pcDire("Co\xC3\xA9quipier indisponible"); return false; }
    const Ped moi = pcMoi();
    const Vector3 ici = ouEst(moi);
    Ped choisi{};
    float mieux = 35.f;
    static Entity tous[1024];
    const int n = std::min(worldGetAll(VH_WORLD_PEDS, tous, 1024), 1024);
    for (int i = 0; i < n; i++) {
        const Ped p = tous[i];
        if (!p.valid() || p == moi || !vivant(p) || !policier(p) || pcEnAuto(p) || pcEstNotre(p)) continue;
        if (PED::IS_PED_IN_COMBAT(p, Entity{}) || ENTITY::IS_ENTITY_A_MISSION_ENTITY(p)) continue;
        const float d = dist(ouEst(p), ici);
        if (d < mieux) mieux = d, choisi = p;
    }
    bool cree = false;
    essaiDebut(L"pl_coequipier");
    if (!choisi.valid()) {
        const Vector3 av = ENTITY::GET_ENTITY_FORWARD_VECTOR(moi);
        Vector3 q{ici.x - av.x * 2.5f + av.y * 1.5f, ici.y - av.y * 2.5f - av.x * 1.5f, ici.z + 0.5f};
        const uint64_t k = cleDe(POLICE[pcHomme(moi) ? 1 : 0]);  // l'autre genre que vous
        if (k && spawnPed(k, q, capDeg(moi), &choisi)) cree = true;
    }
    if (choisi.valid()) {
        pcNoter(choisi);
        pcPrendre(choisi);
        if (!WEAPON::IS_PED_ARMED(choisi, 6)) giveWeapon(choisi, ARME_PISTOLET);
        bloquer(choisi, true);
    }
    essaiFin(L"pl_coequipier");
    if (!choisi.valid()) { logf("coequipier : aucun agent a moins de 35 m et creation refusee par le jeu"); pcDire("Aucun agent disponible"); return false; }
    g_plCoeq = PlCoeq{};
    g_plCoeq.e = choisi, g_plCoeq.cree = cree, g_plCoeq.etat = 1;
    logf("coequipier : %s %s", nom(choisi), cree ? "arrive (cree par le mod)" : "vous rejoint (agent du jeu)");
    pcParole(2500, "Central, je prends un co\xC3\xA9quipier");
    pcDire("Un co\xC3\xA9quipier vous accompagne");
    (void)t;
    return true;
}
void plCoeq(ULONGLONG t) {
    static ULONGLONG passeT = 0;
    PlCoeq& q = g_plCoeq;
    if (!q.e.valid() || t - passeT < 500) return;
    passeT = t;
    const Ped e = q.e;
    const Ped moi = pcMoi();
    if (!vivant(e)) {
        logf("coequipier : a terre");
        pcOublier(e);
        g_plCoeq = PlCoeq{};
        pcBandeauDire(5000, PC_ROUGE, "Votre co\xC3\xA9quipier est \xC3\xA0 terre !");
        return;
    }
    const Vector3 ici = ouEst(moi), la = ouEst(e);
    const float d = dist(ici, la);
    // un suspect etoile pres de vous : il se bat
    Ped cible{};
    float mieux = 45.f;
    for (const Fautif& f : g_fautifs) {
        if (!f.e.valid() || !vivant(f.e) || std::max(f.niveau, f.jeu) < 1 || arEstGarde(f.e) || g_arRendu == f.e) continue;
        const float df = dist(ouEst(f.e), ici);
        if (df < mieux) mieux = df, cible = f.e;
    }
    if (cible.valid()) {
        if (pcEnAuto(e)) {
            if (t - q.ordreT > 3000) q.ordreT = t, TASK::TASK_LEAVE_VEHICLE(e, PED::GET_VEHICLE_PED_IS_USING(e, FALSE), 0, Entity{}, 0, 0);
            return;
        }
        if (q.etat != 3 || !(q.cible == cible) || t - q.ordreT > 8000) {
            if (q.etat != 3 || !(q.cible == cible)) logf("coequipier : engage %s a %.0f m de vous", nom(cible), static_cast<double>(mieux));
            q.etat = 3, q.cible = cible, q.ordreT = t;
            bloquer(e, false);
            TASK::CLEAR_PED_TASKS(e, TRUE, FALSE);
            TASK::TASK_COMBAT_PED(e, cible, 0, 16, 0, 0);
        }
        return;
    }
    if (q.etat == 3) {
        logf("coequipier : plus de suspect, il revient");
        q.etat = 1, q.cible = Ped{}, q.ordreT = 0;
        TASK::CLEAR_PED_TASKS(e, TRUE, FALSE);
        bloquer(e, true);
    }
    const Vehicle w = pcAutoDe(moi);
    if (pcExiste(w)) {  // vous roulez : il monte a cote de vous
        if (pcAutoDe(e) == w) { q.etat = 2, q.loinT = 0; return; }
        if (q.etat != 2 || t - q.ordreT > 8000) {
            if (q.etat != 2) q.monteT = t;
            q.etat = 2, q.ordreT = t;
            const Ped passager = pcSiege(w, 0);
            if (passager.valid() && !(passager == e)) { if (t - q.loinT > 20000) q.loinT = t, pcDire("Pas de place \xC3\xA0 c\xC3\xB4t\xC3\xA9 de vous pour votre co\xC3\xA9quipier"); return; }
            arMonter(e, w, 0);
            logf("coequipier : ordre de monter a cote de vous (a %.0f m)", static_cast<double>(d));
        }
        if (d > 45.f && t - q.monteT > 10000 && !pcSiege(w, 0).valid()) {  // vous etes parti sans lui
            PED::SET_PED_INTO_VEHICLE(e, w, 0);
            logf("coequipier : laisse a %.0f m : pose a cote de vous", static_cast<double>(d));
        }
        return;
    }
    if (pcEnAuto(e)) {  // vous etes a pied : il descend
        if (t - q.ordreT > 3000) q.ordreT = t, q.etat = 1, TASK::TASK_LEAVE_VEHICLE(e, PED::GET_VEHICLE_PED_IS_USING(e, FALSE), 0, Entity{}, 0, 0);
        return;
    }
    q.etat = 1;
    if (d > 4.f && t - q.ordreT > 2000) {
        q.ordreT = t;
        TASK::TASK_GO_TO_ENTITY(e, moi, -1, 2.5f, d > 12.f ? 3.f : 1.5f);
    }
    if (d > 90.f) {
        if (!q.loinT) q.loinT = t;
        else if (t - q.loinT > 20000) plCoeqFin("a plus de 90 m pendant 20 s", true);
    } else q.loinT = 0;
}

// ---- le module --------------------------------------------------------------------------------------------------------
void plTick(ULONGLONG t) {
    plTrafic(t);
    plEsprit(t);
    plArmePointee(t);
    plCoeq(t);
}
void plFin() {
    plTraficRendre("fin de service");
    plCoeqFin("fin de service", false);
    g_plEsprit = PlEsprit{};
}
int plDispo(int code, const char** pourquoi) {
    (void)pourquoi;
    return code == PC_PL_COEQUIPIER ? 1 : 0;
}
bool plAction(int code) {
    if (code != PC_PL_COEQUIPIER) return false;
    if (g_plCoeq.e.valid()) { plCoeqFin("renvoye par le joueur", true); return true; }
    return plCoeqAppeler(GetTickCount64());
}
