// Police Justice : module autonome pour ViceHook (ni ViceMenu, ni Lua, ni aucune autre option).
// La police intervient contre les PNJ armes qui s'en prennent a vous ou qui tirent : signalement par un temoin
// ou un policier, etoiles de 3 a 6 sur le criminel, policiers presents envoyes au combat, renforts police puis SWAT.
// Reglages : menu en jeu (F5, ou L1 + R1 + croix bas), gardes dans PoliceJustice.ini a cote de ce fichier.
#include "natives.h"  // main.h, types.h, nativecaller.h

#include <algorithm>
#include <atomic>
#include <random>
#include <cmath>
#include <cstdio>
#include <cstring>
#include <cstdarg>
#include <ctime>
#include <deque>
#include <iterator>
#include <map>
#include <string>
#include <unordered_map>
#include <vector>

#include "spawnlist.h"  // les noms des modeles de ViceHook (menu/spawnlist.h)

namespace {
HMODULE g_module;

// ---- reglages ------------------------------------------------------------------------------------------------
struct Cfg {
    int actif = 1;     // 0 coupe tout
    int pnj = 1;       // aussi quand un PNJ tire ou s'en prend a un autre PNJ
    int mains = 0;     // aussi pour une attaque sans arme a feu
    int mission = 0;   // aussi contre les personnages de mission
    int ordres = 0;    // (22/12) 0 : la police du jeu agit seule contre un suspect (ni ordre de combat, ni sommation, ni tir du mod) ; 1 : l'ancien fonctionnement
    int dur = 1;       // tir sans sommation
    int temoins = 1;   // il faut un temoin ou un policier
    int etoiles = 1;   // renforts : 0 aucun, 1 oui
    int bareme = 1;    // etoiles des criminels : 1 comme pour le joueur (selon le crime), 0 reglage manuel (depart + 1 par meurtre)
    int depart = 3;    // etoiles donnees au signalement, de 1 a 6 (un tireur en a une de plus)
    int maxi = 6;      // etoiles au plus, de 1 a 6
    int voiture = 1;   // les renforts arrivent en voiture de police, sirene allumee
    int policeJeu = 1; // la police du jeu elle-meme est appelee sur le suspect ; les voitures du mod ne servent plus que de secours
    int realiste = 0;  // retire le 19/12 a la demande : un temoin appelle, l'appel aboutit toujours, le bon suspect est poursuivi
    int ville = 1;     // vie de la ville : enquetes, barrages, ambulance, curieux, patrouilles de quartier
    int crime = 1;     // criminels organises : ils ripostent, se mettent a couvert, appellent des complices
    int radio = 1;     // fil radio de la police a l'ecran
    int gangs = 1;     // braquages de gang : 0 non, 1 rares (toutes les 12 a 16 min), 2 frequents (5 a 7 min)
    int taille = 0;    // taille d'un gang : 0 six, 1 dix, 2 quinze
    int balle = 0;     // tir force : 0 jamais essaye, 1 essai en cours, 2 les balles marchent, -1 elles ont fait planter le jeu
    int horsScripte = 1;   // le systeme se met en pause dans les missions et les zones scriptees (gang, vol de voiture...)
    int defense = 0;       // (23/12, demande du joueur : 0 par defaut, le jeu decide seul de vos etoiles en mode normal) legitime defense : pas d'etoiles pour vous quand vous tirez sur un suspect violent du mod
    int fusillades = 1;    // les fusillades scriptees de rue (des PNJ du jeu qui se tirent dessus) sont signalees
    int coffre = 0;  // (23/12) 0 : la fouille n'ouvre plus le coffre de la voiture controlee (piste du plantage)
    int profilImpose = 1;
    int tuerie = 1;     // (26/12) emeute : la foule rassemblee passe a l'attaque des passants meme sans police (avant : elle se dispersait)
    int patrouille = 1; // (23/12) aucun agent pres du suspect : le policier du jeu le plus proche (700 m) est envoye vers lui
    int rappels = 0;    // (23/12) 0 : plus de rappel ni de repli (chacun remettait les etoiles du suspect a zero)
    int sondes = 0;     // (23/12) 0 : les releves de diagnostic (dossier compare, sonde appel, police seule) ne sont plus faits
    int presence = 1;   // (23/12) votre presence pres du suspect vaut celle d'un policier du jeu : il est signale "repere"
    int leve = 0;       // (23/12) essai de levee d'interdiction en service : n'a rien montre, coupe
    int niveauRenfort = 0;  // (23/12) personne n'est venu : l'intervention du suspect passe au niveau 3 puis 4, ses etoiles ne changent pas  // (23/12) 0 : le profil d'intervention appris sur le joueur n'est plus impose durablement au suspect
    int interPropre = 1;  // (26/12 22:30) le suspect recoit SA propre intervention du jeu (ouverte une fois en son nom, sans temoin), dont le niveau suit ses etoiles : c'est ce que le jeu fait pour le joueur
    int appelInter = 1;  // (23/12) 0 : le mod n'ouvre pas d'intervention du jeu pour un suspect (ses etoiles suffisent), sauf si personne ne vient en 45 s ; 1 : comme avant
    int delaiRecherche = 300;  // secondes sans policier a moins de 40 m avant que le suspect soit considere comme echappe (0 : jamais)
    int vehService = 0;    // (26/12) mode policier : le vehicule de service choisi dans le menu (0 = au hasard), voir AUTOS_SERVICE
    int sireneMuette = 0;  // mode policier : la sirene de votre voiture de service ne s'entend pas (les gyrophares restent)
    int avis = 1;      // tout l'affichage du mod a l'ecran (etoiles, alerte, radio, messages) ; le menu reste
    int langue = 2;    // 0 la langue du jeu, 1 francais, 2 anglais (par defaut), 3 a 12 : voir LANGUES
    int evts = 1;      // (28/12) evenements au hasard (forcene, vol a l'arrache, agression, emeute, conducteur ivre) : 0 aucun
    int nuit = 1;      // la nuit (21 h - 6 h), beaucoup plus de crimes : agressions, forcenes, convois attaques, emeutes
    int scenes = 1;    // emeutes : la nuit, un quartier peut basculer (prise d'otage et convoi retires : plus jamais lances)
    int telephone = 1; // la tuile 911 sur le telephone du jeu
    int lampes = 0;    // lampes des armes la nuit : 0 eteintes (agents et criminels), 1 laissees au jeu
    int surTete = 1;   // les etoiles affichees au-dessus de chaque suspect
    int dossier = 1;   // le dossier de recherche du jeu attache a chaque suspect (essai)
    int frequence = 1;    // (27/12) evenements au hasard : 0 rarement, 1 parfois, 2 souvent
    int arrache = 1;      // vol a l'arrache au hasard
    int fuyardArme = 1;   // un fuyard coince sort parfois arme de sa voiture
    int typesCond = 1;    // types de conducteurs au controle routier
    int ivre = 1;         // un conducteur ivre apparait parfois dans le trafic (en service)
    int ivreZigzag = 1;   // il devie au volant (fonction jamais eprouvee)
} cfg;
// (27/12 22h, demande du joueur : "une barre de reglage pour affiner au mieux le systeme d'etoile") Le calage des etoiles
// et du pointeur : de -100 a +100 ms par pas de 5 (cran 20 = 0). Negatif : la marque est retardee (elle devancait sa
// cible) ; positif : elle est avancee (elle trainait). Regle au menu F5, garde dans [police] calage_etoiles.
int g_calage = 14;  // (28/12) en huitiemes d'image de retard : 14 = 1,75 image
// (27/12 23h, demande du joueur : "mets les voitures de la couleur d'origine ou blanche, car elles sont noires")
// 0 : couleur d'origine (celle de la voiture de police apprise ; blanche si le mod ne la connait pas) ; 1 : toujours blanche.
int g_couleurService = 0;
// (27/12 22h) Phares de nuit de la voiture de service : la methode se choisit au menu F5 ([police] phares_methode).
int g_pharesMethode = 0;  // (22h30) aucune des quatre methodes n'allumait : retirees du menu, plus rien n'est envoye

const float RAYON_POLICE = 150.f;  // distance maximale entre un policier present et le criminel
const float RAYON_SCAN = 120.f;    // au-dela de cette distance de vous, un pieton n'est pas regarde
const ULONGLONG DUREE = 600000;  // (22/12) 10 min, pour laisser les 5 min de recherche se derouler ; avant 5 min. Ancien commentaire :    // les etoiles restent jusqu'a la mort du criminel, sa fuite au loin, ou 5 min
const float PERDU = 250.f;         // au-dela, il est perdu de vue
const ULONGLONG APPEL = 3000;      // temps que met un temoin a prevenir la police
const ULONGLONG RELANCE = 8000;    // delai avant de redonner l'ordre aux policiers presents
const int EFFECTIF[7] = {0, 2, 4, 6, 8, 10, 10};  // regle du 20/12 : une voiture par etoile, cinq voitures au plus (a 6 etoiles aussi)  // avant :  // une voiture de deux agents par etoile (regle le 19/12) ;  // 1 etoile : seulement les policiers deja sur place  // renforts en tout a chaque niveau d'etoiles
const int SWAT_DES = 5;            // a partir de ce niveau, les nouveaux sont du SWAT
const size_t MAX_RENFORTS = 12;    // douze policiers du mod au plus, tous suspects confondus
// (26/12 soir, retour du joueur : "les armes des criminels ont encore des led ou laser actifs, donne des armes classiques
// sans mod dessus") Les armes generiques du jeu ("Pistol", "Shotgun", "Assault Rifle") sortent equipees d'une lampe ou
// d'un laser, et ViceHook n'a aucune fonction pour retirer un accessoire. Le mod donne donc des modeles d'ancienne
// facture : revolver .38 (deja choisi le 23/12 pour la meme raison), fusil de chasse et fusil d'assaut de type ancien.
// [police] armes_classiques=0 remet les armes d'avant. NON VERIFIE a l'ecran : a juger de nuit.
uint32_t ARME_PISTOLET = 0xB0942FB7;  // Hawk & Little .38 (avant : 0x7F0243FE "Pistol")
uint32_t ARME_FUSIL = 0x73C0E6BD;     // Fortune & Son Gorse 425 (avant : 0xE33BF980 "Shotgun")
uint32_t ARME_ASSAUT = 0x5DD5E66D;    // Kozlov KZ-59 (avant : 0xA13BCF8E "Assault Rifle")
uint32_t ARME_SMG = 0x63900E61;       // Duke Mustang .357 Revolver (avant : 0x3B209582 Deever Tech DSG SMG)
const char* const POLICE[] = {"s_m_x_vc_policedispatch_00", "s_f_x_vc_policedispatch_00"};
// La voiture de patrouille du jeu ("lowline") et son habillage police, releves en jeu (version 1.0.2.1) : valeurs de depart
// pour une installation neuve, sinon les renforts arrivent en fourgon tant qu'aucune voiture de police du jeu n'a ete vue.
const wchar_t* const AUTO_POLICE_DEFAUT = L"E72C86983FEF4C16";
const wchar_t* const PIECES_POLICE_DEFAUT =
    L"964A9DD9,F3228B66,A7CE58B6,17B64888,D0998730,A8B17BE4,FD9BDB81,5497BF7D,8B1EA617,DC4AC3FF,4FD248B1,FA62E35F,3BB5C845,C59A03AB,C90F0651,18B078D1,"
    L"8C8BC67F,A47C7007,ECC1B775,B2EA0686,9DA9221A,D68406E6,B980334C,84D34F89,ABAFCCFF,86DC1A2A,0D4B6F95,547568B0,8F6C99F0,A86B1720,B0CE883C,3A5E7F0C,"
    L"F1CF0D89,2954C7E7,F99325A2,42F9FBFD,0AA235CB,F3DD47EF,B652A0BB,81C0C69B,A63D93E7,7062DED2,D8F61C7F,683F9392,FDC9D78A,1C06D296,D2A86560,CBA0E700,"
    L"77F205B7,39C92275,DC70043B,FDDE2F44,670F8D4C,4B253772,5DBE22D4,6E48E7FB,99F16C5D,68BC3B8F,0EAC3BE5,0180C1FB,9F2C2BE3,CC3B7D09,3DC7F07D,FB76CEB1,"
    L"6FDFBF3F,F33FD98E,07446F7B,BE2AB100,5EFDCEED,C3A8A3FB,F124D5AA,3FEE5791,F25D3737,B72C8297,2E64F7B5,012658DF,9C603D28,DB9EB53A,2C6F452A,CDD72D77,"
    L"FD852EDB,172CC303,F95B2EB3,AACCE8A4,5B57D780,C387ADFC,4F1B49CC,E07E9B46,B8A8476E,BC61F4C6,E3CE7611,02D41A6B,708876EB,FC702453,67D53B08,6EA87D37,"
    L"21D5A89C,FB581211,46564C08,82A28E34,80DEA2CE,24D289D8,79BD3C46,9DBF0777,80A306CF,785D7AF9,78A686BB,B5B05FD4,19E54102,2A99048E,BCF151CD,674D1AA8,"
    L"89F88AB3,5ECF4C3F,1771567A,13DFA405,4B52FC69,09AD1256,2798DA69,05F50F71,7F8F4E97,56544852,5AA7D621,B3EE1D37,FB5C0871,74151025,5131CA5F,866734BD,"
    L"951D9C0C,3D6B5B2B,DE6C6DB6,83F17461,19F49B7B,876F6D18,C7962957,3A402C7E,1A0723F2,B2BFA7A8,232BE68A,B4172A23,7D06B144,9CCD770E,A20F4FC3,BAE6A806,"
    L"E98F6CA0,454727A6,5D95D924,02BEEEEE,2A49069D,1DF59FB1,5603AC09,56DFECD0,96FBDCF0,9A013C8B,8270757B,C9D4B663,6CD224D5,9D6D6B4C,BBDE1E93,9AEAD1E9,";
uint64_t g_autoPolice;   // le modele des voitures de patrouille du jeu, appris en regardant ses policiers en voiture
ULONGLONG g_autoPoliceT;
// Toutes les voitures de police connues (modele + habillage) : celle integree au mod, puis celles apprises en regardant les
// policiers du jeu (Stanier, Buffalo, Gauntlet, Tempesta...). Chaque voiture envoyee est tiree au sort parmi elles.
struct AutoPolice { uint64_t modele = 0; std::vector<uint32_t> pieces; };
// (26/12 soir, demande du joueur : "mets la moto en rouge donc non dispo, quand je monterai dessus elle apprendra")
// L'habillage appris de la moto de police (97 pieces) la cree incomplete. Il est tenu pour A REFAIRE : la moto n'est ni
// proposee ni tiree au sort, et elle est reapprise, a la meme place du fichier, des que vous montez sur une moto de police
// du jeu ou qu'un policier du jeu en conduit une. [police] moto_reapprise=1 est alors ecrit.
const uint64_t MOTO_POLICE = 0x9E726DFFC8D22DECull;
bool g_motoARefaire = false;
bool aRefaire(uint64_t m) { return m == MOTO_POLICE && g_motoARefaire; }
std::vector<AutoPolice> g_autosPolice;
const size_t AUTOS_POLICE_MAX = 20;  // (26/12) 8 -> 20 : pour apprendre tous les vehicules du choix de service
std::vector<uint32_t> g_piecesPolice;  // l'habillage de cette voiture : dans ce jeu, une voiture de police est un modele civil avec ses pieces
const char* const FOURGON = "riot";
const char* const SECOURISTES[] = {"s_m_x_aa_emt_00", "s_f_x_aa_emt_00"};
const char* const PHOTOGRAPHE = "s_m_x_aa_photographer_00";
const char* const AMBULANCE = "ambulance";
const char* const POMPIERS[] = {"s_m_x_lc_firefighteruniform_00", "s_f_x_lc_firefighteruniform_00"};
const char* const CAMION_POMPIERS = "firetruk2";
// Scenarios du jeu (menu/scenariolist.h de ViceHook), lances comme le fait ViceMenu.
const uint32_t SC_GUET = 0x68299154;  // "stand cellphone gangvibe"
const char* const INDICES = "prop_am_police_evidencemarkers_01a";
const uint32_t SC_TELEPHONE = 0xA98783F1, SC_FILME = 0xF7356024, SC_FILME_HAUT = 0x8DCC66AD, SC_PHOTO = 0x7A36875A;
const char* const SWAT[] = {"s_m_x_aa_armoredswat_00", "s_m_x_aa_lightarmoredswat_00"};

// (28/12, demande du joueur : "ameliorer le mod pour qu'il ne fasse pas de micro-lag ; supprimer tout ce qui est ecriture
// du mod dans un fichier journal") MESURES de la partie de 22h38 : 679 lignes ecrites en 7 minutes (100 par minute), et le
// fichier de reglages RELU SUR LE DISQUE a chaque passage par une vingtaine de fonctions (GetPrivateProfileIntW ouvre et
// relit le fichier a chaque appel). Maintenant :
//   - le journal est COUPE ([police] journal=1 le remet, pour chercher une panne) : plus aucune ecriture, et les releves
//     qui ne servaient qu'au journal (trafic, vitesses, fiches et listes de pieces, photos) ne sont plus calcules ;
//   - chaque reglage est lu UNE fois puis garde en memoire (une ecriture du mod efface seulement la valeur ecrite) ;
//   - une traduction deja trouvee est retrouvee par son adresse, sans reparcourir les 722 textes.
bool g_journal = false;
SRWLOCK g_iniVerrou = SRWLOCK_INIT;
std::unordered_map<std::wstring, int> g_iniMemoire;
std::wstring g_iniFichier;  // le fichier de reglages (le meme que g_ini, connu avant lui)
int iniLu(const wchar_t* section, const wchar_t* cle, int defaut, const wchar_t* fichier) {
    if (!section || !cle) return (GetPrivateProfileIntW)(section, cle, defaut, fichier);
    std::wstring k = section;
    k += L'|', k += cle;
    AcquireSRWLockShared(&g_iniVerrou);
    const auto it = g_iniMemoire.find(k);
    const bool la = it != g_iniMemoire.end();
    const int v = la ? it->second : 0;
    ReleaseSRWLockShared(&g_iniVerrou);
    if (la) return v == INT_MIN ? defaut : v;
    // INT_MIN : la cle est absente du fichier (deux lectures avec deux valeurs de repli differentes le disent)
    const int a = static_cast<int>((GetPrivateProfileIntW)(section, cle, INT_MIN + 7, fichier));
    const int lu = a == INT_MIN + 7 && static_cast<int>((GetPrivateProfileIntW)(section, cle, INT_MIN + 9, fichier)) == INT_MIN + 9 ? INT_MIN : a;
    AcquireSRWLockExclusive(&g_iniVerrou);
    g_iniMemoire[k] = lu;
    ReleaseSRWLockExclusive(&g_iniVerrou);
    return lu == INT_MIN ? defaut : lu;
}
void iniOublier(const wchar_t* section, const wchar_t* cle) {
    AcquireSRWLockExclusive(&g_iniVerrou);
    if (!section || !cle) g_iniMemoire.clear();
    else {
        std::wstring k = section;
        k += L'|', k += cle;
        g_iniMemoire.erase(k);
    }
    ReleaseSRWLockExclusive(&g_iniVerrou);
}
BOOL iniEcrit(const wchar_t* section, const wchar_t* cle, const wchar_t* valeur, const wchar_t* fichier) {
    if (section) iniOublier(section, cle);  // (section nulle : simple demande de vidage du tampon de Windows)
    return (WritePrivateProfileStringW)(section, cle, valeur, fichier);
}
#define GetPrivateProfileIntW(section, cle, defaut, fichier) iniLu(section, cle, defaut, fichier)
#define WritePrivateProfileStringW(section, cle, valeur, fichier) iniEcrit(section, cle, valeur, fichier)

void logf(const char* fmt, ...) {
    if (!g_journal) return;
    char b[512];
    va_list a;
    va_start(a, fmt);
    const int n = snprintf(b, sizeof(b), "PoliceJustice: ");
    vsnprintf(b + n, sizeof(b) - n, fmt, a);
    va_end(a);
    logLine(b);
}

std::wstring g_ini;
// (29/12, demande du joueur : "une sauvegarde speciale dans un fichier cree automatiquement, pour que les gens puissent
// installer les mises a jour sans perdre leur carriere") La carriere (XP, compteurs, armes choisies, somme a verser)
// n'est plus dans le fichier de reglages : elle est dans PolicePatrouille.sauvegarde.ini, a cote, section [carriere],
// cree par le mod au premier lancement et JAMAIS fourni dans l'archive. Une mise a jour peut donc remplacer
// PolicePatrouille.asi et PolicePatrouille.ini sans y toucher. Au premier lancement, une carriere deja presente dans
// [policier] de l'ancien fichier de reglages y est reprise, puis retiree de l'ancien fichier.
std::wstring g_car;
void carriereFichier() {
    g_car = g_ini.substr(0, g_ini.find_last_of(L'.')) + L".sauvegarde.ini";
    if (GetFileAttributesW(g_car.c_str()) != INVALID_FILE_ATTRIBUTES) return;
    if (FILE* f = _wfopen(g_car.c_str(), L"wb")) {
        fputs("; Police Patrol : votre carriere / your career. Ne pas supprimer : gardez ce fichier lors d'une mise a jour.\r\n"
              "; Keep this file when you update the mod.\r\n[carriere]\r\n", f);
        fclose(f);
    }
    static const wchar_t* const CLES[] = {L"xp", L"services", L"amendes", L"argent", L"arrestations", L"neutralises", L"armes", L"a_verser"};
    int reprises = 0;
    for (const wchar_t* k : CLES) {
        wchar_t b[1200];
        if (!(GetPrivateProfileStringW)(L"policier", k, L"", b, 1200, g_ini.c_str())) continue;
        (WritePrivateProfileStringW)(L"carriere", k, b, g_car.c_str());
        (WritePrivateProfileStringW)(L"policier", k, nullptr, g_ini.c_str());
        reprises++;
    }
    logf("carriere : fichier de sauvegarde cree, %d valeur(s) reprise(s) de l'ancien fichier de reglages", reprises);
}
void lireReglages() {
    wchar_t p[MAX_PATH];
    GetModuleFileNameW(g_module, p, MAX_PATH);
    std::wstring& ini = g_ini;
    ini = p;
    ini = ini.substr(0, ini.find_last_of(L'.')) + L".ini";
    iniOublier(nullptr, nullptr);  // relecture complete : tout est relu une fois
    g_journal = (GetPrivateProfileIntW)(L"police", L"journal", 0, ini.c_str()) != 0;
    if (GetFileAttributesW(ini.c_str()) != INVALID_FILE_ATTRIBUTES || g_car.empty()) carriereFichier();
    if (GetFileAttributesW(ini.c_str()) == INVALID_FILE_ATTRIBUTES) {
        if (FILE* f = _wfopen(ini.c_str(), L"wb")) {
            fputs("; Police Justice : 1 = oui, 0 = non. En jeu : F5, ou L1 + R1 + croix bas.\r\n[police]\r\n"
                  "actif=1      ; 0 coupe tout\r\n"
                  "pnj=1        ; aussi quand un PNJ tire ou s'en prend a un autre PNJ\r\n"
                  "mains=0      ; aussi pour une attaque sans arme a feu\r\n"
                  "mission=0    ; aussi contre les personnages de mission\r\n"
                  "dur=1        ; tir sans sommation\r\n"
                  "temoins=1    ; il faut un temoin ou un policier pour que le crime soit signale\r\n"
                  "etoiles=1    ; renforts : 0 aucun, 1 oui\r\n"
                  "depart=1     ; etoiles au signalement, de 1 a 6 (une de plus par meurtre)\r\n"
                  "maxi=6       ; etoiles au plus, de 1 a 6\r\n"
                  "voiture=1    ; les renforts arrivent en voiture de police\r\n"
                  "police_jeu=1 ; la police du jeu elle-meme est appelee sur le suspect (0 : les voitures du mod)\r\n"
                  "ville=1      ; vie de la ville : enquetes, barrages, ambulance, curieux, patrouilles\r\n"
                  "crime=1      ; criminels organises : riposte, couvert, complices qui viennent les aider\r\n"
                  "radio=1      ; fil radio de la police a l'ecran\r\n"
                  "frequence_evenements=1 ; evenements au hasard (forcene, vol a l'arrache, agression, emeute, conducteurs) : 0 rarement, 1 parfois, 2 souvent\r\n"
                  "gangs=1      ; forcene : un passant devient fou et tire sur tout le monde, au hasard (voir frequence_evenements)\r\n"
                  "vol_arrache=1       ; un passant arrache le sac d'un autre et s'enfuit en courant, au hasard\r\n"
                  "freinage_fuyards=1  ; un fuyard au volant ralentit devant une voiture au lieu de s'y ecraser\r\n"
                  "fuyard_arme=1       ; un fuyard coince sort parfois arme de sa voiture (0 : il fuit toujours a pied)\r\n"
                  "types_conducteurs=1 ; controle routier : peureux, tete brulee, ivre, tetu, pro (0 : comme avant)\r\n"
                  "conducteur_ivre=1   ; en service, un conducteur ivre apparait parfois dans le trafic\r\n"
                  "ivre_zigzag=1       ; il devie au volant\r\n"
                  "avis=1       ; affichage du mod a l'ecran : etoiles, alerte, radio, messages (le menu reste)\r\n"
                  "langue=2     ; 0 la langue du jeu, 1 francais, 2 anglais\r\n"
                  "nuit=1       ; la nuit (21 h - 6 h), beaucoup plus de crimes (0 : ni agression ni emeute au hasard)\r\n"
                  "scenes=1     ; emeutes : la nuit, un quartier peut basculer\r\n"
                  "lampes=0     ; lampes des armes la nuit : 0 eteintes (policiers et criminels), 1 allumees comme dans le jeu\r\n", f);
            fclose(f);
        }
    }
    auto lu = [&](const wchar_t* k, int d) { return static_cast<int>(GetPrivateProfileIntW(L"police", k, d, ini.c_str())); };
    auto lire = [&](const wchar_t* k, int d) { return std::clamp(lu(k, d), 0, 6); };
    auto oui = [&](const wchar_t* k, int d) { return lu(k, d) != 0 ? 1 : 0; };
    cfg.actif = oui(L"actif", 1), cfg.pnj = oui(L"pnj", 1), cfg.mains = oui(L"mains", 0), cfg.mission = oui(L"mission", 0);
    cfg.sireneMuette = 0;  // (26/12 nuit) option supprimee a la demande du joueur
    cfg.vehService = static_cast<int>(GetPrivateProfileIntW(L"police", L"vehicule_service", 0, ini.c_str()));
    if (cfg.vehService < 0 || cfg.vehService > 29) cfg.vehService = 0;
    cfg.horsScripte = oui(L"pause_zones_scriptees", 1), cfg.fusillades = oui(L"fusillades_scriptees", 1);
    cfg.defense = oui(L"legitime_defense", 0);
    cfg.delaiRecherche = std::clamp(lu(L"delai_evasion", 300), 0, 900);  // lu() et non lire() : lire() borne a 6, le delai valait donc 6 s depuis sa creation  // (22/12) 5 min ; nouvelle cle : l'ancien reglage de 60 s (delai_recherche) n'est plus lu
    cfg.ordres = oui(L"ordres_police", 0);
    cfg.coffre = oui(L"coffre_ouvert", 1);  // (27/12) remis a la demande du joueur ; 0 dans l'ini pour fouiller sans ouvrir
    cfg.presence = oui(L"signal_presence", 1);
    cfg.patrouille = oui(L"patrouille_proche", 1);
    cfg.tuerie = oui(L"emeute_tuerie", 1);
    // (26/12 soir, decision du joueur) "l'appel a temoin est supprime" : le mod n'ouvre plus d'intervention du jeu pour un
    // suspect. Ce qui fait venir la police : la voiture de police du jeu la plus proche a 700 m, forcee a venir, et la
    // position du suspect redonnee au jeu toutes les 5 s. [police] appel_intervention4=1 remet l'appel.
    // (26/12 18:30, demande du joueur : "avant la mise a jour de ViceHook ca marchait bien, regarde ce qui a change")
    // Compare : les fonctions de police sont IDENTIQUES entre ViceHook 0.15 et 0.34 (memes adresses, memes parametres).
    // Ce qui a change, c'est ce reglage : la version de 15:31 ouvrait l'intervention du jeu au nom du suspect (1). Les
    // quatre sessions de ce soir sans elle : personne ne vient, ou un agent seul qui n'agit pas ; la seule ou elle a ete
    // ouverte (18:09, par le 911) : 4 puis 8 policiers, trois affaires reglees, joueur a 0 etoile. Remise a 1.
    // (26/12 21:00) demande du joueur : "que la police arrive mais sans zone de recherche du suspect, elle se retourne contre
    // moi quand elle passe a cote de moi". L'intervention du jeu ouverte au nom du suspect (celle qui pose la zone) n'est plus
    // ouverte du tout : ni au premier appel, ni en repli, ni par le 911. La police vient par l'ENVOI des voitures de police
    // du jeu les plus proches (700 m), une par etoile, puis l'ordre donne agent par agent a l'arrivee. C'est aussi ce qui
    // precedait de quelques secondes les deux plantages du jour (16:59 et 20:37, meme adresse dans le jeu) : une intervention
    // reglee au niveau 2. [police] intervention_jeu=1 la remet.
    cfg.interPropre = oui(L"intervention_propre", 1);
    cfg.profilImpose = oui(L"profil_impose", 1);  // remis : la sonde appel (00:54) montre que l'appel ne touche pas au dossier du joueur
    cfg.dur = oui(L"dur", 1), cfg.temoins = oui(L"temoins", 0), cfg.etoiles = oui(L"etoiles", 1), cfg.avis = oui(L"avis", 1);
    cfg.bareme = oui(L"bareme_joueur", 1);
    cfg.depart = std::clamp(lire(L"depart", 1), 1, 6), cfg.maxi = std::clamp(lire(L"maxi", 6), 1, 6);
    cfg.voiture = oui(L"voiture", 1), cfg.policeJeu = 1;  // (22/12) plus reglable : toujours la police du jeu
    cfg.ville = oui(L"ville", 1), cfg.crime = oui(L"crime", 1);
    cfg.radio = oui(L"radio", 1);
    cfg.gangs = 1,  // (28/12, demande du joueur) forcene et emeutes ne se reglent plus au menu : toujours actifs, "Evenements au hasard" coupe tout
     cfg.taille = std::clamp(lire(L"taille", 0), 0, 2);
    cfg.balle = lu(L"balle", 0);
    cfg.langue = std::clamp(lu(L"langue", 2), 0, 12), cfg.evts = lu(L"evenements", 1) ? 1 : 0;  // anglais par defaut (22/12)
    cfg.nuit = oui(L"nuit", 1), cfg.scenes = 1;
    cfg.frequence = std::clamp(lu(L"frequence_evenements", 1), 0, 2);
    g_calage = std::clamp(lu(L"calage_images", 14), 0, 40), g_couleurService = std::clamp(lu(L"couleur_service", 0), 0, 1);
    cfg.arrache = oui(L"vol_arrache", 1), cfg.fuyardArme = oui(L"fuyard_arme", 1), cfg.typesCond = oui(L"types_conducteurs", 1);
    cfg.ivre = oui(L"conducteur_ivre", 1), cfg.ivreZigzag = oui(L"ivre_zigzag", 1);
    cfg.lampes = oui(L"lampes", 0);
    if (!oui(L"armes_classiques", 1)) ARME_PISTOLET = 0x7F0243FE, ARME_FUSIL = 0xE33BF980, ARME_ASSAUT = 0xA13BCF8E, ARME_SMG = 0x3B209582;
    cfg.telephone = oui(L"telephone", 1);
    cfg.surTete = oui(L"etoiles_sur_tete", 1);
    cfg.dossier = oui(L"dossier_suspect", 1);
    wchar_t hex[32] = L"";
    GetPrivateProfileStringW(L"police", L"modele_voiture", AUTO_POLICE_DEFAUT, hex, 32, ini.c_str());
    g_autoPolice = wcstoull(hex, nullptr, 16);
    static wchar_t liste[4096];
    liste[0] = 0;
    GetPrivateProfileStringW(L"police", L"pieces_voiture", PIECES_POLICE_DEFAUT, liste, 4096, ini.c_str());
    g_piecesPolice.clear();
    for (wchar_t* q = liste; *q;) {
        wchar_t* fin = nullptr;
        const unsigned long x = wcstoul(q, &fin, 16);
        if (fin == q) break;
        g_piecesPolice.push_back(static_cast<uint32_t>(x));
        q = *fin == L',' ? fin + 1 : fin;
    }
    if (g_piecesPolice.empty() || g_piecesPolice.size() == 96) g_autoPolice = 0;  // sans habillage, ou liste coupee a 96 : a rapprendre
    if (!g_autoPolice) {  // rien d'utilisable dans le fichier : la voiture integree au mod (jamais le fourgon)
        g_autoPolice = wcstoull(AUTO_POLICE_DEFAUT, nullptr, 16);
        g_piecesPolice.clear();
        for (const wchar_t* q = PIECES_POLICE_DEFAUT; *q;) {
            wchar_t* fin = nullptr;
            const unsigned long x = wcstoul(q, &fin, 16);
            if (fin == q) break;
            g_piecesPolice.push_back(static_cast<uint32_t>(x));
            q = *fin == L',' ? fin + 1 : fin;
        }
    }
    g_autosPolice.clear();
    if (g_autoPolice) g_autosPolice.push_back({g_autoPolice, g_piecesPolice});
    for (int k = 2; k <= static_cast<int>(AUTOS_POLICE_MAX); k++) {  // les variantes apprises en jeu
        wchar_t cle[32];
        swprintf(cle, 32, L"modele_voiture%d", k);
        GetPrivateProfileStringW(L"police", cle, L"", hex, 32, ini.c_str());
        AutoPolice a;
        a.modele = wcstoull(hex, nullptr, 16);
        swprintf(cle, 32, L"pieces_voiture%d", k);
        liste[0] = 0;
        GetPrivateProfileStringW(L"police", cle, L"", liste, 4096, ini.c_str());
        for (wchar_t* q = liste; *q;) {
            wchar_t* fin = nullptr;
            const unsigned long x = wcstoul(q, &fin, 16);
            if (fin == q) break;
            a.pieces.push_back(static_cast<uint32_t>(x));
            q = *fin == L',' ? fin + 1 : fin;
        }
        bool connue = false;
        for (const AutoPolice& o : g_autosPolice) connue = connue || o.modele == a.modele;
        if (a.modele && !a.pieces.empty() && !connue) g_autosPolice.push_back(a);
    }
    g_motoARefaire = !GetPrivateProfileIntW(L"police", L"moto_reapprise", 0, ini.c_str());
    if (cfg.balle == 1) {  // l'essai precedent n'est jamais revenu : le jeu a plante sur la balle, on s'en passe
        cfg.balle = -1;
        WritePrivateProfileStringW(L"police", L"balle", L"-1", ini.c_str());
        logf("tir force : les balles ont fait planter le jeu au dernier essai, degats directs a la place");
    }
    logf("charge : actif=%d pnj=%d mains=%d mission=%d dur=%d temoins=%d etoiles=%d depart=%d maxi=%d avis=%d", cfg.actif,
         cfg.pnj, cfg.mains, cfg.mission, cfg.dur, cfg.temoins, cfg.etoiles, cfg.depart, cfg.maxi, cfg.avis);
}

// ---- modeles ---------------------------------------------------------------------------------------------------
std::unordered_map<uint64_t, const char*> g_noms;     // cle du modele -> nom (les pietons de la liste de ViceHook)
std::unordered_map<uint64_t, bool> g_estPolice;       // cle du modele -> son nom est celui d'une force de l'ordre
void chargerModeles() {
    static const char* const MOTS[] = {"cop", "police", "sheriff", "deputy", "trooper", "swat", "highway", "ranger", "coastguard", "fib", "tactical"};
    for (int g = 0; g < kPeds.count; g++)
        for (int i = 0; i < kPeds.groups[g].count; i++) {
            const SpawnModel& m = kPeds.groups[g].models[i];
            g_noms[m.key] = m.name;
            bool p = false;
            for (const char* w : MOTS) p = p || strstr(m.name, w) != nullptr;
            g_estPolice[m.key] = p;
        }
}
uint64_t cleVehicule(const char* nom) {
    for (int g = 0; g < kVehicles.count; g++)
        for (int i = 0; i < kVehicles.groups[g].count; i++)
            if (!strcmp(kVehicles.groups[g].models[i].name, nom)) return kVehicles.groups[g].models[i].key;
    return 0;
}
uint64_t cleDe(const char* nom) {
    for (const auto& kv : g_noms)
        if (!strcmp(kv.second, nom)) return kv.first;
    return 0;
}
// La cle entiere (64 bits) du modele : natives.h type GET_ENTITY_MODEL en 32 bits.
uint64_t modele(Entity e) {
    nativeInit(0x6DEF2C9A2589560Cull);
    nativePush64(e.a);
    nativePush64(e.b);
    const uint64_t* r = nativeCall();
    return r ? r[0] : 0;
}
const char* nom(Entity e) {
    const auto it = g_noms.find(modele(e));
    return it == g_noms.end() ? "?" : it->second;
}

// ---- etat ------------------------------------------------------------------------------------------------------
struct Vu { Ped e; Vector3 ou; bool police = false, arme = false;
            bool script = false;   // (22/12) un personnage place par un script du jeu (mission) : jamais temoin, curieux ni cible
            bool notre = false; }; // (22/12) un agent cree par le mode policier : il ne compte pas comme police du jeu
bool pcEstNotre(Entity e);
bool duMod(Ped e);
std::vector<Entity> g_relaches;  // (27/12) les derniers personnages que le mod avait pris puis rendus au jeu : pas des personnages de script
struct Fautif {
    Ped e;
    const char* pourquoi = "";
    ULONGLONG debut = 0, appel = 0, fin = 0, ordre = 0;
    bool tirs = false;
    int niveau = -1, venus = 0, rates = 0, id = 0;
    ULONGLONG terreT = 0;     // depuis quand il est au sol sans se relever
    Vector3 stagOu{};         // ou il etait quand il a bouge pour la derniere fois
    bool bagarreVue = false;  // (29/12) le style de bagarre a ete decide pour lui
    ULONGLONG cvVu = 0, cvInactif = 0, cvAmiT = 0;  // (27/12) cerveau : derniere passe, inactif depuis, dernier tir ami corrige
    Vector3 cvOu{};
    int cvDernier = -1;
    bool script = false;      // (27/12) personnage place par un script du jeu : l'IA n'y touche pas
    ULONGLONG stagT = 0, stagVu = 0, bouge = 0;  // depuis quand il est la ; dernier controle ; il se deplace jusqu'a cette heure
    int pjPropres = 0;        // (26/12 22:30) combien de fois sa propre intervention a ete ouverte (3 au plus)
    int pjIncident = -1;      // l'intervention du jeu ouverte en son nom (-1 : aucune)
    bool pjSans = false;      // (23/12) pas d'intervention ouverte par le mod : ses etoiles du jeu font venir la police
    int pjNiveau = -1;        // le niveau de son intervention dans le jeu (-1 : pas d'intervention)
    ULONGLONG pjRedonne = 0;  // derniere fois que ses etoiles du jeu ont ete redonnees
    ULONGLONG patrT = 0;      // derniere recherche d'une patrouille du jeu a envoyer vers lui
    Vector3 pjSignalOu{};     // (26/12 18:40) ou il etait au dernier signalement
    ULONGLONG pjSignalT = 0;  // (26/12) dernier signalement "repere par la police" donne au jeu pour lui
    bool patrFaite = false;   // (26/12) une voiture de police lui a deja ete envoyee : plus jamais d'autre ordre, le jeu prend la suite
    ULONGLONG pjRepere = 0;   // dernier signalement "repere par la police" fait au jeu
    ULONGLONG repereT = 0;    // dernier moment ou un policier (ou vous, en service) etait a moins de 40 m : etoiles pleines
    int jeu = 0;  // ses etoiles dans le dossier du jeu (0 : pas de dossier, ou pas recherche par le jeu)
    ULONGLONG proche = 0, feu = 0;  // depuis quand un policier est a portee, dernier tir force
    int signaleParVous = 0;  // signalements "repere par la police" faits par votre seule presence
    int nivDit = 0;  // dernier niveau d'intervention annonce au journal
    int pjAppels = 0, pjRefus = 0, pjRappels = 0;  // police du jeu : appels acceptes, refuses, refaits faute d'arrivee
    ULONGLONG pjT = 0, pjVu = 0;                   // le dernier appel, le dernier releve dans le journal
    bool intervDit = false;         // "La police intervient" deja affiche pour lui
    ULONGLONG inactT = 0;           // (23/12) depuis quand des agents du jeu sont pres de lui sans rien faire
    ULONGLONG somT = 0;             // debut de la sommation : le premier policier a pied arrive a portee
    bool somFin = false;            // la sommation est rompue (il a tire ou frappe un policier) ou terminee
    int tour = 0, forces = 0;
    int grade = 2;           // gravite : 1 sans arme, 2 arme, 3 a tire
    int flicsTues = 0;       // policiers qu'il a tues : au moins 3 etoiles, comme pour le joueur
    int plus = 0;            // etoiles ajoutees a la main par le joueur policier (roue : ETOILE)
    int delits = 0;          // (26/12 nuit) etoiles pour les delits commis APRES le signalement : agression (+1), vol de voiture (+1)
    bool volCompte = false, coupsComptes = false;
    std::vector<Ped> frappes;  // les personnes qu'il a frappees (vivantes), chacune une fois
    int pjRouvertes = 0;     // rappels "personne depuis 45 s" deja faits pour cette affaire
    int meurtres = 0;        // les personnes qu'il a tuees : une etoile chacune
    int bonus = 0;           // (ne compte plus dans les etoiles) dans un quartier deja sous surveillance
    Ped temoin;              // celui qui appelle le 911, tant que l'appel dure
    bool enquete = false;    // delit mineur : une patrouille vient voir, pas de chasse
    ULONGLONG enqFin = 0;
    Ped faux;                // le temoin s'est trompe : la police controle d'abord cette personne
    ULONGLONG fauxFin = 0;
    int barrages = 0;
    ULONGLONG barrageT = 0;
    bool journaliste = false;
    Ped deposant;            // le temoin qui a appele : il vient parler aux policiers
    int unite = 0;           // l'indicatif de la premiere unite envoyee
    bool contact = false, averti = false, annonce = false;
    int caractere = -1;      // face a la police : 0 il fuit, 1 il riposte a couvert, 2 il fonce
    bool reveille = false, amisAppeles = false, complice = false;
    int amisRates = 0;       // routes refusees pour la voiture des amis
    int amis = 0;            // les amis qu'il appelle a l'aide : 0, 1 ou 2, au hasard
    ULONGLONG engage = 0, riposteT = 0, amisQuand = 0;
    bool armeVue = false;    // il a deja tenu une arme a feu (elle peut etre rangee pendant qu'il fuit)
    bool rendu = false, blesse = false, cache = false, voleur = false, roule = false;
    ULONGLONG renduT = 0, mainsT = 0, loinT = 0, volT = 0;
    int vie0 = 0, vols = 0, egarees = 0;
    Vehicle fuiteAuto;
    int blsEtat = 0;         // suspect blesse (sous 45 % de sa vie) : 0 rien, 1 il decroche, 2 c'est joue (une seule fois)
    ULONGLONG blsT = 0;      // fin du repli : il se rend, ou il tente un dernier tir
    int sirN = 0;            // (27/12) ordres de fuite restes sans effet (voiture toujours a l'arret)
    ULONGLONG sirT = 0;      // (27/12) dernier ordre de fuite donne a ce conducteur
    ULONGLONG lentT = 0, lentVu = 0;  // (27/12 soir) sous 3 m/s depuis ; dernier releve de sa vitesse
    int fvEtat = 0;          // fuite en voiture du suspect arme : 0 rien, 1 il court a la voiture, 2 il roule, 3 c'est fini
    ULONGLONG fvT = 0;
    bool fvTente = false, fvRadio = false;  // une seule tentative par suspect ; l'annonce de la poursuite, une fois
    bool otage = false;  // (reste de la prise d'otage retiree : toujours faux)
    Vector3 vuOu{};          // sa derniere position connue
    int primeEtoiles = 0;    // le plus d'etoiles qu'il a portees (affichees au-dessus de lui) : sert a la prime en service
    bool garde = false;      // retenu en jeu par le mod (sinon le jeu l'efface des qu'il sort de votre vue)
    int vus = 0, caches = 0; // tirs forces : policier qui voit le suspect, ou non
    uint64_t avisModele = 0; // avis de recherche : son modele, lu a la creation (il peut avoir disparu a la cloture)
    bool avisRepris = false; // fiche sur avis de recherche : il ne donne pas lieu a un nouvel avis
    int face = 0;            // (27/12) fuyard coince : 0 pas tire, 1 il sortira arme, 2 non, 3 fait
    ULONGLONG faceT = 0, arracheT = 0;  // arracheT : il court encore apres un vol a l'arrache
    int arraches = 0;        // vols a l'arrache deja commis
};
struct Embarque { Ped e; ULONGLONG quand; };
std::vector<Embarque> g_embarques;  // interpelles, assis dans une voiture de police
std::vector<Ped> g_arretes;         // deja interpelles : ils ne sont plus signales
struct Complice {
    Ped e;
    Vehicle v;
    int chef = 0;
    bool conducteur = false, descendu = false;
    ULONGLONG monte = 0, vu = 0, seul = 0;
    Vector3 but;
    bool guet = false, fuit = false, roule = false;
    float dmin = 1e9f;
    ULONGLONG progres = 0;
    ULONGLONG repere = 0;
    bool gang = false;       // membre d'un gang en plein braquage : c'est le gang qui decide de son depart
    Ped victime;
    int etat = 0;            // 0 il va vers sa victime, 1 il la tient en respect, 2 il lui tire dessus
    ULONGLONG vicT = 0;
    bool solo = false;       // un criminel isole (agresseur de nuit) : il est juge comme tout suspect, pas comme un complice
    bool convoi = false;     // assaillant d'un convoi, ou detenu evade : c'est le convoi qui decide de son depart
    bool emeute = false;     // meneur arme d'une emeute
    ULONGLONG tenu = 0;      // jusque-la, il reste sur place meme sans police en vue
};
struct Gang {
    bool actif = false;
    int phase = 0, a_creer = 0, crees = 0, place = 0, vols = 0, bande = 0;
    ULONGLONG debut = 0, pas = 0, vu = 0;
    Vector3 centre, but;
    Vehicle auto_;
    bool annonce = false, chefTombe = false, alerte = false, fuite = false;
    int sieges = 2, autos = 0;
    ULONGLONG policeDes = 0;  // la police met 15 a 20 s a venir apres l'appel : avant, aucun renfort contre la bande
    int partis = 0;    // ceux qui ont deserte a la mort du chef
    Vector3 tete;      // la premiere voiture : les suivantes se rangent derriere elle, en convoi
    float capTete = 0;
    Ped pilote;
    ULONGLONG etatT = 0;
    Ped chef;
} g_gang;
struct Fou {
    bool actif = false, sorti = false;
    Ped e, cible, ancien;
    ULONGLONG debut = 0, vu = 0, cibleT = 0, etatT = 0, sortiT = 0, mainT = 0;
    uint32_t arme = 0;
    bool repli = false;  // il n'a pas sorti son arme : remplace par son double arme
    int victimes = 0;
    std::string ligne;
} g_fou;
// (27/12) le vol a l'arrache et le planificateur unique des evenements au hasard
struct Arrache { bool actif = false; Ped e, v; ULONGLONG debut = 0; } g_arrache;  // avant le vol seulement ; ensuite c'est une fiche ordinaire
enum { EV_FORCENE, EV_ARRACHE, EV_AGRESSION, EV_EMEUTE, EV_IVRE, EV_N };
const char* const EV_NOMS[EV_N] = {"forcene", "vol a l'arrache", "agression", "emeute", "conducteur ivre"};
struct Planif { ULONGLONG apres = 0; int freq = -1, nuit = -1, dernier = -1; } g_evt;  // LA minuterie des evenements au hasard
ULONGLONG g_missionT = 0;  // dernier indice de mission, meme si pause_zones_scriptees=0
const char* const VOL_ARRACHE = "vol \xC3\xA0 l'arrach\xC3\xA9";
// Signale pour une agression : sa premiere victime est deja comptee dans son etoile de depart.
bool dejaAgresseur(const Fautif& f) { return !strcmp(f.pourquoi, "bagarre") || !strcmp(f.pourquoi, "attaque quelqu'un") || !strcmp(f.pourquoi, VOL_ARRACHE); }
struct Emeute {
    bool actif = false;
    int phase = 0, recrues = 0, meneurs = 0, tour = 0;  // phase : 0 la foule se rassemble, 1 elle attaque
    Vector3 centre;
    ULONGLONG debut = 0, vu = 0, fouleT = 0, meneurT = 0, radioT = 0, quand = 0, actionT = 0, voitureT = 0;
    bool voiture = false;  // une voiture de police a ete envoyee vers l'attroupement
    std::vector<Ped> foule, agents;
    std::string ligne;
} g_emeute;
ULONGLONG g_emeuteApres, g_heureT;  // g_emeuteApres : un repos entre deux emeutes, pas une minuterie
int g_heure = 12;  // l'heure du jeu, relue toutes les 5 s
bool g_demandeEmeute, g_demandeEvt;
bool nuit() { return cfg.nuit && (g_heure >= 21 || g_heure < 6); }
struct Scene { bool active = false; Vector3 ou; Ped corps; ULONGLONG fin = 0; std::vector<Object> objets; } g_scene;
struct Ligne { std::string s; ULONGLONG t; };
std::deque<Ligne> g_radio;
std::string g_menaceVue;  // ce qui est montre : la copie de g_menace une fois complete
std::string g_menace;  // la ligne d'alerte sous les etoiles : ce qui se passe pres de vous
std::vector<Ped> g_voles;
std::vector<Complice> g_complices;
bool estDuGang(Ped e) {
    for (const Complice& c : g_complices)
        if (c.e == e) return true;
    return false;
}
struct Corps { Ped e; ULONGLONG quand; };
struct Mort { Ped e; ULONGLONG vu; bool compte; };
std::vector<Mort> g_morts;         // les morts vus autour de vous, pour compter les meurtres de chaque suspect
std::vector<Corps> g_corps;        // les morts crees par le mod, retires plus tard loin de vous
int g_recherche;                   // vos etoiles a vous
bool g_demandeGang, g_demandeNettoyage;  // poses par les touches, traites dans la fibre du script
ULONGLONG g_photoApres;
struct Renfort {
    int methode = 0;
    float depart = 0;        // en voiture : la distance au suspect au depart
    float dmin = 1e9f;       // en voiture : la plus courte distance atteinte, et quand
    ULONGLONG progres = 0;
    Ped e;
    int cible = 0;  // l'id du fautif
    ULONGLONG fin = 0, vu = 0, part = 0;
    int mode = 0;   // 1 il court vers le criminel, 2 il combat
    float d = -1;
    bool combat = false;
    Vehicle auto_;         // sa voiture de patrouille, gardee en memoire pour repartir avec
    Vector3 but{};         // la destination donnee au conducteur
    int depart2 = 0;       // le depart : 1 il regagne sa voiture, 2 il roule, 3 il s'eloigne a pied
    Vehicle voiture;       // la voiture dans laquelle il est (arrivee ou depart)
    bool conducteur = false;
    ULONGLONG monte = 0, route = 0;  // quand il est monte, quand la destination a ete redonnee
    ULONGLONG piedT = 0;             // depuis quand il est a pied (0 : encore en voiture)
    int fvEtat = 0, fvPour = 0;      // fuite en voiture : 1 il regagne sa voiture pour poursuivre, et pour quelle fiche
    ULONGLONG fvT = 0;
};
struct Voiture { Vehicle v; ULONGLONG quand; bool police = false; };
enum { CONTROLE, PATROUILLE, SECOURS, BARRAGE, VERS_EMEUTE };
struct Equipe {  // une voiture et ses deux occupants, hors renforts : controle, patrouille de quartier, ambulance, barrage
    int genre = 0;
    Vehicle v;
    Ped a, b;
    Vector3 but;
    Ped corps;
    bool feu = false;  // (28/12) les pompiers : une equipe de secours en camion, qui eteint les feux
    int cible = 0, etape = 0;
    ULONGLONG debut = 0, etapeT = 0, vu = 0;
};
struct Curieux { Ped e; ULONGLONG fin; bool cree; ULONGLONG part; };
struct Zone { float c; time_t maj; };
std::vector<Equipe> g_equipes;
std::vector<Curieux> g_curieux;
std::vector<Ped> g_muets;  // temoins intimides : ils ne rappellent pas
std::map<long long, Zone> g_zones;
bool g_zonesSales;
Vector3 g_ici;
ULONGLONG g_villeT, g_curieuxT, g_patrouilleApres, g_secoursQuand, g_secoursApres, g_911, g_911Apres, g_zoneAvis, g_zonesT;
Vector3 g_secoursOu;
ULONGLONG g_secoursDebut;
Ped g_secoursCorps;
int g_911Vides;
std::vector<Voiture> g_voitures;
std::vector<Vu> g_vus;
std::vector<Fautif> g_fautifs;
std::vector<Renfort> g_renforts;
std::vector<Ped> g_durcis;
int g_prochainId = 1;
ULONGLONG g_prochain, g_etatQuand, g_dernierAvis;

float dist(const Vector3& a, const Vector3& b) {
    const float x = a.x - b.x, y = a.y - b.y, z = a.z - b.z;
    return std::sqrt(x * x + y * y + z * z);
}
Vector3 ouEst(Entity e) { return ENTITY::GET_ENTITY_COORDS(e, TRUE); }
// (27/12 15h) MESURE de 14:33-14:35 : ENTITY::GET_ENTITY_HEADING rend ici le cap en RADIANS (1 a 3 quand le vecteur
// avant donne 53 a 179 degres), alors que tout le mod le prenait pour des degres : l'axe "devant vous" etait faux
// (voiture proche "pas devant", voiture lointaine "devant", passant en face non controle). Le cap en DEGRES est
// maintenant tire du vecteur avant de l'entite, qui a fait ses preuves.
float capDeg(Entity e) {
    const Vector3 f = ENTITY::GET_ENTITY_FORWARD_VECTOR(e);
    return std::atan2(-f.x, f.y) * 57.29578f;
}
// Rien n'est retire sous vos yeux : il faut etre a plus de TRESLOIN m, ou a plus de PRES m et dans votre dos.
float g_capMoi, g_capCam;
bool horsVue(const Vector3& p, float pres, float tresLoin) {
    const float d = dist(p, g_ici);
    if (d > tresLoin) return true;
    if (d <= pres) return false;
    const float dx = p.x - g_ici.x, dy = p.y - g_ici.y;
    auto derriere = [&](float cap) {
        const float rad = cap * 0.0174533f;
        return -std::sin(rad) * dx + std::cos(rad) * dy < -0.25f * d;
    };
    return derriere(g_capMoi) && derriere(g_capCam);
}
bool vivant(Entity e) { return ENTITY::DOES_ENTITY_EXIST(e) && !PED::IS_PED_DEAD_OR_DYING(e, TRUE); }
Fautif* fautifDe(int id) {
    for (Fautif& f : g_fautifs)
        if (f.id == id) return &f;
    return nullptr;
}
bool estEquipe(Entity e) {  // barrage, patrouille, controle, ambulance : ils ont leur propre role
    for (const Equipe& q : g_equipes)
        if (q.a == e || q.b == e) return true;
    return false;
}
bool estRenfort(Entity e) {
    for (const Renfort& r : g_renforts)
        if (r.e == e) return true;
    return false;
}
bool policier(Entity e) {
    if (estRenfort(e)) return true;
    const auto it = g_estPolice.find(modele(e));
    return it != g_estPolice.end() && it->second;
}

// Les pietons autour de PED. Le jeu rend un tableau a lui : en-tete de 0x28 octets, le nombre a +8, la taille d'un
// element a +0x10, un drapeau a +0x14, puis les elements (16 octets par pieton). Verifie en jeu le 18/12/2026.
void pietons(Ped ped, std::vector<Ped>& out) {
    out.clear();
    alignas(16) uint64_t slot[2] = {};
    PED::GET_PED_NEARBY_PEDS(ped, reinterpret_cast<Any>(slot), -1);
    const void* p = reinterpret_cast<const void*>(slot[0]);
    uint8_t tete[0x28];
    if (!p || !memRead(p, tete, sizeof(tete))) return;
    uint32_t n, taille;
    memcpy(&n, tete + 8, 4), memcpy(&taille, tete + 0x10, 4);
    if (!n || n > 255 || taille != 16 || (tete[0x14] & 1)) return;
    out.resize(n);
    if (!memRead(static_cast<const uint8_t*>(p) + 0x28, out.data(), n * sizeof(Ped))) out.clear();
}

// Tir sans sommation : le policier lache ce qu'il fait, ne fuit pas, avance et tire. Les numeros sont ceux des jeux
// precedents de la serie (46 = se bat toujours, 5 = se bat meme mal arme) : non confirmes pour ce jeu.
void durcir(Ped p) {
    if (std::find(g_durcis.begin(), g_durcis.end(), p) != g_durcis.end()) return;
    if (g_durcis.size() > 200) g_durcis.erase(g_durcis.begin(), g_durcis.begin() + 100);
    g_durcis.push_back(p);
    TASK::CLEAR_PED_TASKS(p, TRUE, FALSE);  // une seule fois : le refaire relance son action et le fait hesiter
    PED::SET_PED_COMBAT_ATTRIBUTES(p, 46, TRUE);
    PED::SET_PED_COMBAT_ATTRIBUTES(p, 5, TRUE);
    PED::SET_PED_COMBAT_ABILITY(p, 2);
    PED::SET_PED_COMBAT_MOVEMENT(p, 2);
    PED::SET_PED_COMBAT_RANGE(p, 2);
    PED::SET_PED_FLEE_ATTRIBUTES(p, 0, FALSE);
    PED::SET_PED_ACCURACY(p, 70);
}
void combattre(Ped p, Ped cible) {
    PED::REGISTER_TARGET(p, cible, TRUE);
    TASK::TASK_COMBAT_PED(p, cible, 0, 16, 0, 0);
    if (cfg.dur) PED::SET_PED_KEEP_TASK(p, TRUE);
}

bool paisible(const Fautif& f) { return f.enquete || f.faux.valid() || f.rendu || f.otage; }  // la police vient voir, sans chasse
// Les etoiles d'un criminel. Bareme "comme le joueur" (22/12) : 1 pour une bagarre ou une menace, 2 des qu'il tire ou
// qu'il tue, puis une de plus par meurtre suivant ; 3 au moins s'il a tue un policier. Reglage manuel : l'ancienne regle
// (etoiles au depart, puis une par meurtre).
int etoilesSelonCrime(const Fautif& f) {
    if (!cfg.bareme) return cfg.depart + f.meurtres + f.plus + f.delits;
    int n = f.grade >= 3 || f.tirs ? 2 : 1;
    if (f.meurtres > 0) n = std::max(n, 2) + f.meurtres - 1;
    if (f.flicsTues > 0) n = std::max(n, 2 + f.meurtres);  // 3 au premier policier tue, puis +1 par meurtre (les policiers etaient comptes deux fois)
    return n + f.plus + f.delits;
}
int niveau(const Fautif& f, ULONGLONG t) {
    if (t < f.appel || f.enquete) return 0;
    const int n = std::min(cfg.maxi, etoilesSelonCrime(f));
    return f.faux.valid() ? std::min(n, 2) : n;
}
int besoin(const Fautif& f, ULONGLONG t) {
    if (f.complice && g_gang.actif && t < g_gang.policeDes) return 0;  // braquage : les voitures sont encore en route
    return t < f.appel ? 0 : f.enquete ? 2 : EFFECTIF[std::clamp(f.niveau, 0, 6)];
}

// Un tirage stable entre deux personnes : le meme temoin reagit toujours pareil devant le meme suspect.
ULONGLONG auSort(ULONGLONG mini, ULONGLONG maxi) {  // un vrai tirage, different a chaque partie
    static std::mt19937_64 de(GetTickCount64() ^ (static_cast<ULONGLONG>(GetCurrentProcessId()) << 32));
    return mini + de() % (maxi - mini + 1);
}
unsigned hasard(Ped a, Ped b, unsigned sel) {
    uint64_t h = a.a * 0x9E3779B97F4A7C15ull ^ b.a * 0xC2B2AE3D27D4EB4Full ^ a.b ^ (b.b << 1) ^ sel * 0x165667B19E3779F9ull;
    h ^= h >> 29, h *= 0xBF58476D1CE4E5B9ull, h ^= h >> 32;
    return static_cast<unsigned>(h % 100);
}
// (27/12) le reglage "Frequence des evenements" : Rarement / Parfois / Souvent
int selonFrequence(int rare, int parfois, int souvent) { return cfg.frequence <= 0 ? rare : cfg.frequence == 1 ? parfois : souvent; }
unsigned freqChance(unsigned base) { return std::min(95u, base * static_cast<unsigned>(selonFrequence(50, 100, 170)) / 100u); }  // s'applique au SEUIL, jamais au tirage hasard()
float capVers(const Vector3& de, const Vector3& vers) { return std::atan2(-(vers.x - de.x), vers.y - de.y) * 57.29578f; }
void scenario(Ped p, uint32_t sc, const Vector3& vers) {
    const float cap = capVers(ouEst(p), vers);
    TASK::CLEAR_PED_TASKS(p, TRUE, FALSE);
    ENTITY::SET_ENTITY_HEADING(p, cap);
    TASK::TASK_START_SCENARIO_IN_PLACE_HASH(p, sc, -1, TRUE, 0, cap, FALSE);
}
int& essai(const wchar_t* cle);
void essaiDebut(const wchar_t* cle);
void essaiFin(const wchar_t* cle);
struct Retire { Entity e; ULONGLONG quand; int essais; };
std::vector<Retire> g_retires;
void lacherCible(Ped cible) {
    auto calmer = [&](Ped p) {
        if (p == cible || !vivant(p) || !PED::IS_PED_IN_COMBAT(p, cible)) return false;
        TASK::CLEAR_PED_TASKS(p, TRUE, FALSE);
        TASK::TASK_WANDER_STANDARD(p, 10.f, 10);
        return true;
    };
    for (Fautif& f : g_fautifs)
        if (calmer(f.e)) f.riposteT = 0;  // criminels() lui redonne un policier au passage suivant
    for (const Complice& c : g_complices) calmer(c.e);
    if (g_fou.actif && (calmer(g_fou.e) || g_fou.cible == cible)) g_fou.cible = Ped{}, g_fou.cibleT = 0;
    for (Ped q : g_emeute.foule) calmer(q);
}
void dossierEffacer(Ped e);
void supprimer(Entity e) {
    if (!e.valid() || !ENTITY::DOES_ENTITY_EXIST(e)) return;
    dossierEffacer(e);  // jamais de suppression d'un personnage que le jeu recherche encore (plantages du 22/12)
    g_retires.push_back({e, GetTickCount64(), 0});
    if (essai(L"entite_de_mission") >= 0) {  // un passant du jeu ne se laisse retirer qu'une fois pris en charge
        essaiDebut(L"entite_de_mission");
        ENTITY::SET_ENTITY_AS_MISSION_ENTITY(e, TRUE, TRUE);
        essaiFin(L"entite_de_mission");
    }
    alignas(16) Entity d = e;
    ENTITY::DELETE_ENTITY(reinterpret_cast<Any>(&d));
}

// ---- langue : les textes sont ecrits en francais ; en anglais, chacun est remplace par sa traduction ------------------
// "auto" suit la langue du jeu (lue une fois, au debut) ; si le jeu ne la donne pas, celle de Windows.
// (28/12, demande du joueur : "traduire dans une dizaine de langues") 1 francais, 2 anglais, puis 3 espagnol, 4 portugais,
// 5 allemand, 6 italien, 7 russe, 8 polonais, 9 turc, 10 japonais, 11 coreen, 12 chinois. "auto" : la langue du jeu, sinon
// celle de Windows. Un texte sans traduction dans la langue choisie sort en anglais.
int langueWindows() {
    switch (PRIMARYLANGID(GetUserDefaultUILanguage())) {
    case LANG_FRENCH: return 1;
    case LANG_SPANISH: return 3;
    case LANG_PORTUGUESE: return 4;
    case LANG_GERMAN: return 5;
    case LANG_ITALIAN: return 6;
    case LANG_RUSSIAN: return 7;
    case LANG_POLISH: return 8;
    case LANG_TURKISH: return 9;
    case LANG_JAPANESE: return 10;
    case LANG_KOREAN: return 11;
    case LANG_CHINESE: return 12;
    }
    return 2;
}
int g_autoLangue = langueWindows();
int langueActive() { return cfg.langue ? cfg.langue : g_autoLangue; }
bool anglais() { return langueActive() != 1; }
struct Mot { const char* fr; const char* en; };
const Mot MOTS_EN[] = {
    {"Unité %d sur place", "Unit %d on scene"},
    {"Unité %d sur place, en appui de l'unité %d", "Unit %d on scene, backing up unit %d"},
    {"Unité %d : contact visuel, suspect %s de vous", "Unit %d: visual contact, suspect %s of you"},
    {"Unité %d : contact repris, suspect %s de vous", "Unit %d: contact regained, suspect %s of you"},
    {"Unité %d : on perd le contact, suspect en fuite cap %s", "Unit %d: losing contact, suspect fleeing heading %s"},
    {"Unité %d : on perd le contact, dernière position %s de vous", "Unit %d: losing contact, last known position %s of you"},
    {"Agent à terre ! Demande de renforts, %s de vous", "Officer down! Requesting backup, %s of you"},
    {"Central : bilan unité %d, %d min %02d, %d agent(s) engagé(s), %d à terre, %s", "Dispatch: unit %d report, %d min %02d, %d officer(s) committed, %d down, %s"},
    {"suspect abattu", "suspect shot dead"},
    {"suspect interpellé", "suspect in custody"},
    {"suspect en fuite", "suspect at large"},
    {"sans suite", "no further action"},
    {"Central : avis de recherche diffusé, %s", "Dispatch: wanted notice issued, %s"},
    {"Central : un témoin a reconnu le suspect recherché pour %s, %.0f m au %s. Unité %d en route", "Dispatch: a witness recognised the suspect wanted for %s, %.0f m %s. Unit %d en route"},
    {"Unité %d : périmètre de recherche autour de sa dernière position connue", "Unit %d: search perimeter around the last known position"},
    {"Unité %d : secteur fouillé, rien à signaler", "Unit %d: area searched, nothing to report"},
    {"Unité %d : suspect retrouvé dans le périmètre, on reprend la poursuite", "Unit %d: suspect found inside the perimeter, resuming pursuit"},
    {"Central : braquage en bande, une dizaine de suspects armés. Toutes unités", "Dispatch: gang robbery, about ten armed suspects. All units"},
    {"Un témoin appelle le 911…", "A witness is calling 911..."},
    {"OFFICIER À TERRE ! Renforts immédiats, %s de vous", "OFFICER DOWN! Immediate backup, %s of you"},
    {"Unité %d : contact visuel avec le suspect", "Unit %d: visual on the suspect"},
    {"Central : barrages demandés autour du suspect", "Dispatch: roadblocks requested around the suspect"},
    {"Central : le SWAT est engagé", "Dispatch: SWAT is engaged"},
    {"Central : toutes les unités disponibles sur le secteur", "Dispatch: all available units to the area"},
    {"Central : signalement, %s, %.0f m au %s. Unité %d en route", "Dispatch: report, %s, %.0f m %s. Unit %d en route"},
    {"Police : dégagez de la zone, immédiatement !", "Police: clear the area, now!"},
    {"Police : lâchez votre arme, mains en l'air !", "Police: drop your weapon, hands up!"},
    {"Police : dernière sommation !", "Police: last warning!"},
    {"911 : ligne occupée, réessayez plus tard", "911: line busy, try again later"},
    {"911 : vous signalez un incident…", "911: you are reporting an incident..."},
    {"Central : appel d'un civil, suspect désigné", "Dispatch: civilian call, suspect identified"},
    {"911 : suspect signalé, la police arrive", "911: suspect reported, police on the way"},
    {"911 : signalement confirmé, la police arrive", "911: report confirmed, police on the way"},
    {"911 : la police est déjà à vos trousses…", "911: the police are already after you..."},
    {"911 : appels abusifs, votre ligne est coupée deux minutes", "911: prank calls, your line is cut for two minutes"},
    {"911 : rien de précis ? Une patrouille vient vérifier", "911: nothing specific? A patrol will check"},
    {"911 : aucune patrouille disponible", "911: no patrol available"},
    {"Unité %d : suspect neutralisé, on sécurise la scène", "Unit %d: suspect down, securing the scene"},
    {"Unité %d : suspect perdu de vue, recherches abandonnées", "Unit %d: suspect lost, search called off"},
    {"Unité %d : rien à signaler, fin d'intervention", "Unit %d: nothing to report, clearing the call"},
    {"Le témoin, intimidé, raccroche", "The witness, intimidated, hangs up"},
    {"911 : une patrouille vient voir", "911: a patrol is coming to check"},
    {"911 : signalement reçu, la police arrive", "911: report received, police on the way"},
    {"Erreur de signalement : la police se retourne vers le vrai suspect", "Wrong person reported: police turn to the real suspect"},
    {"Unité %d : flagrant délit, on passe à la poursuite", "Unit %d: caught in the act, in pursuit"},
    {"Flagrant délit : la police passe à la poursuite", "Caught in the act: police give chase"},
    {"Enquête classée : rien à signaler", "Case closed: nothing to report"},
    {"Central : une ambulance est en route", "Dispatch: an ambulance is on the way"},
    {"Ambulance : victime prise en charge, on repart", "Ambulance: casualty attended to, heading back"},
    {"Quartier sous surveillance : les patrouilles ont été renforcées", "Area under watch: patrols have been stepped up"},
    {"Des complices du suspect arrivent", "The suspect's accomplices are arriving"},
    {"Attention : véhicule suspect en approche, %d individu(s) armé(s)", "Caution: suspect vehicle inbound, %d armed individual(s)"},
    {"Le suspect appelle ses complices", "The suspect is calling his accomplices"},
    {"Pas de route libre pour un gang ici", "No clear road for a gang here"},
    {"Aucun passant ici pour devenir fou", "No bystander here to snap"},
    {"Quelqu'un, tout près, est sur le point de craquer…", "Someone nearby is about to snap..."},
    {"Central : tireur neutralisé, %d victime(s) à déplorer", "Dispatch: shooter down, %d casualties"},
    {"Un passant sort une arme et ouvre le feu !", "A bystander pulls a gun and opens fire!"},
    {"Central : TIREUR FOU, %.0f m au %s. Il tire sur les passants. Toutes unités", "Dispatch: ACTIVE SHOOTER, %.0f m %s. Firing on bystanders. All units"},
    {"Central : une victime confirmée, le tireur continue", "Dispatch: one casualty confirmed, shooter still active"},
    {"Central : %d victimes, le tireur est toujours actif", "Dispatch: %d casualties, shooter still active"},
    {"TIREUR FOU : %d victime(s), %.0f m au %s", "ACTIVE SHOOTER: %d casualties, %.0f m %s"},
    {"Le gang a renoncé : pas de route libre", "The gang gave up: no clear road"},
    {"Le chef de la bande est à terre", "The gang leader is down"},
    {"Le chef du gang est tombé : une partie de la bande s'enfuit", "The gang leader is down: part of the gang flees"},
    {"Le guetteur du gang donne l'alerte : la police arrive", "The gang's lookout raises the alarm: police incoming"},
    {"Un guetteur du gang vous a repéré… éloignez-vous", "A gang lookout has spotted you... move away"},
    {"Un gang braque des passants !", "A gang is robbing bystanders!"},
    {"Les suspects prennent la fuite, véhicules en mouvement", "Suspects fleeing, vehicles on the move"},
    {"Le gang décroche et tente de fuir", "The gang breaks off and tries to flee"},
    {"GANG : %d membres, %.0f m au %s", "GANG: %d members, %.0f m %s"},
    {"Central : la bande s'est dispersée", "Dispatch: the gang has scattered"},
    {"Central : bande neutralisée, fin d'alerte", "Dispatch: gang neutralized, all clear"},
    {"Le gang se disperse", "The gang scatters"},
    {"Le gang a été neutralisé", "The gang has been neutralized"},
    {"Unité %d : suspect embarqué, retour au poste", "Unit %d: suspect in custody, returning to station"},
    {"Unité %d : le suspect se rend, on l'interpelle", "Unit %d: suspect surrendering, making the arrest"},
    {"Le suspect est rattrapé : il se rend", "The suspect is caught: he surrenders"},
    {"Blessé et encerclé, le suspect se rend", "Wounded and surrounded, the suspect surrenders"},
    {"Suspect touché, il se retranche", "Suspect hit, he is digging in"},
    {"Unité %d : suspect touché, il décroche", "Unit %d: suspect hit, he is breaking off"},
    {"Blessé, le suspect se rend", "Wounded, the suspect surrenders"},
    {"Unité %d : il ressort et tire ! Attention", "Unit %d: he is back out and shooting! Watch out"},
    {"Unité %d : le suspect s'empare d'un véhicule !", "Unit %d: suspect is taking a vehicle!"},
    {"Suspect en fuite en véhicule, %s. Poursuite engagée", "Suspect fleeing by vehicle, %s. In pursuit"},
    {"Unité %d : le suspect prend la fuite en voiture, %s", "Unit %d: the suspect is fleeing by car, %s"},
    {"Unité %d : on remonte en voiture, poursuite engagée", "Unit %d: back in the cars, in pursuit"},
    {"Le suspect a volé une voiture : poursuite !", "The suspect stole a car: pursuit!"},
    {"Unité %d : plus de visuel sur le suspect, on quadrille", "Unit %d: lost visual on the suspect, sweeping the area"},
    {"Unité %d : le suspect nous a semés", "Unit %d: the suspect lost us"},
    {"%s à %.0f m, %s", "%s at %.0f m, %s"},
    {"La police intervient", "Police responding"},
    {"Fin d'intervention, les unités quittent les lieux", "Call cleared, units leaving the scene"},
    {"F8  /  L1 + R1 + haut", "F8  /  L1 + R1 + up"},
    {"F8  /  LB + RB + haut", "F8  /  LB + RB + up"},
    {"Quartier : %s (chaleur %.1f)", "Area: %s (heat %.1f)"},
    {"sous tension, patrouilles renforcées", "tense, patrols stepped up"},
    {"sous surveillance", "under watch"},
    {"calme", "calm"},
    {"Haut / bas : choisir   Gauche / droite : changer   F5 ou rond : fermer", "Up / down: select   Left / right: change   F5 or circle: close"},
    {"  SUSPECT", "  SUSPECT"},
    {"ENQUÊTE EN COURS", "INVESTIGATION UNDER WAY"},
    {"APPEL AU 911…", "CALLING 911..."},
    {"nord", "north"},
    {"nord-est", "north-east"},
    {"est", "east"},
    {"sud-est", "south-east"},
    {"sud", "south"},
    {"sud-ouest", "south-west"},
    {"ouest", "west"},
    {"nord-ouest", "north-west"},
    {"braquage", "robbery"},
    {"individu armé", "armed individual"},
    {"coups de feu", "shots fired"},
    {"bagarre", "fight"},
    {"non", "no"},
    {"oui", "yes"},
    {"rares", "rare"},
    {"fréquents", "frequent"},
    {"Appeler le 911", "Call 911"},
    {"Mod actif", "Mod enabled"},
    {"Aussi PNJ contre PNJ", "Also NPC against NPC"},
    {"Aussi sans arme à feu", "Also without a firearm"},
    {"Aussi personnages de mission", "Also mission characters"},
    {"Tir sans sommation", "Shoot on sight"},
    {"Témoin nécessaire", "Witness required"},
    {"Renforts", "Backup"},
    {"Étoiles au départ", "Starting stars"},
    {"Étoiles au maximum", "Maximum stars"},
    {"Renforts en voiture", "Backup by car"},
    {"Police du jeu (autonome)", "Game's own police (autonomous)"},
    {"Vie de la ville", "City life"},
    {"Criminels organisés", "Organized criminals"},
    {"Radio de la police", "Police radio"},
    {"Forcené (tireur fou)", "Active shooter"},
    {"Déclencher un forcené", "Trigger an active shooter"},
    {"Affichage du mod à l'écran", "Mod display on screen"},
    {"Langue", "Language"},
    {"français", "French"},
    {"auto (langue de Windows)", "auto (Windows language)"},
    {"prise d'otage", "hostage taking"},
    {"agression armée", "armed assault"},
    {"émeutier", "rioter"},
    {"détenu évadé", "escaped inmate"},
    {"Unité %d : PRISE D'OTAGE ! Personne ne tire. On négocie", "Unit %d: HOSTAGE SITUATION! Hold your fire. We negotiate"},
    {"Prise d'otage : la police ne tire plus. Vous avez 30 secondes", "Hostage situation: police hold their fire. You have 30 seconds"},
    {"Central : preneur d'otage neutralisé, l'otage est sain et sauf", "Dispatch: hostage taker down, the hostage is safe"},
    {"Vous avez sauvé l'otage", "You saved the hostage"},
    {"L'otage est libre", "The hostage is free"},
    {"Unité %d : il a exécuté l'otage ! Feu à volonté", "Unit %d: he executed the hostage! Fire at will"},
    {"L'otage a été exécuté", "The hostage was executed"},
    {"Unité %d : l'otage est à terre ! Feu à volonté", "Unit %d: hostage down! Fire at will"},
    {"Le preneur d'otage hurle : reculez !", "The hostage taker yells: back off!"},
    {"Unité %d : l'otage s'échappe ! Feu à volonté", "Unit %d: the hostage is running! Fire at will"},
    {"Il lâche l'otage et se jette sur vous !", "He lets the hostage go and comes at you!"},
    {"Unité %d : il relâche l'otage et se rend. On l'interpelle", "Unit %d: he releases the hostage and surrenders. Taking him in"},
    {"Le preneur d'otage se rend", "The hostage taker surrenders"},
    {"Vous l'avez manqué : il tire sur l'otage !", "You missed: he shoots the hostage!"},
    {"PRISE D'OTAGE : %d s, %.0f m au %s. La police ne tire pas", "HOSTAGE SITUATION: %d s, %.0f m %s. Police hold their fire"},
    {"Central : convoi pénitentiaire en transit, %.0f m au %s. Gardez vos distances", "Dispatch: prison convoy in transit, %.0f m %s. Keep your distance"},
    {"CONVOI ATTAQUÉ ! Véhicule en travers, individus armés, %.0f m au %s. Renforts immédiats", "CONVOY UNDER ATTACK! Vehicle blocking the road, armed men, %.0f m %s. Immediate backup"},
    {"Embuscade : des hommes armés attaquent le convoi !", "Ambush: armed men are attacking the convoy!"},
    {"Convoi : assaillants neutralisés, le détenu reste sous clé", "Convoy: attackers down, the inmate stays locked up"},
    {"Vous avez défendu le convoi : la police vous remercie", "You defended the convoy: the police thank you"},
    {"L'attaque du convoi a échoué", "The attack on the convoy failed"},
    {"ÉVASION ! Le détenu est sorti du fourgon, %s de vous", "BREAKOUT! The inmate is out of the van, %s of you"},
    {"Évasion réussie, grâce à vous", "Breakout successful, thanks to you"},
    {"Évasion : le détenu s'échappe !", "Breakout: the inmate is escaping!"},
    {"CONVOI ATTAQUÉ : %d assaillant(s), %d garde(s), %.0f m au %s", "CONVOY UNDER ATTACK: %d attacker(s), %d guard(s), %.0f m %s"},
    {"Les évadés prennent la fuite en véhicule, %s", "The fugitives are fleeing by car, %s"},
    {"Central : le détenu évadé s'enfuit à pied, %s. Interpellez-le", "Dispatch: the escaped inmate is fleeing on foot, %s. Take him in"},
    {"Central : attroupement hostile, %.0f m au %s. Des témoins crient à la bavure", "Dispatch: hostile crowd, %.0f m %s. Witnesses are calling it police brutality"},
    {"La foule gronde : le quartier est sur le point de basculer", "The crowd is growling: the neighborhood is about to snap"},
    {"Central : le calme revient dans le secteur", "Dispatch: the area is calming down"},
    {"L'émeute s'éteint", "The riot dies down"},
    {"Ça dégénère ! La foule s'en prend aux agents. Renforts immédiats", "It's getting out of hand! The crowd is attacking officers. Immediate backup"},
    {"Le quartier bascule : émeute !", "The neighborhood snaps: riot!"},
    {"Central : émeute en cours, évitez le secteur", "Dispatch: riot in progress, avoid the area"},
    {"Unité %d : on recule, ils sont trop nombreux", "Unit %d: falling back, there are too many of them"},
    {"Central : le quartier est bouclé, toutes les unités sur place", "Dispatch: the area is sealed off, all units on scene"},
    {"Unité %d : jets de projectiles, un agent blessé", "Unit %d: objects thrown, one officer hurt"},
    {"ÉMEUTE : %d émeutier(s), depuis %d:%02d, %.0f m au %s", "RIOT: %d rioter(s), for %d:%02d, %.0f m %s"},
    {"ATTROUPEMENT HOSTILE : %d personne(s), depuis %d:%02d, %.0f m au %s", "HOSTILE CROWD: %d people, for %d:%02d, %.0f m %s"},
    {"Central : la nuit tombe, toutes les patrouilles en alerte", "Dispatch: night is falling, all patrols on alert"},
    {"La nuit tombe : les rues deviennent dangereuses", "Night falls: the streets are getting dangerous"},
    {"Pas assez de passants ici pour une prise d'otage", "Not enough bystanders here for a hostage situation"},
    {"Pas de route libre pour un convoi ici", "No clear road for a convoy here"},
    {"Pas assez de monde ici pour une émeute", "Not enough people here for a riot"},
    {"Nuit dangereuse", "Dangerous nights"},
    {"Lampes des armes la nuit", "Weapon lights at night"},
    {"\xC3\x89toiles au-dessus des suspects", "Stars above suspects"},
    {"Validez pour appeler la police", "Select to call the police"},
    {"Vous \xC3\xAAtes recherch\xC3\xA9 : pas de prise de service", "You are wanted: you cannot go on duty"},
    {"Descendez du v\xC3\xA9hicule pour prendre votre service", "Get out of the vehicle to go on duty"},
    {"Prise de service impossible dans cette version du jeu", "Going on duty is not possible in this game version"},
    {"Le jeu enregistre : r\xC3\xA9" "essayez dans un instant", "The game is saving: try again in a moment"},
    {"Aucun agent disponible", "No officer available"},
    {"Le jeu a refus\xC3\xA9 la prise de service", "The game refused to put you on duty"},
    {"911 : rien \xC3\xA0 signaler pr\xC3\xA8s de vous", "911: nothing to report near you"},
    {"Prise de service impossible pendant une mission", "You cannot go on duty during a mission"},
    {"911 : indisponible pendant une mission", "911: unavailable during a mission"},
    {"FUSIL \xC3\x80 POMPE", "PUMP SHOTGUN"},
    {"Le prendre dans le coffre de votre voiture", "Take it from your car's trunk"},
    {"Aucune voiture de service", "No patrol car"},
    {"Approchez-vous de votre voiture", "Get closer to your car"},
    {"Le fusil est d\xC3\xA9j\xC3\xA0 pris", "The shotgun is already taken"},
    {"Le jeu a refus\xC3\xA9 le fusil", "The game refused the shotgun"},
    {"Fusil \xC3\xA0 pompe pris dans le coffre", "Pump shotgun taken from the trunk"},
    {"De retour en service, \xC3\xA0 bord d'une nouvelle voiture", "Back on duty, aboard a new patrol car"},
    {"Pause en mission et zone de gang", "Pause in missions and gang areas"},
    {"L\xC3\xA9gitime d\xC3\xA9" "fense (pas d'\xC3\xA9toiles pour vous)", "Self-defence (no stars for you)"},
    {"Fusillades de rue du jeu", "The game's street shootouts"},
    {"Le suspect s'est \xC3\xA9" "chapp\xC3\xA9", "The suspect got away"},
    {"Sir\xC3\xA8ne muette (votre voiture)", "Silent siren (your car)"},
    {"V\xC3\xA9hicule de service", "Duty vehicle"},
    {"Voiture de police apprise : disponible dans le choix du v\xC3\xA9hicule de service", "Police car learned: now available as a duty vehicle"},
    {"Au hasard", "Random"},
    {"Moto de police", "Police motorcycle"},
    {"4x4 de police Montagne", "Police SUV Montagne"},
    {"4x4 de police Landstalker", "Police SUV Landstalker"},
    {"Pick-up de police Bison", "Police pickup Bison"},
    {"%s : disponible", "%s: available"},
    {"%s : pas encore vu en jeu (indisponible pour l'instant)", "%s: not seen in game yet (unavailable for now)"},
    {"%s : pas encore vu en jeu, v\xC3\xA9hicule au hasard", "%s: not seen in game yet, random vehicle"},
    {"%s : aper\xC3\xA7u indisponible", "%s: preview unavailable"},
    {"ROUTE", "ROAD"},
    {"Circulation et barrage", "Traffic and roadblock"},
    {"Patrouille, ambulance, 911", "Patrol, ambulance, 911"},
    {"Fouiller le v\xC3\xA9hicule et le conducteur", "Search the vehicle and the driver"},
    {"Fin du contr\xC3\xB4le : il remonte et repart", "End of the stop: the driver gets back in and leaves"},
    {"Feux seuls : la voiture de devant s'arr\xC3\xAAte", "Lights only: the car ahead stops"},
    {"Feux et sir\xC3\xA8ne : les voitures s'\xC3\xA9" "cartent", "Lights and siren: cars move aside"},
    {"TOUT RETIRER", "REMOVE ALL"},
    {"Lever le barrage", "Lift the roadblock"},
    {"Fl\xC3\xA8" "ches ou stick droit : choisir   Entr\xC3\xA9" "e / A : valider   \xC3\x89" "chap / B : retour", "Arrows or right stick: choose   Enter / A: confirm   Esc / B: back"},
    {"FOUILLE : V\xC3\x89HICULE ET CONDUCTEUR", "SEARCH: VEHICLE AND DRIVER"},
    {"Fouille du v\xC3\xA9hicule et du conducteur...", "Searching the vehicle and the driver..."},
    {"\xC3\x89TOILE", "STAR"},
    {"Le d\xC3\xA9signer comme recherch\xC3\xA9 : une \xC3\xA9toile de plus", "Flag as wanted: one more star"},
    {"Central, individu recherch\xC3\xA9 devant moi", "Dispatch, wanted individual in front of me"},
    {"Central, on monte d'un cran sur ce suspect", "Dispatch, raise the level on this suspect"},
    {"d\xC3\xA9sign\xC3\xA9 par un policier", "flagged by an officer"},
    {"\xC3\x89toiles des criminels", "Criminals' stars"},
    {"R\xC3\xA9glage manuel", "Manual setting"},
    {"Comme le joueur", "Same as the player"},
    {"Central : coups de feu, activit\xC3\xA9 de gang signal\xC3\xA9" "e. Unit\xC3\xA9s en route", "Dispatch: shots fired, gang activity reported. Units en route"},
    // ---- mode policier (modules pp_*.h) ----
    {"Amendes vers\xC3\xA9" "es dans votre portefeuille : %d $", "Fines paid into your wallet: $%d"},
    {"Amendes et primes vers\xC3\xA9" "es dans votre portefeuille : %d $", "Fines and bonuses paid into your wallet: $%d"},
    {"Prime d'arrestation : %d $", "Arrest bonus: $%d"},
    {"Ne bougez plus ! Mains dans le dos", "Don't move! Hands behind your back"},
    {"Central : coups de feu dans la foule, plusieurs victimes. Toutes les unit\xC3\xA9s", "Dispatch: shots fired in the crowd, multiple victims. All units"},
    {"arme \xC3\xA0 feu", "firearm"},
    {"couteau", "knife"},
    {"stup\xC3\xA9" "fiants", "drugs"},
    {"mandat d'arr\xC3\xAAt", "arrest warrant"},
    {"permis invalide", "invalid licence"},
    {"ivresse", "drunkenness"},
    {"faux papiers", "forged papers"},
    {"nervosit\xC3\xA9", "nervousness"},
    {"v\xC3\xA9hicule vol\xC3\xA9", "stolen vehicle"},
    {"d\xC3\xA9" "faut d'assurance", "no insurance"},
    {"\xC3\xA9quipement d\xC3\xA9" "fectueux", "defective equipment"},
    {"exc\xC3\xA8s de vitesse", "speeding"},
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
    {"Aucun v\xC3\xA9hicule devant vous", "No vehicle in front of you"},
    {"V\xC3\xA9hicule sans conducteur", "Vehicle has no driver"},
    {"Allumez vos gyrophares", "Turn on your emergency lights"},
    {"Trop loin", "Too far"},
    {"Action en cours", "Action in progress"},
    {"Action impossible", "Action not possible"},
    {"Interceptez d'abord le v\xC3\xA9hicule", "Pull the vehicle over first"},
    {"Descendez et approchez-vous", "Get out and move closer"},
    {"Le conducteur est d\xC3\xA9j\xC3\xA0 descendu", "The driver is already out"},
    {"Le conducteur est au volant", "The driver is at the wheel"},
    {"Faites d'abord descendre le conducteur", "Order the driver out first"},
    {"Approchez-vous du v\xC3\xA9hicule", "Move closer to the vehicle"},
    {"Ce conducteur ne peut pas \xC3\xAAtre contr\xC3\xB4l\xC3\xA9", "This driver cannot be stopped"},
    {"Suspect recherch\xC3\xA9 : poursuivez-le", "Wanted suspect: pursue him"},
    {"Police ! Rangez-vous sur le c\xC3\xB4t\xC3\xA9", "Police! Pull over"},
    {"Interception en cours...", "Pulling the vehicle over..."},
    {"Central, refus d'obtemp\xC3\xA9rer, je prends en chasse", "Dispatch, driver failed to stop, I am in pursuit"},
    {"D\xC3\xA9lit de fuite : poursuite !", "Driver is fleeing: pursuit!"},
    {"V\xC3\xA9hicule immobilis\xC3\xA9. Approchez-vous du conducteur", "Vehicle stopped. Walk up to the driver"},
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
    {"Mandat d'arr\xC3\xAAt : arr\xC3\xAAtez le conducteur", "Arrest warrant: arrest the driver"},
    {"Soufflez dans l'\xC3\xA9thylotest", "Blow into the breathalyser"},
    {"\xC3\x89thylotest en cours...", "Breath test in progress..."},
    {"Coupez le moteur et descendez du v\xC3\xA9hicule", "Turn off the engine and step out of the vehicle"},
    {"Le conducteur refuse de descendre", "The driver refuses to get out"},
    {"Remontez dans votre v\xC3\xA9hicule", "Get back in your vehicle"},
    {"Fouille du v\xC3\xA9hicule...", "Searching the vehicle..."},
    {"FOUILLE DU V\xC3\x89HICULE", "VEHICLE SEARCH"},
    {"Dans le coffre : %s", "In the boot: %s"},
    {"roue de secours", "spare wheel"},
    {"sac de sport", "gym bag"},
    {"outils", "tools"},
    {"courses", "groceries"},
    {"Vous pouvez repartir. Bonne route", "You are free to go. Drive safely"},
    {"Simple avertissement pour cette fois. Soyez prudent", "Just a warning this time. Drive carefully"},
    {"Tenez... voil\xC3\xA0", "Here... take it"},
    {"Jamais de la vie !", "Not a chance!"},
    {"Le conducteur est \xC3\xA0 terre", "The driver is down"},
    {"Contr\xC3\xB4le abandonn\xC3\xA9 : le v\xC3\xA9hicule repart", "Stop abandoned: the vehicle drives off"},
    {"Interception : le v\xC3\xA9hicule se range", "Traffic stop: the vehicle is pulling over"},
    {"Contr\xC3\xB4le routier : %s - roue (G) pour la suite", "Traffic stop: %s - wheel (G) for what comes next"},
    {"Maximum atteint (4 unit\xC3\xA9s)", "Maximum reached (4 units)"},
    {"Aucune voiture de police connue", "No known police car"},
    {"Ralentissez pour poser le barrage", "Slow down to set up the roadblock"},
    {"Maximum atteint (16 objets)", "Maximum reached (16 objects)"},
    {"Une herse est d\xC3\xA9j\xC3\xA0 pos\xC3\xA9" "e", "A spike strip is already down"},
    {"Rien \xC3\xA0 retirer", "Nothing to remove"},
    {"Aucun barrage en place", "No roadblock in place"},
    {"Circulation d\xC3\xA9j\xC3\xA0 arr\xC3\xAAt\xC3\xA9" "e", "Traffic already stopped"},
    {"La circulation n'est pas arr\xC3\xAAt\xC3\xA9" "e", "Traffic is not stopped"},
    {"Aucun v\xC3\xA9hicule retenu", "No vehicle held"},
    {"Emplacement occup\xC3\xA9 : d\xC3\xA9placez-vous un peu", "Spot occupied: move a little"},
    {"Le jeu a refus\xC3\xA9 la voiture du barrage", "The game refused the roadblock car"},
    {"Barrage : unit\xC3\xA9 %d en position", "Roadblock: unit %d in position"},
    {"Central, barrage en place, unit\xC3\xA9 %d", "Dispatch, roadblock in place, unit %d"},
    {"Objet introuvable dans cette version du jeu", "Object not found in this game version"},
    {"Le jeu a refus\xC3\xA9 l'objet", "The game refused the object"},
    {"C\xC3\xB4nes pos\xC3\xA9s", "Cones placed"},
    {"Barri\xC3\xA8re pos\xC3\xA9" "e", "Barrier placed"},
    {"Herse pos\xC3\xA9" "e", "Spike strip placed"},
    {"Dernier \xC3\xA9l\xC3\xA9ment retir\xC3\xA9", "Last item removed"},
    {"Barrage lev\xC3\xA9", "Roadblock lifted"},
    {"Circulation arr\xC3\xAAt\xC3\xA9" "e ! Restez o\xC3\xB9 vous \xC3\xAAtes", "Traffic stopped! Stay where you are"},
    {"Circulation arr\xC3\xAAt\xC3\xA9" "e autour de vous", "Traffic stopped around you"},
    {"Vous vous \xC3\xA9loignez : la circulation reprend", "You are moving away: traffic resumes"},
    {"Circulez !", "Move along!"},
    {"La circulation reprend", "Traffic resumes"},
    {"Vous, avancez", "You, move forward"},
    {"Un v\xC3\xA9hicule passe (%d encore retenus)", "One vehicle goes through (%d still held)"},
    {"Barrage : %d unit\xC3\xA9(s)", "Roadblock: %d unit(s)"},
    {"circulation arr\xC3\xAAt\xC3\xA9" "e, %d v\xC3\xA9hicule(s) retenu(s)", "traffic stopped, %d vehicle(s) held"},
    {"D\xC3\xA9j\xC3\xA0 menott\xC3\xA9", "Already handcuffed"},
    {"Il se rend d\xC3\xA9j\xC3\xA0", "Already surrendering"},
    {"Laissez-lui le temps de r\xC3\xA9pondre", "Give him time to answer"},
    {"Police ! Mains en l'air, ne bougez plus !", "Police! Hands up, don't move!"},
    {"Il se rend : menottez-le", "He surrenders: cuff him"},
    {"Il refuse de se rendre", "He refuses to surrender"},
    {"Il baisse les mains et repart", "He lowers his hands and walks away"},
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
    {"La personne menott\xC3\xA9" "e, trop loin de vous, a \xC3\xA9t\xC3\xA9 rel\xC3\xA2" "ch\xC3\xA9" "e", "The handcuffed person, too far from you, was released"},
    {"La personne gard\xC3\xA9" "e est morte", "The person in custody has died"},
    {"Votre voiture de service est trop loin", "Your service car is too far"},
    {"Plus de place \xC3\xA0 l'arri\xC3\xA8re", "No room left in the back"},
    {"Montez \xC3\xA0 l'arri\xC3\xA8re", "Get in the back"},
    {"Suspect \xC3\xA0 bord. Demandez un transport ou gardez-le avec vous", "Suspect on board. Request a transport or keep him with you"},
    {"Impossible de le faire monter dans la voiture", "Could not get him into the car"},
    {"Aucune personne \xC3\xA0 transporter", "Nobody to transport"},
    {"Un transport est d\xC3\xA9j\xC3\xA0 en route", "A transport is already on its way"},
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
    {"Indisponible", "Unavailable"},
    {"EN SERVICE %02d:%02d", "ON DUTY %02d:%02d"},
    {"Contr\xC3\xB4le routier en cours", "Traffic stop in progress"},
    {"Garde \xC3\xA0 vue : %d", "In custody: %d"},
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
    {"Dossier du jeu sur les suspects", "Game's wanted record on suspects"},
    {"Émeutes la nuit", "Riots at night"},
    {"Essai : appeler la police du jeu", "Test: call the game's own police"},
    {"Essai : dossier de joueur (relev\xC3\xA9)", "Test: player record (survey)"},
    {"Essai : dossier pour un criminel", "Test: record for a criminal"},
    {"Essai : dossier attach\xC3\xA9 au criminel", "Test: record attached to the criminal"},
    {"Essai : dossier impossible", "Test: record not possible"},
    {"Essai : relev\xC3\xA9 \xC3\xA9" "crit dans le journal", "Test: survey written to the log"},
    {"Essai : police du jeu appelée, voir le journal", "Test: game police called, see the log"},
    {"Essai : la police du jeu ne peut pas être appelée", "Test: the game's police cannot be called"},
    {"Déclencher une prise d'otage", "Trigger a hostage situation"},
    {"Déclencher un convoi attaqué", "Trigger a convoy ambush"},
    {"Déclencher une émeute", "Trigger a riot"},
    // (27/12) module plus
    {"La personne semble %s", "The person seems %s"},
    {"polie", "polite"},
    {"agacée", "annoyed"},
    {"paniquée", "panicked"},
    {"arrogante", "cocky"},
    {"fatiguée", "tired"},
    {"bavarde", "chatty"},
    {"ivre", "drunk"},
    {"Sa main glisse vers sa ceinture...", "His hand slides toward his belt..."},
    {"Il jette des regards autour de lui...", "He keeps glancing around..."},
    {"Police ! Montrez vos mains !", "Police! Show me your hands!"},
    {"Il lève les mains", "He raises his hands"},
    {"Il ne bouge pas et vous défie", "He stands his ground and defies you"},
    {"Coéquipier indisponible", "Partner unavailable"},
    {"Central, je prends un coéquipier", "Dispatch, I'm taking a partner"},
    {"Un coéquipier vous accompagne", "A partner is with you"},
    {"Votre coéquipier reprend sa patrouille", "Your partner goes back on patrol"},
    {"Votre coéquipier est à terre !", "Your partner is down!"},
    {"Pas de place à côté de vous pour votre coéquipier", "No seat next to you for your partner"},
    {"COÉQUIPIER", "PARTNER"},
    {"Un agent vous accompagne, ou le renvoyer", "An officer rides with you, or dismiss him"},
    {"Un suspect braque un passant !", "A suspect is robbing a passerby!"},
    {"Le suspect abandonne sa voiture et fuit à pied !", "The suspect bails out and runs!"},
    // (27/12) evenements au hasard, vol a l'arrache, fuyard arme, types de conducteurs
    {"Fréquence des événements", "Event frequency"},
    {"EN SERVICE", "ON DUTY"},
    {"Calage des \xC3\xA9toiles", "Star sync"},
    {"Couleur de la voiture", "Car colour"},
    {"Phares de nuit", "Night headlights"},
    {"laiss\xC3\xA9s au jeu", "left to the game"},
    {"m\xC3\xA9thode 1", "method 1"},
    {"Tournez la cam\xC3\xA9ra : l'\xC3\xA9toile d'essai doit rester sur la voiture", "Turn the camera: the test star must stay on the car"},
    {"L'\xC3\xA9toile part du c\xC3\xB4t\xC3\xA9 o\xC3\xB9 vous tournez : gauche. De l'autre : droite", "Star slides the way you turn: go left. The other way: go right"},
    {"HORS SERVICE", "OFF DUTY"},
    {"Conducteur introuvable", "Driver not found"},
    {"Rarement", "Rarely"},
    {"Parfois", "Sometimes"},
    {"Souvent", "Often"},
    {"Un événement est déjà en cours", "An event is already in progress"},
    {"Événements au hasard", "Random events"},
    {"Lancer un événement aléatoire", "Start a random event"},
    {"Aucun événement possible ici pour l'instant", "No event possible here right now"},
    {"Un événement commence près de vous", "An event is starting near you"},
    {"vol à l'arraché", "bag snatching"},
    {"Vol à l'arraché : le voleur s'enfuit en courant !", "Bag snatching: the thief is running away!"},
    {"Aucun passant ici pour un vol à l'arraché", "Nobody here for a bag snatching"},
    {"Le suspect sort de sa voiture, une arme à la main !", "The suspect gets out of the car, gun in hand!"},
    {"Ses mains tremblent sur le volant", "His hands are shaking on the wheel"},
    {"Il ne s'arrête pas", "He is not stopping"},
    {"Pourquoi vous m'arrêtez ? Je n'ai rien fait", "Why are you stopping me? I did nothing"},
    {"Il refuse : insistez", "He refuses: insist"},
    {"Il descend et s'enfuit !", "He gets out and runs!"},
    {"Conduite dangereuse signalée près de vous", "Reckless driver reported near you"},
    // (27/12 soir) radar
    {"RADAR", "RADAR"},
    {"Vitesse et plaque, devant et derrière : marche / arrêt", "Speed and plate, front and rear: on / off"},
    {"VERROU RADAR", "LOCK RADAR"},
    {"Figer la lecture du radar, ou la libérer", "Freeze the radar reading, or release it"},
    {"DEVANT", "FRONT"},
    {"DERRIÈRE", "REAR"},
    {"EXCÈS", "SPEEDING"},
    {"Radar allumé", "Radar on"},
    {"Radar coupé", "Radar off"},
    {"Radar libéré", "Radar released"},
    {"Radar verrouillé : %s, %.0f km/h", "Radar locked: %s, %.0f km/h"},
    {"Montez dans votre voiture", "Get in your car"},
    {"Allumez d'abord le radar", "Turn the radar on first"},
    {"Aucun véhicule au radar", "No vehicle on radar"},
    // a la fin : ajoutes apres l'envoi des 720 premiers textes aux traducteurs (traductions dans langues/generer.py)
    {"d'origine", "original"},
    {"blanche", "white"},
    {"Prime : suspect neutralis\xC3\xA9 (%d \xC3\xA9toile(s)) : %d $", "Bounty: suspect neutralized (%d star(s)): $%d"},    // (28/12) carriere, telephone, armurerie (langues/ajouts.py)
    {"Appeler la police", "Call the police"},
    {"M\xC3\xA9" "decin", "Medic"},
    {"Profil", "Profile"},
    {"Armurerie", "Armoury"},
    {"Paie", "Pay rate"},
    {"Prochain grade : %s", "Next rank: %s"},
    {"Grade maximal", "Top rank"},
    {"Services", "Shifts"},
    {"Arrestations", "Arrests"},
    {"Criminels neutralis\xC3\xA9s", "Criminals neutralized"},
    {"Amendes", "Fines"},
    {"Argent gagn\xC3\xA9", "Money earned"},
    {"Gains de ce service", "This shift's earnings"},
    {"DE SERVICE", "ISSUED"},
    {"\xC3\x89QUIP\xC3\x89" "E", "EQUIPPED"},
    {"DISPONIBLE", "AVAILABLE"},
    {"Retour", "Back"},
    {"Prendre / retirer", "Take / remove"},
    {"Choisir", "Select"},
    {"Promotion : vous \xC3\xAAtes maintenant %s", "Promotion: you are now %s"},
    {"%s : grade %s requis", "%s: rank %s required"},
    {"%s : ajout\xC3\xA9 \xC3\xA0 votre \xC3\xA9quipement", "%s added to your loadout"},
    {"%s : retir\xC3\xA9 de votre \xC3\xA9quipement", "%s removed from your loadout"},
    {"Le jeu a refus\xC3\xA9 cette arme", "The game refused this weapon"},
    {"M\xC3\xA9" "decin : vous \xC3\xAAtes soign\xC3\xA9", "Medic: you have been treated"},
    {"M\xC3\xA9" "decin indisponible (%d s)", "Medic unavailable (%d s)"},
    {"Fusil \xC3\xA0 pompe : grade %s requis", "Shotgun: rank %s required"},
    {"Votre grade : %s", "Your rank: %s"},
    {"Pistolets", "Pistols"},
    {"Revolvers", "Revolvers"},
    {"Pistolets-mitrailleurs", "SMGs"},
    {"Fusils \xC3\xA0 pompe", "Shotguns"},
    {"Fusils d'assaut", "Assault rifles"},
    {"Fusils tactiques", "Tactical rifles"},
    {"Fusils de pr\xC3\xA9" "cision", "Sniper rifles"},
    {"Mitrailleuses", "Machine guns"},
    {"Lanceurs", "Launchers"},
    {"Projectiles", "Thrown"},
    {"Sp\xC3\xA9" "cial", "Special"},
    {"Corps \xC3\xA0 corps", "Melee"},
    {"Outils", "Tools"},
    {"Sport", "Sports"},
    {"Divers", "Other"},
    {"Grades", "Ranks"},
    {"Primes", "Bounties"},
    {"Arrestation", "Arrest"},
    {"%d \xC3\xA9toile(s)", "%d star(s)"},
    {"Vie", "Health"},
    {"Gilet", "Vest"},
    {"Aucun", "None"},
    {"L\xC3\xA9ger", "Light"},
    {"Lourd", "Heavy"},
    {"Neutralis\xC3\xA9s", "Neutralized"},
    {"Pompiers", "Fire department"},
    {"Pompiers en route", "Fire department on the way"},
    {"Pompiers indisponibles pour l'instant", "Fire department unavailable right now"},
    {"Pompiers : feu \xC3\xA9teint, on repart", "Fire department: fire out, heading back"},
    {"%s remplace %s", "%s replaces %s"},
    {"Carri\xC3\xA8re (F3)", "Career (F3)"},
    {"Carri\xC3\xA8re : disponible en service", "Career: available on duty"},
    {"En service, seule l'application Police du t\xC3\xA9l\xC3\xA9phone est disponible", "On duty, only the Police app of the phone is available"},
};
#include "pp_langues.h"
static_assert(std::size(MOTS_LANGUES[0]) == std::size(MOTS_EN), "pp_langues.h : autant de textes que MOTS_EN");
const char* T(const char* fr) {
    const int l = langueActive();
    if (!fr || l == 1) return fr;
    const auto rendu = [l](size_t i) { return l >= 3 && l <= 12 && MOTS_LANGUES[l - 3][i][0] ? MOTS_LANGUES[l - 3][i] : MOTS_EN[i].en; };
    static SRWLOCK verrou = SRWLOCK_INIT;
    static std::unordered_map<const char*, size_t> rangs;  // l'adresse d'un texte deja traduit -> son rang (verifie a chaque fois)
    AcquireSRWLockShared(&verrou);
    const auto it = rangs.find(fr);
    const size_t connu = it != rangs.end() ? it->second : SIZE_MAX;
    ReleaseSRWLockShared(&verrou);
    if (connu != SIZE_MAX && !strcmp(MOTS_EN[connu].fr, fr)) return rendu(connu);
    for (size_t i = 0; i < std::size(MOTS_EN); i++)
        if (!strcmp(MOTS_EN[i].fr, fr)) {
            AcquireSRWLockExclusive(&verrou);
            if (rangs.size() < 4096) rangs[fr] = i;
            ReleaseSRWLockExclusive(&verrou);
            return rendu(i);
        }
    return fr;
}
void dire(const char* s) { if (cfg.avis) showNotification(T(s)); }  // un message du mod, si l'affichage est permis
void direNom(const char* modele, const char* nom) {  // un message avec un nom dedans (les deux traduits)
    char b[160];
    snprintf(b, sizeof(b), T(modele), T(nom));
    if (cfg.avis) showNotification(b);
}
void ecrire(const char* s, float x, float y, float h, uint32_t c, int a) { drawText(T(s), x, y, h, c, a); }

// ---- (27/12 soir) le style du mod --------------------------------------------------------------------------------------
// Demande du joueur : "une belle refonte graphique de tout ce qui est visuel". Un seul jeu de fonctions pour tous les
// panneaux : verre sombre (le jeu floute derriere), coins arrondis, filet clair, lisere bleu et rouge de la rampe, titres
// en Bahnschrift. [policier] style=0 rend les anciens rectangles pleins.
const uint32_t ST_HAUT = 0x121C30EE, ST_BAS = 0x070B15EE, ST_BLEU = 0x2D7DFFFF, ST_ROUGE = 0xFF4D5EFF, ST_OR = 0xFFC940FF, ST_TEXTE = 0xF4F7FBFF,
               ST_SOURD = 0x9FAEC4FF, ST_VERT = 0x53E08AFF;
bool stBeau() {
    static int v = -1;
    static ULONGLONG lu = 0;
    const ULONGLONG t = GetTickCount64();
    if (v < 0 || t - lu > 5000) lu = t, v = GetPrivateProfileIntW(L"policier", L"style", 1, g_ini.c_str()) ? 1 : 0;
    return v == 1;
}
void stPanneau(float x, float y, float w, float h, float r = 0.009f) {
    if (w <= 0.f || h <= 0.f) return;
    if (!stBeau()) { drawRect(x, y, w, h, 0x101418E0); return; }
    if (w > r && h > r * 2.f) drawBlur(x + r * 0.3f, y + r * 0.5f, w - r * 0.6f, h - r, 0.008f, 0);
    drawGradient(x, y, w, h, ST_HAUT, ST_BAS, 0, r, 0.f);
    drawGradient(x, y, w, h, 0xFFFFFF3A, 0xFFFFFF10, 0, r, 0.0011f);
}
void stLisere(float x, float y, float w) {  // la rampe en haut d'un panneau : moitie bleue, moitie rouge
    if (!stBeau() || w < 0.05f) return;
    const float e = 0.0030f, m = 0.007f, l = w * 0.5f - m - 0.0015f;
    drawGradient(x + m, y + 0.0040f, l, e, ST_BLEU, 0x2D7DFF50, 1, e * 0.5f, 0.f);
    drawGradient(x + w * 0.5f + 0.0015f, y + 0.0040f, l, e, 0xFF4D5E50, ST_ROUGE, 1, e * 0.5f, 0.f);
}
void stChoix(float x, float y, float w, float h) {  // la ligne qui a le curseur
    if (!stBeau()) { drawRect(x, y, w, h, 0xFFFFFF30); return; }
    drawGradient(x, y, w, h, 0x2D7DFF78, 0x2D7DFF12, 1, 0.005f, 0.f);
    drawGradient(x + 0.0015f, y + h * 0.20f, 0.0022f, h * 0.60f, ST_BLEU, ST_BLEU, 0, 0.0015f, 0.f);
}
void stTitre(const char* s, float x, float y, float taille, uint32_t c, int a) {  // deja traduit
    if (stBeau()) drawTextFont(s, x, y, taille, c, a, 3);
    else drawText(s, x, y, taille, c, a);
}
void stPastille(const char* s, float x, float y, float taille, uint32_t c) {  // une ligne d'etat : texte dans un petit panneau
    stPanneau(x, y, getTextWidth(s, taille) + 0.018f, taille + 0.009f, 0.006f);
    drawText(s, x + 0.009f, y + 0.0032f, taille, c, 0);
}
constexpr uint32_t hachage(const char* t) {
    uint32_t h = 0;
    for (; *t; t++) h += static_cast<unsigned char>(*t), h += h << 10, h ^= h >> 6;
    h += h << 3, h ^= h >> 11;
    return h + (h << 15);
}
bool g_telPretAff();
void pcFin();
void pcDebut();
void pcVerser();
void pcPrimeNeutralise(Ped e, int etoiles);
bool pcEstNotre(Entity e);
float pcVitesse(Vehicle v);
bool serviceEstMoi(Ped e);  // votre personnage, mis de cote pendant le service
bool serviceEnCours();
bool g_zoneScripteeVu();
int g_mission = -1;  // (22/12) l'histoire du jeu : 1 une mission est en cours, 0 non, -1 on ne sait pas (ViceHook : getFlowState)
bool arEstGarde(Ped e);
bool pcSujetEst(Ped e);
// (27/12) l'IA des criminels (pp_ia.h, inclus apres les modules du mode policier)
bool iaActif();                                  // [police] ia_criminels
bool iaVoiture();                                // elle mene aussi les conducteurs : [police] ia_voiture
void iaTick(ULONGLONG t);
Ped iaMenace(const Vector3& ou, float* dOut);    // la police la plus proche, vous compris en service
bool iaEstCriminel(Ped e);
bool iaIntouchable(Ped e);                       // jamais la cible d'un criminel
bool iaVictime(Ped e);                           // tenue en respect par un criminel
bool iaPeutOrdre(Ped e, bool aPied);
bool iaTenu(Ped e);                              // menotte, controle, arrete, rendu, ou personnage de script
bool iaMenottage(Ped e);                         // vous lui posez les menottes en ce moment
void iaReprendre(Ped e);
void iaOubli(Ped e);
void iaFermer();
void iaATire(Ped e, ULONGLONG t);
void iaEnragerPlusTard(Ped p);
// (27/12) evenements au hasard et conducteur ivre
bool lancerArrache(ULONGLONG t, bool force);     // pp_ia.h
bool pcControleEnCours();                        // un controle est en cours : rien d'autre ne part
bool caIvreLancer(ULONGLONG t);                  // pp_controle_auto.h
bool caIvreActif();
bool caIvreForce(Ped e);                         // ce conducteur est ivre, quel que soit le tirage de pcVerite
bool g_telCurseurAff();
void langueDuJeu() {
    if (essai(L"langue_du_jeu") < 0) return;
    essaiDebut(L"langue_du_jeu");
    const int l = LOCALIZATION::GET_CURRENT_LANGUAGE();
    essaiFin(L"langue_du_jeu");
    // numerotation habituelle de ces jeux : 0 anglais, 1 francais, 2 allemand, 3 italien, 4 espagnol, 5 portugais,
    // 6 polonais, 7 russe, 8 coreen, 9 chinois, 10 japonais, 11 espagnol (Mexique), 12 chinois simplifie
    static const int DU_JEU[13] = {2, 1, 5, 6, 3, 4, 8, 7, 11, 12, 10, 3, 12};
    if (l >= 0 && l <= 12) g_autoLangue = DU_JEU[l];
    logf("langue du jeu : %d ; textes du mod : langue %d (reglage langue=%d ; 1 francais, 2 anglais, 3 a 12 les autres)", l, langueActive(), cfg.langue);
}

// ---- fil radio : chaque etape d'une intervention est annoncee, comme sur un scanner de police -------------------------
void radio(const char* fmt, ...) {
    char b[200];
    va_list a;
    va_start(a, fmt);
    vsnprintf(b, sizeof(b), T(fmt), a);
    va_end(a);
    logf("radio : %s", b);
    // plus rien a l'ecran (21/12)
}
const char* versOu(const Vector3& de, const Vector3& vers) {  // la direction, sur la boussole du jeu (+y = nord)
    static const char* const ROSE[] = {"nord", "nord-est", "est", "sud-est", "sud", "sud-ouest", "ouest", "nord-ouest"};
    const float a = std::atan2(vers.x - de.x, vers.y - de.y) * 57.29578f;
    return T(ROSE[static_cast<int>(std::floor((a + 382.5f) / 45.f)) % 8]);
}
const char* nature(int grade, const char* pourquoi) {
    if (!strcmp(pourquoi, "braquage")) return T("braquage");
    if (!strcmp(pourquoi, "complice")) return T("individu armé");
    if (!strcmp(pourquoi, "prise d'otage")) return T("prise d'otage");
    if (!strcmp(pourquoi, "agression")) return T("agression armée");
    if (!strcmp(pourquoi, "émeutier")) return T("émeutier");
    if (!strcmp(pourquoi, "évadé")) return T("détenu évadé");
    if (!strcmp(pourquoi, VOL_ARRACHE)) return T(VOL_ARRACHE);
    return T(grade == 3 ? "coups de feu" : grade == 2 ? "individu armé" : "bagarre");
}
// ---- radio vivante : annonces d'ambiance (unite sur place, contact pris ou perdu) et bilan de fin d'intervention ------
// Les annonces d'ambiance attendent leur tour : une toutes les 12 s au plus, jamais dans les 4 s qui suivent une autre
// annonce, et celles qui ont trop attendu sont abandonnees. Tout passe par radio(), qui respecte le reglage "radio".
struct RvFiche {                 // ce que la radio retient d'une intervention, par id de fautif
    std::vector<Ped> agents;     // les policiers du mod engages sur cette fiche, chacun compte une fois
    std::vector<Vehicle> autos;  // les voitures deja arrivees sur place
    int tombes = 0;              // agents a terre
    bool visuel = false, perdu = false;
    ULONGLONG presT = 0, contactT = 0;  // dernier moment ou un policier etait pres du suspect, derniere annonce de contact
    Vector3 vuOu{};              // ou etait le suspect au dernier contact
};
struct RvAttente { std::string s; ULONGLONG des, expire; bool bilan; int contactId; };
std::map<int, RvFiche> g_rvFiches;
std::deque<RvAttente> g_rvAttente;
ULONGLONG g_rvAmbianceT, g_rvEmisT, g_rvTombeT, g_rvSuiviT;
Ped flicProche(const Vector3& ou, float* dOut);
void rvVider() {
    g_rvFiches.clear(), g_rvAttente.clear();
    g_rvAmbianceT = g_rvEmisT = g_rvTombeT = g_rvSuiviT = 0;
}
void rvAttendre(ULONGLONG t, ULONGLONG delai, ULONGLONG vie, bool bilan, int contactId, const char* fmt, ...) {
    char b[200];
    va_list a;
    va_start(a, fmt);
    vsnprintf(b, sizeof(b), T(fmt), a);
    va_end(a);
    if (!bilan && g_rvAttente.size() >= 4) { logf("radio vivante : file pleine, annonce abandonnee : %s", b); return; }
    g_rvAttente.push_back({b, t + delai, t + delai + vie, bilan, contactId});
}
void rvCompter(RvFiche& x, int id) {  // les policiers du mod affectes a cette fiche
    for (const Renfort& r : g_renforts) {
        if (r.cible != id || x.agents.size() >= 40) continue;
        bool connu = false;
        for (const Ped& e : x.agents) connu = connu || e == r.e;
        if (!connu) x.agents.push_back(r.e);
    }
}
// (a) une voiture du mod arrive a moins de 30 m du suspect : une annonce par voiture. La premiere est deja annoncee par
// "contact visuel avec le suspect" tant que ce contact n'a pas ete pris.
void rvSurPlace(const Renfort& r, const Fautif& f, ULONGLONG t) {
    if (r.d < 0.f || r.d >= 30.f || !r.voiture.valid()) return;
    RvFiche& x = g_rvFiches[f.id];
    for (const Vehicle& v : x.autos)
        if (v == r.voiture) return;
    const int rang = static_cast<int>(x.autos.size());
    if (rang >= 12) return;
    x.autos.push_back(r.voiture);
    const int unite = 11 + ((f.unite - 11 + 7 * rang) % 60 + 60) % 60;
    logf("radio vivante : voiture %d de la fiche %d sur place a %.0f m (unite %d)", rang + 1, f.id, r.d, unite);
    if (!f.contact) return;  // l'annonce de contact visuel, qui suit, vaut arrivee
    if (unite == f.unite) rvAttendre(t, 0, 10000, false, 0, "Unité %d sur place", unite);
    else rvAttendre(t, 0, 10000, false, 0, "Unité %d sur place, en appui de l'unité %d", unite, f.unite);
}
// (c) un policier du mod tombe : il est compte pour le bilan ; la demande de renfort n'est faite ici que si l'annonce
// "OFFICIER A TERRE" ne vient pas d'etre faite (agent tombe apres la cloture de sa fiche).
void rvAgentTombe(const Renfort& r, bool dejaAnnonce, ULONGLONG t, const Vector3& ici) {
    if (!ENTITY::DOES_ENTITY_EXIST(r.e)) return;  // efface par le jeu, pas tue
    const auto it = g_rvFiches.find(r.cible);
    if (it != g_rvFiches.end()) it->second.tombes++;
    logf("radio vivante : agent a terre (fiche %d, %s)", r.cible, dejaAnnonce ? "deja annonce" : "pas encore annonce");
    if (dejaAnnonce) { g_rvTombeT = t; return; }
    if (g_rvTombeT && t - g_rvTombeT < 20000) return;
    g_rvTombeT = t;
    radio("Agent à terre ! Demande de renforts, %s de vous", versOu(ici, ouEst(r.e)));
}
// (d) cloture d'une fiche : une ligne de bilan, quelques secondes apres l'annonce de fin.
void rvBilan(const Fautif& f, const char* raison, ULONGLONG t) {
    const auto it = g_rvFiches.find(f.id);
    if (it == g_rvFiches.end()) return;
    RvFiche& x = it->second;
    rvCompter(x, f.id);
    const int engages = static_cast<int>(x.agents.size());
    if (t >= f.appel && f.annonce && engages > 0) {
        const bool la = ENTITY::DOES_ENTITY_EXIST(f.e);
        const char* issue = "suspect en fuite";
        if (la && !vivant(f.e)) issue = "suspect abattu";
        else if (f.rendu || !strcmp(raison, "interpelle")) issue = "suspect interpellé";
        else if (f.enquete || !strcmp(raison, "enquete classee") || !strcmp(raison, "la police s'occupe de vous")) issue = "sans suite";
        const int secondes = static_cast<int>((t - f.appel) / 1000);
        logf("radio vivante : bilan fiche %d (%s) : %d s, %d agent(s), %d a terre, %d voiture(s) arrivee(s)", f.id, raison, secondes, engages, x.tombes,
             static_cast<int>(x.autos.size()));
        if (secondes >= 30 && strcmp(f.pourquoi, "émeutier") && !g_emeute.actif)  // pas un bilan par emeutier ni pour une affaire reglee en quelques secondes
            rvAttendre(t, 3500, 40000, true, 0, "Central : bilan unité %d, %d min %02d, %d agent(s) engagé(s), %d à terre, %s", f.unite, secondes / 60, secondes % 60,
                   engages, x.tombes, T(issue));
    }
    g_rvFiches.erase(it);
}
// A chaque balayage : (b) le contact avec chaque suspect, puis une annonce en attente si le fil est calme.
void rvMaj(ULONGLONG t) {
    if (t - g_rvSuiviT >= 1000) {
        g_rvSuiviT = t;
        for (auto it = g_rvFiches.begin(); it != g_rvFiches.end();) {  // fiches closes sans bilan (mod coupe, liste videe)
            if (fautifDe(it->first)) ++it;
            else it = g_rvFiches.erase(it);
        }
        for (Fautif& f : g_fautifs) {
            RvFiche& x = g_rvFiches[f.id];
            rvCompter(x, f.id);
            if (vivant(f.e)) {  // repere : un policier a moins de 40 m, ou vous-meme en service
                float dp = 1e9f;
                const Vector3 la = ouEst(f.e);
                if ((flicProche(la, &dp).valid() && dp < 40.f) || (serviceEnCours() && dist(la, g_ici) < 40.f)) f.repereT = t;
            }
            if (t < f.appel || !f.annonce || paisible(f) || !vivant(f.e)) continue;
            const Vector3 ou = ouEst(f.e);
            float d = 1e9f;
            if (!flicProche(ou, &d).valid()) d = 1e9f;
            if (d <= 55.f) x.presT = t;
            if (d < 40.f) {
                if (!x.visuel) {
                    x.visuel = true;
                    if (x.perdu && t - x.contactT > 20000) {
                        x.contactT = t;
                        rvAttendre(t, 0, 8000, false, 0, "Unité %d : contact repris, suspect %s de vous", f.unite, versOu(g_ici, ou));
                    } else if (!x.perdu && !f.contact) {  // premier contact, pris a pied ou par un policier du jeu
                        x.contactT = t;
                        rvAttendre(t, 0, 8000, false, f.id, "Unité %d : contact visuel, suspect %s de vous", f.unite, versOu(g_ici, ou));
                    }
                    x.perdu = false;
                    logf("radio vivante : contact avec le suspect de la fiche %d, policier a %.0f m", f.id, d);
                }
                x.vuOu = ou;
            } else if (x.visuel && d > 55.f && t - x.presT > 4000) {
                x.visuel = false, x.perdu = true;
                logf("radio vivante : contact perdu avec le suspect de la fiche %d, policier le plus proche a %.0f m", f.id, d < 1e8f ? d : -1.f);
                if (!f.cache && t - x.contactT > 20000) {  // "plus de visuel, on quadrille" est deja passe quand il se cache
                    x.contactT = t;
                    if (dist(x.vuOu, ou) > 6.f) rvAttendre(t, 0, 8000, false, 0, "Unité %d : on perd le contact, suspect en fuite cap %s", f.unite, versOu(x.vuOu, ou));
                    else rvAttendre(t, 0, 8000, false, 0, "Unité %d : on perd le contact, dernière position %s de vous", f.unite, versOu(g_ici, x.vuOu));
                }
            }
        }
    }
    while (!g_rvAttente.empty() && t > g_rvAttente.front().expire) {
        logf("radio vivante : annonce perimee, abandonnee : %s", g_rvAttente.front().s.c_str());
        g_rvAttente.pop_front();
    }
    if (g_rvAttente.empty() || t < g_rvAttente.front().des) return;
    const ULONGLONG derniere = std::min(t, std::max(g_rvEmisT, g_radio.empty() ? 0ULL : g_radio.back().t));  // la derniere annonce, quelle qu'elle soit (bornee a t : radio() date ses lignes apres le debut du balayage)
    if (derniere > t) return;  // une annonce vient de partir dans ce meme balayage (datee apres t) : on attend
    const RvAttente n = g_rvAttente.front();
    if (n.bilan ? t - derniere < 2500 : (t - derniere < 4000 || (g_rvAmbianceT && t - g_rvAmbianceT < 12000))) return;
    g_rvAttente.pop_front();
    if (n.contactId) {  // un premier contact : sans objet si l'annonce d'origine est passee entre-temps
        Fautif* f = fautifDe(n.contactId);
        if (!f || f->contact) return;
        f->contact = true;
    }
    if (!n.bilan) g_rvAmbianceT = t;
    g_rvEmisT = t;
    radio("%s", n.s.c_str());
}

uint64_t cleObjet(const char* nom) {
    for (const SpawnShelf& r : kProps)
        for (int g = 0; g < r.count; g++)
            for (int i = 0; i < r.groups[g].count; i++)
                if (!strcmp(r.groups[g].models[i].name, nom)) return r.groups[g].models[i].key;
    return 0;
}

// ---- chaleur de quartier : chaque incident chauffe son carre de 200 m ; la chaleur baisse de moitie en 20 minutes et
// reste d'une partie a l'autre (PoliceJustice.zones). Quartier chaud : appels plus rapides, une etoile de plus, patrouilles.
long long cleZone(const Vector3& v) {
    return (static_cast<long long>(std::floor(v.x / 200.f)) << 32) ^ static_cast<uint32_t>(static_cast<int>(std::floor(v.y / 200.f)));
}
float chaleur(const Vector3& v) {
    const auto it = g_zones.find(cleZone(v));
    if (it == g_zones.end()) return 0;
    return it->second.c * std::pow(0.5f, static_cast<float>(std::difftime(std::time(nullptr), it->second.maj)) / 1200.f);
}
void chauffer(const Vector3& v, float q) {
    Zone& z = g_zones[cleZone(v)];
    z.c = std::min(12.f, chaleur(v) + q), z.maj = std::time(nullptr);
    g_zonesSales = true;
    logf("quartier : chaleur %.1f", z.c);
}
std::wstring fichierZones() { return g_ini.substr(0, g_ini.find_last_of(L'.')) + L".zones"; }
void lireZones() {
    if (FILE* f = _wfopen(fichierZones().c_str(), L"rb")) {
        long long k, m;
        float c;
        while (fscanf(f, "%lld %f %lld", &k, &c, &m) == 3) g_zones[k] = {c, static_cast<time_t>(m)};
        fclose(f);
    }
}
void ecrireZones() {
    g_zonesSales = false;
    if (FILE* f = _wfopen(fichierZones().c_str(), L"wb")) {
        const time_t t = std::time(nullptr);
        for (const auto& z : g_zones)
            if (z.second.c * std::pow(0.5f, static_cast<float>(std::difftime(t, z.second.maj)) / 1200.f) > 0.2f)
                fprintf(f, "%lld %.2f %lld\n", z.first, z.second.c, static_cast<long long>(z.second.maj));
        fclose(f);
    }
}

// ---- chaine de signalement -----------------------------------------------------------------------------------------
// Un policier qui voit le crime reagit tout de suite. Sinon il faut qu'un passant appelle le 911 : tous ne le font pas
// (certains fuient, d'autres filment), l'appel dure de 4 a 13 s selon le temoin, le quartier et le monde autour, et il
// est perdu si le temoin tombe ou se fait intimider avant la fin. Un temoin panique peut aussi designer la mauvaise
// personne. Sans temoin, rien ne se passe : des coups de feu loin de tout le monde ne sont signales qu'une fois sur deux.
// Les suspects mis hors de combat (a terre, vivants) : sans cela le mod rouvrait leur affaire toutes les 6 s (vu le 21/12)
// et leurs etoiles revenaient. Pendant 3 minutes, plus aucune affaire contre eux.
struct ATerre { Ped e; ULONGLONG t; };
std::vector<ATerre> g_aTerre;
bool aTerre(Ped e, ULONGLONG t) {
    for (size_t i = g_aTerre.size(); i-- > 0;)
        if (t - g_aTerre[i].t > 180000 || !ENTITY::DOES_ENTITY_EXIST(g_aTerre[i].e)) g_aTerre.erase(g_aTerre.begin() + i);
    for (const ATerre& a : g_aTerre)
        if (a.e == e) return true;
    return false;
}
Fautif* creer(Ped e, const char* pourquoi, int grade, ULONGLONG appel, const char* par) {
    const ULONGLONG t = GetTickCount64();
    const Vector3 ou = ouEst(e);
    Fautif n;
    n.e = e, n.pourquoi = pourquoi, n.grade = grade, n.tirs = grade == 3, n.debut = t, n.appel = appel, n.fin = t + DUREE, n.id = g_prochainId++;
    n.bonus = chaleur(ou) >= 3.f ? 1 : 0;
    n.unite = 11 + n.id * 7 % 60;
    n.avisModele = modele(e);
    // (26/12 20:00, controle par 10 agents) celui qui est fiche PARCE QU'IL FUIT reste un fuyard : sans cela, des qu'une patrouille passait a
    // 70 m, 8 fois sur 10 il recevait un pistolet et un ordre de combat qui annulait sa fuite (fuyards qui freinent).
    if (!strcmp(pourquoi, "d\xC3\xA9lit de fuite") || !strcmp(pourquoi, "refus d'obtemp\xC3\xA9rer") || !strcmp(pourquoi, VOL_ARRACHE)) n.caractere = 0;
    // (27/12) personnage place par un script du jeu : fiche, mais aucun ordre de l'IA. Lu ICI, avant que la ligne suivante ne fasse de lui
    // une entite de mission, et pas seulement dans g_vus : cette liste date du passage precedent, un tireur qui arrive n'y est pas.
    if (!duMod(e) && !policier(e) && std::find(g_relaches.begin(), g_relaches.end(), e) == g_relaches.end()) {
        n.script = ENTITY::IS_ENTITY_A_MISSION_ENTITY(e) != FALSE;
        for (const Vu& v : g_vus) n.script = n.script || (v.e == e && v.script);
        if (n.script) logf("fautif : %s est un personnage de script : aucun ordre de l'IA", nom(e));
    }
    if (essai(L"entite_de_mission") > 0 && !ENTITY::IS_ENTITY_A_MISSION_ENTITY(e)) ENTITY::SET_ENTITY_AS_MISSION_ENTITY(e, TRUE, TRUE), n.garde = true;
    for (const Complice& c : g_complices)
        if (c.e == e && !c.solo) n.complice = true, n.caractere = 2, n.annonce = c.gang && g_gang.alerte;  // une seule annonce pour toute la bande
    if (n.complice && g_gang.actif && !g_gang.policeDes) g_gang.policeDes = std::max(appel, GetTickCount64()) + 15000 + n.id * 977 % 5000;
    if (n.complice && g_gang.actif && !g_gang.alerte && estDuGang(e)) {
        g_gang.alerte = true;
        radio("Central : braquage en bande, une dizaine de suspects arm\xC3\xA9s. Toutes unit\xC3\xA9s");
        n.annonce = true;
    }
    // (retire le 19/12 a la demande : plus d'enquete calme pour un delit mineur, la police poursuit comme pour le joueur)
    if (iaActif() && std::find(g_emeute.foule.begin(), g_emeute.foule.end(), e) != g_emeute.foule.end()) n.caractere = 2, n.reveille = true, n.amisAppeles = true;
    g_fautifs.push_back(n);
    if (!n.complice) chauffer(ou, grade == 3 ? 4.f : grade == 2 ? 2.f : 1.f);
    logf("fautif : %s (%s), gravite %d, signale par %s, appel de %.1f s%s", nom(e), pourquoi, grade, par,
         appel > t ? (appel - t) / 1000.f : 0.f, n.enquete ? ", enquete" : "");
    return &g_fautifs.back();
}
void marquer(Ped e, const char* pourquoi, int grade) {
    if (g_zoneScripteeVu()) return;  // mission ou zone scriptee : aucun nouveau suspect
    if (std::find(g_arretes.begin(), g_arretes.end(), e) != g_arretes.end()) return;
    for (Fautif& g : g_fautifs)  // deja connu : rien a chercher
        if (g.e == e) {
            if (grade > g.grade) g.grade = grade;
            if (grade == 3) g.tirs = true;
            return;
        }
    // Vous etes recherche : la police a deja affaire a vous. Seul un tireur l'interesse encore, et pas au-dela de 2 etoiles.
    if (g_recherche > 2 || (g_recherche > 0 && grade < 3)) return;
    const Vector3 ou = ouEst(e);
    const uint64_t m = modele(e);
    for (Fautif& g : g_fautifs)  // le jeu donne parfois deux references au meme pieton
        if (ENTITY::DOES_ENTITY_EXIST(g.e) && modele(g.e) == m && dist(ouEst(g.e), ou) < 2.f) {
            if (grade > g.grade) g.grade = grade;
            if (grade == 3) g.tirs = true;
            return;
        }
    const ULONGLONG t = GetTickCount64();
    if (aTerre(e, t)) return;  // hors de combat : son affaire est close, elle n'est pas rouverte
    creer(e, pourquoi, grade, t, "police");  // (26/12) plus d'appel a temoin : le crime est signale directement
}

// Ou faire apparaitre un renfort : a la place d'un passant deja present, entre 15 et 50 m du criminel et a plus de
// 15 m de vous. C'est un sol sur lequel le jeu a deja pose quelqu'un : aucune fonction de recherche de terrain n'est
// appelee (GET_SAFE_COORD_FOR_PED a fait planter le jeu le 18/12/2026).
bool point(const Vector3& ou, const Vector3& ici, int i, Vector3* out) {
    std::vector<Vector3> bons;
    for (const Vu& v : g_vus) {
        const float d = dist(v.ou, ou);
        if (d >= 15.f && d <= 50.f && dist(v.ou, ici) >= 15.f && std::fabs(v.ou.z - ou.z) < 12.f) bons.push_back(v.ou);
    }
    if (bons.empty()) return false;
    *out = bons[i % bons.size()];
    out->x += ((i * 7) % 5 - 2) * 0.6f, out->y += ((i * 3) % 5 - 2) * 0.6f;
    return true;
}


// Une voiture de police sur la route la plus proche d'un point a 80 m du criminel, avec un conducteur et un equipier.
// Les fonctions utilisees sont celles que ViceMenu emploie deja (route la plus proche, monter, rouler vers un point,
// sirene) ; aucune fonction de poursuite du jeu n'est appelee.
// Au volant, un policier ou un membre de gang qui voit une bagarre ou entend des tirs abandonne sa route : il entre en
// combat depuis son siege, et la voiture s'arrete ou repart ailleurs. Tant qu'il roule, ses reactions sont bloquees ;
// elles lui sont rendues quand il descend.
int& essai(const wchar_t* cle);
void essaiDebut(const wchar_t* cle);
void essaiFin(const wchar_t* cle);
void bloquer(Ped e, bool oui) {
    if (essai(L"bloquer_reactions") < 0) return;
    essaiDebut(L"bloquer_reactions");
    PED::SET_BLOCKING_OF_NON_TEMPORARY_EVENTS(e, oui ? TRUE : FALSE);
    essaiFin(L"bloquer_reactions");
}

// Un point de depart sur la route, a RAYON de CENTRE, dont le sens de circulation va vers CIBLE. Le jeu fait rouler ses
// conducteurs dans le sens de la voie : une voiture posee sur la voie d'en face part a l'oppose et fait un long detour.
// Quatre directions sont essayees, la voie la mieux orientee est gardee ; si aucune ne va vers la cible, la voiture est
// au moins tournee face a elle.
// Quatre facons de donner la route au conducteur, essayees a tour de role : le journal dit lesquelles arrivent.
//  0 : ordre "va a ce point", conduite 786468, redonne toutes les 4 s (la facon d'origine)
//  1 : le meme ordre donne une seule fois, conduite 0 et 25 m/s, comme ViceMenu
//  2 : le meme ordre donne une seule fois, conduite 786468
//  3 : ordre "rejoins cette personne" (jamais essaye, protege)
int g_methode, g_arrivees[4], g_perdues[4];
void conduire(Ped e, Vehicle v, Ped vise, const Vector3& but, int m) {
    if (m == 3 && essai(L"rejoindre_personne") >= 0) {
        essaiDebut(L"rejoindre_personne");
        TASK::TASK_VEHICLE_MISSION_PED_TARGET(e, v, vise, 4, 30.f, 786468, 12.f, -1.f, TRUE);
        essaiFin(L"rejoindre_personne");
    } else if (m == 1) TASK::TASK_VEHICLE_DRIVE_TO_COORD(e, v, but, 25.f, 0, 0, 0, 10.f, -1.f);
    else TASK::TASK_VEHICLE_DRIVE_TO_COORD(e, v, but, 32.f, 0, 0, 786468, 12.f, -1.f);
}
float g_vers;  // la derniere route trouvee : 1 la voie mene droit a la cible, -1 elle lui tourne le dos
bool routeVers(const Vector3& centre, float rayon, float angle, const Vector3& cible, const Vector3& ici, Vector3* n, float* cap) {
    float mieux = -2.f;
    static const float PORTEE[3] = {1.f, 1.35f, 0.7f};
    for (int k = 0; k < 36; k++) {
        Vector3 depart = centre;
        const float ray = rayon * PORTEE[k / 12], ang = angle + (k % 12) * 0.5236f;
        depart.x += std::cos(ang) * ray, depart.y += std::sin(ang) * ray;
        alignas(16) Vector3 noeud{};
        alignas(16) float c[4] = {};
        if (!PATHFIND::GET_CLOSEST_VEHICLE_NODE_WITH_HEADING(depart, reinterpret_cast<Any>(&noeud), reinterpret_cast<Any>(c), 1, 3.f, FALSE)) continue;
        const float d = dist(noeud, cible);
        if (d < 35.f || d > 220.f || dist(noeud, ici) < 30.f) continue;
        const float rad = c[0] * 0.0174533f;
        const float vers = (-std::sin(rad) * (cible.x - noeud.x) + std::cos(rad) * (cible.y - noeud.y)) / std::max(1.f, d);  // 1 : droit dessus
        if (vers > mieux) mieux = vers, *n = noeud, *cap = c[0];
        if (vers > 0.6f) break;
    }
    g_vers = mieux;
    if (mieux < -1.5f) return false;
    if (mieux < 0.f) *cap = std::atan2(-(cible.x - n->x), cible.y - n->y) * 57.29578f;  // face a la cible
    return true;
}

// Une des voitures de police connues, au hasard : g_autoPolice et g_piecesPolice designent celle qui va etre creee.
// Jamais le 4x4 militaire (patriot3), que le jeu a aussi montre avec des policiers. SERVICE : pour la voiture du joueur
// policier, une berline de patrouille (stanierg2, buffalo6) si elle est connue.
// (26/12, demande du joueur) Le vehicule de service se choisit dans le menu avant de prendre le service. Dans ce jeu une
// voiture de police est un modele civil plus son habillage, et le mod ne connait l'habillage que des vehicules qu'il a vus
// conduits par la police du jeu : un choix pas encore vu n'est pas disponible (le menu le dit) et le tirage au sort sert.
// Les modeles donnes sont ceux du jeu dont le nom correspond ; "Ghost" et "STX Pursuit" n'ont pas de modele de ce nom.
// (27/12 apres-midi, demande du joueur) "ajoute la liste des voitures de 'au hasard' pour pouvoir choisir n'importe
// laquelle, supprime celles que nous avions faites" : le menu ne propose plus que les voitures a livree OFFICIELLE du jeu,
// une par police de secteur. Les anciennes (Gauntlet, moto, Tempesta, Coquette, Ghost, STX : habillage appris) sont retirees.
struct AutoService { const char* nom; uint64_t modele; uint32_t preset; };
// (27/12 16h, demande du joueur) "la liste n'est pas complete, il faut toutes les voitures de police du jeu" : tous les
// modeles de police au sol et toutes leurs livrees officielles (numeros du jeu, releves a la lecture du mod Leonida
// Dispatch ; aucun code repris). Les camions du SWAT restent hors liste (demande du 20/12 : pas de camion).
const AutoService AUTOS_SERVICE[] = {
    {"Au hasard", 0, 0},
    {"Stanier - Vice Beach", 0xBF0A70C52349C98Full, 0xD75192A7u},
    {"Stanier - Hamlet", 0xBF0A70C52349C98Full, 0x2CA274DEu},
    {"Stanier - Kelly County", 0xBF0A70C52349C98Full, 0x7F8AE636u},
    {"Stanier - Lummox County", 0xBF0A70C52349C98Full, 0x8BDE041Cu},
    {"Lowline - Vice City", 0xE72C86983FEF4C16ull, 0xA8CE1EF9u},
    {"Lowline - Vice City 2", 0xE72C86983FEF4C16ull, 0x8FAD92A8u},
    {"Lowline - Vice-Dale", 0xE72C86983FEF4C16ull, 0xAA183385u},
    {"Lowline 4", 0xE72C86983FEF4C16ull, 0x25A217E7u},
    {"Lowline 5", 0xE72C86983FEF4C16ull, 0xFEB8CA15u},
    {"Lowline 6", 0xE72C86983FEF4C16ull, 0xF8C7DE61u},
    {"Buffalo Pursuit", 0x006FB8715D528CAEull, 0x84F29776u},
    {"Buffalo 2", 0x006FB8715D528CAEull, 0x845C4327u},
    {"Buffalo 3", 0x006FB8715D528CAEull, 0x6FCFC207u},
    {"Buffalo Classic", 0x4A107770FE63D53Aull, 0x1FD2CC6Cu},
    {"Gauntlet Hellfire 1", 0x1E4C5B339626C217ull, 0x087D0BC4u},
    {"Gauntlet Hellfire 2", 0x1E4C5B339626C217ull, 0x829DF565u},
    {"Coquette D10 1", 0x96F79E5E3405B7E9ull, 0x5E3E0034u},
    {"Coquette D10 2", 0x96F79E5E3405B7E9ull, 0xA5088879u},
    // (27/12 17h, retour du joueur : "la Tempesta n'est pas la version police") Il n'y a pas d'autre modele : la Tempesta de
    // police est ce meme modele avec des pieces de police, et la livree AA5C6802 n'en est pas une (le jeu ne la tient pas
    // pour un vehicule de police). Sans livree officielle : proposee seulement une fois son habillage appris sur une
    // Tempesta de police du jeu (montez dedans ou croisez-en une conduite par la police).
    {"Tempesta", 0xC5DFEB180225A12Aull, 0u},
    {"Montagne - Vice-Dale", 0xAB8A9425D879B1C4ull, 0x38332F67u},
    {"Montagne - Leonard County", 0xAB8A9425D879B1C4ull, 0x9C9F68DEu},
    {"Granger", 0x1226EFAFEE3CCE80ull, 0xF6263CCAu},
    {"Granger 3600LX", 0xEAA63C6E490A96D5ull, 0x09BB8533u},
    {"Landstalker XL", 0x0969E976D376E60Bull, 0x82D4A58Cu},
    {"Bison 1800 - 1", 0x090032E09079F6FEull, 0x272B583Fu},
    {"Bison 1800 - 2", 0x090032E09079F6FEull, 0x916E4C03u},
    {"Bison 1800 - 3", 0x090032E09079F6FEull, 0x2F56BEA2u},
    {"Blast", 0xFDA9BEA1D416F987ull, 0x825481B7u},
    {"Verus", 0x4B82320CC5293143ull, 0xB129588Au},
};
const char* const NOMS_AUTOS_SERVICE[] = {AUTOS_SERVICE[0].nom, AUTOS_SERVICE[1].nom, AUTOS_SERVICE[2].nom, AUTOS_SERVICE[3].nom, AUTOS_SERVICE[4].nom, AUTOS_SERVICE[5].nom, AUTOS_SERVICE[6].nom, AUTOS_SERVICE[7].nom, AUTOS_SERVICE[8].nom, AUTOS_SERVICE[9].nom, AUTOS_SERVICE[10].nom, AUTOS_SERVICE[11].nom, AUTOS_SERVICE[12].nom, AUTOS_SERVICE[13].nom, AUTOS_SERVICE[14].nom, AUTOS_SERVICE[15].nom, AUTOS_SERVICE[16].nom, AUTOS_SERVICE[17].nom, AUTOS_SERVICE[18].nom, AUTOS_SERVICE[19].nom, AUTOS_SERVICE[20].nom, AUTOS_SERVICE[21].nom, AUTOS_SERVICE[22].nom, AUTOS_SERVICE[23].nom, AUTOS_SERVICE[24].nom, AUTOS_SERVICE[25].nom, AUTOS_SERVICE[26].nom, AUTOS_SERVICE[27].nom, AUTOS_SERVICE[28].nom, AUTOS_SERVICE[29].nom};
static_assert(std::size(AUTOS_SERVICE) == 30, "menu du vehicule de service : mettre a jour la liste des noms et les limites");
// (27/12, "reprends les vraies voitures") Livree OFFICIELLE du jeu : au lieu de rhabiller la voiture piece par piece
// (habillage appris), le jeu applique lui-meme son modele de voiture de police ("preset"), comme pour ses propres
// patrouilles. Plus besoin d'avoir vu la voiture en jeu. La police change selon le secteur : au choix "Au hasard", le
// service prend la voiture du secteur ou vous etes. Fonctions du jeu et numeros releves a la lecture du mod Cops
// Control Overhaul (aucun code repris). [police] livree_officielle=0 revient a l'habillage appris ; essais vs_livree, vs_zone.
struct Livree { uint64_t modele; uint32_t preset; };
const Livree LIVREES[] = {
    {0xBF0A70C52349C98Full, 0xD75192A7u},  // Stanier
    {0xE72C86983FEF4C16ull, 0xA8CE1EF9u},  // Lowline
    {0x006FB8715D528CAEull, 0x84F29776u},  // Buffalo
    {0xAB8A9425D879B1C4ull, 0x38332F67u},  // Montagne
    {0x0969E976D376E60Bull, 0x82D4A58Cu},  // Landstalker
    {0x090032E09079F6FEull, 0x272B583Fu},  // Bison
};
struct ZonePolice { uint32_t id; const char* nom; uint64_t modele; uint32_t preset; };
const ZonePolice ZONES_POLICE[] = {
    {0x53D45990u, "Vice City", 0xE72C86983FEF4C16ull, 0xA8CE1EF9u},
    {0xDB11C23Au, "Vice Beach", 0xBF0A70C52349C98Full, 0xD75192A7u}, {0x47BB00B2u, "Vice Beach", 0xBF0A70C52349C98Full, 0xD75192A7u},
    {0x9AAAA694u, "Vice Beach", 0xBF0A70C52349C98Full, 0xD75192A7u},
    {0xDAD12E19u, "Vice-Dale", 0xAB8A9425D879B1C4ull, 0x38332F67u}, {0xDA5E32BBu, "Vice-Dale", 0xAB8A9425D879B1C4ull, 0x38332F67u},
    {0x57F0D646u, "Hamlet", 0xBF0A70C52349C98Full, 0x2CA274DEu}, {0x8DFE5035u, "Hamlet", 0xBF0A70C52349C98Full, 0x2CA274DEu},
    {0x439D2706u, "Key Lento", 0xAB8A9425D879B1C4ull, 0x38332F67u},
    {0x73D3DF94u, "Ambrosia", 0xE72C86983FEF4C16ull, 0xA8CE1EF9u},
    {0x93F4EB89u, "Port Gellhorn", 0xBF0A70C52349C98Full, 0xD75192A7u},
    {0x14B57221u, "Capri", 0xBF0A70C52349C98Full, 0xD75192A7u},
    {0x0812EE80u, "Kelly County", 0xBF0A70C52349C98Full, 0x7F8AE636u}, {0x821D7253u, "Kelly County", 0xBF0A70C52349C98Full, 0x7F8AE636u},
    {0x95A35AF4u, "Kelly County", 0xBF0A70C52349C98Full, 0x7F8AE636u},
    {0x78A5CFCDu, "Leonard County", 0xAB8A9425D879B1C4ull, 0x9C9F68DEu}, {0x593A247Cu, "Leonard County", 0xAB8A9425D879B1C4ull, 0x9C9F68DEu},
    {0x4D3B385Au, "Leonard County", 0xAB8A9425D879B1C4ull, 0x9C9F68DEu}, {0x4F04612Eu, "Leonard County", 0xAB8A9425D879B1C4ull, 0x9C9F68DEu},
    {0x3241908Du, "Lummox County", 0xBF0A70C52349C98Full, 0x8BDE041Cu}, {0x85B035DDu, "Lummox County", 0xBF0A70C52349C98Full, 0x8BDE041Cu},
    {0x1D77E76Cu, "Lummox County", 0xBF0A70C52349C98Full, 0x8BDE041Cu},
};
uint32_t g_livreePolice = 0;  // la livree officielle a appliquer a la prochaine voiture de service (0 : habillage appris)
bool livreesActives() { return GetPrivateProfileIntW(L"police", L"livree_officielle", 1, g_ini.c_str()) != 0 && essai(L"vs_livree") >= 0; }
uint32_t livreeDe(uint64_t m) {
    for (const Livree& l : LIVREES)
        if (l.modele == m) return l.preset;
    return 0;
}
const ZonePolice* zonePoliceIci() {  // la police du secteur ou se trouve le joueur ; nul si le jeu ne le dit pas ou si le secteur est inconnu
    if (essai(L"vs_zone") < 0) return nullptr;
    const Ped moi = PLAYER::PLAYER_PED_ID();
    if (!moi.valid()) return nullptr;
    essaiDebut(L"vs_zone");
    const uint32_t id = vh::invoke<uint32_t>(0x59419E5A4F5129FBull, ouEst(moi));
    essaiFin(L"vs_zone");
    for (const ZonePolice& z : ZONES_POLICE)
        if (z.id == id) return &z;
    logf("vehicule de service : secteur de police %08X inconnu du mod", id);
    return nullptr;
}
const AutoPolice* autoServiceChoisie() {  // la voiture apprise qui correspond au choix du menu ; nullptr : au hasard, ou pas encore vue
    if (cfg.vehService <= 0 || cfg.vehService >= static_cast<int>(std::size(AUTOS_SERVICE))) return nullptr;
    static AutoPolice choix;
    choix.modele = AUTOS_SERVICE[cfg.vehService].modele, choix.pieces.clear();
    for (const AutoPolice& a : g_autosPolice)
        if (a.modele == choix.modele && !aRefaire(a.modele)) choix.pieces = a.pieces;  // repli si le jeu refuse la livree
    if ((!livreesActives() || !AUTOS_SERVICE[cfg.vehService].preset) && choix.pieces.empty()) return nullptr;
    return &choix;
}
void tirerAutoPolice(bool service = false) {
    g_livreePolice = 0;
    const ZonePolice* zone = service && livreesActives() ? zonePoliceIci() : nullptr;
    if (service && cfg.vehService > 0) {
        if (const AutoPolice* a = autoServiceChoisie()) {
            g_autoPolice = a->modele, g_piecesPolice = a->pieces;
            if (livreesActives()) g_livreePolice = AUTOS_SERVICE[cfg.vehService].preset;
            logf("vehicule de service : %s (choix du menu), livree officielle %08X, secteur %s", AUTOS_SERVICE[cfg.vehService].nom, g_livreePolice, zone ? zone->nom : "inconnu");
            return;
        }
        direNom("%s : pas encore vu en jeu, v\xC3\xA9hicule au hasard", AUTOS_SERVICE[cfg.vehService].nom);
        logf("vehicule de service : %s choisi mais son habillage police n'est pas connu, tirage au sort", AUTOS_SERVICE[cfg.vehService].nom);
    }
    if (zone) {  // au hasard : la voiture de la police du secteur
        g_autoPolice = zone->modele, g_livreePolice = zone->preset;
        g_piecesPolice.clear();
        for (const AutoPolice& a : g_autosPolice)
            if (a.modele == zone->modele) g_piecesPolice = a.pieces;  // repli si le jeu refuse la livree
        logf("vehicule de service : voiture de la police de %s, livree officielle %08X", zone->nom, g_livreePolice);
        return;
    }
    const uint64_t MILITAIRE = 0x4F973E5E23201EB3ull, BERLINES[] = {0xBF0A70C52349C98Full, 0x006FB8715D528CAEull};
    std::vector<const AutoPolice*> bons, berlines;
    for (const AutoPolice& a : g_autosPolice) {
        if (a.modele == MILITAIRE || a.modele == MOTO_POLICE) continue;  // la moto ne sert jamais aux renforts ni aux transports, meme reapprise  // (26/12 soir) ni la moto, creee incomplete, pour le vehicule de service
        bons.push_back(&a);
        if (a.modele == BERLINES[0] || a.modele == BERLINES[1]) berlines.push_back(&a);
    }
    const std::vector<const AutoPolice*>& choix = service && !berlines.empty() ? berlines : bons;
    if (choix.empty()) return;
    const AutoPolice& a = *choix[static_cast<size_t>(auSort(0, static_cast<int>(choix.size()) - 1))];
    g_autoPolice = a.modele, g_piecesPolice = a.pieces;
}
// ---- sommation (regle du 20/12) ------------------------------------------------------------------------------------
// A 1 etoile, la police essaie de convaincre le suspect : elle le tient a distance 15 s avant de tirer ; a 2 etoiles,
// 6 s ; a partir de 3 etoiles, sans sommation. Le delai part quand le premier policier a pied arrive a portee. Il est
// rompu si le suspect tire ou blesse un policier, et il n'y en a pas pour un tireur (grade 3 : forcene, fusillade).
ULONGLONG delaiSommation(const Fautif& f) {
    // (26/12 soir, decision du joueur) "les faire l'arreter, tirer sans sommation" : plus de delai, a aucun niveau.
    // [police] sommation=1 remet 15 s a 1 etoile et 6 s a 2.
    if (!GetPrivateProfileIntW(L"police", L"sommation", 0, g_ini.c_str())) return 0;
    if (f.somFin || f.tirs || f.grade >= 3) return 0;
    return f.niveau <= 1 ? 15000u : f.niveau == 2 ? 6000u : 0u;
}
bool enSommation(Fautif& f, ULONGLONG t) {
    const ULONGLONG d = delaiSommation(f);
    if (!d) return false;
    if (f.somT && vivant(f.e) && PED::IS_PED_SHOOTING(f.e)) {
        f.somFin = true;
        logf("sommation rompue : %s tire", nom(f.e));
        return false;
    }
    if (f.somT && t - f.somT >= d) {
        f.somFin = true;
        logf("sommation terminee apres %.0f s (%d etoile(s)) : la police ouvre le feu sur %s", d / 1000.f, f.niveau, nom(f.e));
        return false;
    }
    return true;
}
void sommer(Fautif& f, ULONGLONG t) {  // le premier policier est a portee : le delai commence
    if (f.somT || !delaiSommation(f)) return;
    f.somT = t;
    dire("Police : l\xC3\xA2" "chez votre arme, mains en l'air !");
    logf("sommation : %.0f s pour %s (%d etoile(s))", delaiSommation(f) / 1000.f, nom(f.e), f.niveau);
}

// ---- fuite en voiture (fv) : le suspect arme que la police serre de pres court, une fois sur quatre, a la voiture la
// plus proche, y monte et s'enfuit au volant. Une seule tentative par suspect. S'il n'est pas monte en 15 s, il renonce
// et reprend le combat. Les agents a pied qui ont encore leur voiture de patrouille y remontent et le poursuivent.
// Rien n'est cree ni retire ici : la voiture est une voiture du jeu, les agents sont les renforts deja la.
bool fvNotre(Vehicle v) {  // une voiture du mod, ou la votre : il n'y touche pas
    if (pcEstNotre(v)) return true;
    for (const Voiture& c : g_voitures)
        if (c.v == v) return true;
    for (const Equipe& q : g_equipes)
        if (q.v == v) return true;
    for (const Renfort& r : g_renforts)
        if (r.auto_ == v || r.voiture == v) return true;
    if (v == g_gang.auto_) return true;
    return PED::IS_PED_IN_ANY_VEHICLE(PLAYER::PLAYER_PED_ID(), FALSE, FALSE, FALSE) && dist(ouEst(v), g_ici) < 4.f;
}
void fvFin(Fautif& f, const char* raison) {  // la fuite a echoue ou cesse : il redevient un tireur comme avant
    f.fvEtat = 3, f.voleur = false, f.roule = false, f.riposteT = 0;
    bloquer(f.e, false);
    TASK::CLEAR_PED_TASKS(f.e, TRUE, FALSE);
    logf("fuite en voiture : %s %s, il reprend le combat", nom(f.e), raison);
}
// (26/12 soir) MESURE de 17:31 : un conducteur en delit de fuite roulait entre 0 et 56 km/h et s'arretait 30 s a 5 m de
// vous. Il n'avait qu'un ordre de PROMENADE (TASK_VEHICLE_DRIVE_WANDER) : il suit la circulation, s'arrete aux feux et cede
// le passage a votre sirene. C'etait ca, "les fuyards freinent". Il recoit maintenant une vraie mission de FUITE devant
// vous (TASK_VEHICLE_MISSION_PED_TARGET, mission 8), conducteur habile et agressif. La mission 8 n'a jamais ete eprouvee
// dans ce jeu : elle est protegee par l'essai fuite_mission, et la promenade reste le repli. Le releve "vitesses" tranchera.
// (26/12 nuit) MESURE de 21:48-21:52 : le fuyard roule a 60-90 km/h a plus de 20 m de vous et tombe a 35 km/h des que vous
// etes a moins de 20 m ; la voiture de police envoyee fait 55 km/h a 400 m et 9 km/h a moins de 110 m. Le style de conduite
// 786464 (0xC0020) contient le bit 0x40000, qu'AUCUN script du jeu ne passe (docs\DRIVING.md de ViceHook). COMPARAISON :
// un ordre sur deux est donne avec ce style, l'autre avec le style 0 (aucune retenue : mesure par ViceHook, la voiture ne
// s'arrete pas et contourne). Le journal dit lequel ; [police] conduite_police / conduite_fuite fixent un style.
int styleConduite(const wchar_t* cle, const char* quoi) {
    const int fixe = static_cast<int>(GetPrivateProfileIntW(L"police", cle, -1, g_ini.c_str()));
    static std::map<std::wstring, int> tours;  // un compteur par sorte d'ordre
    const int style = fixe >= 0 ? fixe : (tours[cle]++ % 2 == 0 ? 0 : 786464);
    logf("conduite : %s : style %d (0x%X)%s", quoi, style, style, fixe >= 0 ? ", fixe par le reglage" : ", comparaison un ordre sur deux");
    return style;
}
void fuirEnVoiture(Ped e, Vehicle v) {
    if (GetPrivateProfileIntW(L"police", L"fuite_mission", 1, g_ini.c_str()) != 0 && essai(L"fuite_mission") >= 0) {
        essaiDebut(L"fuite_mission");
        PED::SET_DRIVER_ABILITY(e, 1.f);
        PED::SET_DRIVER_AGGRESSIVENESS(e, 1.f);
        TASK::TASK_VEHICLE_MISSION_PED_TARGET(e, v, PLAYER::PLAYER_PED_ID(), 8, 45.f, styleConduite(L"conduite_fuite", "fuite en voiture"), 500.f, -1.f, TRUE);  // 500 m : a 30 m la fuite etait "accomplie" tout de suite (hypothese)
        essaiFin(L"fuite_mission");
        logf("fuite en voiture : %s recoit une mission de fuite (mission 8, 45 m/s)", nom(e));
        return;
    }
    TASK::TASK_VEHICLE_DRIVE_WANDER(e, v, 32.f, 786468, FALSE);
}
// (27/12 soir) LA regle de l'ordre de fuite, pour tout conducteur mene hors de pp_ia.h : il n'est redonne que si la voiture est
// restee sous 3 m/s pendant 4 s, jamais a intervalle regulier (chaque nouvel ordre fait freiner une voiture qui roule).
bool fvLent(Fautif& f, Vehicle v, ULONGLONG t) {
    const float vit = pcVitesse(v);
    if (t - f.lentVu > 5000) f.lentT = 0, f.sirN = 0;  // il n'etait plus suivi : on recommence a compter
    f.lentVu = t;
    if (vit >= 3.f) { f.lentT = 0, f.sirN = 0; return false; }
    if (!f.lentT) f.lentT = t;
    return t - f.lentT >= 4000;
}
void fvOrdre(Fautif& f, Vehicle v, ULONGLONG t) {
    f.sirT = t, f.sirN++, f.lentT = 0;
    fuirEnVoiture(f.e, v);
}
void fvFuite(Fautif& f, ULONGLONG t, const Vector3& ou, float d, bool arme, bool enAuto) {
    if (f.fvEtat == 0) {
        if (f.fvTente || !arme || enAuto || f.caractere <= 0 || f.voleur || f.complice || f.e == g_fou.e || estDuGang(f.e) || d > 60.f || t - f.engage < 8000) return;
        if (essai(L"voiture_la_plus_proche") < 0 || essai(L"monter_en_voiture") < 0) return;
        f.fvTente = true;  // la question ne se pose qu'une fois
        const unsigned de = hasard(f.e, f.e, 57);
        if (de >= 25u) { logf("fuite en voiture : %s n'y songe pas (tirage %u)", nom(f.e), de); return; }
        essaiDebut(L"voiture_la_plus_proche");
        const Vehicle v = VEHICLE::GET_CLOSEST_VEHICLE(ou, 30.f, 0, 70);
        essaiFin(L"voiture_la_plus_proche");
        if (!v.valid() || !ENTITY::DOES_ENTITY_EXIST(v) || fvNotre(v)) { logf("fuite en voiture : %s cherche une voiture, aucune a sa portee", nom(f.e)); return; }
        f.fvEtat = 1, f.fvT = t, f.fuiteAuto = v;
        f.voleur = f.roule = true;  // l'ancien vol de voiture (fuyard, blesse) ne s'en mele pas
        f.riposteT = t;
        TASK::CLEAR_PED_TASKS(f.e, TRUE, FALSE);
        bloquer(f.e, true);  // il ne se retourne pas pour tirer : il court a la voiture
        essaiDebut(L"monter_en_voiture");
        TASK::TASK_ENTER_VEHICLE(f.e, v, 15000, -1, 2.f, 1);
        essaiFin(L"monter_en_voiture");
        PED::SET_PED_KEEP_TASK(f.e, TRUE);
        logf("fuite en voiture : %s court vers une voiture a %.0f m (tirage %u, police a %.0f m)", nom(f.e), dist(ouEst(v), ou), de, d);
    } else if (f.fvEtat == 1) {
        f.riposteT = t;  // ni riposte ni prise d'otage pendant qu'il court
        if (enAuto) {
            logf("fuite en voiture : %s est monte en %.1f s, il roule", nom(f.e), (t - f.fvT) / 1000.f);
            f.fvEtat = 2, f.fvT = t, f.stagT = 0;
            fvOrdre(f, f.fuiteAuto, t);
            radio("Unit\xC3\xA9 %d : le suspect prend la fuite en voiture, %s", f.unite, versOu(g_ici, ou));
        } else if (t - f.fvT > 15000 || !ENTITY::DOES_ENTITY_EXIST(f.fuiteAuto)) {
            fvFin(f, "n'a pas atteint la voiture");
        }
    } else if (f.fvEtat == 2) {
        f.riposteT = t;  // au volant, il ne descend pas pour tirer
        if (enAuto) {
            f.fvT = t;
            // (26/12 20:30) voiture coincee ou sur le toit : il restait assis sans rien faire. S'il n'a pas fait 5 m en 12 s, il
            // descend ; fvFin le rend ensuite a sa conduite a pied.
            const Vector3 ouF = ouEst(f.e);
            if (!f.stagT || dist(ouF, f.stagOu) > 5.f) f.stagOu = ouF, f.stagT = t;
            else if (t - f.stagT > 12000) {
                f.stagT = t;
                logf("fuite en voiture : %s n'avance plus depuis 12 s, il descend", nom(f.e));
                TASK::TASK_LEAVE_VEHICLE(f.e, f.fuiteAuto, 0, Entity{}, 0, 0);
            }
            // l'ordre a pu etre donne avant qu'il soit bien assis : redonne deux fois au plus (vers 4 et 8 s). Pas une troisieme : elle
            // tomberait juste apres l'ordre de descendre des 12 s et l'annulerait
            if (ENTITY::DOES_ENTITY_EXIST(f.fuiteAuto) && fvLent(f, f.fuiteAuto, t) && f.sirN < 2) fvOrdre(f, f.fuiteAuto, t);
        } else if (t - f.fvT > 3000) {
            fvFin(f, "a quitte la voiture");
        }
    }
}
// Appele pour un agent a pied : vrai s'il est occupe a regagner sa voiture (le reste de sa conduite a pied est saute).
bool fvRemonter(Renfort& r, Fautif& f, ULONGLONG t) {
    const bool fuite = f.fvEtat == 2 && PED::IS_PED_IN_ANY_VEHICLE(f.e, FALSE, FALSE, FALSE);
    if (r.fvEtat == 1 && (r.fvPour != f.id || !fuite)) {  // la fuite a cesse, ou il a change d'affaire
        r.fvEtat = 0, r.fvT = t;
        TASK::CLEAR_PED_TASKS(r.e, TRUE, FALSE);
        return false;
    }
    if (!fuite) return false;
    if (r.fvEtat == 1) {
        if (PED::IS_PED_IN_ANY_VEHICLE(r.e, FALSE, FALSE, FALSE)) {
            bool attend = false;  // le conducteur laisse huit secondes a son equipier
            if (r.conducteur && t - r.fvT < 8000)
                for (const Renfort& o : g_renforts)
                    attend = attend || (&o != &r && o.auto_ == r.auto_ && o.fvEtat == 1 && vivant(o.e) && !PED::IS_PED_IN_ANY_VEHICLE(o.e, FALSE, FALSE, FALSE));
            if (attend) return true;
            r.fvEtat = 0, r.fvT = t;
            r.voiture = r.auto_, r.mode = 0, r.depart = 0, r.dmin = 1e9f, r.progres = r.monte = r.route = t;
            bloquer(r.e, true);
            if (r.conducteur) {
                VEHICLE::SET_VEHICLE_HAS_MUTED_SIRENS(r.voiture, FALSE);
                r.but = ouEst(f.e);
                conduire(r.e, r.voiture, f.e, r.but, r.methode);
                if (!f.fvRadio) f.fvRadio = true, radio("Unit\xC3\xA9 %d : on remonte en voiture, poursuite engag\xC3\xA9" "e", f.unite);
                logf("fuite en voiture : une voiture de police repart a la poursuite de %s (a %.0f m)", nom(f.e), dist(r.but, ouEst(r.e)));
            }
            return true;
        }
        if (t - r.fvT > 15000 || !ENTITY::DOES_ENTITY_EXIST(r.auto_)) {  // pas remonte : il continue a pied
            r.fvEtat = 0, r.fvT = t;
            TASK::CLEAR_PED_TASKS(r.e, TRUE, FALSE);
            logf("fuite en voiture : un agent n'a pas pu regagner sa voiture");
            return false;
        }
        return true;
    }
    if (r.d < 40.f || t - r.fvT < 20000 || essai(L"monter_en_voiture") < 0) return false;  // le suspect est encore a portee : on reste a pied et on tire  // vingt secondes entre deux essais
    if (!r.auto_.valid() || !ENTITY::DOES_ENTITY_EXIST(r.auto_) || dist(ouEst(r.auto_), ouEst(r.e)) > 60.f) return false;
    bool pilote = false;  // un autre agent vivant de la meme affaire conduit-il cette voiture ?
    for (const Renfort& o : g_renforts) pilote = pilote || (&o != &r && o.auto_ == r.auto_ && o.conducteur && vivant(o.e) && o.cible == r.cible);
    if (!pilote) r.conducteur = true;
    r.fvEtat = 1, r.fvPour = f.id, r.fvT = t, r.mode = 0;
    TASK::CLEAR_PED_TASKS(r.e, TRUE, FALSE);
    essaiDebut(L"monter_en_voiture");
    TASK::TASK_ENTER_VEHICLE(r.e, r.auto_, 15000, r.conducteur ? -1 : 0, 2.f, 1);
    essaiFin(L"monter_en_voiture");
    logf("fuite en voiture : un agent regagne sa voiture (%s), a %.0f m de lui", r.conducteur ? "conducteur" : "equipier", dist(ouEst(r.auto_), ouEst(r.e)));
    return true;
}
void fvNettoyer() {  // le mod est coupe : les suspects en fuite retrouvent leurs reactions
    for (const Fautif& f : g_fautifs)
        if ((f.fvEtat == 1 || f.fvEtat == 2) && vivant(f.e)) bloquer(f.e, false);
}

// Un agent dont l'affaire est finie est repris par le suspect deja signale le plus proche qui manque d'agents ; sinon il
// repart (avant, il restait plante tant qu'un autre suspect existait quelque part).
bool reaffecter(Renfort& r, ULONGLONG t) {
    if (r.depart2 == 2) return false;  // deja reparti en voiture
    const Vector3 ou = ouEst(r.e);
    float md = 150.f;
    Fautif* neuf = nullptr;
    for (Fautif& g : g_fautifs) {
        if (t < g.appel || !vivant(g.e) || paisible(g) || g.venus >= besoin(g, t)) continue;
        const float d = dist(ouEst(g.e), ou);
        if (d < md) md = d, neuf = &g;
    }
    if (!neuf) return false;
    if (r.mode == 5) bloquer(r.e, false);
    neuf->venus++;
    r.cible = neuf->id, r.mode = 0, r.vu = 0, r.part = 0, r.depart2 = 0, r.fin = t + 20000;
    r.depart = 0, r.dmin = 1e9f, r.progres = r.monte = r.route = t;
    if (r.auto_.valid() && ENTITY::DOES_ENTITY_EXIST(r.auto_) && PED::IS_PED_IN_ANY_VEHICLE(r.e, FALSE, FALSE, FALSE)) {
        r.voiture = r.auto_;
        bloquer(r.e, true);
        if (r.conducteur) {
            VEHICLE::SET_VEHICLE_HAS_MUTED_SIRENS(r.voiture, FALSE);
            r.but = ouEst(neuf->e);
            conduire(r.e, r.voiture, neuf->e, r.but, r.methode);
        }
    }
    return true;
}
// ---- la police du jeu, appelee sur le suspect (20/12) ---------------------------------------------------------------
// Essais du 20/12 : LAW::_CREATE_LAW_DISPATCH_RESPONSE_FOR_COORDS, appelee en VOTRE nom, a la position d'un personnage,
// avec le type 5B6323DB et les reglages 0 0 0 0, ouvre un incident : le jeu envoie sa propre police (deux agents en voiture
// en 25 s environ) sans vous donner d'etoile. Au nom du personnage, le jeu refuse. Le mod n'a donc plus a creer ni a
// conduire de voitures : un appel par etoile (cinq au plus en tout), huit secondes entre deux, refait une ou deux fois si
// personne n'arrive en 45 s. Les policiers du jeu arrives recoivent l'ordre habituel contre le suspect (boucle "ordre aux
// policiers deja sur place"). Apres deux refus pour un suspect, ou avec police_jeu=0, les voitures du mod reprennent.
const uint32_t PJ_TYPE = 0x5B6323DBu;
const std::vector<Ped>& policiersDuMonde(ULONGLONG t);
int pjPres(const Vector3& ou, float rayon, int* enAuto) {  // les policiers du jeu (pas ceux du mod) autour d'un point
    int n = 0;
    *enAuto = 0;
    for (const Vu& v : g_vus) {
        if (!v.police || v.notre || estRenfort(v.e) || estEquipe(v.e) || dist(v.ou, ou) > rayon) continue;
        n++;
        *enAuto += PED::IS_PED_IN_ANY_VEHICLE(v.e, FALSE, FALSE, FALSE) != FALSE;
    }
    // (26/12 20:00, controle par 10 agents) g_vus s'arrete a RAYON_SCAN (120 m) de VOUS, alors qu'un suspect est suivi
    // jusqu'a 250 m. Journal de 18:31:54 et 18:32:25 : "0 policier" pres d'un suspect a 133 puis 228 m de vous, alors
    // qu'un agent venait d'arriver a 11 m de lui -> intervention rouverte pour rien, voiture pilotee pour rien. Au-dela
    // de 120 m de vous, le releve partage des policiers du monde complete le compte.
    if (!g_fautifs.empty() && dist(ou, g_ici) + rayon > RAYON_SCAN)
        for (const Ped& e : policiersDuMonde(GetTickCount64())) {
            if (!vivant(e) || pcEstNotre(e) || estRenfort(e) || estEquipe(e)) continue;
            const Vector3 p = ouEst(e);
            if (dist(p, g_ici) <= RAYON_SCAN || dist(p, ou) > rayon) continue;  // deja compte par g_vus, ou trop loin
            n++;
            *enAuto += PED::IS_PED_IN_ANY_VEHICLE(e, FALSE, FALSE, FALSE) != FALSE;
        }
    return n;
}
bool pjPossible(const Fautif&) { return essai(L"police_du_jeu") >= 0; }  // (22/12) la police du jeu, toujours : un refus est retente, plus de voitures du mod
// Le dossier de recherche du jeu, attache au suspect lui-meme (20/12). Le jeu garde 32 places de dossier de joueur, 2 sont
// prises par les personnages jouables ; sa routine jeu+0x5834B20 en attache un a un personnage (elle prend une place,
// construit le dossier et l'accroche). Rend vrai si le personnage a un dossier, attache maintenant ou avant. Protege par
// l'essai dossier_criminel : un plantage ici coupe la fonction au lancement suivant. 20 dossiers au plus par session.
int g_dossiersFaits;
// Lecture directe protegee (21/12). memRead de ViceHook interroge Windows sur chaque page avant de lire : sous la couche
// de compatibilite cela coutait pres d'une milliseconde par lecture, soit 25 a 45 ms par seconde et par suspect (mesure),
// d'ou la saccade. Ici la copie est faite directement ; une adresse invalide est rattrapee au lieu de planter.
bool lire(const void* adresse, void* vers, size_t n) {
    if (reinterpret_cast<uintptr_t>(adresse) < 0x10000) return false;
    __try {
        std::memcpy(vers, adresse, n);
        return true;
    } __except (EXCEPTION_EXECUTE_HANDLER) {
        return false;
    }
}
// (22/12) Les places de dossier. Le jeu en a 32 et rend une place quand le personnage disparait (vu au journal : les
// memes cases resservent). Plus de plafond par session : le mod tient la liste des personnages a qui il a attache un
// dossier, n'en garde jamais plus de 24 a la fois, et quand la liste est pleine il retire du monde ceux dont l'affaire
// est close et qui sont loin de vous (morts ou partis), ce qui rend leurs places.
std::vector<Ped> g_dossierPeds;
bool dossierPlace() {
    g_dossierPeds.erase(std::remove_if(g_dossierPeds.begin(), g_dossierPeds.end(), [](Ped p) { return !ENTITY::DOES_ENTITY_EXIST(p); }), g_dossierPeds.end());
    // (26/12, demande du joueur : "donner de la place") Le jeu a 32 places, 2 pour les personnages jouables : 30 pour les
    // suspects. Le menage commence maintenant des 14 dossiers tenus (avant : seulement a 24, la liste pleine) et redescend
    // a 10 ; le refus ne tombe qu'a 28, ce qui laisse 2 places de marge au jeu.
    if (g_dossierPeds.size() < 14) return true;
    int rendus = 0;
    for (size_t i = g_dossierPeds.size(); i-- > 0 && g_dossierPeds.size() >= 10;) {
        const Ped p = g_dossierPeds[i];
        bool enCours = p == PLAYER::PLAYER_PED_ID();
        for (const Fautif& f : g_fautifs) enCours = enCours || f.e == p;
        // jamais un personnage de mission ou tenu par un script, ni une personne gardee ou controlee par le policier ; un
        // vivant seulement a plus de 150 m, un mort a plus de 60 m
        if (enCours || ENTITY::IS_ENTITY_A_MISSION_ENTITY(p) || arEstGarde(p) || pcSujetEst(p)) continue;
        if (dist(ouEst(p), g_ici) < (vivant(p) ? 150.f : 60.f)) continue;
        g_dossierPeds.erase(g_dossierPeds.begin() + static_cast<std::ptrdiff_t>(i));
        supprimer(p);
        rendus++;
        break;  // (26/12 20:00, controle par 10 agents) UN personnage retire par passage : plusieurs suppressions suivies d'un nouveau dossier dans la meme image, c'est le cas de l'emeute
    }
    static ULONGLONG ditT = 0;
    if (const ULONGLONG t = GetTickCount64(); rendus || t - ditT > 10000)
        ditT = t, logf("dossiers : %d place(s) rendue(s) au jeu, %d dossier(s) tenus par le mod sur 30", rendus, static_cast<int>(g_dossierPeds.size()));
    return g_dossierPeds.size() < 28;
}
const uint8_t* dossierDe(Ped e, bool creer) {
    static const uint8_t ATTENDU1[] = {0x56, 0x48, 0x83, 0xEC, 0x20, 0xE8};                                // jeu+0x526E340 : retrouver un personnage
    static const uint8_t ATTENDU2[] = {0x44, 0x8B, 0x81, 0x9C, 0x00, 0x00, 0x00, 0x48, 0x89, 0xCA};  // jeu+0x5834B20 : attacher un dossier
    static int etat = 0;  // 0 pas encore verifie, 1 possible, -1 impossible dans ce jeu
    const uint8_t* base = static_cast<const uint8_t*>(getGameBase());
    if (!etat) {
        uint8_t vu1[sizeof(ATTENDU1)] = {}, vu2[sizeof(ATTENDU2)] = {};
        etat = base && memRead(base + 0x526E340, vu1, sizeof(vu1)) && !std::memcmp(vu1, ATTENDU1, sizeof(vu1)) && memRead(base + 0x5834B20, vu2, sizeof(vu2)) &&
               !std::memcmp(vu2, ATTENDU2, sizeof(vu2)) ? 1 : -1;
        if (etat < 0) logf("dossier du suspect : impossible, ce n'est pas la version du jeu attendue");
    }
    if (etat < 0 || essai(L"trouver_personnage") < 0 || essai(L"dossier_criminel") < 0 || !ENTITY::DOES_ENTITY_EXIST(e) || (creer && e == PLAYER::PLAYER_PED_ID())) return nullptr;
    const uint8_t* index = nullptr;
    uint32_t pas = 0, id = 0;
    const uint8_t* gest = nullptr;
    const uint8_t* fiches = nullptr;
    uint64_t taille = 0;
    if (!lire(base + 0xABBEED8, &index, 8) || !lire(base + 0xABBEECC, &pas, 4) || !index || !pas || !lire(base + 0xABBEEE8, &gest, 8) || !gest || !lire(gest + 0x4A0, &fiches, 8) ||
        !lire(gest + 0x4A8, &taille, 8) || !fiches || taille != 52448)
        return nullptr;
    typedef const uint8_t* (*Trouver)(const Entity*);
    typedef void (*Attacher)(const uint8_t*);
    alignas(16) Entity h = e;
    essaiDebut(L"trouver_personnage");
    const uint8_t* perso = reinterpret_cast<Trouver>(const_cast<uint8_t*>(base) + 0x526E340)(&h);
    essaiFin(L"trouver_personnage");
    if (!perso || !lire(perso + 0x9C, &id, 4) || (id & 0x3E0000) != 0x60000) return nullptr;
    const uint8_t* ou = index + (static_cast<uint64_t>(id & 0x1FFFF) * pas + 0x4A) * 2;
    uint16_t c = 0xFFFF;
    lire(ou, &c, 2);
    if (c != 0xFFFF) return fiches + static_cast<uint64_t>(c) * taille;
    if (!creer || !dossierPlace()) return nullptr;
    essaiDebut(L"dossier_criminel");
    reinterpret_cast<Attacher>(const_cast<uint8_t*>(base) + 0x5834B20)(perso);
    essaiFin(L"dossier_criminel");
    lire(ou, &c, 2);
    g_dossiersFaits++;
    if (c != 0xFFFF) g_dossierPeds.push_back(e);
    logf("dossier du suspect : %s : %s (case %u, %d fait(s) dans cette session, %d tenu(s) en ce moment sur 30)", nom(e), c != 0xFFFF ? "attache" : "le jeu ne l'a pas attache", static_cast<unsigned>(c), g_dossiersFaits, static_cast<int>(g_dossierPeds.size()));
    return c != 0xFFFF ? fiches + static_cast<uint64_t>(c) * taille : nullptr;
}
bool dossierAttacher(Ped e) { return dossierDe(e, true) != nullptr; }
// Le systeme du jeu RETRANSMIS aux criminels (21/12). Quand VOUS etes recherche, le mod lit dans votre dossier les
// interventions que le jeu a ouvertes contre vous (4 cases de 0x1E0 octets a dossier+0x56F0, chacune avec la poignee d'un
// objet de la reserve [jeu+0xA02CEB8]) et, pour chacune, le profil que le jeu utilise (objet+0x2AA8, cle a +0x38) et son
// niveau (objet+0xB224). Le profil vu a chaque niveau d'etoiles est retenu (section [profils] du fichier ini) et sert
// ensuite pour les criminels du meme niveau. Lecture seule.
uint32_t g_profilNiveau[7];
void profilsApprendre(ULONGLONG t) {
    static bool charge = false;
    static ULONGLONG vu = 0;
    static uint32_t dernier[4];
    if (!charge) {
        charge = true;
        for (int n = 1; n <= 6; n++) {
            wchar_t cle[16], val[16] = L"";
            swprintf(cle, 16, L"niveau_%d", n);
            GetPrivateProfileStringW(L"profils", cle, L"", val, 16, g_ini.c_str());
            g_profilNiveau[n] = static_cast<uint32_t>(wcstoul(val, nullptr, 16));
            if (g_profilNiveau[n]) logf("profils : %d etoile(s) -> %08X (appris avant)", n, g_profilNiveau[n]);
        }
    }
    if (!cfg.dossier || t - vu < 2000) return;
    vu = t;
    const Ped moi = PLAYER::PLAYER_PED_ID();
    const int etoiles = PLAYER::GET_PLAYER_WANTED_LEVEL(moi);
    if (etoiles < 1 || etoiles > 6) return;
    const uint8_t* base = static_cast<const uint8_t*>(getGameBase());
    const uint8_t* d = dossierDe(moi, false);
    const uint8_t* reserve = nullptr;
    const uint8_t* objets = nullptr;
    const uint8_t* gens = nullptr;
    uint32_t taille = 0, masque = 0;
    if (!d || !base || !lire(base + 0xA02CEB8, &reserve, 8) || !reserve || !lire(reserve, &objets, 8) || !lire(reserve + 8, &taille, 4) || !lire(reserve + 0x28, &gens, 8) ||
        !lire(reserve + 0x30, &masque, 4) || !objets || !gens || !taille)
        return;
    for (int c = 0; c < 4; c++) {
        uint32_t h = 0x1FFFF, gen = 0, cle = 0;
        int niveau = -1;
        const uint8_t* profil = nullptr;
        if (!lire(d + 0x56F0 + c * 0x1E0, &h, 4) || h == 0x1FFFF || !lire(gens + static_cast<uint64_t>(h & 0x1FFFF) * 4, &gen, 4) || (h ^ gen) > 0x1FFFF || (gen & masque) != masque) continue;
        const uint8_t* o = objets + static_cast<uint64_t>(h & 0x1FFFF) * taille;
        if (!lire(o + 0x2AA8, &profil, 8) || !profil || !lire(profil + 0x38, &cle, 4) || !cle) continue;
        lire(o + 0xB224, &niveau, 4);
        if (cle != dernier[c]) dernier[c] = cle, logf("profils : vous, %d etoile(s) : intervention %d, profil %08X (niveau de l'intervention %d)", etoiles, c, cle, niveau);
        if (g_profilNiveau[etoiles] != cle && c == 0) {
            g_profilNiveau[etoiles] = cle;
            wchar_t k[16], v[16];
            swprintf(k, 16, L"niveau_%d", etoiles);
            swprintf(v, 16, L"%08X", cle);
            WritePrivateProfileStringW(L"profils", k, v, g_ini.c_str());
            logf("profils : retenu pour %d etoile(s) : %08X", etoiles, cle);
        }
    }
}
uint32_t profilPour(int etoiles) {  // le profil appris pour ce niveau ; a defaut celui du niveau connu juste en dessous, puis au-dessus
    for (int n = std::min(6, std::max(1, etoiles)); n >= 1; n--)
        if (g_profilNiveau[n]) return g_profilNiveau[n];
    for (int n = etoiles + 1; n <= 6; n++)
        if (g_profilNiveau[n]) return g_profilNiveau[n];
    return 0;
}
// Les VRAIES etoiles du jeu sur le suspect (20/12) : une fois le dossier attache, son niveau de recherche du jeu est monte
// au niveau que le mod lui donne ; le jeu envoie alors lui-meme la reponse de ce niveau, pour lui. Essai etoiles_reelles.
// (26/12, plantage de 16:59:03 pendant une emeute : quatre dossiers attaches dans la meme milliseconde, puis deux autres
// en 10 s, le dernier dans la seconde du plantage) Un seul NOUVEAU dossier toutes les 1,5 s : les suivants attendent
// leur tour ici et sont repris par le releve des dossiers (une fois par seconde).
std::vector<std::pair<Ped, int>> g_dossierAttente;
ULONGLONG g_dossierNeufT = 0;
void dossierEtoiles(Ped e, int n) {
    if (g_zoneScripteeVu()) return;
    if (!cfg.dossier || n < 1 || essai(L"etoiles_reelles") < 0 || essai(L"etoiles_du_criminel") < 0) return;
    if (!dossierDe(e, false)) {
        const ULONGLONG t = GetTickCount64();
        if (t - g_dossierNeufT < 1500) {
            bool la = false;
            for (auto& a : g_dossierAttente)
                if (a.first == e) a.second = std::max(a.second, n), la = true;
            if (!la) g_dossierAttente.push_back({e, n}), logf("dossier du suspect : %s attend son tour (%d en attente)", nom(e), static_cast<int>(g_dossierAttente.size()));
            return;
        }
        g_dossierNeufT = t;
    }
    if (!dossierAttacher(e)) return;
    essaiDebut(L"etoiles_du_criminel");
    const int avant = PLAYER::GET_PLAYER_WANTED_LEVEL(e);
    essaiFin(L"etoiles_du_criminel");
    // La fonction du jeu qui monte le niveau ne fait qu'envoyer un signalement, sans effet sur un suspect (essai du 20/12).
    // Ici le SCORE de recherche est regle directement dans son dossier, par la routine du jeu qui le fait pour vous
    // (jeu+0x5828EB0 : dossier, score, motif) : le niveau suit le bareme du jeu (1, 400, 1000, 5000, 9500, 17011).
    static const uint8_t ATTENDU3[] = {0x56, 0x57, 0x48, 0x83, 0xEC, 0x28, 0x44, 0x89, 0xC6, 0x48, 0x89, 0xCF, 0xE8};
    const uint8_t* base = static_cast<const uint8_t*>(getGameBase());
    const uint8_t* d = dossierDe(e, false);
    uint8_t vu3[sizeof(ATTENDU3)] = {};
    int score0 = -1, score1 = -1, niv1 = -1;
    if (d) lire(d + 0x5F28, &score0, 4);
    if (avant < n && d && essai(L"etoiles_score") >= 0 && memRead(base + 0x5828EB0, vu3, sizeof(vu3)) && !std::memcmp(vu3, ATTENDU3, sizeof(vu3))) {
        // (23/12) profil ELEVE : avant, le score etait pose au seuil exact du niveau (1 pour une etoile), alors que le joueur
        // a une etoile porte 50 a 399. Session de 00:52 : suspect a 1 etoile, score 1, deux agents a moins de 60 m pendant
        // 38 s, aucun n'intervient. Le score est maintenant pose a 60 % du chemin vers le niveau suivant (1 etoile : 240).
        const int bas = PLAYER::GET_WANTED_LEVEL_THRESHOLD(std::min(n, 6));
        const int haut = n < 6 ? PLAYER::GET_WANTED_LEVEL_THRESHOLD(n + 1) : bas;
        const int seuil = haut > bas ? bas + (haut - bas) * 6 / 10 : bas;
        typedef void (*Regler)(const uint8_t*, int, int);
        essaiDebut(L"etoiles_score");
        reinterpret_cast<Regler>(const_cast<uint8_t*>(base) + 0x5828EB0)(d, std::max(seuil, score0), 4);
        essaiFin(L"etoiles_score");
    }
    if (d) lire(d + 0x5F28, &score1, 4), lire(d + 0x5F2C, &niv1, 4);
    logf("etoiles du jeu : %s : %d -> %d (demande %d) ; score %d -> %d, niveau du dossier %d ; vous : %d", nom(e), avant, PLAYER::GET_PLAYER_WANTED_LEVEL(e), n, score0, score1, niv1,
         PLAYER::GET_PLAYER_WANTED_LEVEL(PLAYER::PLAYER_PED_ID()));
}
// (22/12) L'affaire est finie : le jeu ne le recherche plus. Ne CREE plus de dossier (avant, chaque personnage supprime
// par le mod en recevait un juste avant de disparaitre). L'effacement se decide sur le contenu du dossier (score, niveau,
// interventions ouvertes) et non sur le seul niveau lu par le jeu, qui vaut souvent 0 juste apres un appel ; il est
// reverifie 1 s, 3 s et 10 s plus tard (dossierReverifier) : une intervention restee ouverte faisait venir la police apres coup.
struct DossierClos { Ped e; ULONGLONG t; int fois; };
std::vector<Ped> g_closParJeu;  // (22/12) suspects dont le jeu a clos lui-meme la recherche
void finir(size_t i, const char* raison, ULONGLONG t);
std::vector<DossierClos> g_dossiersClos;
int dossierEtat(Ped e, int* score, int* niveau) {  // le nombre d'interventions ouvertes ; -1 sans dossier
    const uint8_t* d = dossierDe(e, false);
    *score = 0, *niveau = 0;
    if (!d) return -1;
    lire(d + 0x5F28, score, 4), lire(d + 0x5F2C, niveau, 4);
    int ouvertes = 0;
    for (int c = 0; c < 4; c++) {
        uint32_t h = 0x1FFFF;
        if (lire(d + 0x56F0 + c * 0x1E0, &h, 4) && h != 0x1FFFF) ouvertes++;
    }
    return ouvertes;
}
bool dossierVider(Ped e, const char* quand) {
    int score = 0, niveau = 0;
    const int ouvertes = dossierEtat(e, &score, &niveau);
    if (ouvertes < 0) return false;
    // (22/12, releve de 22:36) Un dossier qui a eu des etoiles garde UNE intervention, presente avant tout appel du mod et
    // que rien ne ferme : c'est sa place de base, pas une recherche en cours. Seule une deuxieme (celle qu'un appel du mod
    // ajoute) compte comme ouverte. Avant, cette place faisait effacer quatre fois de suite un suspect deja blanchi.
    if (score <= 0 && niveau <= 0 && ouvertes <= 1 && PLAYER::GET_PLAYER_WANTED_LEVEL(e) < 1) return false;
    essaiDebut(L"etoiles_effacees");
    PLAYER::CLEAR_PLAYER_WANTED_LEVEL(e);
    essaiFin(L"etoiles_effacees");
    int score2 = 0, niveau2 = 0;
    const int ouvertes2 = dossierEtat(e, &score2, &niveau2);
    logf("etoiles du jeu : effacees pour %s (%s) : score %d -> %d, niveau %d -> %d, interventions ouvertes %d -> %d", nom(e), quand, score, score2, niveau, niveau2, ouvertes, ouvertes2);
    return true;
}
void dossierEffacer(Ped e) {
    if (!cfg.dossier || essai(L"etoiles_effacees") < 0 || essai(L"etoiles_du_criminel") < 0 || !g_dossiersFaits || !ENTITY::DOES_ENTITY_EXIST(e) || e == PLAYER::PLAYER_PED_ID()) return;
    if (!dossierDe(e, false)) return;
    dossierVider(e, "cloture");
    for (const DossierClos& c : g_dossiersClos)
        if (c.e == e) return;
    g_dossiersClos.push_back({e, GetTickCount64(), 0});
}
void dossierReverifier(ULONGLONG t) {
    static const ULONGLONG QUAND[3] = {1000, 3000, 10000};
    for (size_t i = g_dossiersClos.size(); i-- > 0;) {
        DossierClos& c = g_dossiersClos[i];
        bool rouvert = false;
        for (const Fautif& f : g_fautifs) rouvert = rouvert || f.e == c.e;
        if (rouvert || !ENTITY::DOES_ENTITY_EXIST(c.e) || c.fois >= 3) { g_dossiersClos.erase(g_dossiersClos.begin() + static_cast<std::ptrdiff_t>(i)); continue; }
        if (t - c.t < QUAND[c.fois]) continue;
        c.fois++;
        if (dossierVider(c.e, c.fois == 1 ? "1 s apres" : c.fois == 2 ? "3 s apres" : "10 s apres")) logf("etoiles du jeu : %s etait encore recherche apres la cloture de son affaire", nom(c.e));
    }
}
// (23/12) L'appel ouvre-t-il quelque chose AU NOM DU JOUEUR ? Le dossier du joueur est copie juste avant un appel, puis
// 1,5 s apres, et ce qui a change est ecrit au journal. Un releve temoin, sans appel, donne le bruit de fond (positions,
// compteurs). Huit releves par session au plus.
struct SondeAppel { std::vector<uint8_t> avant; ULONGLONG t = 0; bool attend = false; char qui[64] = "temoin, sans appel"; int faits = 0; bool temoin = false; };
SondeAppel g_sondeAppel;
// (23/12) En service, session 01:18-01:33 : 4 appels au nom d'une suspecte, 14 releves, jamais un policier du jeu a moins
// de 80 m. Piste : l'interdiction de recherche posee a chaque image sur le policier-joueur (depuis le 23/12) empeche aussi le
// jeu d'envoyer ses patrouilles. ESSAI MESURE : si personne n'est venu 30 s apres un appel en service, l'interdiction est
// levee jusqu'a cette heure (25 s) ; toute etoile contre vous reste effacee a chaque image par serviceVeille.
bool pjAppeler(Fautif& f, ULONGLONG t, bool forcer = false) {
    if (g_zoneScripteeVu()) return false;  // (22/12) jamais de police du jeu appelee pendant une mission ou une zone scriptee
    if (cfg.dossier && !dossierDe(f.e, false)) {  // (26/12 20:00, controle par 10 agents) l'appel creerait un dossier : meme frein que dossierEtoiles (un nouveau toutes les 1,5 s)
        const ULONGLONG t2 = GetTickCount64();
        if (t2 - g_dossierNeufT < 1500) return false;
        g_dossierNeufT = t2;
    }
    forcer = false;  // (26/12 21:00) sans intervention du jeu : aucun repli, aucun 911 ne l'ouvre
    const Ped moi = PLAYER::PLAYER_PED_ID();
    const Vector3 ou = ouEst(f.e);
    int enAuto = 0;
    const int avant = pjPres(ou, 150.f, &enAuto);
    int id = -1;
    // (23/12) Le joueur a vu une zone de recherche s'ouvrir pour lui apres l'appel d'un temoin, puis une etoile. L'appel du
    // mod ouvrait une intervention du jeu (une 2e : le jeu en ouvre deja une des que le dossier du suspect a des etoiles),
    // avec le profil appris sur le joueur. Il n'est donc plus fait : le suspect recoit son dossier et ses etoiles, et c'est
    // la recherche du jeu qui envoie la police. Il n'est refait (forcer) que si personne n'est venu en 45 s.
    if (!forcer && cfg.dossier && dossierAttacher(f.e)) {
        f.pjSans = true, f.pjT = t, f.pjAppels++;
        // (26/12 22:30) LECTURE DES RENFORTS de 21:11 : le dossier du JOUEUR tient une intervention (case 0) dont le niveau
        // suit ses etoiles (score 400 = 2, 1000 = 3, 6950 = 4, 17010 = 5) ; c'est elle qui fait venir 5, 7 puis 18 policiers.
        // Le dossier d'un suspect n'en avait aucune (aucune ligne "niveau de son intervention" de toute la session) : avec
        // 3 etoiles et un score de 3400, le jeu n'a envoye personne. Il recoit donc la sienne : ouverte EN SON NOM, une
        // fois (rouverte 2 fois au plus si le jeu la ferme), sans temoin ; son niveau est regle plus bas sur ses etoiles.
        const bool ouverte = f.pjIncident >= 0 && essai(L"incident_actif") >= 0 && LAW::IS_LAW_INCIDENT_ACTIVE(f.e, f.pjIncident, FALSE);
        if (cfg.interPropre && !ouverte && f.pjPropres < 3 && essai(L"intervention_propre") >= 0) {
            int moiAvant = 0, sc = 0, nv = 0;
            moiAvant = dossierEtat(moi, &sc, &nv);
            essaiDebut(L"intervention_propre");
            const int rep = LAW::_CREATE_LAW_DISPATCH_RESPONSE_FOR_COORDS(f.e, ou, static_cast<int>(PJ_TYPE), 0, 0, 0, FALSE);
            essaiFin(L"intervention_propre");
            f.pjPropres++;
            if (rep >= 0) f.pjIncident = rep;
            logf("police du jeu : intervention PROPRE a %s ouverte en son nom (%d/3, reponse %d%s), a %.0f m de vous ; ses etoiles : %d ; vos interventions %d -> %d, vos etoiles : %d",
                 nom(f.e), f.pjPropres, rep, rep < 0 ? " : refus" : "", dist(ou, g_ici), std::max(f.jeu, f.niveau), moiAvant, dossierEtat(moi, &sc, &nv), PLAYER::GET_PLAYER_WANTED_LEVEL(moi));
            return true;
        }
        logf("police du jeu : PAS d'intervention ouverte par le mod pour %s a %.0f m de vous : %s ; deja %d policier(s) du jeu a moins de 150 m ; vous : %d etoile(s)",
             nom(f.e), dist(ou, g_ici), ouverte ? "la sienne est deja ouverte" : "son dossier et ses etoiles du jeu font venir la police", avant, PLAYER::GET_PLAYER_WANTED_LEVEL(moi));
        return true;
    }
    if (forcer) f.pjSans = false, logf("police du jeu : personne n'est venu pour %s : une intervention est ouverte par le mod (repli)", nom(f.e));
    // d'abord EN SON NOM, s'il a un dossier : la police du jeu vient pour lui, pas pour vous. Sinon, ou si le jeu refuse, en votre nom.
    if (cfg.dossier && essai(L"appel_au_nom_du_criminel") >= 0 && dossierAttacher(f.e)) {
        essaiDebut(L"appel_au_nom_du_criminel");
        // avec de vraies etoiles du jeu, le profil est laisse au jeu (0) : il prend celui de son niveau ; sinon le profil de base
        // le profil : celui que le jeu a utilise contre VOUS au meme niveau d'etoiles (appris en jeu), sinon le profil de base
        const int etoiles = std::max(f.jeu, f.niveau);
        // (26/12 20:00, controle par 10 agents) le profil "appris sur vous" depend de VOTRE delit : a 18:32:41 celui du niveau 2 a ete remplace
        // (1EA473DC) par un profil jamais mesure sur un suspect. Le profil de base, celui de toutes les sessions reussies, est impose.
        const uint32_t appris = essai(L"profil_appris") > 0 && GetPrivateProfileIntW(L"police", L"profil_appris", 0, g_ini.c_str()) ? profilPour(etoiles) : PJ_TYPE;
        const bool auJeu = appris != 0;
        if (auJeu) {
            id = LAW::_CREATE_LAW_DISPATCH_RESPONSE_FOR_COORDS(f.e, ou, static_cast<int>(appris), 0, 0, 0, FALSE);
            if (id >= 0 && cfg.profilImpose && essai(L"profil_impose") >= 0) {  // et le jeu garde ce profil pour la suite de son intervention
                essaiDebut(L"profil_impose");
                LAW::_SET_CUSTOM_LAW_DISPATCH_RESPONSE(f.e, appris, 0);
                essaiFin(L"profil_impose");
            }
        }
        const int premier = id;
        if (id < 0) id = LAW::_CREATE_LAW_DISPATCH_RESPONSE_FOR_COORDS(f.e, ou, static_cast<int>(PJ_TYPE), 0, 0, 0, FALSE);
        essaiFin(L"appel_au_nom_du_criminel");
        logf("police du jeu : appel AU NOM DE %s (%d etoile(s) du jeu), %s : reponse %d%s", nom(f.e), f.jeu, auJeu ? (premier >= 0 ? "profil appris sur vous a ce niveau" : "profil appris refuse, profil de base") : "profil de base (rien d'appris)",
             id, id < 0 ? " (refus : les voitures du mod viendront)" : "");
        if (id >= 0) f.pjIncident = id;  // (26/12 20:00, controle par 10 agents) un refus n'efface pas l'intervention deja ouverte
    }
    // (22/12) plus JAMAIS d'appel en votre nom : la police du jeu venait alors pour vous (une etoile des qu'elle vous
    // voyait). Sans dossier pour le suspect (40 dossiers par session au plus), ce sont les voitures du mod qui viennent.
    (void)moi;
    f.pjT = t;
    if (id < 0) {
        f.pjRefus++;
        logf("police du jeu : appel REFUSE pour %s (%d refus)%s", nom(f.e), f.pjRefus, f.pjRefus >= 2 ? " : les voitures du mod reprennent pour lui" : "");
        return false;
    }
    f.pjAppels++;
    logf("police du jeu : appel %d/%d pour %s a %.0f m de vous (reponse %d) ; deja %d policier(s) du jeu a moins de 150 m dont %d en voiture ; vous : %d etoile(s)", f.pjAppels,
         std::min(5, std::max(1, f.niveau)), nom(f.e), dist(ou, g_ici), id, avant, enAuto, PLAYER::GET_PLAYER_WANTED_LEVEL(moi));
    return true;
}
// Le NIVEAU de l'intervention du suspect (21/12). Appris sur vous : le jeu garde le meme profil (5B6323DB) de 1 a 5
// etoiles ; ce qui fait grossir la reponse, c'est le niveau de l'objet d'intervention lui-meme (objet+0xB224, score a
// +0xB1F0), que le jeu monte avec vos etoiles. Pour un suspect, cet objet restait au niveau de base. Ici son score est
// regle au bareme de ses etoiles par la routine du jeu (jeu+0x595D3A0 : objet, score). Rend le niveau le plus haut lu.
int interventionNiveau(Ped e, int etoiles, bool regler) {
    static const uint8_t ATTENDU[] = {0x56, 0x57, 0x53, 0x48, 0x83, 0xEC, 0x20, 0x8B, 0xB1, 0x24, 0xB2, 0x00, 0x00, 0x89, 0xD3};
    const uint8_t* base = static_cast<const uint8_t*>(getGameBase());
    const uint8_t* d = dossierDe(e, false);
    const uint8_t* reserve = nullptr;
    const uint8_t* objets = nullptr;
    const uint8_t* gens = nullptr;
    uint32_t taille = 0, masque = 0;
    if (!d || !base || !lire(base + 0xA02CEB8, &reserve, 8) || !reserve || !lire(reserve, &objets, 8) || !lire(reserve + 8, &taille, 4) || !lire(reserve + 0x28, &gens, 8) ||
        !lire(reserve + 0x30, &masque, 4) || !objets || !gens || !taille)
        return -1;
    int haut = -1;
    for (int c = 0; c < 4; c++) {
        uint32_t h = 0x1FFFF, gen = 0;
        int niveau = -1, apres = -1;
        if (!lire(d + 0x56F0 + c * 0x1E0, &h, 4) || h == 0x1FFFF || !lire(gens + static_cast<uint64_t>(h & 0x1FFFF) * 4, &gen, 4) || (h ^ gen) > 0x1FFFF || (gen & masque) != masque) continue;
        const uint8_t* o = objets + static_cast<uint64_t>(h & 0x1FFFF) * taille;
        if (!lire(o + 0xB224, &niveau, 4) || niveau < 0 || niveau > 6) continue;
        apres = niveau;
        uint8_t vu[sizeof(ATTENDU)] = {};
        if (regler && niveau < std::min(etoiles, 5) && essai(L"intervention_score") >= 0 && memRead(base + 0x595D3A0, vu, sizeof(vu)) && !std::memcmp(vu, ATTENDU, sizeof(vu))) {
            typedef void (*Regler)(const uint8_t*, int);
            const int seuil = PLAYER::GET_WANTED_LEVEL_THRESHOLD(std::min(etoiles, 6));
            essaiDebut(L"intervention_score");
            reinterpret_cast<Regler>(const_cast<uint8_t*>(base) + 0x595D3A0)(o, seuil);
            essaiFin(L"intervention_score");
            lire(o + 0xB224, &apres, 4);
            logf("intervention du jeu : %s, intervention %d : niveau %d -> %d (score %d, pour %d etoile(s))", nom(e), c, niveau, apres, seuil, etoiles);
        }
        haut = std::max(haut, apres);
    }
    return haut;
}
// (26/12 23:00) LE PLANTAGE jeu+0x62569D (16:59, 20:37, 21:31, toujours en service), lu au desassembleur (dumpbin) :
// la routine jeu+0x625430 (X, personnage B) est appelee par le code de la police (jeu+0x192C0C0 : A, B). Si B a un
// DOSSIER (composant 0x4A, jeu+0x4F68B80) et que jeu+0x825F0(B) repond oui, elle prend le personnage A tenu par X
// ([X+8]) et lit son composant 0x40 (jeu+0x4EF6280) SANS verifier qu'il existe : "test byte [rax+15h],20h" avec rax nul.
// Dans le jeu d'origine, seul le joueur a un dossier et A est toujours un PNJ, qui a ce composant. Avec le mod, B est un
// suspect a qui le mod a donne un dossier, et A est un personnage sans ce composant (le joueur lui-meme n'en a pas : la
// routine le teste pour B ; en service, le joueur est un policier que ce code de police interroge). Ce n'est donc ni
// l'intervention ni son niveau. REMEDE a la cause : un crochet devant cette routine ; quand B a un dossier, n'est pas le
// joueur, et que A n'a pas le composant 0x40, elle repond non au lieu de planter. Tout le reste passe a l'original.
typedef uint8_t (*GardeVueFn)(const uint8_t*, const uint8_t*);
typedef const uint8_t* (*ComposantFn)(uint32_t);
GardeVueFn g_gvOrig = nullptr;
ComposantFn g_gvC40 = nullptr, g_gvC4A = nullptr;
std::atomic<uintptr_t> g_gvMoi{0};
std::atomic<int> g_gvEvites{0}, g_gvParMoi{0}, g_gvSurMoi{0};
uint8_t gardeVueDetour(const uint8_t* x, const uint8_t* b) {
    if (x && b && g_gvC40 && g_gvC4A) {
        const uintptr_t a = *reinterpret_cast<const uintptr_t*>(x + 8) & ~static_cast<uintptr_t>(0xF);
        const uintptr_t moi = g_gvMoi.load(std::memory_order_relaxed);
        // (26/12 nuit) plantage de 22:25:18 A TRAVERS ce crochet : le cas "le personnage regarde est VOUS" etait exclu, en
        // croyant que le jeu s'en sortait seul. Il ne s'en sort pas : la lecture fautive est la meme. Plus d'exclusion.
        if (a) {
            const uint32_t idA = *reinterpret_cast<const uint32_t*>(a + 0x9C), idB = *reinterpret_cast<const uint32_t*>(b + 0x9C);
            if (!g_gvC40(idA) && g_gvC4A(idB)) {
                g_gvEvites.fetch_add(1, std::memory_order_relaxed);
                if (a == moi) g_gvParMoi.fetch_add(1, std::memory_order_relaxed);
                if (reinterpret_cast<uintptr_t>(b) == moi) g_gvSurMoi.fetch_add(1, std::memory_order_relaxed);
                return 0;
            }
        }
    }
    return g_gvOrig(x, b);
}
void gardeVue(ULONGLONG t) {
    static const uint8_t ATTENDU[] = {0x41, 0x56, 0x56, 0x57, 0x55, 0x53, 0x48, 0x83, 0xEC, 0x20, 0x48, 0x85, 0xD2, 0x0F, 0x84, 0x94, 0x02, 0x00, 0x00, 0x8B, 0xAA, 0x9C, 0x00, 0x00, 0x00};
    static const uint8_t COMP40[] = {0x89, 0xC8, 0x25, 0x00, 0x00, 0x3E, 0x00, 0x3D, 0x00, 0x00, 0x06, 0x00};
    static int etat = 0;  // 0 pas encore pose, 1 pose, -1 impossible
    static ULONGLONG vuT = 0, ditT = 0;
    static int dits = 0;
    uint8_t* base = static_cast<uint8_t*>(getGameBase());
    if (!etat) {
        etat = -1;
        uint8_t a[sizeof(COMP40)] = {}, b[sizeof(COMP40)] = {};
        const bool ok = base && GetPrivateProfileIntW(L"police", L"garde_vue", 1, g_ini.c_str()) && essai(L"garde_vue") >= 0 && memRead(base + 0x4EF6280, a, sizeof(a)) && !std::memcmp(a, COMP40, sizeof(a)) &&
                        memRead(base + 0x4F68B80, b, sizeof(b)) && !std::memcmp(b, COMP40, sizeof(b));
        if (ok) {
            g_gvC40 = reinterpret_cast<ComposantFn>(base + 0x4EF6280), g_gvC4A = reinterpret_cast<ComposantFn>(base + 0x4F68B80);
            essaiDebut(L"garde_vue");
            const int id = hookInstall(g_module, base + 0x625430, reinterpret_cast<void*>(&gardeVueDetour), reinterpret_cast<void**>(&g_gvOrig), ATTENDU, static_cast<int>(sizeof(ATTENDU)));
            essaiFin(L"garde_vue");
            if (id > 0 && g_gvOrig) etat = 1;
            logf("garde : crochet devant la routine du jeu qui plantait (jeu+0x625430) : %s", etat > 0 ? "pose" : "REFUSE par ViceHook (octets differents ou deja pose)");
        } else
            logf("garde : crochet non pose (coupe par l'ini, mis de cote apres un plantage, ou autre version du jeu)");
    }
    if (etat < 0 || t - vuT < 1000) return;
    vuT = t;
    // l'adresse du joueur, pour ne jamais toucher au cas du jeu d'origine (B = le joueur)
    typedef const uint8_t* (*Trouver)(const Entity*);
    static const uint8_t TROUVER[] = {0x56, 0x48, 0x83, 0xEC, 0x20, 0xE8};
    static int trouverOk = 0;
    if (!trouverOk) {
        uint8_t v[sizeof(TROUVER)] = {};
        trouverOk = memRead(base + 0x526E340, v, sizeof(v)) && !std::memcmp(v, TROUVER, sizeof(v)) ? 1 : -1;
    }
    if (trouverOk > 0 && essai(L"trouver_personnage") >= 0) {
        alignas(16) Entity h = PLAYER::PLAYER_PED_ID();
        g_gvMoi.store(reinterpret_cast<uintptr_t>(reinterpret_cast<Trouver>(base + 0x526E340)(&h)), std::memory_order_relaxed);
    }
    const int n = g_gvEvites.load(std::memory_order_relaxed);
    if (n != dits && t - ditT >= 5000) {
        logf("garde : %d plantage(s) evite(s) de plus (%d en tout, dont %d ou le personnage sans le composant etait VOUS et %d ou le personnage regarde etait VOUS) ; en service : %d ; suspects en cours : %d", n - dits, n, g_gvParMoi.load(std::memory_order_relaxed), g_gvSurMoi.load(std::memory_order_relaxed),
             serviceEnCours() ? 1 : 0, static_cast<int>(g_fautifs.size()));
        dits = n, ditT = t;
    }
}
// (22/12) SONDE, lecture seule : ce que le jeu sait de la recherche d'un personnage, pour vous quand vous etes recherche
// et pour chaque suspect. Une ligne au journal quand une valeur change. Sert a decider si le reperage, l'evasion, la
// fouille et l'arrestation peuvent etre lus dans le jeu au lieu d'etre simules. Chaque fonction a son essai : si l'une
// plante, elle est coupee au lancement suivant. Option ini sonde_recherche=0 pour tout couper.
struct SondeVu { Ped e; char s[200]; ULONGLONG t; };
std::vector<SondeVu> g_sondeVus;
// (23/12, idee du joueur) Un policier du jeu a moins de 60 m du suspect suffit : il le signale, ses collegues arrivent et le
// jeu entretient lui-meme la poursuite. Quand il n'y en a AUCUN, le policier du jeu le plus proche, jusqu'a 700 m, recoit
// l'ordre d'aller vers le suspect (au volant : il y roule ; a pied : il y court). Arrive a 45 m, il est rendu au jeu. Aucun
// policier n'est cree : ce sont ceux du jeu. Le journal dit combien de policiers le jeu compte et a quelle distance.
struct Envoi { Ped agent; Ped suspect; ULONGLONG ordreT = 0, debutT = 0; float d0 = 0.f; Vector3 but{}; int mode = 2; ULONGLONG arriveT = 0; };  // but : ou l'ordre l'envoie ; mode 1 : position signalee, 2 : conduite ordonnee
std::vector<Envoi> g_envois;
Ped g_patrRate{};            // (26/12 20:00, controle par 10 agents) le dernier conducteur envoye pour rien
ULONGLONG g_patrRateT = 0;   // il est ecarte 60 s : une autre voiture est essayee
// (26/12 20:00, controle par 10 agents) les ordres du mod aux policiers du jeu sont suivis AGENT PAR AGENT. Avant, l'inaction etait comptee
// pour le groupe : un seul agent au combat empechait les autres de recevoir l'ordre, le delai reel etait de 8 a 16 s, deux
// suspects proches se reprenaient les memes agents, et l'ordre n'etait jamais retire a la reddition.
struct OrdreAgent { Ped agent; Ped suspect; ULONGLONG inactT = 0, ordreT = 0, sortieT = 0, routeT = 0; int essais = 0; };
std::vector<OrdreAgent> g_ordresAgents;
OrdreAgent& ordreDe(Ped a) {
    for (OrdreAgent& o : g_ordresAgents)
        if (o.agent == a) return o;
    OrdreAgent o;
    o.agent = a;
    g_ordresAgents.push_back(o);
    return g_ordresAgents.back();
}
void ordresLacher(Ped suspect) {  // il s'est rendu ou l'affaire est close : seuls les agents commandes par le mod arretent
    for (size_t i = g_ordresAgents.size(); i-- > 0;) {
        const OrdreAgent o = g_ordresAgents[i];
        if (!o.ordreT || !(o.suspect == suspect)) continue;
        if (vivant(o.agent) && PED::IS_PED_IN_COMBAT(o.agent, suspect)) TASK::CLEAR_PED_TASKS(o.agent, TRUE, FALSE);
        g_ordresAgents.erase(g_ordresAgents.begin() + static_cast<std::ptrdiff_t>(i));
    }
}
// (26/12, demande du joueur : "les voitures de police en intervention freinent tout le temps, donne juste la position du
// suspect une fois et laisse le jeu faire") Mesure du 26/12 16:40 : la voiture pilotee par le mod a mis 57 s pour 312 m
// (5,5 m/s). MODE 1 : la position du suspect est seulement SIGNALEE a l'agent par la tache d'enquete du jeu
// (TASK_INVESTIGATE) : c'est lui qui conduit, a sa facon. MODE 2 (repli, une seule fois, si la voiture ne s'est pas
// rapprochee au bout de 25 s) : l'ancien ordre de conduite vers la position.
void patrouilleOrdre(Ped agent, Ped suspect, int mode) {
    if (mode == 1) {
        essaiDebut(L"patrouille_enquete");
        TASK::TASK_INVESTIGATE(agent, ouEst(suspect), 0, 0);
        essaiFin(L"patrouille_enquete");
        return;
    }
    const Vehicle v = PED::GET_VEHICLE_PED_IS_USING(agent, FALSE);
    const int style = styleConduite(L"conduite_police", "voiture de police envoyee");
    // (26/12 nuit) MESURE de 21:30 en service : la voiture envoyee roulait a 46 km/h, l'ordre a ete redonne (le fuyard avait
    // bouge de plus de 30 m), elle est retombee a 3 km/h. Contre un suspect AU VOLANT l'ordre etait donc redonne toutes les
    // 8 s et la voiture ne faisait que repartir. Mode 3 : UN seul ordre "rejoins cette personne" ; le jeu suit la cible
    // qui bouge, le mod ne redonne plus rien.
    if (mode == 3) {
        essaiDebut(L"patrouille_suivi");
        if (v.valid() && ENTITY::DOES_ENTITY_EXIST(v)) TASK::TASK_VEHICLE_MISSION_PED_TARGET(agent, v, suspect, 4, 32.f, style, 15.f, -1.f, TRUE);
        essaiFin(L"patrouille_suivi");
        return;
    }
    essaiDebut(L"patrouille_proche");
    if (v.valid() && ENTITY::DOES_ENTITY_EXIST(v)) // (26/12 20:00, controle par 10 agents) drapeau de conduite 786468 = 0x4 + 0x20 + 0x40000 + 0x80000 ; d'apres docs\DRIVING.md de
        // ViceHook, le bit 0x4 fait attendre 9 s derriere chaque voiture arretee avant de la contourner (mesure en jeu par ses
        // auteurs), ce qui colle avec 197 m en 56 s. Il est retire ([police] conduite_police pour changer).
        TASK::TASK_VEHICLE_DRIVE_TO_COORD(agent, v, ouEst(suspect), 28.f, 0, 0, style, 15.f, -1.f);
    essaiFin(L"patrouille_proche");
}
// (26/12 18:50) UN SEUL releve complet des personnages pour trouver les policiers du jeu, refait au plus toutes les 3 s et
// partage par l'envoi d'une voiture a 700 m et par la prise en compte des policiers assis (avant : deux releves, l'un
// toutes les 2 s, l'autre toutes les 15 s).
// (26/12 20:00, controle par 10 agents) le test des ~300 personnages est ETALE : 60 par appel (le releve tombait d'un coup, 7 a 18 ms).
// La liste rendue est la derniere complete ; un nouveau releve commence au plus toutes les 3 s. Le releve lui-meme
// (worldGetAll) est chronometre.
const std::vector<Ped>& policiersDuMonde(ULONGLONG t) {
    static std::vector<Ped> liste, neuve;
    static ULONGLONG lu = 0;
    static Entity monde[1024];
    static int n = 0, i = 0;
    static bool enCours = false;
    if (!enCours && (!lu || t - lu >= 3000)) {
        lu = t, i = 0, enCours = true;
        neuve.clear();
        LARGE_INTEGER qa, qb, qhz;
        QueryPerformanceCounter(&qa);
        essaiDebut(L"patrouille_proche");
        n = std::clamp(worldGetAll(VH_WORLD_PEDS, monde, 1024), 0, 1024);
        essaiFin(L"patrouille_proche");
        QueryPerformanceCounter(&qb), QueryPerformanceFrequency(&qhz);
        const double ms = 1000.0 * static_cast<double>(qb.QuadPart - qa.QuadPart) / static_cast<double>(qhz.QuadPart);
        static int lent = 0;
        if (ms > 2.0 && lent < 30) lent++, logf("lenteur : releve des personnages du monde : %.1f ms (%d personnages)", ms, n);
    }
    for (const int fin = std::min(n, i + 60); i < fin; i++)
        if (monde[i].valid() && ENTITY::DOES_ENTITY_EXIST(monde[i]) && policier(monde[i])) neuve.push_back(monde[i]);
    if (enCours && i >= n) enCours = false, liste.swap(neuve);
    return liste;
}
void patrouilleProche(ULONGLONG t) {
    static ULONGLONG passe = 0;
    if (!cfg.patrouille || essai(L"patrouille_proche") < 0 || t - passe < 2000) return;
    passe = t;
    for (size_t i = g_envois.size(); i-- > 0;) {
        Envoi& n = g_envois[i];
        const bool la = ENTITY::DOES_ENTITY_EXIST(n.agent) && vivant(n.agent) && ENTITY::DOES_ENTITY_EXIST(n.suspect) && vivant(n.suspect);
        bool suivi = false;
        for (const Fautif& f : g_fautifs) suivi = suivi || (f.e == n.suspect && f.niveau >= 1);
        const float d = la ? dist(ouEst(n.agent), ouEst(n.suspect)) : -1.f;
        // (26/12 soir) MESURE de 18:01 : la voiture arrivait a 40 m du suspect en 39 s, puis l'agent restait assis sans rien
        // faire, et le mod le renvoyait en boucle (6 envois en 1 min) : il n'etait pas compte parmi les policiers "pres du
        // suspect". Maintenant, a l'arrivee, l'agent recoit l'ordre d'INTERPELLER le suspect (TASK_ARREST_PED, essai
        // patrouille_arret ; sinon l'ordre de combat habituel), une fois ; il reste tenu pour "sur place" pendant 60 s
        // tant qu'il est a moins de 90 m, ce qui declenche le signalement de la position au jeu.
        if (la && suivi && n.arriveT) {
            if (d < 90.f && t - n.arriveT < 60000) continue;
            logf("patrouille : %s n'est plus tenu pour sur place (%.0f m, %.0f s apres son arrivee)", nom(n.suspect), d, (t - n.arriveT) / 1000.f);
            g_envois.erase(g_envois.begin() + static_cast<std::ptrdiff_t>(i));
            continue;
        }
        if (la && suivi && d <= 45.f) {
            n.arriveT = t;
            // (26/12 soir) session 18:09 : avec l'ordre d'interpeller, l'agent est reste 40 s pres du suspect sans agir ; et le
            // joueur demande le tir sans sommation : ordre de combat a l'arrivee. [police] arret_a_l_arrivee=1 remet l'autre.
            const bool arret = GetPrivateProfileIntW(L"police", L"arret_a_l_arrivee", 0, g_ini.c_str()) != 0 && essai(L"patrouille_arret") >= 0;
            if (arret) {
                essaiDebut(L"patrouille_arret");
                TASK::TASK_ARREST_PED(n.agent, n.suspect);
                essaiFin(L"patrouille_arret");
            } else if (PED::IS_PED_IN_ANY_VEHICLE(n.suspect, FALSE, FALSE, FALSE) && PED::IS_PED_IN_ANY_VEHICLE(n.agent, FALSE, FALSE, FALSE)) {
                // (26/12 nuit) poursuite : l'agent roule derriere un suspect qui roule. Son ordre de suivre n'est pas remplace
                // par un ordre de combat (qui faisait ramper la voiture) : le jeu continue la poursuite.
                logf("patrouille : agent a %.0f m de %s, tous deux au volant : poursuite laissee au jeu", d, nom(n.suspect));
                continue;
            } else {
                if (!PED::IS_PED_IN_COMBAT(n.agent, n.suspect)) {
                    PED::REGISTER_TARGET(n.agent, n.suspect, TRUE);
                    TASK::TASK_COMBAT_PED(n.agent, n.suspect, 0, 16, 0, 0);
                }
                OrdreAgent& o = ordreDe(n.agent);  // la boucle "sur place" sait qu'il a deja son ordre
                o.suspect = n.suspect, o.ordreT = o.inactT = t, o.sortieT = 0, o.essais = 1;
            }
            logf("patrouille : agent arrive a %.0f m de %s (parti de %.0f m, %.0f s) : ordre %s", d, nom(n.suspect), n.d0, (t - n.debutT) / 1000.f, arret ? "d'interpeller" : "de combat");
            continue;
        }
        if (la && suivi && d > 45.f && t - n.debutT < 120000) {
            // (26/12, retour du joueur : "des voitures de police freinent et avancent en meme temps") L'ordre etait redonne
            // toutes les 6 s : a chaque fois la voiture abandonnait sa conduite et la reprenait. Il n'est plus redonne que
            // si le suspect s'est deplace de plus de 40 m depuis le dernier ordre, et au plus toutes les 12 s.
            // (26/12, demande du joueur : "leur demander de venir une fois puis le jeu prend la suite, au lieu de forcer tout
            // le temps") UN SEUL ordre par suspect : il n'est jamais redonne, et aucune autre voiture n'est envoyee ensuite.
            // L'envoi n'est plus suivi que pour le journal (arrivee, duree), et pour le repli ci-dessous.
            // (26/12 soir) ce repli pilotait encore la voiture : il ne sert plus que si [police] patrouille_repli=1
            // (26/12 soir, demande du joueur apres essai : "les voitures n'ont plus l'air bloquees ; remets l'appel force de la
            // police a 700 m toutes les 5 s pour qu'elle intervienne a l'endroit ou le suspect a ete vu la derniere fois")
            // L'ordre de conduite est de nouveau FORCE : donne au depart, puis redonne toutes les 5 s vers la DERNIERE
            // position du suspect. S'il n'a pas bouge de plus de 10 m, l'ordre en cours est deja le bon : il n'est pas
            // redonne (le redonner a l'identique faisait lacher puis reprendre la conduite).
            // (26/12 soir) MESURE de 17:51 : avec l'ordre de CONDUITE (mode 2) la voiture se traine a 5-20 km/h (150 m en
            // 75 s ; deja 312 m en 57 s a 16:40), alors qu'avec la position SIGNALEE (mode 1) elle a fait 178 m en 15 s et
            // 505 m en 31 s a 16:49. La relance toutes les 5 s se fait donc en mode 1 ; l'ordre de conduite n'est donne
            // que si la voiture ne s'est pas rapprochee de 20 % en 25 s.
            if ((n.mode == 1 || n.mode == 3) && t - n.debutT > 25000 && d > n.d0 * 0.8f) {
                n.mode = 2, n.ordreT = t, n.but = ouEst(n.suspect);
                patrouilleOrdre(n.agent, n.suspect, 2);
                logf("patrouille : la position signalee n'a pas fait venir la voiture (%.0f m au depart, %.0f m apres 25 s) : ordre de conduite", n.d0, d);
            // (26/12 18:40, retour du joueur : "elles freinent toutes les 5 secondes en repartant") chaque ordre redonne fait
            // refaire son trajet a la voiture, donc lever le pied. L'ordre n'est plus redonne que si le suspect s'est eloigne
            // de plus de 30 m du point vise (avant : 10 m), et au plus toutes les 8 s.
            } else if (n.mode != 3 && t - n.ordreT >= 8000 && dist(ouEst(n.suspect), n.but) > 30.f && !(d <= 60.f && PED::IS_PED_IN_COMBAT(n.agent, n.suspect))) {
                n.ordreT = t, n.but = ouEst(n.suspect);
                patrouilleOrdre(n.agent, n.suspect, n.mode);
                static ULONGLONG ditT = 0;
                if (t - ditT > 10000) ditT = t, logf("patrouille : ordre redonne vers la derniere position de %s (voiture a %.0f m)", nom(n.suspect), d);
            }
            continue;
        }
        if (la && suivi && d > 45.f) g_patrRate = n.agent, g_patrRateT = t;
        logf("patrouille : envoi termine pour %s : %s (parti de %.0f m, %.0f s)", la ? nom(n.suspect) : "?",
             !la ? "agent ou suspect disparu" : !suivi ? "affaire close" : d <= 45.f ? "agent arrive, le jeu prend la suite" : "pas arrive en 2 min", n.d0, (t - n.debutT) / 1000.f);
        g_envois.erase(g_envois.begin() + static_cast<std::ptrdiff_t>(i));
    }
    for (Fautif& f : g_fautifs) {
        if (f.niveau < 1 || !f.pjAppels || t < f.appel || t - f.patrT < 5000 || !vivant(f.e)) continue;  // (26/12 soir) recherche d'une voiture toutes les 5 s (avant : 15 s, une seule fois par suspect)
        int enAuto = 0;
        const Vector3 la = ouEst(f.e);
        // (26/12 21:00) sans intervention du jeu, c'est cet envoi qui fait venir la police : une voiture par etoile (5 au
        // plus), une nouvelle toutes les 5 s tant que le compte n'y est pas. Deux agents sur place valent une voiture.
        const int presents = pjPres(la, 60.f, &enAuto);
        int enRoute = 0;
        for (const Envoi& n : g_envois) enRoute += n.suspect == f.e && !n.arriveT;
        const int voulu = std::clamp(std::max(f.jeu, f.niveau), 1, 5);
        if (enRoute + (presents + 1) / 2 >= voulu) continue;
        f.patrT = t;
        const std::vector<Ped>& tous = policiersDuMonde(t);
        const int n = static_cast<int>(tous.size());
        int flics = 0, a700 = 0, aPied = 0;
        Ped choix{};
        float mieux = 700.f;
        for (int i = 0; i < std::min(n, 1024); i++) {
            const Ped e = tous[i];
            if (!e.valid() || !ENTITY::DOES_ENTITY_EXIST(e) || !policier(e) || pcEstNotre(e) || estRenfort(e) || estEquipe(e) || PED::IS_PED_A_PLAYER(e) || serviceEstMoi(e) || !vivant(e)) continue;
            flics++;
            const float d = dist(ouEst(e), la);
            if (d > 700.f) continue;
            a700++;
            bool pris = g_patrRateT && e == g_patrRate && t - g_patrRateT < 60000;
            for (const Envoi& o : g_envois) pris = pris || o.agent == e;
            // (26/12 18:40) journal de 18:31:51 : 5 policiers en voiture a 700 m, aucun envoye, le suspect en fuite a 108 m du
            // plus proche ("on perd le contact") : ils etaient tous "au combat" contre lui, de loin. Un policier au combat
            // n'est ecarte que s'il est a moins de 80 m du suspect.
            if (pris || (d < 80.f && PED::IS_PED_IN_COMBAT(e, f.e))) continue;
            const Vehicle v = PED::GET_VEHICLE_PED_IS_USING(e, FALSE);
            // (23/12, demande du joueur) seulement une VOITURE de police : un agent a pied a plus de 60 m est trop loin
            if (!v.valid() || !ENTITY::DOES_ENTITY_EXIST(v)) { aPied++; continue; }
            if (!(VEHICLE::GET_PED_IN_VEHICLE_SEAT(v, -1) == e)) continue;  // passager : c'est son conducteur qui est pris
            if (d < mieux) mieux = d, choix = e;
        }
        if (!choix.valid()) {
            static ULONGLONG ditAucT = 0;
            if (t - ditAucT < 20000) continue;  // (26/12 20:00, controle par 10 agents) continue : les autres suspects sont examines aussi
            ditAucT = t;
            logf("patrouille : aucune voiture de police du jeu a envoyer vers %s : le jeu compte %d policier(s) (sur %d personnages), dont %d a moins de 700 m, dont %d a pied (non envoyes)", nom(f.e), flics, n, a700, aPied);
            break;
        }
        Envoi o;
        o.agent = choix, o.suspect = f.e, o.ordreT = o.debutT = t, o.d0 = mieux, o.but = ouEst(f.e);
        g_envois.push_back(o);
        f.patrFaite = true;
        g_envois.back().mode = 2;  // (26/12 18:30) la position signalee a rate 3 fois sur 3 a 18:21-18:24 (5 sur 8 ce soir) : ordre de conduite direct
        if (PED::IS_PED_IN_ANY_VEHICLE(f.e, FALSE, FALSE, FALSE) && GetPrivateProfileIntW(L"police", L"patrouille_suivi", 1, g_ini.c_str()) != 0 && essai(L"patrouille_suivi") >= 0) g_envois.back().mode = 3;
        patrouilleOrdre(choix, f.e, g_envois.back().mode);
        logf("patrouille : mode %d (1 : position signalee a l'agent, le jeu conduit ; 2 : conduite ordonnee ; 3 : suspect au volant, un seul ordre de le rejoindre, jamais redonne)", g_envois.back().mode);
        logf("patrouille : aucun agent pres de %s : la voiture de police du jeu la plus proche (conducteur %s, a %.0f m, %s) est envoyee vers lui (voulues %d, en route %d, agents sur place %d) ; le jeu compte %d policier(s), dont %d a moins de 700 m", nom(f.e), nom(choix), mieux,
             PED::IS_PED_IN_ANY_VEHICLE(choix, FALSE, FALSE, FALSE) ? "en voiture" : "a pied", voulu, enRoute + 1, presents, flics, a700);
        break;  // un suspect par passage
    }
}
void pjSuivre(ULONGLONG t) {  // un releve toutes les 10 s par suspect, et le rappel si personne n'est venu
    dossierReverifier(t);
    for (const Ped e : g_closParJeu)  // (22/12) les affaires que le jeu a closes lui-meme au tour precedent
        for (size_t i = g_fautifs.size(); i-- > 0;)
            if (g_fautifs[i].e == e) { finir(i, "recherche close par le jeu", t); break; }
    g_closParJeu.clear();
    patrouilleProche(t);
    gardeVue(t);
    profilsApprendre(t);
    static ULONGLONG lu = 0;
    if (cfg.dossier && g_dossiersFaits && t - lu >= 1000) {  // les etoiles du jeu de chaque suspect, pour l'affichage
        lu = t;
        LARGE_INTEGER qa, qb, qhz;
        QueryPerformanceCounter(&qa);
        struct Mesure { LARGE_INTEGER& a; LARGE_INTEGER& b; LARGE_INTEGER& hz; ~Mesure() {
            QueryPerformanceCounter(&b), QueryPerformanceFrequency(&hz);
            const double ms = 1000.0 * static_cast<double>(b.QuadPart - a.QuadPart) / static_cast<double>(hz.QuadPart);
            static int lent = 0, dit = 0;
            if (dit < 3) dit++, logf("duree : lecture des dossiers : %.2f ms", ms);
            if (ms > 2.0 && lent < 20) lent++, logf("lenteur : lecture des dossiers : %.1f ms", ms);
        } } mesure{qa, qb, qhz};
        if (!g_dossierAttente.empty() && GetTickCount64() - g_dossierNeufT >= 1500) {  // (26/12) le dossier suivant de la file
            const auto a = g_dossierAttente.front();
            g_dossierAttente.erase(g_dossierAttente.begin());
            bool suivi = false;
            for (const Fautif& f : g_fautifs) suivi = suivi || (f.e == a.first && f.niveau >= 1);
            if (suivi && ENTITY::DOES_ENTITY_EXIST(a.first) && vivant(a.first)) dossierEtoiles(a.first, a.second);
        }
        for (Fautif& f : g_fautifs) {
            const uint8_t* d = dossierDe(f.e, false);
            int n = 0;
            if (d) lire(d + 0x5F2C, &n, 4);
            if (n != f.jeu) logf("etoiles du jeu : %s passe de %d a %d", nom(f.e), f.jeu, n);
            const int jeuAvant = f.jeu;
            f.jeu = n >= 0 && n <= 6 ? n : 0;
            // (22/12, releve de 22:36) Le JEU a remis lui-meme ses etoiles a zero (score 0), hors des 5 s qui suivent un appel
            // du mod (ouvrir une intervention les remet a zero) : sa police a fini avec lui, ou l'a perdu. Le mod ne les
            // redonne plus : l'affaire est close, comme pour vous quand vos etoiles tombent.
            int scoreJeu = -1;
            if (d) lire(d + 0x5F28, &scoreJeu, 4);
            if (d && jeuAvant >= 1 && f.jeu == 0 && scoreJeu == 0 && f.pjT && t - f.pjT > 5000 && t - f.pjRedonne > 2500 && !f.otage) {
                float dp = -1.f;
                const Ped agent = flicProche(ouEst(f.e), &dp);
                // (22/12, retour du joueur : "des etoiles s'effacent seules alors qu'il tirait") Le jeu efface vite les etoiles
                // d'un PNJ. La cloture n'est acceptee que si un agent est sur lui (30 m) ET qu'il n'est plus dangereux : ni
                // tireur, ni en train de tirer ou de se battre. Sinon ses etoiles sont redonnees (plus bas) et c'est le delai
                // d'evasion du mod (5 min) qui decide.
                const bool dangereux = f.tirs || f.grade >= 3 || PED::IS_PED_SHOOTING(f.e) || PED::IS_PED_IN_COMBAT(f.e, Entity{});
                const bool accepte = ENTITY::DOES_ENTITY_EXIST(agent) && dp <= 30.f && !dangereux;
                logf("police du jeu : le jeu a efface lui-meme les etoiles de %s (%d -> 0, score 0), policier le plus proche a %.0f m, %s : %s", nom(f.e), jeuAvant, dp,
                     dangereux ? "encore dangereux" : "plus dangereux", accepte ? "affaire close" : "etoiles redonnees");
                if (accepte) { g_closParJeu.push_back(f.e); continue; }
            }
            // et le jeu compte lui-meme ses crimes : s'il lui donne plus d'etoiles que le mod, le mod suit
            if (f.jeu > f.niveau && f.niveau >= 1 && f.jeu <= cfg.maxi) logf("etoiles : le jeu en donne %d a %s (le mod : %d) : le mod suit", f.jeu, nom(f.e), f.niveau), f.plus += f.jeu - f.niveau, f.niveau = f.jeu;
            // ouvrir une intervention remet ses etoiles du jeu a zero (vu le 20/12) : elles sont redonnees aussitot
            if (d && f.jeu < f.niveau && f.niveau >= 1 && vivant(f.e) && t - f.pjRedonne >= 3000) f.pjRedonne = t, dossierEtoiles(f.e, f.niveau);
            if (d && f.niveau >= 1 && vivant(f.e)) {  // son intervention suit ses etoiles, comme la votre suit les votres
                // (23/12) Constat du joueur : a 3 etoiles la police vient en nombre, a 1 etoile personne. Les etoiles AFFICHEES
                // du suspect ne changent pas ; seul le niveau de SON intervention (ce qui fait grossir la reponse du jeu) est
                // monte quand personne n'est venu : niveau 3 apres un premier rappel, 4 apres le deuxieme.
                const int vrai = std::max(f.jeu, f.niveau);
                const int voulu = vrai;  // (23/12, demande du joueur) niveau 3 des le premier appel
                if (voulu > vrai && f.nivDit != voulu) f.nivDit = voulu, logf("intervention du jeu : %s a %d etoile(s) : son intervention est demandee au niveau %d (rappels %d)", nom(f.e), vrai, voulu, f.pjRappels);
                const int ni = interventionNiveau(f.e, voulu, true);
                if (ni != f.pjNiveau) logf("intervention du jeu : %s : niveau de son intervention %d -> %d (ses etoiles : %d)", nom(f.e), f.pjNiveau, ni, std::max(f.jeu, f.niveau));
                f.pjNiveau = ni;
            }
        }
    }
    for (Fautif& f : g_fautifs) {
        if (!f.pjAppels || t - f.pjVu < 30000 || !vivant(f.e)) continue;  // (23/12) un releve toutes les 30 s (avant : 10 s)
        f.pjVu = t;
        int enAuto = 0;
        const Vector3 ou = ouEst(f.e);
        const int pres = pjPres(ou, 80.f, &enAuto);
        logf("police du jeu : %s, %.0f s apres le dernier appel : %d policier(s) du jeu a moins de 80 m dont %d en voiture ; vous : %d etoile(s)", nom(f.e), (t - f.pjT) / 1000.f, pres,
             enAuto, PLAYER::GET_PLAYER_WANTED_LEVEL(PLAYER::PLAYER_PED_ID()));
    }
    // L'intervention est ENTRETENUE tant que le suspect est recherche (20/12) : la police tombait et plus personne ne
    // venait, les appels etant comptes une fois pour toutes. Ici, toutes les 5 s et pour chaque suspect : s'il y a moins
    // d'agents du jeu pres de lui que son niveau n'en demande (2 par etoile, 12 au plus), un nouvel appel part en son
    // nom. Au plus un appel toutes les 8 s en tout, et un toutes les 20 s par suspect.
    static ULONGLONG entretien = 0, dernier = 0;
    if (t - entretien >= 5000) {
        entretien = t;
        // Le relais est laisse au JEU : une intervention ouverte en son nom vit sa vie (unites, niveau, recherche). Le mod
        // ne la rouvre que si le jeu l'a fermee alors que le suspect est toujours recherche, ou si personne n'est pres de
        // lui depuis 45 s.
        Fautif* choix = nullptr;
        int manque = 0;
        bool fermee = false;
        for (Fautif& f : g_fautifs) {
            if (!pjPossible(f) || !vivant(f.e) || t < f.appel || f.niveau < 1 || t - f.pjT < 20000 || dist(ouEst(f.e), g_ici) > 250.f) continue;
            const int etoiles = std::max(f.jeu, f.niveau);
            int enAuto = 0;
            const int m = std::min(12, 2 * etoiles) - pjPres(ouEst(f.e), 100.f, &enAuto);
            const bool active = (f.pjSans && f.pjIncident < 0) || (f.pjIncident >= 0 && essai(L"incident_actif") >= 0 && LAW::IS_LAW_INCIDENT_ACTIVE(f.e, f.pjIncident, FALSE));
            // (26/12 soir) MESURE de 17:31 : sans intervention ouverte par le mod, AUCUN policier en 120 s, et ce repli ne
            // partait jamais (il attendait le reglage "rappels"). Il part maintenant 30 s apres, une fois, si personne n'est la.
            // (26/12 soir, 3e retour : "qu'il soit recherche et que la police arrive") aucun policier a 100 m de lui 30 s apres le
            // dernier appel : l'intervention est rouverte (trois fois au plus par affaire), que le premier appel ait ete fait ou non.
            if (m <= 0 || active) continue;  // (23/12) sans rappels : rouverte seulement si le jeu l'a fermee  // assez d'agents pres de lui : rien a rouvrir
            {  // (22/12) le jeu tient deja une intervention ouverte pour lui : on n'en ouvre pas une deuxieme
                int sc = 0, nv = 0;
                if (dossierEtat(f.e, &sc, &nv) > 0) continue;  // (26/12 soir) session de 17:42 : 3 min sans un policier, le repli etait arrete ici
            }
            if (f.pjRouvertes >= 3 && t - f.pjT < 90000) continue;  // (26/12 20:00, controle par 10 agents) plafond aussi quand le jeu a ferme l'intervention ; il se releve apres 90 s
            if (!choix || m > manque) manque = m, choix = &f, fermee = !active;
        }
        if (choix && t - dernier >= 8000) {
            dernier = t;
            logf("police du jeu : %s pour %s (%d etoile(s), il manque %d agent(s)) : l'intervention est rouverte", choix->pjIncident < 0 ? "premier appel" : fermee ? "le jeu a ferme l'intervention" : "aucun policier a 100 m depuis 30 s",
                 nom(choix->e), std::max(choix->jeu, choix->niveau), manque);
            choix->pjRouvertes++;
            pjAppeler(*choix, t, !fermee);  // personne depuis 45 s : la, une vraie intervention est ouverte
        }
    }
    // Ce qui fait vivre une poursuite dans le jeu : la police lui signale ou est le recherche (pour vous, c'est un agent
    // qui vous voit). Pour un suspect, le mod le signale au jeu toutes les 2 s tant qu'un agent du jeu est a moins de
    // 60 m de lui : son intervention reste en poursuite au lieu de s'eteindre, et elle suit son niveau d'etoiles.
    // Un seul suspect par passage et pas plus d'un toutes les 400 ms (21/12 : tous signales dans la meme image, cela faisait
    // une saccade toutes les 2 s), chacun toutes les 4 s. La duree de l'appel est mesuree et notee si elle depasse 2 ms.
    static ULONGLONG dernierRepere = 0;
    for (Fautif& f : g_fautifs) {
        if (t - dernierRepere < 400) break;
        if (!cfg.dossier || f.jeu < 1 || f.niveau < 1 || t - f.pjRepere < 4000 || essai(L"repere_par_police") < 0 || !vivant(f.e)) continue;
        f.pjRepere = t;
        int enAuto = 0;
        // (23/12, idee du joueur) Un policier du jeu sur place fait venir ses collegues ; sans lui, personne. Votre presence
        // vaut maintenant la sienne : a moins de 60 m du suspect et en vue directe, c'est VOUS qui le signalez au jeu comme
        // repere par la police (en service comme hors service). C'est son dossier qui est signale, jamais le votre.
        int agents = pjPres(ouEst(f.e), 60.f, &enAuto);
        for (const Envoi& n : g_envois) agents += n.suspect == f.e && n.arriveT != 0;  // (26/12 soir) l'agent envoye et arrive compte
        bool parVous = false;
        // (26/12 21:30) demande du joueur : "que le suspect soit repere quand je suis a proximite" : a moins de 40 m, toujours
        // (meme cache par une voiture) ; jusqu'a 120 m s'il est en vue directe (avant : 60 m et seulement en vue).
        if (agents < 1 && cfg.presence && essai(L"signal_presence") >= 0 && dist(ouEst(f.e), g_ici) <= 120.f) {
            essaiDebut(L"signal_presence");
            parVous = dist(ouEst(f.e), g_ici) <= 40.f || ENTITY::HAS_ENTITY_CLEAR_LOS_TO_ENTITY(PLAYER::PLAYER_PED_ID(), f.e, TRUE, FALSE) != FALSE;
            essaiFin(L"signal_presence");
        }
        // (26/12 soir, decision du joueur) "il faut utiliser le meme systeme pour une etoile meme si le suspect n'est pas
        // repere" : le signalement qui fait appeler les renforts par la police du jeu est donne pour tout suspect a etoiles,
        // sans attendre qu'un agent ou vous-meme soyez a 60 m. [police] alerte_sans_reperage=0 remet la condition.
        const bool sansReperage = GetPrivateProfileIntW(L"police", L"alerte_sans_reperage", 0, g_ini.c_str()) != 0;
        if ((agents < 1 && !parVous && !sansReperage) || !dossierDe(f.e, false)) continue;
        if (agents < 1 && !parVous) {
            static ULONGLONG ditS = 0;
            if (t - ditS > 15000) ditS = t, logf("police du jeu : %s (%d etoile(s) du jeu) signale au jeu SANS etre repere (ni agent ni vous a 60 m), a %.0f m de vous", nom(f.e), f.jeu, dist(ouEst(f.e), g_ici));
        }
        // (26/12, retour du joueur : "les voitures d'intervention freinent et accelerent toujours, elles semblent
        // controlees") Journal de 16:51 : le suspect etait signale au jeu toutes les 4 s, 11 fois de suite ; a chaque
        // signalement le jeu recoit une nouvelle position et les voitures en route refont leur trajet. Maintenant : par
        // VOTRE presence, UNE fois, puis au plus toutes les 45 s ; avec un agent du jeu sur place, au plus toutes les 15 s.
        // (26/12 soir, 2e retour) remis comme avant : toutes les 4 s (le delai de 45 s / 15 s laissait la poursuite s'eteindre)
        // (26/12 soir, 4e retour : "les vehicules sont de nouveau ralentis quand ils arrivent a 60 m") 60 m, c'est le rayon
        // de CE signalement : remis toutes les 4 s, il ralentit de nouveau les voitures ; espace, elles roulaient. Donc :
        // avec un agent du jeu a moins de 60 m, une fois puis toutes les 30 s (il le voit lui-meme) ; par votre presence
        // seule, toutes les 12 s. L'intervention ouverte par le mod, elle, reste : c'est elle qui fait venir la police.
        // (26/12 soir, decision du joueur) "redonne la position des fuyards quand je suis a proximite toutes les 5 s, ou
        // quand les policiers les ont reperes naturellement" : 5 s dans les deux cas ([police] signalement_s pour changer).
        // (26/12 18:40, meme retour) le signalement redonne au jeu la position du suspect, et les voitures en route
        // refont leur trajet : toutes les 5 s ([police] signalement_s) seulement s'il a bouge de plus de 15 m depuis le
        // dernier ; sinon toutes les 20 s, pour que la recherche ne s'eteigne pas.
        {
            const ULONGLONG pas = static_cast<ULONGLONG>(std::clamp(static_cast<int>(GetPrivateProfileIntW(L"police", L"signalement_s", 5, g_ini.c_str())), 2, 120)) * 1000ull;
            const bool bouge = dist(ouEst(f.e), f.pjSignalOu) > 15.f;
            if (f.pjSignalT && t - f.pjSignalT < (bouge ? pas : std::max<ULONGLONG>(pas, 20000ull))) continue;
        }
        f.pjSignalT = t, f.pjSignalOu = ouEst(f.e);
        if (parVous) {
            static int ditV = 0;
            f.signaleParVous++;
            if (ditV < 12 || f.signaleParVous == 1) ditV++, logf("police du jeu : aucun agent pres de %s : VOTRE presence (a %.0f m, en vue) le signale au jeu comme repere par la police (%d fois pour lui)", nom(f.e), dist(ouEst(f.e), g_ici), f.signaleParVous);
        }
        dernierRepere = t;
        LARGE_INTEGER a, b, hz;
        QueryPerformanceCounter(&a);
        essaiDebut(L"repere_par_police");
        PLAYER::REPORT_POLICE_SPOTTED_PLAYER(f.e, 0);
        essaiFin(L"repere_par_police");
        QueryPerformanceCounter(&b), QueryPerformanceFrequency(&hz);
        const double ms = 1000.0 * static_cast<double>(b.QuadPart - a.QuadPart) / static_cast<double>(hz.QuadPart);
        static int dit = 0, lent = 0;
        if (dit < 5) dit++, logf("police du jeu : %s signale au jeu comme repere par la police (%d etoile(s) du jeu), %.2f ms", nom(f.e), f.jeu, ms);
        if (ms > 2.0 && lent < 20) lent++, logf("lenteur : signalement de %s : %.1f ms", nom(f.e), ms);
        break;
    }
}
void renforcer(ULONGLONG t, const Vector3& ici) {
    {
        LARGE_INTEGER a, b, hz;
        QueryPerformanceCounter(&a);
        pjSuivre(t);
        QueryPerformanceCounter(&b), QueryPerformanceFrequency(&hz);
        const double ms = 1000.0 * static_cast<double>(b.QuadPart - a.QuadPart) / static_cast<double>(hz.QuadPart);
        static int lent = 0;
        if (ms > 4.0 && lent < 30) lent++, logf("lenteur : suivi de la police du jeu : %.1f ms (%d suspect(s))", ms, static_cast<int>(g_fautifs.size()));
    }
    for (size_t i = g_renforts.size(); i-- > 0;) {
        Renfort& r = g_renforts[i];
        Fautif* f = fautifDe(r.cible);
        if (!vivant(r.e)) {
            if (f && !ENTITY::DOES_ENTITY_EXIST(r.e) && f->venus > 0) f->venus--;  // efface par le jeu, pas tue : une place est rendue
            if (f && ENTITY::DOES_ENTITY_EXIST(r.e)) {  // un policier est tombe : tout le monde durcit le ton
                radio("OFFICIER \xC3\x80 TERRE ! Renforts imm\xC3\xA9" "diats, %s de vous", versOu(ici, ouEst(r.e)));
            }
            rvAgentTombe(r, f != nullptr, t, ici);
            if (ENTITY::DOES_ENTITY_EXIST(r.e)) g_corps.push_back({r.e, t});
            g_renforts.erase(g_renforts.begin() + i);
        } else if (!f && reaffecter(r, t)) {  // repris par le suspect signale le plus proche
        } else if (!f && t > r.fin) {  // l'affaire est finie : il s'eloigne, puis il est retire une fois loin de vous
            // Il ne reste pas plante la : il regagne sa voiture de patrouille, l'equipage repart, et la voiture est retiree
            // une fois loin de vous. Sans voiture (arrive a pied, voiture detruite ou trop loin), il s'eloigne a pied.
            const Vector3 ou = ouEst(r.e);
            const bool dedans = PED::IS_PED_IN_ANY_VEHICLE(r.e, FALSE, FALSE, FALSE) != FALSE;
            if (!r.part) {
                r.part = t;
                static ULONGLONG annonce = 0;
                if (t - annonce > 15000) annonce = t, radio("Fin d'intervention, les unités quittent les lieux");
                TASK::CLEAR_PED_TASKS(r.e, TRUE, FALSE);
                bloquer(r.e, false);
                const bool aSaVoiture = r.auto_.valid() && ENTITY::DOES_ENTITY_EXIST(r.auto_) && dist(ouEst(r.auto_), ou) < 90.f;
                if (dedans && aSaVoiture) {
                    r.voiture = r.auto_, r.depart2 = 1;
                } else if (aSaVoiture) {
                    bool pilote = false;  // un autre agent vivant conduit-il cette voiture ?
                    for (const Renfort& o : g_renforts) pilote = pilote || (&o != &r && o.auto_ == r.auto_ && o.conducteur && vivant(o.e) && !fautifDe(o.cible) && o.depart2 != 3 && dist(ouEst(o.e), ouEst(r.auto_)) < 90.f);
                    if (!pilote) r.conducteur = true;
                    r.voiture = r.auto_, r.depart2 = 1;
                    TASK::TASK_ENTER_VEHICLE(r.e, r.auto_, 15000, r.conducteur ? -1 : 0, 1.5f, 1);
                } else {
                    r.depart2 = 3;
                    TASK::TASK_WANDER_STANDARD(r.e, 10.f, 10);
                }
            } else if (r.depart2 == 1 && dedans) {  // a bord : le conducteur attend son equipier (20 s au plus), puis demarre, sirene coupee
                bool attend = false;
                if (r.conducteur && t - r.part < 20000)
                    for (const Renfort& o : g_renforts)
                        attend = attend || (&o != &r && o.auto_ == r.auto_ && o.depart2 <= 1 && !fautifDe(o.cible) && vivant(o.e) &&
                                            !PED::IS_PED_IN_ANY_VEHICLE(o.e, FALSE, FALSE, FALSE) && dist(ouEst(o.e), ou) < 90.f);
                if (!attend) {
                    r.depart2 = 2, r.monte = t;
                    if (r.conducteur) {
                        VEHICLE::SET_VEHICLE_HAS_MUTED_SIRENS(r.voiture, TRUE);
                        TASK::TASK_VEHICLE_DRIVE_WANDER(r.e, r.voiture, 18.f, 786468, FALSE);
                        logf("fin d'intervention : une voiture de police repart");
                    }
                }
            } else if (r.depart2 == 1 && !dedans && t - r.part > 20000) {  // il n'a pas pu remonter : il part a pied
                r.depart2 = 3, r.voiture = Vehicle{};
                TASK::CLEAR_PED_TASKS(r.e, TRUE, FALSE);
                TASK::TASK_WANDER_STANDARD(r.e, 10.f, 10);
            } else if (horsVue(ou, r.depart2 == 2 ? 110.f : 70.f, 170.f) || (t - r.part > 180000 && dist(ou, ici) > 40.f)) {  // loin de vous : retire
                lacherCible(r.e);
                supprimer(r.e);
                g_renforts.erase(g_renforts.begin() + i);
            }
        } else if (f) {
            r.fin = t + 10000, r.part = 0, r.depart2 = 0;  // dix secondes sur place apres la fin, puis il repart
            if (t - r.vu > 2000) {  // toutes les 2 s : il court vers le criminel, puis il tire
                r.vu = t;
                const bool calme = paisible(*f);
                const Ped vise = f->faux.valid() && ENTITY::DOES_ENTITY_EXIST(f->faux) ? f->faux : f->e;
                const Vector3 but = ouEst(vise);
                r.d = dist(ouEst(r.e), but);
                r.combat = PED::IS_PED_IN_COMBAT(r.e, f->e) != FALSE;
                if (r.voiture.valid() && PED::IS_PED_IN_ANY_VEHICLE(r.e, FALSE, FALSE, FALSE)) {
                    // en voiture : le conducteur roule vers le criminel ; a 30 m, ou apres 75 s, tout le monde descend
                    const bool roule = PED::IS_PED_IN_ANY_VEHICLE(f->e, FALSE, FALSE, FALSE) != FALSE;  // poursuite : on reste en voiture
                    if (roule) r.monte = t;
                    if (r.d < 0.f) continue;  // position pas encore connue
                    if (!r.depart) r.depart = r.d;
                    if (r.d < r.dmin - 3.f) r.dmin = r.d, r.progres = t;
                    // egaree : elle n'approche plus depuis 15 s, ou elle a pris 90 m dans le mauvais sens (un detour par le carrefour suivant est permis). Retiree, une autre part.
                    if (!roule && r.d > 60.f && (t - r.progres > 15000 || r.d > r.depart + 90.f) && horsVue(ouEst(r.e), 70.f, 130.f)) {  // jamais sous vos yeux : sinon les agents finissent a pied
                        const Renfort perdu = r;  // la fiche est copiee avant d'etre retiree de la liste
                        lacherCible(perdu.e);
                        supprimer(perdu.e);
                        if (f->venus > 0) f->venus--;
                        if (perdu.conducteur) f->egarees++;
                        g_renforts.erase(g_renforts.begin() + i);
                        bool occupee = false;
                        for (const Renfort& o : g_renforts) occupee = occupee || o.voiture == perdu.voiture;
                        if (!occupee) supprimer(perdu.voiture);  // la voiture vide part avec son equipage
                        if (perdu.conducteur) {
                            g_perdues[perdu.methode & 3]++;
                            logf("voiture de police egaree a %.0f m (partie de %.0f m, au plus pres %.0f m, methode %d, apres %.0f s), remplacee", perdu.d, perdu.depart, perdu.dmin, perdu.methode, (t - perdu.monte) / 1000.f);
                        }
                        continue;
                    }
                    // arretee : a l'arret pour de bon, a moins de 60 m, sans progres depuis 6 s (ou 30 s sous vos yeux, plus loin). Une voiture qui roule
                    // encore n'est plus jamais videe en marche : c'etait la cause des voitures de police sans personne dedans (20/12).
                    const bool stop = ENTITY::DOES_ENTITY_EXIST(r.voiture) && VEHICLE::IS_VEHICLE_STOPPED(r.voiture) != FALSE;
                    const bool bloquee = !roule && stop && ((r.d <= 60.f && t - r.progres > 6000) || t - r.progres > 30000);
                    if (bloquee && r.conducteur) {
                        g_perdues[r.methode & 3]++;
                        logf("voiture de police arretee a %.0f m (methode %d) : les agents finissent a pied", r.d, r.methode);
                    }
                    if ((r.d < (roule ? 10.f : 30.f)) || bloquee || (stop && t - r.monte > 75000) || !ENTITY::DOES_ENTITY_EXIST(r.voiture)) {
                        bloquer(r.e, false);
                        if (r.conducteur && ENTITY::DOES_ENTITY_EXIST(r.voiture)) VEHICLE::SET_VEHICLE_HAS_MUTED_SIRENS(r.voiture, TRUE);  // arrive : gyrophares seuls
                        if (r.conducteur && !bloquee && r.d < 30.f) {
                            g_arrivees[r.methode & 3]++;
                            logf("voiture de police ARRIVEE en %.0f s (methode %d) ; bilan arrivees/perdues : m0 %d/%d, m1 %d/%d, m2 %d/%d, m3 %d/%d", (t - r.monte) / 1000.f, r.methode,
                                 g_arrivees[0], g_perdues[0], g_arrivees[1], g_perdues[1], g_arrivees[2], g_perdues[2], g_arrivees[3], g_perdues[3]);
                        }
                        rvSurPlace(r, *f, t);
                        if (r.d < 30.f && !f->contact) f->contact = true, radio("Unit\xC3\xA9 %d : contact visuel avec le suspect", f->unite);
                        TASK::TASK_LEAVE_VEHICLE(r.e, r.voiture, 0, Entity{}, 0, 0);
                        r.voiture = Vehicle{}, r.mode = 0, r.piedT = t;
                    } else if (r.conducteur && t - r.route > 4000) {
                        const bool suit = r.methode == 3 && essai(L"rejoindre_personne") >= 0;  // celle-la suit deja la personne
                        if (r.methode == 0 || roule || (!suit && dist(but, r.but) > 15.f) || (stop && t - r.progres > 8000)) {  // le suspect a bouge, ou la voiture s'est arretee en chemin : la route est redonnee
                            r.route = t, r.but = but;
                            conduire(r.e, r.voiture, vise, but, r.methode);
                        }
                    }
                    continue;
                }
                r.voiture = Vehicle{};
                if (!r.piedT) r.piedT = t;
                if (fvRemonter(r, *f, t)) continue;  // le suspect file en voiture : il regagne la sienne
                // seme a pied : retire quand il est loin de vous aussi, pour qu'une voiture reparte a sa place
                if (cfg.voiture && r.d > 120.f && t - r.piedT > 12000 && horsVue(ouEst(r.e), 60.f, 140.f)) {
                    const Renfort perdu = r;  // la fiche est copiee avant d'etre retiree de la liste
                    lacherCible(perdu.e);
                    supprimer(perdu.e);
                    if (f->venus > 0) f->venus--;
                    g_renforts.erase(g_renforts.begin() + i);
                    bool occupee = false;
                    for (const Renfort& o : g_renforts) occupee = occupee || o.auto_ == perdu.auto_ || o.voiture == perdu.auto_;
                    const bool autoPartie = !occupee && ENTITY::DOES_ENTITY_EXIST(perdu.auto_) && horsVue(ouEst(perdu.auto_), 60.f, 140.f);
                    if (autoPartie) supprimer(perdu.auto_);  // sa voiture vide part avec lui
                    logf("renfort seme a %.0f m, remplace%s", perdu.d, autoPartie ? " (sa voiture vide aussi)" : "");
                    continue;
                }
                if (calme && f->otage) {  // prise d'otage : on s'arrete a quatorze metres, arme au pied
                    if (r.mode != 5) {
                        TASK::CLEAR_PED_TASKS(r.e, TRUE, FALSE);
                        bloquer(r.e, true);
                        TASK::TASK_GO_TO_ENTITY(r.e, f->e, -1, 14.f, 1.5f), r.mode = 5;
                    }
                } else if (calme) {  // enquete ou controle : le conducteur va au suspect, son equipier va entendre le temoin
                    const Ped vers = !r.conducteur && f->deposant.valid() && vivant(f->deposant) ? f->deposant : vise;
                    if (r.d > 6.f && r.mode != 3) TASK::TASK_GO_TO_ENTITY(r.e, vers, -1, 3.f, 1.5f), r.mode = 3;
                } else if (enSommation(*f, t)) {  // sommation : on s'approche a huit metres, sans tirer
                    if (r.d <= 25.f) sommer(*f, t);
                    if (ENTITY::HAS_ENTITY_BEEN_DAMAGED_BY_ENTITY(r.e, f->e, TRUE, TRUE)) {
                        f->somFin = true;
                        logf("sommation rompue : %s a blesse un policier", nom(f->e));
                    } else if (r.mode != 6 || t - r.route > 4000) {
                        r.route = t;
                        if (r.combat) TASK::CLEAR_PED_TASKS(r.e, TRUE, FALSE);
                        TASK::TASK_GO_TO_ENTITY(r.e, f->e, -1, 8.f, 2.f), r.mode = 6;
                    }
                } else if (r.d > (r.combat ? 45.f : 35.f)) {  // il s'eloigne : on court apres lui, meme en plein combat
                    if (r.mode != 1 || t - r.route > 5000) {
                        r.route = t;
                        if (r.combat) TASK::CLEAR_PED_TASKS(r.e, TRUE, FALSE);
                        TASK::TASK_GO_TO_ENTITY(r.e, f->e, -1, 12.f, 3.f), r.mode = 1;
                    }
                } else if (!r.combat) {
                    if (r.d > 25.f) {
                        if (r.mode != 1) TASK::TASK_GO_TO_ENTITY(r.e, f->e, -1, 12.f, 3.f), r.mode = 1;
                    } else {
                        combattre(r.e, f->e), r.mode = 2;
                    }
                }
            }
        }
    }
    for (size_t i = g_voitures.size(); i-- > 0;) {
        const Voiture& c = g_voitures[i];
        bool prise = false;
        for (const Renfort& r : g_renforts) prise = prise || r.voiture == c.v || (r.auto_ == c.v && vivant(r.e) && r.depart2 != 3);
        for (const Complice& k : g_complices)
            prise = prise || (k.v == c.v && (!k.descendu || k.fuit || PED::IS_PED_IN_ANY_VEHICLE(k.e, FALSE, FALSE, FALSE)));
        if (!ENTITY::DOES_ENTITY_EXIST(c.v)) {
            g_voitures.erase(g_voitures.begin() + i);
        } else if (!prise && t - c.quand > (c.police ? 8000u : 30000u) && (c.police || g_fautifs.empty() || t - c.quand > 240000) && horsVue(ouEst(c.v), 70.f, 130.f)) {
            if (c.police) logf("voiture de police vide retiree, a %.0f m de vous", dist(ouEst(c.v), g_ici));
            alignas(16) Vehicle d = c.v;
            ENTITY::DELETE_ENTITY(reinterpret_cast<Any>(&d));
            g_voitures.erase(g_voitures.begin() + i);
        }
    }
    for (size_t i = g_corps.size(); i-- > 0;) {  // les corps restent 3 minutes, puis partent quand vous etes loin
        const Corps& c = g_corps[i];
        if (!ENTITY::DOES_ENTITY_EXIST(c.e)) g_corps.erase(g_corps.begin() + i);
        else if (t - c.quand > 180000 && horsVue(ouEst(c.e), t - c.quand > 480000 ? 25.f : 60.f, t - c.quand > 480000 ? 60.f : 120.f)) supprimer(c.e), g_corps.erase(g_corps.begin() + i);
    }
    if (!g_renforts.empty() && t - g_etatQuand > 6000) {  // un etat dans le journal, pour le reglage
        g_etatQuand = t;
        int nc = 0, na = 0, nv = 0;
        float dmin = 1e9f, dmax = 0;
        for (const Renfort& r : g_renforts) {
            nc += r.combat, na += WEAPON::IS_PED_ARMED(r.e, 6) != FALSE, nv += r.voiture.valid();
            if (r.d >= 0) dmin = std::min(dmin, r.d), dmax = std::max(dmax, r.d);
        }
        logf("renforts : %d presents, %d armes, %d en combat, %d en voiture, de %.0f a %.0f m du criminel",
             static_cast<int>(g_renforts.size()), na, nc, nv, dmin < 1e9f ? dmin : 0.f, dmax);
    }
    for (Fautif& f : g_fautifs) {
        const int n = niveau(f, t);
        if (n != f.niveau) {
            // (22/12) plus d'annonce de barrage : le mod n'en pose plus, la police du jeu decide des siens
            if (n > f.niveau && n == 6) radio("Central : toutes les unit\xC3\xA9s disponibles sur le secteur");
            f.niveau = n;
            logf("etoiles : %d contre %s", n, nom(f.e));
            dossierEtoiles(f.e, n);  // le dossier du jeu s'attache au suspect des sa premiere etoile, avec les vraies etoiles du jeu
        }
        if (!f.annonce && t >= f.appel) {  // l'appel a abouti : le central envoie
            f.annonce = true;
            const Vector3 ou = ouEst(f.e);
            radio("Central : signalement, %s, %.0f m au %s. Unit\xC3\xA9 %d en route", nature(f.grade, f.pourquoi), dist(ou, ici), versOu(ici, ou), f.unite);
            static ULONGLONG gangT = 0;
            if (f.grade >= 3 && t - gangT > 20000) {  // des tirs dans la rue : le central annonce une activite de gang (message du bas)
                gangT = t;
                dire("Central : coups de feu, activit\xC3\xA9 de gang signal\xC3\xA9" "e. Unit\xC3\xA9s en route");
            }
        }
        // la police vous crie de degager quand vous restez au milieu d'une intervention
        if (!f.averti && !paisible(f) && f.contact && dist(ouEst(f.e), ici) < 12.f) {
            f.averti = true;
            dire("Police : d\xC3\xA9gagez de la zone, imm\xC3\xA9" "diatement !");
        }
    }
    if (cfg.etoiles == 0 || t < g_prochain || g_renforts.size() + 2 > MAX_RENFORTS) return;  // une voiture amene deux agents : jamais plus de douze
    int etoilesMax = 1;  // regle du 20/12 : en tout, une voiture par etoile de l'affaire la plus grave, cinq au plus
    for (const Fautif& g : g_fautifs)
        if (t >= g.appel) etoilesMax = std::max(etoilesMax, g.niveau);
    if (g_renforts.size() + 2 > static_cast<size_t>(2 * std::min(5, etoilesMax))) return;
    Fautif* f = nullptr;  // priorite des menaces : le plus grave d'abord (tireur, puis arme, puis delit mineur), puis le moins servi
    for (Fautif& g : g_fautifs)
        // (26/12 20:00, controle par 10 agents) journal : chaque NOUVEL appel pour le meme suspect remet son intervention a zero ("niveau 0 -> N")
        // pendant que la police arrive. Un seul appel par suspect ici ; la montee d'etoiles est suivie par interventionNiveau,
        // et la reouverture (personne a 100 m apres 30 s) reste dans pjSuivre.
        if (!g.pjAppels && g.venus < besoin(g, t) && (!f || g.grade > f->grade || (g.grade == f->grade && g.venus < f->venus))) f = &g;
    if (!f) return;
    g_prochain = t + 700;  // une apparition a la fois
    if (pjPossible(*f)) {  // la police du jeu : un appel vaut une voiture de deux agents
        int appels = 0;
        for (const Fautif& g : g_fautifs) appels += g.pjAppels;
        (void)appels;  // plus de plafond commun a tous les suspects : chacun a ses appels, et l'entretien (pjSuivre) fait le reste
        if (f->pjAppels >= std::min(5, std::max(1, f->niveau))) { g_prochain = t + 2000; return; }
        if (pjAppeler(*f, t, f->pjRappels > 0)) f->venus += 2, g_prochain = t + 8000;
        else g_prochain = t + 3000;
        return;
    }
    // (22/12) seule la police du jeu intervient : plus de voiture ni d'agent crees par le mod pour un suspect
}

// Tir sans sommation, pour de bon. Devant un suspect qui fuit ou qui n'est pas arme, les policiers du jeu le tiennent en
// joue et lui crient de ne pas bouger, sans tirer. Si le suspect est encore debout 4 s apres qu'un policier a pied est
// arrive a moins de 45 m, le mod tire a sa place : une balle part du policier vers le suspect toutes les 450 ms. Apres
// 15 s, chaque tir retire aussi de la vie au suspect (comme ViceMenu le fait), pour qu'il tombe a coup sur.
void tirForce(ULONGLONG t) {
    if (!cfg.dur || !cfg.ordres) return;  // (22/12) plus de balle tiree par le mod a la place d'un agent du jeu
    for (Fautif& f : g_fautifs) {
        if (t < f.appel || !vivant(f.e) || paisible(f)) continue;
        const Vector3 ou = ouEst(f.e);
        std::vector<Ped> tireurs;
        for (const Renfort& r : g_renforts)
            if (r.cible == f.id && !r.voiture.valid() && vivant(r.e) && dist(ouEst(r.e), ou) < 30.f && WEAPON::IS_PED_ARMED(r.e, 6)) tireurs.push_back(r.e);
        for (const Vu& v : g_vus)
            if (v.police && !v.notre && !estRenfort(v.e) && dist(v.ou, ou) < 30.f && vivant(v.e) && WEAPON::IS_PED_ARMED(v.e, 6) && PED::IS_PED_IN_COMBAT(v.e, f.e)) tireurs.push_back(v.e);
        if (tireurs.empty()) {
            if (f.proche && t - f.feu > 5000 && t - f.proche > 5000 && t - f.riposteT > 5000) f.proche = 0;
            continue;
        }
        if (!f.proche) f.proche = t;
        sommer(f, t);
        if (enSommation(f, t)) continue;  // la police parle encore : pas de tir force
        // un suspect qui riposte est laisse a la fusillade du jeu : le tir force n'intervient qu'au bout de 20 s
        if (t - f.feu < 800) continue;
        if (t - f.proche < 4000 || (t - f.proche < 20000 && f.reveille && PED::IS_PED_IN_COMBAT(f.e, tireurs[0]))) continue;
        f.feu = t;
        const Ped qui = tireurs[f.tour++ % tireurs.size()];
        if (!vivant(qui) || PED::IS_PED_IN_ANY_VEHICLE(qui, FALSE, FALSE, FALSE)) continue;
        if (!f.forces++) logf("tir force contre %s (%d policier(s) a portee)", nom(f.e), static_cast<int>(tireurs.size()));
        bool vue = false;  // pas de balle dans un mur ou dans le vide
        if (essai(L"ligne_de_vue") >= 0) {
            essaiDebut(L"ligne_de_vue");
            vue = ENTITY::HAS_ENTITY_CLEAR_LOS_TO_ENTITY(qui, f.e, TRUE, FALSE) != FALSE;
            essaiFin(L"ligne_de_vue");
        }
        (vue ? f.vus : f.caches)++;
        if ((f.vus + f.caches) % 10 == 1) logf("tir force contre %s : %d en vue, %d sans vue", nom(f.e), f.vus, f.caches);
        if (cfg.balle >= 0 && vue) {
            Vector3 de = ouEst(qui), vers = ou;
            de.z += 0.55f, vers.z += 0.25f;
            const float d = std::max(1.f, dist(de, vers));  // la balle part a 1 m devant le policier, pas dans son corps
            de.x += (vers.x - de.x) / d, de.y += (vers.y - de.y) / d;
            if (cfg.balle == 0) {
                cfg.balle = 1;
                WritePrivateProfileStringW(L"police", L"balle", L"1", g_ini.c_str());
                WritePrivateProfileStringW(nullptr, nullptr, nullptr, g_ini.c_str());  // ecrit tout de suite sur le disque
            }
            MISC::SHOOT_SINGLE_BULLET_BETWEEN_COORDS(de, vers, 40, TRUE, ARME_PISTOLET, qui, TRUE, -1.f, FALSE);
            if (cfg.balle == 1) {
                cfg.balle = 2;
                WritePrivateProfileStringW(L"police", L"balle", L"2", g_ini.c_str());
                logf("tir force : la premiere balle est partie sans faute");
            }
        }
        if (cfg.balle < 0 || t - f.proche > 15000) {
            const int hp = ENTITY::GET_ENTITY_HEALTH(f.e);
            ENTITY::SET_ENTITY_HEALTH(f.e, hp > 35 ? hp - 35 : 0, qui, FALSE, FALSE);
        }
    }
}

// ---- la ville autour ---------------------------------------------------------------------------------------------
// La route la plus proche d'un point a RAYON m de CENTRE, dans la direction ANGLE.
bool g_equipeDemandee = false;  // vrai le temps d'une demande faite par le policier en service (roue : RENFORTS)
// (28/12, RETOUR DU JOUEUR : "il y a des voitures qui apparaissent en l'air") Toute voiture creee par le mod est posee
// sur ses roues par le jeu juste apres sa creation (fonction du jeu jamais eprouvee ici : sous essai).
void poserAuSol(Vehicle v, const char* quoi) {
    if (!v.valid() || !ENTITY::DOES_ENTITY_EXIST(v) || essai(L"pose_au_sol") < 0) return;
    const float avant = ouEst(v).z;
    essaiDebut(L"pose_au_sol");
    const BOOL fait = VEHICLE::SET_VEHICLE_ON_GROUND_PROPERLY(v, FALSE, 0, FALSE);
    essaiFin(L"pose_au_sol");
    const float apres = ouEst(v).z;
    if (!fait || std::fabs(apres - avant) > 0.8f) logf("pose au sol (%s) : %s, hauteur %.1f -> %.1f m", quoi, fait ? "faite" : "REFUSEE par le jeu", avant, apres);
}
bool route(const Vector3& centre, float rayon, float angle, Vector3* n, float* cap) {
    Vector3 depart = centre;
    depart.x += std::cos(angle) * rayon, depart.y += std::sin(angle) * rayon;
    alignas(16) Vector3 noeud{};
    alignas(16) float c[4] = {};
    if (!PATHFIND::GET_CLOSEST_VEHICLE_NODE_WITH_HEADING(depart, reinterpret_cast<Any>(&noeud), reinterpret_cast<Any>(c), 1, 3.f, FALSE)) return false;
    *n = noeud, *cap = c[0];
    return true;
}
bool g_equipeFeu = false;  // vrai le temps d'un appel : l'equipe de secours demandee est celle des pompiers
bool creerEquipe(int genre, const Vector3& but, float rayon, float angle, ULONGLONG t, int cible = 0, Ped corps = Ped{}) {
    Vector3 n;
    float cap;
    // (22/12) seule la police du jeu : le mod ne cree plus de voiture de police (patrouille de quartier, barrage, unite
    // vers une emeute). Restent l'ambulance, et la patrouille que VOUS demandez par la roue en service.
    if (genre != SECOURS && !g_equipeDemandee) return false;
    if (g_equipes.size() >= 6 || !route(but, rayon, angle, &n, &cap)) return false;
    const float d = dist(n, but);
    if (d < (genre == BARRAGE ? 60.f : 35.f) || d > 230.f || dist(n, g_ici) < 30.f) return false;
    if ((genre == SECOURS || genre == VERS_EMEUTE) && !horsVue(n, 60.f, 140.f)) return false;  // l'ambulance et la voiture de l'emeute n'apparaissent jamais sous vos yeux
    for (const Equipe& q : g_equipes)
        if (ENTITY::DOES_ENTITY_EXIST(q.v) && dist(ouEst(q.v), n) < 10.f) return false;
    Equipe q;
    q.genre = genre, q.but = but, q.cible = cible, q.corps = corps, q.debut = q.etapeT = t;
    q.feu = genre == SECOURS && g_equipeFeu;
    tirerAutoPolice();
    const uint64_t kv = genre == SECOURS ? cleVehicule(q.feu ? CAMION_POMPIERS : AMBULANCE) : g_autoPolice;  // jamais de fourgon : sans voiture de police connue, pas de vehicule
    n.z += 0.5f;
    if (!kv || !spawnVehicle(kv, n, cap + (genre == BARRAGE ? 80.f : 0.f), &q.v)) { logf("vehicule refuse par le jeu (equipe %d)", genre); return false; }
    poserAuSol(q.v, "equipe");
    if (genre != SECOURS && g_autoPolice && kv == g_autoPolice)
        for (uint32_t x : g_piecesPolice) addVehiclePart(q.v, x);  // l'habillage police, comme pour les renforts
    if (genre != PATROUILLE) VEHICLE::_0x1B9107B9A2DDFF65(q.v, TRUE);
    Vector3 pied = n;
    pied.z += 1.5f;
    for (int i = 0; i < 2; i++) {
        Ped e;
        if (genre == BARRAGE) pied.x = n.x + std::cos(angle) * (3.f + i * 1.5f), pied.y = n.y + std::sin(angle) * (3.f + i * 1.5f);
        const uint64_t kp = cleDe(genre == SECOURS ? (q.feu ? POMPIERS[i] : SECOURISTES[i]) : POLICE[i]);
        if (!kp || !spawnPed(kp, pied, cap, &e)) continue;
        if (genre != SECOURS) giveWeapon(e, ARME_PISTOLET);
        if (genre != BARRAGE) PED::SET_PED_INTO_VEHICLE(e, q.v, i == 0 ? -1 : 0);
        (i == 0 ? q.a : q.b) = e;
    }
    if (q.a.valid() && genre == PATROUILLE) TASK::TASK_VEHICLE_DRIVE_WANDER(q.a, q.v, 11.f, 786603, FALSE);
    else if (q.a.valid() && genre != BARRAGE) TASK::TASK_VEHICLE_DRIVE_TO_COORD(q.a, q.v, but, genre == SECOURS ? 26.f : 30.f, 0, 0, 786468, 10.f, -1.f);
    g_equipes.push_back(q);
    static const char* const NOMS[] = {"controle", "patrouille", "ambulance", "barrage", "voiture vers l'emeute"};
    logf("%s a %.0f m", NOMS[genre], d);
    return true;
}
// ---- l'ambulance ---------------------------------------------------------------------------------------------------
// Apres une fusillade qui laisse un corps, une ambulance vient par la route, hors de vue. Les deux secouristes descendent,
// vont au corps le plus proche, restent a genoux pres de lui une quinzaine de secondes, remontent et repartent ; la
// voiture est retiree hors de vue par majEquipes(). Une seule a la fois, trois minutes au moins entre deux, et jamais
// tant que des tirs continuent autour du corps : elle attend, ou repart si les tirs reprennent.
extern ULONGLONG g_jeTire;  // defini plus bas : la derniere image ou vous avez tire
int g_menaceId = 0;         // (23/12) la fiche du dernier suspect du mod qui vous a menace
const uint32_t AMB_SC_GENOU = 0x1A9338C9, AMB_SC_SOL = 0x0E726ECF;  // "kneel inspect", "kneel inspect ground" (menu/scenariolist.h)
const ULONGLONG AMB_PAUSE = 180000, AMB_SOINS = 15000;
std::vector<Ped> g_ambTraites;  // les corps deja vus par une ambulance : pas de seconde visite
ULONGLONG g_ambReport;          // depuis quand l'ambulance est retenue par des tirs
Ped g_ambDernier;               // le dernier corps demande, et combien de fois de suite
int g_ambDemandes;
bool ambTraite(Ped e) { return std::find(g_ambTraites.begin(), g_ambTraites.end(), e) != g_ambTraites.end(); }
void ambNoter(Ped e) {
    if (!e.valid() || ambTraite(e)) return;
    if (g_ambTraites.size() > 40) g_ambTraites.erase(g_ambTraites.begin(), g_ambTraites.begin() + 20);
    g_ambTraites.push_back(e);
}
bool ambEnCours() {
    for (const Equipe& q : g_equipes)
        if (q.genre == SECOURS) return true;
    return false;
}
// Des tirs autour de OU : les votres, un suspect encore poursuivi, quelqu'un d'arme au combat, une emeute.
bool ambDanger(const Vector3& ou, ULONGLONG t) {
    if (dist(g_ici, ou) < 80.f && (t - g_jeTire < 10000 || g_recherche > 0)) return true;
    for (const Fautif& f : g_fautifs)
        if (!paisible(f) && t >= f.appel && vivant(f.e) && dist(ouEst(f.e), ou) < 80.f) return true;
    for (const Vu& v : g_vus)
        if ((v.arme || v.police) && dist(v.ou, ou) < 60.f && vivant(v.e) && (PED::IS_PED_SHOOTING(v.e) || PED::IS_PED_IN_COMBAT(v.e, Entity{}))) return true;
    return g_emeute.actif && dist(g_emeute.centre, ou) < 80.f;
}
// Le corps le plus proche de REF, a moins de RAYON m : celui de la scene de crime et ceux que le mod suit.
Ped ambCorpsProche(const Vector3& ref, float rayon, ULONGLONG t, bool neufs, float* dOut) {
    Ped mieux;
    float dm = rayon;
    auto voir = [&](Ped e) {
        if (!e.valid() || !ENTITY::DOES_ENTITY_EXIST(e) || vivant(e) || (neufs && ambTraite(e))) return;
        if (PED::IS_PED_IN_ANY_VEHICLE(e, FALSE, FALSE, FALSE)) return;  // un corps reste dans une voiture : hors d'atteinte
        const float d = dist(ouEst(e), ref);
        if (d < dm) dm = d, mieux = e;
    };
    if (g_scene.active) voir(g_scene.corps);
    for (const Corps& c : g_corps)
        if (!neufs || t - c.quand < 300000) voir(c.e);
    if (dOut) *dOut = dm;
    return mieux;
}
// Un corps autour de vous qu'aucune ambulance n'a vu : elle est demandee, et part 8 s plus tard.
void ambChercher(ULONGLONG t) {
    if (!cfg.ville || g_secoursQuand || t <= g_secoursApres || ambEnCours()) return;
    float d = 0;
    const Ped e = ambCorpsProche(g_ici, 150.f, t, true, &d);
    if (!e.valid()) return;
    g_ambDemandes = e == g_ambDernier ? g_ambDemandes + 1 : 1, g_ambDernier = e;
    if (g_ambDemandes > 3) {  // trois demandes sans qu'aucune ambulance ait pu venir : ce corps est laisse
        ambNoter(e);
        logf("ambulance : aucune route vers ce corps, abandon");
        return;
    }
    g_secoursQuand = t + 8000, g_secoursDebut = t, g_secoursOu = ouEst(e), g_secoursCorps = e;
    logf("ambulance demandee : un corps a %.0f m de vous", d);
}
// L'ambulance demandee peut-elle partir ? Pas sans corps, pas s'il y en a deja une, pas tant que les tirs continuent.
bool ambPret(ULONGLONG t) {
    const bool corps = g_secoursCorps.valid() && ENTITY::DOES_ENTITY_EXIST(g_secoursCorps) && !vivant(g_secoursCorps);
    if (!corps || ambEnCours() || dist(g_secoursOu, g_ici) > 220.f) {
        logf("ambulance annulee : %s", !corps ? "plus de corps" : ambEnCours() ? "une autre est deja la" : "vous etes parti");
        g_secoursQuand = 0, g_ambReport = 0;
        return false;
    }
    if (ambDanger(g_secoursOu, t)) {
        if (!g_ambReport) g_ambReport = t, logf("ambulance retenue : des tirs continuent pres du corps");
        g_secoursQuand = t + 4000, g_secoursDebut = t;  // les 40 s d'essais de route ne comptent qu'une fois le calme revenu
        return false;
    }
    if (g_ambReport) logf("ambulance : le calme est revenu apres %.0f s", static_cast<double>(t - g_ambReport) / 1000.0);
    g_ambReport = 0;
    return true;
}
void ambGenou(Ped p, uint32_t sc, const Vector3& vers) {
    if (essai(L"amb_genou") < 0) {  // sans ce scenario, il reste simplement debout pres du corps
        TASK::CLEAR_PED_TASKS(p, TRUE, FALSE);
        return;
    }
    essaiDebut(L"amb_genou");
    scenario(p, sc, vers);
    essaiFin(L"amb_genou");
}
// Les etapes : 0 en route, 1 ils descendent, 2 ils marchent vers le corps, 3 les soins, 4 ils remontent, 5 elle repart.
// Rend vrai quand l'equipe peut etre retiree (majEquipes() attend encore que tout soit hors de vue).
bool ambMaj(Equipe& q, ULONGLONG t, bool la) {
    if (!la) return true;
    const bool va = vivant(q.a), vb = vivant(q.b);
    if (!va && !vb) return true;
    const Vector3 ouV = ouEst(q.v);
    const Ped pilote = va ? q.a : q.b, autre = va && vb ? q.b : Ped{};
    auto assis = [](Ped c) { return PED::IS_PED_IN_ANY_VEHICLE(c, FALSE, FALSE, FALSE) != FALSE; };
    auto rouler = [&](const char* pourquoi) {  // l'equipage est a bord : l'ambulance s'en va
        VEHICLE::SET_VEHICLE_HAS_MUTED_SIRENS(q.v, TRUE);
        if (assis(pilote)) TASK::TASK_VEHICLE_DRIVE_WANDER(pilote, q.v, 14.f, 786603, FALSE);
        q.etape = 5, q.etapeT = t;
        logf("ambulance : elle repart (%s)", pourquoi);
    };
    auto remonter = [&](const char* pourquoi) {
        bool volant = false;
        for (Ped c : {q.a, q.b}) {
            if (!vivant(c)) continue;
            if (!assis(c)) {
                TASK::CLEAR_PED_TASKS(c, TRUE, FALSE);
                TASK::TASK_ENTER_VEHICLE(c, q.v, 15000, volant ? 0 : -1, 1.5f, 1);
            }
            volant = true;
        }
        q.etape = 4, q.etapeT = t;
        logf("ambulance : les secouristes remontent (%s)", pourquoi);
    };
    const bool corpsLa = q.corps.valid() && ENTITY::DOES_ENTITY_EXIST(q.corps) && !vivant(q.corps);
    const Vector3 oc = corpsLa ? ouEst(q.corps) : q.but;
    if (q.etape >= 1 && q.etape <= 3 && ambDanger(oc, t)) {  // les tirs reprennent : ils se replient
        remonter("des tirs reprennent");
        return false;
    }
    if (q.etape == 0) {
        const float d = dist(ouV, q.but);
        if (d >= 22.f && t - q.debut <= 70000) return false;
        if (d > 60.f) rouler("elle n'a pas pu arriver");
        else if (ambDanger(q.but, t)) {  // des tirs a l'arrivee : l'equipe reste a bord, une minute au plus
            if (!q.vu) q.vu = t, logf("ambulance : des tirs sur place, l'equipe reste a bord");
            if (t - q.vu > 60000) rouler("les tirs ne cessent pas");
        } else {
            q.etape = 1, q.etapeT = t;
            VEHICLE::SET_VEHICLE_HAS_MUTED_SIRENS(q.v, TRUE);  // sur place : gyrophares seuls
            float dc = 0;
            const Ped c = ambCorpsProche(ouV, 60.f, t, false, &dc);
            if (c.valid()) q.corps = c;
            else if (!corpsLa) q.corps = Ped{};
            if (q.feu) q.corps = Ped{};  // les pompiers ne viennent pas pour un corps
            ambNoter(q.corps);
            if (g_scene.active && dist(g_scene.ou, q.but) < 40.f) ambNoter(g_scene.corps);
            for (const Corps& k : g_corps)  // les autres corps du meme endroit ne feront pas venir une autre ambulance
                if (ENTITY::DOES_ENTITY_EXIST(k.e) && dist(ouEst(k.e), q.but) < 40.f) ambNoter(k.e);
            for (Ped s : {q.a, q.b})
                if (vivant(s)) bloquer(s, true), TASK::TASK_LEAVE_VEHICLE(s, q.v, 0, Entity{}, 0, 0);
            if (q.corps.valid()) logf("ambulance sur place : le corps est a %.0f m", dc);
            else logf("ambulance sur place : plus de corps");
        }
    } else if (q.etape == 1) {
        if (t - q.etapeT <= 3000) return false;
        q.etape = 2, q.etapeT = t;
        if (corpsLa) {
            if (va) TASK::TASK_GO_TO_ENTITY(q.a, q.corps, -1, 1.5f, 1.5f);
            if (vb) TASK::TASK_GO_TO_ENTITY(q.b, q.corps, -1, 2.5f, 1.5f);
        }
    } else if (q.etape == 2) {
        if (q.feu) {  // les pompiers : douze secondes sur place, les feux alentour sont eteints, ils repartent
            if (t - q.etapeT <= 12000) return false;
            const int feux = FIRE::GET_NUMBER_OF_FIRES_IN_RANGE(q.but, 45.f);
            FIRE::STOP_FIRE_IN_RANGE(q.but, 45.f);
            logf("pompiers : %d feu(x) a 45 m, eteints", feux);
            radio("Pompiers : feu \xC3\xA9teint, on repart");
            remonter("feu eteint");
            return false;
        }
        if (!corpsLa) {
            if (t - q.etapeT > 8000) remonter("plus de corps");
            return false;
        }
        bool arrives = true;
        for (Ped c : {q.a, q.b})
            if (vivant(c)) arrives = arrives && dist(ouEst(c), oc) < 4.5f;
        if (!arrives && t - q.etapeT <= 25000) return false;
        q.etape = 3, q.etapeT = t;
        int n = 0;
        for (Ped c : {q.a, q.b})
            if (vivant(c) && !assis(c) && dist(ouEst(c), oc) < 6.f) ambGenou(c, n++ ? AMB_SC_SOL : AMB_SC_GENOU, oc);
        logf("ambulance : %d secouriste(s) aupres du corps", n);
    } else if (q.etape == 3) {
        if (t - q.etapeT <= AMB_SOINS) return false;
        radio("Ambulance : victime prise en charge, on repart");
        remonter("soins finis");
    } else if (q.etape == 4) {
        const bool pret = !autre.valid() || assis(autre);
        if (assis(pilote) && (pret || t - q.etapeT > 20000)) {
            if (!pret) TASK::CLEAR_PED_TASKS(autre, TRUE, FALSE), TASK::TASK_WANDER_STANDARD(autre, 10.f, 10);  // reste a pied
            rouler(pret ? "equipage complet" : "sans le second");
        } else if (!q.cible && t - q.etapeT > 8000) {  // l'ordre est redonne une fois a celui qui n'est pas a bord
            q.cible = -1;  // sert ici de marque : aucun suspect ne porte ce numero
            for (Ped c : {q.a, q.b})
                if (vivant(c) && !assis(c)) TASK::TASK_ENTER_VEHICLE(c, q.v, 15000, c == pilote ? -1 : 0, 1.5f, 1);
        } else if (t - q.etapeT > 45000) {  // la voiture est inaccessible : ils s'en vont a pied
            for (Ped c : {q.a, q.b})
                if (vivant(c) && !assis(c)) TASK::CLEAR_PED_TASKS(c, TRUE, FALSE), TASK::TASK_WANDER_STANDARD(c, 10.f, 10);
            q.etape = 5, q.etapeT = t;
            logf("ambulance : impossible de remonter, les secouristes partent a pied");
        }
    } else {
        return (t - q.etapeT > 15000 && horsVue(ouV, 70.f, 130.f)) || t - q.etapeT > 150000;
    }
    return false;
}

void majEquipes(ULONGLONG t) {
    for (size_t i = g_equipes.size(); i-- > 0;) {
        Equipe& q = g_equipes[i];
        const bool la = ENTITY::DOES_ENTITY_EXIST(q.v);
        const float dj = la ? dist(ouEst(q.v), g_ici) : 999.f;
        bool fini = !la;
        if (q.genre == SECOURS) fini = ambMaj(q, t, la);
        else if (q.genre == PATROUILLE) {
            fini = fini || dj > 230.f || (t - q.debut > 240000 && dj > 90.f) || !vivant(q.a);
        } else if (q.genre == BARRAGE) {
            Fautif* f = fautifDe(q.cible);
            if (f && q.etape == 0) {  // le suspect arrive sur le barrage : les policiers l'engagent
                for (Ped c : {q.a, q.b})
                    if (vivant(c) && dist(ouEst(c), ouEst(f->e)) < 40.f) durcir(c), combattre(c, f->e), q.etape = 1;
            }
            if (f) q.etapeT = t;
            fini = fini || (!f && t - q.etapeT > 20000 && ((la && horsVue(ouEst(q.v), 70.f, 130.f)) || t - q.etapeT > 120000));
        } else if (q.etape == 0) {  // en route
            if (la && (dist(ouEst(q.v), q.but) < 22.f || t - q.debut > 70000)) {
                q.etape = 1, q.etapeT = t;
                for (Ped c : {q.a, q.b})
                    if (vivant(c)) TASK::TASK_LEAVE_VEHICLE(c, q.v, 0, Entity{}, 0, 0);
            }
        } else if (q.etape == 1 && t - q.etapeT > 3000) {  // sur place
            q.etape = 2, q.etapeT = t;
            const Ped moi = PLAYER::PLAYER_PED_ID();
            if (vivant(q.a)) {
                if (q.genre == SECOURS && q.corps.valid() && ENTITY::DOES_ENTITY_EXIST(q.corps)) TASK::TASK_GO_TO_ENTITY(q.a, q.corps, -1, 1.5f, 1.5f);
                else if (q.genre == CONTROLE) TASK::TASK_GO_TO_ENTITY(q.a, moi, -1, 3.f, 1.5f);  // il vient prendre la deposition
            }
            if (vivant(q.b)) {
                if (q.genre == SECOURS && q.corps.valid() && ENTITY::DOES_ENTITY_EXIST(q.corps)) TASK::TASK_GO_TO_ENTITY(q.b, q.corps, -1, 2.5f, 1.5f);
                else if (q.genre != VERS_EMEUTE) TASK::TASK_WANDER_STANDARD(q.b, 10.f, 10);  // devant l'emeute, il reste pres de la voiture
            }
        } else if (q.etape == 2 && t - q.etapeT > 40000 && !(q.genre == VERS_EMEUTE && g_emeute.actif)) {  // ils repartent (ceux de l'emeute restent tant qu'elle dure)
            q.etape = 3, q.etapeT = t;
            for (Ped c : {q.a, q.b})
                if (vivant(c)) TASK::CLEAR_PED_TASKS(c, TRUE, FALSE), TASK::TASK_WANDER_STANDARD(c, 10.f, 10);
        } else if (q.etape == 3) {
            fini = fini || (t - q.etapeT > 20000 && la && horsVue(ouEst(q.v), 70.f, 130.f)) || t - q.etapeT > 150000;
        }
        if (fini && t - q.debut < 900000) {  // rien sous vos yeux, sauf apres 15 min
            bool cache = !la || dj > 230.f || horsVue(ouEst(q.v), 70.f, 130.f);
            for (Ped c : {q.a, q.b})
                if (c.valid() && vivant(c)) cache = cache && horsVue(ouEst(c), 70.f, 130.f);
            fini = cache;
        }
        if (fini) {
            for (Ped c : {q.a, q.b}) {
                if (c.valid() && ENTITY::DOES_ENTITY_EXIST(c) && !vivant(c)) g_corps.push_back({c, t});
                else supprimer(c);
            }
            supprimer(q.v);
            if (q.genre == PATROUILLE) g_patrouilleApres = t + 180000;
            g_equipes.erase(g_equipes.begin() + i);
        }
    }
}

// L'appel au 911 du joueur (menu, F8, ou L1 + R1 + croix haut) : 3 s d'appel, puis la police prend le suspect le plus
// evident autour de vous. S'il n'y a personne a signaler, une patrouille vient verifier ; trois appels pour rien et la
// ligne vous est coupee deux minutes.
void appeler911() {
    const ULONGLONG t = GetTickCount64();
    if (!cfg.actif || g_911) return;
    if (t < g_911Apres) { dire("911 : ligne occup\xC3\xA9" "e, r\xC3\xA9" "essayez plus tard"); return; }
    g_911 = t + 3000;
    dire("911 : vous signalez un incident\xE2\x80\xA6");
    logf("911 : appel du joueur");
}
bool seDefend(Ped e);
void repondre911(ULONGLONG t) {
    g_911 = 0, g_911Apres = t + 15000;
    if (g_zoneScripteeVu()) { dire("911 : indisponible pendant une mission"); return; }
    const Ped moi = PLAYER::PLAYER_PED_ID();
    bool presse = false;
    for (Fautif& f : g_fautifs)  // un appel deja en cours aboutit tout de suite, une erreur de signalement est corrigee
        if (t < f.appel || f.faux.valid()) f.appel = std::min(f.appel, t), f.faux = Ped{}, presse = true;
    Ped qui;
    int note = 0, grade = 1;
    float dq = 1e9f;
    for (const Vu& v : g_vus) {
        // (26/12 20:30) comme la detection automatique : ni celui qui se defend, ni celui que VOUS avez frappe, ni un
        // personnage de script, ni quelqu'un a terre. Le 911 pouvait designer la victime a la place de l'agresseur.
        if (v.police || v.script || !vivant(v.e) || aTerre(v.e, t) || seDefend(v.e) || ENTITY::HAS_ENTITY_BEEN_DAMAGED_BY_ENTITY(v.e, moi, TRUE, TRUE)) continue;
        bool connu = false;
        for (const Fautif& f : g_fautifs) connu = connu || f.e == v.e;
        if (connu) continue;
        const bool surVous = PED::IS_PED_IN_COMBAT(v.e, moi) != FALSE;
        const int n = surVous ? (v.arme ? 4 : 3) : (v.arme && PED::IS_PED_IN_COMBAT(v.e, Entity{})) ? 2 : 0;
        const float d = dist(v.ou, g_ici);
        if (n > note || (n == note && n && d < dq)) note = n, qui = v.e, dq = d, grade = v.arme ? 2 : 1;
    }
    if (g_recherche > 0) qui = Ped{};  // recherche : la police ne prend pas votre signalement
    // (26/12 soir) le joueur a appele pour un suspect a 1 etoile que personne ne venait chercher : "rien a signaler", parce
    // que le suspect etait deja connu du mod. Votre appel vaut maintenant pour le suspect connu le plus proche (200 m) :
    // l'intervention du jeu est ouverte en son nom, a sa position (c'est VOTRE appel, pas celui d'un temoin).
    Fautif* connuPres = nullptr;
    if (!qui.valid() && g_recherche == 0) {
        float dc = PERDU;
        for (Fautif& f : g_fautifs)
            if (vivant(f.e) && !f.rendu && f.niveau >= 1 && dist(ouEst(f.e), g_ici) < dc) dc = dist(ouEst(f.e), g_ici), connuPres = &f;
    }
    if (connuPres) {
        int enAuto911 = 0;
        // (26/12 20:00, controle par 10 agents) police deja sur place avec une intervention ouverte : votre appel ne la remet pas a zero
        const bool dejaLa = connuPres->pjIncident >= 0 && pjPres(ouEst(connuPres->e), 100.f, &enAuto911) > 0;
        const bool ok = dejaLa || pjAppeler(*connuPres, t, true);
        if (!ok) { g_911Vides = 0; dire("911 : aucune patrouille disponible"); logf("911 : appel pour %s refuse par le jeu", nom(connuPres->e)); return; }
        connuPres->patrT = 0;
        logf("911 : votre appel vaut pour %s (%d etoile(s), a %.0f m) : intervention du jeu %s", nom(connuPres->e), connuPres->niveau, dist(ouEst(connuPres->e), g_ici), !ok ? "refusee" : dejaLa ? "deja ouverte, police sur place" : connuPres->pjIncident >= 0 ? "la sienne (propre au suspect), voitures envoyees" : "aucune, voitures envoyees");
        radio("Central : appel d'un civil, suspect d\xC3\xA9sign\xC3\xA9");
        g_911Vides = 0;
        dire("911 : suspect signal\xC3\xA9, la police arrive");
        return;
    }
    if (qui.valid()) {
        creer(qui, "signale par vous", grade, t, "vous (911)");
        radio("Central : appel d'un civil, suspect d\xC3\xA9sign\xC3\xA9");
        g_911Vides = 0;
        dire("911 : suspect signal\xC3\xA9, la police arrive");
    } else if (presse) {
        g_911Vides = 0;
        dire("911 : signalement confirm\xC3\xA9, la police arrive");
    } else if (g_recherche > 0) {
        dire("911 : la police est d\xC3\xA9j\xC3\xA0 \xC3\xA0 vos trousses\xE2\x80\xA6");
    } else if (++g_911Vides >= 3) {
        g_911Vides = 0, g_911Apres = t + 120000;
        dire("911 : appels abusifs, votre ligne est coup\xC3\xA9" "e deux minutes");
    } else {
        dire("911 : rien \xC3\xA0 signaler pr\xC3\xA8s de vous");  // (22/12) plus de patrouille du mod
    }
}

// ---- perimetre de recherche ----------------------------------------------------------------------------------------
// Un suspect perdu sans etre tombe : les agents a pied ne courent plus tous au meme endroit. Chacun recoit un point
// different sur un cercle de 15 a 30 m autour de la derniere position connue, s'y rend, regarde autour de lui (trois
// directions), puis l'unite annonce "secteur fouille" et repart par le depart habituel de renforcer(). La nuit, il sort
// une lampe torche ("Flashlight" de menu/weaponlist.h de ViceHook) et reprend son arme a la fin. Si un agent voit le
// suspect vivant a moins de 40 m pendant la fouille, celui-ci est signale de nouveau (une seule fois par suspect).
// Rien n'est cree ni retire ici : seuls des ordres sont donnes aux agents deja presents.
const uint32_t PERIM_LAMPE = 0xEBA4BBDE;  // "Flashlight" (menu/weaponlist.h)
struct PerimAgent {
    Ped e;
    Vector3 but{};            // son point sur le cercle
    int etape = 0;            // 0 il rejoint son point, 1 il regarde autour, 2 il a fini
    int regards = 0;
    ULONGLONG ordreT = 0, etapeT = 0;
    uint32_t arme = 0;        // l'arme a lui remettre en main quand la lampe a ete sortie
    bool lampeVue = false;    // la question de la lampe est reglee pour lui
};
struct Perim {
    Vector3 centre{};         // la derniere position connue du suspect
    ULONGLONG debut = 0;
    int unite = 0, grade = 2, meurtres = 0;
    const char* pourquoi = "";
    Ped suspect;
    std::vector<PerimAgent> agents;
};
std::vector<Perim> g_perims;      // deux perimetres au plus a la fois
std::vector<Ped> g_perimRevus;    // suspects deja retrouves une fois par un perimetre : pas de boucle sans fin
Renfort* perimRenfort(Ped e) {
    for (Renfort& r : g_renforts)
        if (r.e == e) return &r;
    return nullptr;
}
// Lampes des armes : la nuit, le jeu allume la lampe fixee a l'arme des agents et des passants armes. Avec lampes=0, le
// mod l'eteint sur l'arme tenue en main (l'objet de l'arme), a chaque passage du balayage puisque l'arme peut changer.
// Les deux fonctions de lumiere n'ont jamais ete eprouvees : chacune est protegee par un essai.
bool sombre() { return g_heure >= 20 || g_heure < 7; }
void eteindreLampe(Ped e) {
    if (essai(L"objet_arme") < 0) return;
    essaiDebut(L"objet_arme");
    const Entity o = WEAPON::GET_CURRENT_PED_WEAPON_ENTITY_INDEX(e, 0);
    essaiFin(L"objet_arme");
    if (!o.valid() || !ENTITY::DOES_ENTITY_EXIST(o)) return;
    static bool dit = false;
    if (!dit) dit = true, logf("lampes : premiere arme eteinte (reste a verifier a l'ecran)");
    if (essai(L"lampe_eteinte") >= 0) {
        essaiDebut(L"lampe_eteinte");
        ENTITY::_SET_ENTITY_LIGHTS_ENABLED(o, FALSE);
        essaiFin(L"lampe_eteinte");
    }
    if (essai(L"lampe_intensite") >= 0) {
        essaiDebut(L"lampe_intensite");
        GRAPHICS::_SET_LIGHTS_INTENSITY_FOR_ENTITY(o, 0.f);
        essaiFin(L"lampe_intensite");
    }
}
void perimArme(Ped e, uint32_t arme) {  // l'arme tenue en main
    if (essai(L"arme_en_main") < 0) return;
    essaiDebut(L"arme_en_main");
    WEAPON::SET_CURRENT_PED_WEAPON(e, arme, TRUE, 0, FALSE, FALSE, 0);
    essaiFin(L"arme_en_main");
}
bool perimPossede(Ped e, uint32_t arme) {
    if (essai(L"a_cette_arme") < 0) return false;
    essaiDebut(L"a_cette_arme");
    const bool oui = WEAPON::HAS_PED_GOT_WEAPON(e, arme, 0, FALSE) != FALSE;
    essaiFin(L"a_cette_arme");
    return oui;
}
void perimAller(Ped e, const Vector3& but) {  // en courant vers un point (eprouvee par un autre plugin : docs/research de ViceHook)
    if (essai(L"aller_au_point") < 0) return;
    essaiDebut(L"aller_au_point");
    TASK::TASK_GO_TO_COORD_ANY_MEANS(e, but, 2.f, Entity{}, FALSE, 0, -1.f);
    essaiFin(L"aller_au_point");
}
void perimTourner(Ped e, const Vector3& vers) {
    if (essai(L"tourner_vers_point") < 0) return;
    essaiDebut(L"tourner_vers_point");
    TASK::TASK_TURN_PED_TO_FACE_COORD(e, vers, 2500);
    essaiFin(L"tourner_vers_point");
}
void perimRendre(PerimAgent& a) {  // la lampe est rangee : il reprend son arme
    if (a.arme && vivant(a.e)) perimArme(a.e, a.arme);
    a.arme = 0;
}
void perimVider() { g_perims.clear(), g_perimRevus.clear(); }
// Appele par finir() quand le suspect est perdu : les agents a pied de cette affaire (mode 6) recoivent chacun leur point.
void perimLancer(const Fautif& f, const char* raison, ULONGLONG t) {
    if (!strcmp(raison, "la police s'occupe de vous") || !strcmp(f.pourquoi, "émeutier") || f.otage) return;
    if (!strcmp(raison, "echappe") || !strcmp(raison, "zone scriptee")) return;
    if (!strcmp(raison, "perdu de vue") || !strcmp(raison, "5 minutes ecoulees")) return;  // trop loin de vous, ou delai ecoule : pas de fouille qui rouvrirait la fiche
    if (f.vuOu.x == 0.f && f.vuOu.y == 0.f) { logf("perimetre : aucune position connue (%s)", raison); return; }
    if (essai(L"aller_au_point") < 0) { logf("perimetre : la marche vers un point est abandonnee, les agents quadrillent comme avant"); return; }
    if (g_perims.size() >= 2) { logf("perimetre : deux recherches deja en cours, pas de troisieme"); return; }
    Perim p;
    p.centre = f.vuOu, p.debut = t, p.unite = f.unite, p.grade = f.grade, p.meurtres = f.meurtres, p.pourquoi = f.pourquoi, p.suspect = f.e;
    for (const Renfort& r : g_renforts) {
        if (r.cible != f.id || r.mode != 6 || r.voiture.valid() || !vivant(r.e)) continue;
        if (PED::IS_PED_IN_ANY_VEHICLE(r.e, FALSE, FALSE, FALSE) || dist(ouEst(r.e), f.vuOu) > 120.f) continue;
        PerimAgent a;
        a.e = r.e;
        p.agents.push_back(a);
    }
    if (p.agents.empty()) {
        logf("perimetre : aucun agent a pied a moins de 120 m de la derniere position connue (%s)", raison);
        return;
    }
    const int n = static_cast<int>(p.agents.size());
    for (int k = 0; k < n; k++) {
        PerimAgent& a = p.agents[static_cast<size_t>(k)];
        const float angle = static_cast<float>(f.id) * 1.3f + static_cast<float>(k) * 6.2832f / static_cast<float>(n);
        const float rayon = 15.f + static_cast<float>((k * 7 + f.id) % 4) * 5.f;  // 15, 20, 25 ou 30 m
        a.but = p.centre;
        a.but.x += std::cos(angle) * rayon, a.but.y += std::sin(angle) * rayon;
        a.ordreT = a.etapeT = t;
        perimAller(a.e, a.but);
        if (Renfort* r = perimRenfort(a.e)) r->fin = t + 50000;  // le temps de la fouille ; perimSuivre() le fait repartir avant
    }
    radio("Unité %d : périmètre de recherche autour de sa dernière position connue", p.unite);
    logf("perimetre : %d agent(s) autour de la derniere position connue (%s)%s", n, raison, nuit() ? ", de nuit" : "");
    g_perims.push_back(p);
}
// Une fois par seconde : l'avancee de chaque agent, la lampe, le suspect revu, la fin de la fouille.
void perimSuivre(ULONGLONG t) {
    static ULONGLONG vu = 0;
    if (g_zoneScripteeVu()) return;
    if (g_perims.empty() || t - vu < 1000) return;
    vu = t;
    bool lampeDonnee = false;  // une lampe par passage au plus : la donner prend quelques images
    for (size_t i = g_perims.size(); i-- > 0;) {
        Perim& p = g_perims[i];
        for (size_t j = p.agents.size(); j-- > 0;) {  // un agent tombe, repris par une autre affaire ou deja reparti quitte la fouille
            PerimAgent& a = p.agents[j];
            const Renfort* r = perimRenfort(a.e);
            if (r && vivant(a.e) && r->mode == 6 && !r->part && !fautifDe(r->cible)) continue;
            perimRendre(a);
            p.agents.erase(p.agents.begin() + j);
        }
        bool connu = false, revu = false;
        for (const Fautif& g : g_fautifs) connu = connu || g.e == p.suspect;  // signale de nouveau par ailleurs : la fouille s'arrete
        if (!connu && g_recherche == 0 && p.suspect.valid() && vivant(p.suspect) && essai(L"ligne_de_vue") >= 0 &&
            std::find(g_arretes.begin(), g_arretes.end(), p.suspect) == g_arretes.end() &&
            std::find(g_perimRevus.begin(), g_perimRevus.end(), p.suspect) == g_perimRevus.end()) {
            const Vector3 ou = ouEst(p.suspect);
            for (const PerimAgent& a : p.agents) {
                if (dist(ouEst(a.e), ou) >= 40.f) continue;
                essaiDebut(L"ligne_de_vue");
                const bool vue = ENTITY::HAS_ENTITY_CLEAR_LOS_TO_ENTITY(a.e, p.suspect, TRUE, FALSE) != FALSE;
                essaiFin(L"ligne_de_vue");
                if (vue) { revu = true; break; }
            }
        }
        if (revu) {  // il est signale de nouveau : reaffecter() lui redonne les agents au passage suivant
            if (g_perimRevus.size() > 50) g_perimRevus.erase(g_perimRevus.begin(), g_perimRevus.begin() + 25);
            g_perimRevus.push_back(p.suspect);
            for (PerimAgent& a : p.agents) perimRendre(a);
            radio("Unité %d : suspect retrouvé dans le périmètre, on reprend la poursuite", p.unite);
            logf("perimetre : %s revu par un agent, signale de nouveau", nom(p.suspect));
            const Perim q = p;  // la fiche est copiee avant d'etre retiree de la liste
            g_perims.erase(g_perims.begin() + i);
            if (Fautif* nf = creer(q.suspect, q.pourquoi, q.grade, t, "perimetre de recherche"))
                nf->meurtres = q.meurtres, nf->unite = q.unite, nf->annonce = true, nf->amisAppeles = true, nf->fvTente = true;  // la meme affaire : ses etoiles restent, pas de second signalement, ni seconds amis, otage ou fuite en voiture
            continue;
        }
        int finis = 0;
        for (PerimAgent& a : p.agents) {
            if (!a.lampeVue) {
                if (!nuit() || !cfg.lampes || essai(L"arme_en_main") < 0 || essai(L"a_cette_arme") < 0) {
                    a.lampeVue = true;
                } else if (!lampeDonnee) {
                    a.lampeVue = lampeDonnee = true;
                    const uint32_t arme = perimPossede(a.e, ARME_FUSIL) ? ARME_FUSIL : perimPossede(a.e, ARME_ASSAUT) ? ARME_ASSAUT : ARME_PISTOLET;
                    if (giveWeapon(a.e, PERIM_LAMPE) && vivant(a.e)) {
                        a.arme = arme;
                        perimArme(a.e, PERIM_LAMPE);
                        a.ordreT = 0;  // l'ordre de marche est redonne, au cas ou le changement d'arme l'aurait coupe
                        logf("perimetre : un agent sort sa lampe torche");
                    } else {
                        logf("perimetre : lampe torche refusee par le jeu");
                    }
                }
            }
            if (!vivant(a.e)) continue;  // retire de la fouille au passage suivant
            const Vector3 ou = ouEst(a.e);
            if (a.etape == 0) {
                const float dx = ou.x - a.but.x, dy = ou.y - a.but.y;
                if (dx * dx + dy * dy < 12.25f || t - a.etapeT > 14000) a.etape = 1, a.etapeT = 0;  // arrive a 3,5 m, ou bloque : il regarde de la ou il est
                else if (t - a.ordreT > 5000) a.ordreT = t, perimAller(a.e, a.but);
            }
            if (a.etape == 1 && t - a.etapeT > 2500) {
                if (a.regards >= 3) {
                    a.etape = 2;
                } else {  // vers l'exterieur du cercle, puis d'un cote, puis de l'autre
                    static const float ECART[3] = {0.f, 1.75f, -1.75f};
                    const float angle = std::atan2(ou.y - p.centre.y, ou.x - p.centre.x) + ECART[a.regards];
                    Vector3 vers = ou;
                    vers.x += std::cos(angle) * 10.f, vers.y += std::sin(angle) * 10.f;
                    if (!a.regards) TASK::CLEAR_PED_TASKS(a.e, TRUE, FALSE);
                    perimTourner(a.e, vers);
                    a.regards++, a.etapeT = t;
                }
            }
            finis += a.etape == 2;
        }
        if (p.agents.empty() || connu || finis == static_cast<int>(p.agents.size()) || t - p.debut > 40000) {
            if (!p.agents.empty() && !connu) radio("Unité %d : secteur fouillé, rien à signaler", p.unite);
            logf("perimetre : fin de la fouille apres %.0f s, %d agent(s) repartent", (t - p.debut) / 1000.f, static_cast<int>(p.agents.size()));
            for (PerimAgent& a : p.agents) {
                perimRendre(a);
                if (Renfort* r = perimRenfort(a.e)) r->fin = t + 2000;  // renforcer() le fait repartir (ou le reaffecte)
            }
            g_perims.erase(g_perims.begin() + i);
        }
    }
}

// ---- avis de recherche : le suspect qui echappe a la police (seme, disparu, perdu de vue, 5 minutes) reste recherche. Deux
// a huit minutes plus tard, si un passant du meme modele marche entre 20 et 70 m de vous, pres d'un temoin, celui-ci le
// "reconnait" : il est fiche de nouveau, avec ses meurtres (donc ses etoiles). Aucun personnage n'est cree. Une seule
// reapparition par avis, trois avis au plus, chacun expire au bout de 15 minutes.
struct PjAvis {
    uint64_t modele = 0;
    const char* pourquoi = "";
    int grade = 2, meurtres = 0;
    ULONGLONG quand = 0, des = 0;  // la cloture de la fiche ; a partir de quand un temoin peut le reconnaitre
};
std::vector<PjAvis> g_avis;
ULONGLONG g_avisT;
const size_t PJ_AVIS_MAX = 3;
const ULONGLONG PJ_AVIS_EXPIRE = 900000;
void avisNoter(const Fautif& f, const char* raison, ULONGLONG t) {
    if (strcmp(raison, "seme") && strcmp(raison, "echappe") && strcmp(raison, "suspect disparu") && strcmp(raison, "5 minutes ecoulees") && strcmp(raison, "perdu de vue")) {
        if (f.avisModele && (!strcmp(raison, "suspect a terre") || !strcmp(raison, "interpelle")))  // tombe ou arrete depuis : l'avis sur ce modele n'a plus lieu d'etre
            for (size_t k = g_avis.size(); k-- > 0;)
                if (g_avis[k].modele == f.avisModele) g_avis.erase(g_avis.begin() + k);
        return;
    }
    if (!f.avisModele || f.avisRepris || t < f.appel || f.complice || f.enquete || f.rendu || f.otage || f.faux.valid()) {
        logf("avis de recherche : pas d'avis (%s) : modele %d, repris %d, avant appel %d, complice %d, enquete %d, rendu %d, otage %d, faux %d", raison, f.avisModele != 0, f.avisRepris,
             t < f.appel, f.complice, f.enquete, f.rendu, f.otage, f.faux.valid());
        return;
    }
    if (!strcmp(f.pourquoi, "prise d'otage") || !strcmp(f.pourquoi, "émeutier") || !strcmp(f.pourquoi, "évadé")) return;
    if (ENTITY::DOES_ENTITY_EXIST(f.e) && !vivant(f.e)) return;  // tombe : rien a rechercher
    const auto pol = g_estPolice.find(f.avisModele);
    if (pol != g_estPolice.end() && pol->second) return;
    const auto n = g_noms.find(f.avisModele);
    const char* qui = n == g_noms.end() ? "?" : n->second;
    PjAvis a;
    a.modele = f.avisModele, a.pourquoi = f.pourquoi, a.grade = f.grade, a.meurtres = f.meurtres;
    a.quand = t, a.des = t + auSort(120000, 480000);
    for (PjAvis& k : g_avis)
        if (k.modele == a.modele) {  // deja recherche : l'avis est renouvele, sans perdre de meurtres
            a.meurtres = std::max(a.meurtres, k.meurtres), a.grade = std::max(a.grade, k.grade);
            k = a;
            logf("avis de recherche renouvele : %s (%s), %d meurtre(s), reconnaissable dans %.0f s", qui, raison, a.meurtres, (a.des - t) / 1000.f);
            return;
        }
    if (g_avis.size() >= PJ_AVIS_MAX) g_avis.erase(g_avis.begin());  // le plus ancien cede sa place
    g_avis.push_back(a);
    logf("avis de recherche : %s (%s, %s), gravite %d, %d meurtre(s), reconnaissable dans %.0f s, %d avis en cours", qui, f.pourquoi, raison,
         a.grade, a.meurtres, (a.des - t) / 1000.f, static_cast<int>(g_avis.size()));
    if (f.annonce) radio("Central : avis de recherche diffusé, %s", nature(a.grade, a.pourquoi));
}
void avisVeille(ULONGLONG t) {
    if (g_zoneScripteeVu()) { g_avis.clear(); return; }
    if (g_avis.empty() || t - g_avisT < 2000) return;
    g_avisT = t;
    for (size_t i = g_avis.size(); i-- > 0;)
        if (t - g_avis[i].quand > PJ_AVIS_EXPIRE) {
            logf("avis de recherche expire (%s), %d restant(s)", g_avis[i].pourquoi, static_cast<int>(g_avis.size()) - 1);
            g_avis.erase(g_avis.begin() + i);
        }
    // seulement au calme : vous n'etes pas recherche, aucun suspect ni scenario en cours
    if (g_recherche > 0 || !g_fautifs.empty() || g_gang.actif || g_fou.actif || g_emeute.actif) return;
    for (size_t i = 0; i < g_avis.size(); i++) {
        const PjAvis a = g_avis[i];
        if (t < a.des) continue;
        for (const Vu& v : g_vus) {
            const float d = dist(v.ou, g_ici);
            if (v.police || d < 20.f || d > 70.f || !vivant(v.e) || modele(v.e) != a.modele) continue;
            if (ENTITY::IS_ENTITY_A_MISSION_ENTITY(v.e) || PED::IS_PED_IN_ANY_VEHICLE(v.e, FALSE, FALSE, FALSE)) continue;  // ni personnage de mission, ni mis en scene par le mod
            if (estDuGang(v.e) || v.e == g_fou.e || std::find(g_arretes.begin(), g_arretes.end(), v.e) != g_arretes.end()) continue;
            bool victime = false;  // tenue en joue par un agresseur : ce n'est pas le moment de la ficher
            for (const Complice& c : g_complices) victime = victime || c.victime == v.e;
            if (victime) continue;
            bool pris = false;
            for (const Curieux& c : g_curieux) pris = pris || c.e == v.e;
            for (const Embarque& b : g_embarques) pris = pris || b.e == v.e;
            if (pris) continue;
            bool temoin = false;  // il faut quelqu'un pour le reconnaitre
            for (const Vu& w : g_vus) temoin = temoin || (!w.police && !(w.e == v.e) && dist(w.ou, v.ou) < 25.f);
            if (!temoin || aTerre(v.e, t)) continue;
            Fautif* f = creer(v.e, a.pourquoi, a.grade, t, "avis de recherche");
            f->meurtres = a.meurtres, f->avisRepris = true, f->annonce = true;
            radio("Central : un témoin a reconnu le suspect recherché pour %s, %.0f m au %s. Unité %d en route", nature(a.grade, a.pourquoi), d,
                  versOu(g_ici, v.ou), f->unite);
            logf("avis de recherche : %s reconnu a %.0f m, %.0f s apres la cloture, %d meurtre(s) repris", nom(v.e), d, (t - a.quand) / 1000.f, a.meurtres);
            g_avis.erase(g_avis.begin() + i);
            return;  // un seul a la fois
        }
    }
}

void relacher(Entity e) {  // le suspect n'est plus retenu en jeu par le mod
    if (!ENTITY::DOES_ENTITY_EXIST(e)) return;
    if (std::find(g_relaches.begin(), g_relaches.end(), e) == g_relaches.end()) {
        if (g_relaches.size() >= 80) g_relaches.erase(g_relaches.begin(), g_relaches.begin() + 40);
        g_relaches.push_back(e);
    }
    if (essai(L"plus_besoin") < 0) return;
    essaiDebut(L"plus_besoin");
    alignas(16) Entity d = e;
    ENTITY::SET_ENTITY_AS_NO_LONGER_NEEDED(reinterpret_cast<Any>(&d));
    essaiFin(L"plus_besoin");
}
void finir(size_t i, const char* raison, ULONGLONG t) {
    const Fautif& f = g_fautifs[i];
    const bool la = ENTITY::DOES_ENTITY_EXIST(f.e);
    logf("fin contre %s : %s", la ? nom(f.e) : "?", raison);
    if (la && !vivant(f.e)) pcPrimeNeutralise(f.e, f.primeEtoiles);  // (28/12) en service, tue par vous : prime selon ses etoiles
    iaOubli(f.e);  // (27/12) sa victime est lachee, ses reactions et son groupe lui sont rendus ; aucun ordre n'est efface
    if (la) dossierEffacer(f.e);
    rvBilan(f, raison, t);
    avisNoter(f, raison, t);
    if ((f.fvEtat == 1 || f.fvEtat == 2) && vivant(f.e)) bloquer(f.e, false);  // fuite en voiture : ses reactions lui sont rendues
    if (f.temoin.valid() && vivant(f.temoin)) TASK::CLEAR_PED_TASKS(f.temoin, TRUE, FALSE);
    // apres une fusillade ou un suspect abattu, une ambulance arrive quelques secondes plus tard
    if (cfg.ville && la && !vivant(f.e) && t >= f.appel && t > g_secoursApres && !g_secoursQuand)
        g_secoursQuand = t + 8000, g_secoursDebut = t, g_secoursOu = ouEst(f.e), g_secoursCorps = f.e;
    const bool tombe = la && !vivant(f.e) && t >= f.appel;
    if (t >= f.appel && f.annonce) {
        if (tombe) radio("Unit\xC3\xA9 %d : suspect neutralis\xC3\xA9, on s\xC3\xA9" "curise la sc\xC3\xA8ne", f.unite);
        else if (!strcmp(raison, "perdu de vue")) radio("Unit\xC3\xA9 %d : suspect perdu de vue, recherches abandonn\xC3\xA9" "es", f.unite);
        else if (!strcmp(raison, "enquete classee")) radio("Unit\xC3\xA9 %d : rien \xC3\xA0 signaler, fin d'intervention", f.unite);
    }
    if (la && !vivant(f.e)) {  // son corps ne comptera pour personne
        bool connu = false;
        for (Mort& m : g_morts)
            if (m.e == f.e) m.compte = connu = true;
        if (!connu && g_morts.size() < 300) g_morts.push_back({f.e, t, true});
    }
    if (!tombe && t >= f.appel && !f.rendu && !f.enquete) {
        int n = 0;
        for (Renfort& r : g_renforts) {
            if (r.cible != f.id || !vivant(r.e)) continue;
            if (r.mode == 5) bloquer(r.e, false);
            if (r.voiture.valid()) {  // l'equipage en route passe sur les lieux avant de repartir
                if (r.conducteur && ENTITY::DOES_ENTITY_EXIST(r.voiture)) conduire(r.e, r.voiture, Ped{}, f.vuOu, 1);
                r.fin = t + 30000, n++;
                continue;
            }
            TASK::CLEAR_PED_TASKS(r.e, TRUE, FALSE);
            if (vivant(f.e)) TASK::TASK_GO_TO_ENTITY(r.e, f.e, -1, 8.f, 3.f);  // il court vers l'endroit ou le suspect a file
            else TASK::TASK_WANDER_STANDARD(r.e, 10.f, 10);
            r.fin = t + 30000, r.mode = 6, n++;
        }
        if (n && !la) radio("Unit\xC3\xA9 %d : plus de visuel sur le suspect, on quadrille", f.unite);
        if (n) logf("%d agent(s) quadrillent le secteur", n);
        if (n) perimLancer(f, raison, t);
    }
    if (f.garde && la) {  // le suspect n'est plus retenu en jeu par le mod
        if (!vivant(f.e)) g_corps.push_back({f.e, t});
        else if (!f.rendu && essai(L"plus_besoin") >= 0) {
            essaiDebut(L"plus_besoin");
            alignas(16) Entity d = f.e;
            ENTITY::SET_ENTITY_AS_NO_LONGER_NEEDED(reinterpret_cast<Any>(&d));
            essaiFin(L"plus_besoin");
        }
    }
    if (tombe) {
        // La scene de crime : deux policiers vont au corps, les autres restent sur place 45 s, le temoin vient deposer,
        // des reperes d'indices sont poses au sol, et les curieux s'approchent.
        int n = 0;
        Ped premier;
        for (Renfort& r : g_renforts) {
            if (r.cible != f.id || r.voiture.valid() || !vivant(r.e)) continue;
            r.fin = t + 45000;
            if (!premier.valid()) premier = r.e;
            if (n++ < 2) TASK::TASK_GO_TO_ENTITY(r.e, f.e, -1, 1.8f, 1.5f), r.mode = 4;
        }
        if (premier.valid() && f.deposant.valid() && vivant(f.deposant)) TASK::TASK_GO_TO_ENTITY(f.deposant, premier, -1, 2.f, 1.5f);
        if (cfg.evts && cfg.scenes && nuit() && n && !g_emeute.actif && !g_emeute.quand && t > g_emeuteApres && strcmp(f.pourquoi, "émeutier") && hasard(f.e, f.e, 51) < freqChance(30))
            g_emeute.quand = t + 10000, g_emeute.centre = ouEst(f.e);  // dix secondes plus tard, les passants s'attroupent
        if (cfg.ville && n && (!g_scene.active || horsVue(g_scene.ou, 30.f, 80.f))) {  // l'ancienne scene reste si elle est en vue
            for (Object o : g_scene.objets) supprimer(o);
            g_scene = Scene{};
            g_scene.active = true, g_scene.ou = ouEst(f.e), g_scene.corps = f.e, g_scene.fin = t + 75000;
            if (const uint64_t k = cleObjet(INDICES))
                for (int j = 0; j < 3; j++) {
                    Vector3 q = g_scene.ou;
                    q.x += std::cos(j * 2.1f + f.id) * 1.4f, q.y += std::sin(j * 2.1f + f.id) * 1.4f, q.z -= 0.95f;
                    Object o;
                    if (spawnObject(k, q, &o)) g_scene.objets.push_back(o);
                }
        }
    }
    if (la && !tombe) ordresLacher(f.e);
    if (la && !tombe)
        for (const Vu& v : g_vus)
            if (cfg.ordres && v.police && !v.notre && !estRenfort(v.e) && vivant(v.e) && PED::IS_PED_IN_COMBAT(v.e, f.e)) PED::SET_PED_KEEP_TASK(v.e, FALSE), TASK::CLEAR_PED_TASKS(v.e, TRUE, FALSE);
    g_fautifs.erase(g_fautifs.begin() + i);
}

void ville(ULONGLONG t) {
    const Ped moi = PLAYER::PLAYER_PED_ID();
    // les appels en cours, les erreurs de signalement, les enquetes
    for (size_t i = g_fautifs.size(); i-- > 0;) {
        Fautif& f = g_fautifs[i];
        if (!vivant(f.e)) continue;
        const Vector3 ou = ouEst(f.e);
        const bool arme = WEAPON::IS_PED_ARMED(f.e, 6) != FALSE;
        if (f.temoin.valid() && t < f.appel) {
            if (!vivant(f.temoin)) f.temoin = Ped{};  // le temoin est tombe : l'appel est deja passe, il aboutit quand meme
            if (cfg.realiste && f.temoin.valid() && arme && dist(ouEst(f.temoin), ou) < 12.f && hasard(f.temoin, f.e, 4) < 50) {
                dire("Le t\xC3\xA9moin, intimid\xC3\xA9, raccroche");
                if (g_muets.size() > 60) g_muets.erase(g_muets.begin(), g_muets.begin() + 30);
                g_muets.push_back(f.temoin);
                finir(i, "appel perdu, temoin intimide", t);
                continue;
            }
        } else if (f.temoin.valid()) {  // l'appel a abouti
            if (vivant(f.temoin)) TASK::CLEAR_PED_TASKS(f.temoin, TRUE, FALSE);
            f.deposant = f.temoin;
            f.temoin = Ped{};
            logf("appel abouti contre %s%s", nom(f.e), f.faux.valid() ? " (mauvaise personne designee)" : "");
            dire(f.enquete ? "911 : une patrouille vient voir" : "911 : signalement re\xC3\xA7u, la police arrive");
        }
        if (f.faux.valid() && (t > f.fauxFin || f.tirs || !vivant(f.faux))) {
            f.faux = Ped{}, f.appel = std::min(f.appel, t);
            for (Renfort& r : g_renforts)
                if (r.cible == f.id) r.mode = 0;
            logf("erreur de signalement corrigee contre %s", nom(f.e));
            dire("Erreur de signalement : la police se retourne vers le vrai suspect");
        }
        if (f.enquete && t >= f.appel) {
            bool flagrant = arme || f.tirs || f.grade >= 2;
            if (!flagrant && PED::IS_PED_IN_COMBAT(f.e, Entity{})) {  // pris sur le fait par un policier arrive sur place
                for (const Renfort& r : g_renforts) flagrant = flagrant || (r.cible == f.id && !r.voiture.valid() && r.d >= 0 && r.d < 25.f);
                for (const Vu& v : g_vus) flagrant = flagrant || (v.police && dist(v.ou, ou) < 25.f);
            }
            if (flagrant) {
                f.enquete = false, f.appel = t;
                for (Renfort& r : g_renforts)
                    if (r.cible == f.id) r.mode = 0;
                logf("flagrant delit : %s", nom(f.e));
                radio("Unit\xC3\xA9 %d : flagrant d\xC3\xA9lit, on passe \xC3\xA0 la poursuite", f.unite);
                dire("Flagrant d\xC3\xA9lit : la police passe \xC3\xA0 la poursuite");
            } else if (t > f.enqFin) {
                dire("Enqu\xC3\xAAte class\xC3\xA9" "e : rien \xC3\xA0 signaler");
                finir(i, "enquete classee", t);
                continue;
            }
        }
        if (!cfg.ville || paisible(f) || t < f.appel) continue;
        // a 5 etoiles, un photographe de presse arrive
        if (f.niveau >= 5 && !f.journaliste && !g_zoneScripteeVu() && t > g_photoApres && g_curieux.size() < 6) {
            f.journaliste = true, g_photoApres = t + 120000;
            Vector3 q;
            Ped e;
            const uint64_t k = cleDe(PHOTOGRAPHE);
            if (k && point(ou, g_ici, 3, &q) && spawnPed(k, q, 0.f, &e)) {
                scenario(e, SC_PHOTO, ou);
                g_curieux.push_back({e, t + 60000, true, 0});
                logf("un photographe de presse arrive");
            }
        }
    }
    // les curieux : a distance de securite, quelques passants s'arretent et filment
    for (size_t i = g_curieux.size(); i-- > 0;) {
        Curieux& c = g_curieux[i];
        if (!vivant(c.e)) { g_curieux.erase(g_curieux.begin() + i); continue; }
        if (!c.part && (t > c.fin || (g_fautifs.empty() && !g_scene.active))) {
            c.part = t;
            TASK::CLEAR_PED_TASKS(c.e, TRUE, FALSE);
            if (c.cree) TASK::TASK_WANDER_STANDARD(c.e, 10.f, 10);
            else { g_curieux.erase(g_curieux.begin() + i); continue; }
        } else if (c.part && t - c.part > 15000 && horsVue(ouEst(c.e), t - c.part > 120000 ? 35.f : 70.f, 130.f)) {
            supprimer(c.e);
            g_curieux.erase(g_curieux.begin() + i);
        }
    }
    if (cfg.ville && t - g_curieuxT > 3000 && g_curieux.size() < 5) {
        g_curieuxT = t;
        for (const Fautif& f : g_fautifs) {
            if (paisible(f) || t < f.appel || !(f.tirs || f.niveau >= 3) || !vivant(f.e)) continue;
            const Vector3 ou = ouEst(f.e);
            for (const Vu& v : g_vus) {
                const float d = dist(v.ou, ou);
                if (v.police || v.script || v.arme || d < 25.f || d > 60.f || dist(v.ou, g_ici) < 8.f || hasard(v.e, f.e, 6) >= 35 || estEquipe(v.e)) continue;
                bool pris = iaVictime(v.e);  // (27/12) mains en l'air devant un braqueur : elle ne se met pas a filmer
                for (const Curieux& c : g_curieux) pris = pris || c.e == v.e;
                for (Ped q : g_emeute.foule) pris = pris || q == v.e;
                for (const Fautif& g : g_fautifs) pris = pris || g.e == v.e || g.temoin == v.e || g.faux == v.e;
                for (const Complice& c : g_complices) pris = pris || c.e == v.e || c.victime == v.e;
                if (pris || !vivant(v.e) || PED::IS_PED_IN_ANY_VEHICLE(v.e, FALSE, FALSE, FALSE) || PED::IS_PED_IN_COMBAT(v.e, Entity{})) continue;
                scenario(v.e, hasard(v.e, f.e, 7) < 30 ? SC_FILME_HAUT : SC_FILME, ou);
                g_curieux.push_back({v.e, t + 12000 + hasard(v.e, f.e, 8) * 150, false, 0});
                break;  // un a la fois
            }
            break;
        }
    }
    if (cfg.ville && g_scene.active && g_fautifs.empty() && t - g_curieuxT > 2500 && g_curieux.size() < 6) {
        g_curieuxT = t;  // apres la fusillade, les passants s'approchent du corps et filment
        for (const Vu& v : g_vus) {
            const float d = dist(v.ou, g_scene.ou);
            if (v.police || v.script || v.arme || d < 9.f || d > 45.f || dist(v.ou, g_ici) < 6.f || hasard(v.e, g_scene.corps, 6) >= 50) continue;
            bool pris = estDuGang(v.e) || estEquipe(v.e) || iaVictime(v.e);  // ni un secouriste ni un agent d'equipe : ils ont leur propre role
            for (const Curieux& c : g_curieux) pris = pris || c.e == v.e;
            for (Ped q : g_emeute.foule) pris = pris || q == v.e;
            if (pris || !vivant(v.e) || PED::IS_PED_IN_ANY_VEHICLE(v.e, FALSE, FALSE, FALSE) || PED::IS_PED_IN_COMBAT(v.e, Entity{})) continue;
            scenario(v.e, hasard(v.e, g_scene.corps, 7) < 30 ? SC_FILME_HAUT : SC_FILME, g_scene.ou);
            g_curieux.push_back({v.e, t + 15000 + hasard(v.e, g_scene.corps, 8) * 200, false, 0});
            break;
        }
    }
    if (g_scene.active && t > g_scene.fin && horsVue(g_scene.ou, 30.f, 80.f)) {
        for (Object o : g_scene.objets) supprimer(o);
        g_scene = Scene{};
    }
    // l'ambulance
    ambChercher(t);
    if (g_zoneScripteeVu()) g_secoursQuand = 0;  // (22/12) pas d'ambulance du mod pendant une mission ou une cinematique
    if (g_secoursQuand && t > g_secoursQuand && ambPret(t)) {
        g_secoursQuand = 0;
        if (creerEquipe(SECOURS, g_secoursOu, 150.f, t / 1000 % 6 * 1.05f, t, 0, g_secoursCorps)) {
            g_secoursApres = t + AMB_PAUSE;
            radio("Central : une ambulance est en route");
        } else if (t - g_secoursDebut < 40000) {
            g_secoursQuand = t + 5000;  // pas de place ou pas de route : nouvel essai, pendant 40 s
        }
    }
    // la patrouille de quartier : dans un secteur ou les incidents se repetent, une voiture tourne
    const float c = chaleur(g_ici);
    if (cfg.ville && c >= 5.f && g_fautifs.empty() && t > g_patrouilleApres && PLAYER::GET_PLAYER_WANTED_LEVEL(moi) == 0) {
        bool deja = false;
        for (const Equipe& q : g_equipes) deja = deja || q.genre == PATROUILLE;
        g_patrouilleApres = t + 20000;
        if (!deja && creerEquipe(PATROUILLE, g_ici, 90.f, t / 1000 % 6 * 1.05f, t) && cfg.avis && t - g_zoneAvis > 300000)
            g_zoneAvis = t, dire("Quartier sous surveillance : les patrouilles ont \xC3\xA9t\xC3\xA9 renforc\xC3\xA9" "es");
    }
    majEquipes(t);
    if (g_911 && t >= g_911) repondre911(t);
    if (g_zonesSales && t - g_zonesT > 30000) g_zonesT = t, ecrireZones();
}

// ---- les criminels jouent le jeu ---------------------------------------------------------------------------------
// Un suspect que la police approche ne continue plus sa route comme si de rien n'etait. Selon son caractere (tire une
// fois pour toutes), il fuit (1 sur 5), riposte en restant a couvert (2 sur 5) ou fonce sur les policiers (2 sur 5) ;
// s'il n'avait pas d'arme en main, il en sort une. Apres quelques secondes de fusillade, plus d'un sur deux appelle des
// complices : une voiture arrive avec 2 a 4 hommes armes qui descendent et s'en prennent a la police.
const SpawnGroup* groupe(const SpawnShelf& rayon, const char* titre) {
    for (int g = 0; g < rayon.count; g++)
        if (!strcmp(rayon.groups[g].title, titre)) return &rayon.groups[g];
    return nullptr;
}
Ped flicProche(const Vector3& ou, float* dOut) {
    Ped qui;
    float md = 1e9f;
    for (const Renfort& r : g_renforts) {
        if (!vivant(r.e)) continue;
        const float d = dist(ouEst(r.e), ou);
        if (d < md) md = d, qui = r.e;
    }
    for (const Vu& v : g_vus) {
        if (!v.police || v.notre) continue;  // des gardes qui ne font que passer
        const float d = dist(v.ou, ou);
        if (d < md) md = d, qui = v.e;
    }
    *dOut = md;
    return qui;
}
void armerPourTuer(Ped p, bool couvert) {
    TASK::CLEAR_PED_TASKS(p, TRUE, FALSE);
    PED::SET_PED_COMBAT_ATTRIBUTES(p, 46, TRUE);
    PED::SET_PED_COMBAT_ATTRIBUTES(p, 5, TRUE);
    PED::SET_PED_COMBAT_ATTRIBUTES(p, 0, TRUE);  // peut se mettre a couvert (numero des jeux precedents)
    PED::SET_PED_COMBAT_ABILITY(p, 2);
    PED::SET_PED_COMBAT_MOVEMENT(p, couvert ? 1 : 2);  // 1 defensif, 2 il avance
    PED::SET_PED_COMBAT_RANGE(p, couvert ? 1 : 2);
    PED::SET_PED_FLEE_ATTRIBUTES(p, 0, FALSE);
    PED::SET_PED_ACCURACY(p, 45);
}
void appelerComplices(Fautif& f, ULONGLONG t) {
    const Vector3 ou = ouEst(f.e);
    Vector3 n;
    float cap;
    const int combien = std::min(f.amis, 6 - static_cast<int>(g_complices.size()));  // un ou deux amis, tires au sort a l'appel
    if (combien <= 0) return;
    const bool trouve = route(ou, 90.f, f.id * 1.3f + t / 1000 % 6, &n, &cap);
    const float d = trouve ? dist(n, ou) : 0.f;
    if (!trouve || d < 35.f || d > 230.f || dist(n, g_ici) < 30.f) {  // nouvel essai dans 3 s, cinq fois au plus
        if (++f.amisRates < 5 && t - f.engage < 40000) f.amisQuand = t + 3000;
        return;
    }
    const SpawnGroup* autos = groupe(kVehicles, f.id % 2 ? "Cars suv" : "Cars sedan");
    const SpawnGroup* gang = groupe(kPeds, "Gangs");
    if (!autos || !gang || !autos->count || !gang->count) return;
    Vehicle v;
    n.z += 0.5f;
    if (!spawnVehicle(autos->models[hasard(f.e, f.e, 11) % autos->count].key, n, cap, &v)) { logf("voiture des complices refusee par le jeu"); return; }
    poserAuSol(v, "complices");
    g_voitures.push_back({v, t});
    Vector3 q = n;
    q.z += 1.5f;
    int montes = 0;
    const int bande = hasard(f.e, f.e, 13);
    for (int i = 0; i < combien; i++) {
        Ped e;
        if (!spawnPed(gang->models[(bande + i) % gang->count].key, q, cap, &e)) continue;
        giveWeapon(e, i % 2 ? ARME_SMG : ARME_PISTOLET);
        PED::SET_PED_INTO_VEHICLE(e, v, montes - 1);
        Complice c;
        c.e = e, c.v = v, c.chef = f.id, c.conducteur = montes == 0, c.monte = c.vu = t, c.but = ou;
        g_complices.push_back(c);
        if (montes == 0) TASK::TASK_VEHICLE_DRIVE_TO_COORD(e, v, ou, 30.f, 0, 0, iaActif() ? 0 : 786468, 10.f, -1.f);
        montes++;
    }
    logf("complices : %d en voiture a %.0f m, pour %s", montes, d, nom(f.e));
    if (cfg.avis && montes) dire("Des complices du suspect arrivent");
    if (montes) radio("Attention : v\xC3\xA9hicule suspect en approche, %d individu(s) arm\xC3\xA9(s)", montes);
}
// ---- outils des scenarios ------------------------------------------------------------------------------------------
void mainsEnLair(Ped victime, Ped devant);
bool occupe(Ped e) {  // deja pris dans une affaire du mod
    if (serviceEstMoi(e) || iaVictime(e)) return true;
    if (g_arrache.actif && (e == g_arrache.e || e == g_arrache.v)) return true;
    if (e == g_fou.e || e == g_fou.cible) return true;
    for (const Fautif& f : g_fautifs)
        if (f.e == e || f.temoin == e || f.faux == e || f.deposant == e) return true;
    for (const Complice& c : g_complices)
        if (c.e == e || c.victime == e) return true;
    for (const Curieux& c : g_curieux)
        if (c.e == e) return true;
    for (Ped p : g_emeute.foule)
        if (p == e) return true;
    return false;
}
// Un passant libre entre MINI et MAXI m de CENTRE : le plus proche, ou tire au sort si SEL n'est pas nul.
Ped passant(const Vector3& centre, float mini, float maxi, unsigned sel, Ped sauf) {
    Ped qui;
    float md = 1e9f;
    unsigned mh = 1000;
    for (const Vu& v : g_vus) {
        const float d = dist(v.ou, centre);
        if (v.police || v.script || v.arme || v.e == sauf || d < mini || d > maxi || !vivant(v.e) || occupe(v.e)) continue;
        if (PED::IS_PED_IN_ANY_VEHICLE(v.e, FALSE, FALSE, FALSE) || ENTITY::IS_ENTITY_A_MISSION_ENTITY(v.e)) continue;
        if (sel) {
            const unsigned h = hasard(v.e, v.e, sel);
            if (h < mh) mh = h, qui = v.e;
        } else if (d < md) md = d, qui = v.e;
    }
    return qui;
}
// Un passant du jeu ne garde pas l'arme qu'on lui donne : il est remplace sur place par son double, que le mod peut armer.
// Un passant remplace par son double. S'il a deja une fiche de suspect, le jeu le recherche (dossier, etoiles, police
// envoyee) : le supprimer a cet instant a plante le jeu deux fois (22/12, 00:17 et 00:49). Sa fiche passe donc au double,
// ses etoiles du jeu sont effacees, il est cache et fige, et il n'est supprime que 4 secondes plus tard.
std::vector<Corps> g_aRetirer;
void remplacer(Ped ancien, Ped neuf) {
    bool fiche = false;
    for (Fautif& f : g_fautifs)
        if (f.e == ancien) f.e = neuf, fiche = true;
    if (!fiche) { supprimer(ancien); return; }
    logf("double : %s avait deja une fiche : elle passe a son double, l'original est retire dans 4 s", nom(ancien));
    dossierEffacer(ancien);
    g_retires.push_back({ancien, GetTickCount64(), 0});  // ni temoin, ni victime, ni suspect d'ici la
    TASK::CLEAR_PED_TASKS(ancien, TRUE, FALSE);
    ENTITY::SET_ENTITY_VISIBLE(ancien, FALSE);
    ENTITY::SET_ENTITY_COLLISION(ancien, FALSE, FALSE, FALSE);
    ENTITY::FREEZE_ENTITY_POSITION(ancien, TRUE);
    g_aRetirer.push_back({ancien, GetTickCount64()});
}
void retirerEnAttente(ULONGLONG t) {
    for (size_t i = g_aRetirer.size(); i-- > 0;) {
        const Corps c = g_aRetirer[i];
        if (ENTITY::DOES_ENTITY_EXIST(c.e) && t - c.quand < 4000) continue;
        g_aRetirer.erase(g_aRetirer.begin() + i);
        if (!ENTITY::DOES_ENTITY_EXIST(c.e)) continue;
        dossierEffacer(c.e);
        supprimer(c.e);
        logf("double : original retire");
    }
}
// (23/12) L'arme est d'abord donnee au personnage lui-meme, mise en main, et on attend qu'il la tienne : il n'est alors
// PAS remplace. Arme de poing : un revolver (pas de lampe a fixer dessus), le pistolet seulement si le jeu le refuse.
const uint32_t ARME_REVOLVER = 0xB0942FB7;  // "Hawk & Little .38" (menu/weaponlist.h de ViceHook)
// (26/12) Session de 12:43 : le forcene POSSEDAIT son arme mais ne l'a jamais sortie en 3 min ("SANS ARME", 0 victime).
// L'arme donnee est donc mise en main par la fonction du jeu.
void enMain(Ped e, uint32_t arme) {
    if (!vivant(e) || essai(L"arme_en_main") < 0) return;
    essaiDebut(L"arme_en_main");
    WEAPON::SET_CURRENT_PED_WEAPON(e, arme, TRUE, 0, FALSE, FALSE, 0);
    essaiFin(L"arme_en_main");
}
bool armerSurPlace(Ped e, uint32_t arme) {
    if (!vivant(e)) return false;
    uint32_t a = arme == ARME_PISTOLET ? ARME_REVOLVER : arme;
    if (!giveWeapon(e, a)) {
        if (a == arme || !giveWeapon(e, arme)) { logf("arme sur place : refusee par le jeu pour %s", nom(e)); return false; }
        a = arme;
    }
    if (!ENTITY::DOES_ENTITY_EXIST(e) || !vivant(e)) return false;
    perimArme(e, a);
    enMain(e, a);
    // (23/12, session de 00:16) un personnage a l'arret ne la sort pas : "en main" n'est vrai qu'une fois au combat (le
    // forcene, comme son double, la tenait 5 s plus tard). La reussite est donc de POSSEDER l'arme, pas de la tenir.
    const bool possede = perimPossede(e, a) || WEAPON::IS_PED_ARMED(e, 6) != FALSE;
    logf("arme sur place : %s, arme %08X (%s) : possedee %d, en main %d", nom(e), a, a == ARME_REVOLVER ? "revolver" : "autre", possede ? 1 : 0, WEAPON::IS_PED_ARMED(e, 6) ? 1 : 0);
    return possede;
}
Ped doubleArme(Ped qui, uint32_t arme, bool sansDouble = false) {
    if (armerSurPlace(qui, arme)) return qui;  // il garde son arme : aucun remplacement
    if (!ENTITY::DOES_ENTITY_EXIST(qui) || !vivant(qui)) return Ped{};
    if (sansDouble) { logf("arme sur place : %s ne tient pas l'arme ; il n'est pas remplace (demande du 23/12)", nom(qui)); return Ped{}; }
    logf("arme sur place : %s ne tient pas l'arme : repli sur le double", nom(qui));
    const uint64_t cle = modele(qui);
    Vector3 q = ouEst(qui);
    q.z += 0.2f;
    const float cap = capDeg(qui);
    Ped neuf;
    if (!cle || !spawnPed(cle, q, cap, &neuf)) return Ped{};
    remplacer(qui, neuf);
    if (!(arme == ARME_PISTOLET && giveWeapon(neuf, ARME_REVOLVER)) && !giveWeapon(neuf, arme)) logf("arme refusee par le jeu pour un double");
    return neuf;
}


// ---- cerveau des criminels (27/12 apres-midi) -----------------------------------------------------------------------
// Demande du joueur : "il y a encore des criminels qui stagnent sans rien faire quelques secondes ; un systeme plus
// puissant ; qu'ils ne tirent pas sur d'autres personnes qui ont des etoiles ; pas mal de scripts possibles".
// L'ancien controle attendait 4 a 9 s sur place avant d'agir. Le cerveau regarde chaque criminel a pied toutes les
// 0,7 s : s'il n'a rien fait pendant 1,5 s (pas bouge, ni combat, ni tir, ni a terre), il CHOISIT tout de suite un
// script selon son caractere et la situation, sans refaire deux fois le meme :
//   police proche : tirer sur l'agent, foncer dessus, le prendre de flanc, decrocher, rejoindre un autre criminel ;
//   sans police   : s'en prendre a un passant, changer de rue, se sauver loin, rejoindre un autre criminel.
// TIR AMI : un criminel aux prises avec un autre criminel etoile (ou un complice, ou le forcene) lache sa cible et en
// recoit une autre (un agent, sinon un passant, sinon il s'ecarte). [police] cerveau=0 coupe tout ; journal "cerveau :".
bool cvEstCriminel(Ped e) {
    if (!e.valid()) return false;
    if (e == g_fou.e) return true;
    for (const Fautif& f : g_fautifs)
        if (f.e == e && f.niveau >= 1 && !paisible(f)) return true;
    for (const Complice& c : g_complices)
        if (c.e == e) return true;
    return false;
}
void cvCombattre(Fautif& f, Ped cible) {
    bloquer(f.e, false);
    PED::SET_PED_COMBAT_ATTRIBUTES(f.e, 46, TRUE);
    PED::SET_PED_COMBAT_ATTRIBUTES(f.e, 5, TRUE);
    PED::SET_PED_FLEE_ATTRIBUTES(f.e, 0, FALSE);
    TASK::CLEAR_PED_TASKS(f.e, TRUE, FALSE);
    PED::REGISTER_TARGET(f.e, cible, TRUE);
    TASK::TASK_COMBAT_PED(f.e, cible, 0, 16, 0, 0);
    PED::SET_PED_KEEP_TASK(f.e, TRUE);
}
// ---- les bagarreurs (29/12, demande du joueur : "certains criminels sans arme se battent comme des pros") ---------------
// Un criminel sans arme sur deux recoit un style de bagarre du jeu (_SET_PED_BRAWLING_STYLE) et le niveau de combat le
// plus haut : il avance, reste au contact et ne fuit pas. Les trois noms de style (boxer, brawler, scrapper) viennent des
// textes lisibles du mod Fight Club VI (eyedeuh), dont AUCUN code n'est repris ; rien ne prouve encore que le jeu les
// connait : le style est relu apres la pose, et le resultat est note une fois dans [police] bagarre_lu (avant>apres,
// style demande). [police] bagarre_pro=0 coupe tout.
void bagarrePro(Fautif& f) {
    f.bagarreVue = true;
    if (GetPrivateProfileIntW(L"police", L"bagarre_pro", 1, g_ini.c_str()) == 0) return;
    const unsigned tirage = hasard(f.e, f.e, 31);
    static const uint32_t STYLES[3] = {hachage("boxer"), hachage("brawler"), hachage("scrapper")};
    const uint32_t style = STYLES[tirage % 3];  // (29/12, joueur : "tous les PNJ sans arme") plus de tirage un sur deux
    PED::SET_PED_COMBAT_ABILITY(f.e, 2);
    PED::SET_PED_COMBAT_MOVEMENT(f.e, 2);  // il avance
    PED::SET_PED_COMBAT_RANGE(f.e, 0);     // au contact
    PED::SET_PED_COMBAT_ATTRIBUTES(f.e, 46, TRUE);
    PED::SET_PED_COMBAT_ATTRIBUTES(f.e, 5, TRUE);
    if (essai(L"bagarre_style") < 0) return;  // la pose du style a deja plante le jeu : elle n'est plus tentee
    essaiDebut(L"bagarre_style");
    const uint32_t avant = PED::_GET_PED_BRAWLING_STYLE(f.e);
    PED::_SET_PED_BRAWLING_STYLE(f.e, style);
    const uint32_t apres = PED::_GET_PED_BRAWLING_STYLE(f.e);
    essaiFin(L"bagarre_style");
    static bool note = false;
    if (!note) {
        note = true;
        wchar_t b[64];
        swprintf(b, 64, L"%08X>%08X,%08X", avant, apres, style);
        WritePrivateProfileStringW(L"police", L"bagarre_lu", b, g_ini.c_str());
    }
    logf("bagarreur : %s : style %08X -> %08X (demande %08X)", nom(f.e), avant, apres, style);
}
void cerveau(ULONGLONG t) {
    static ULONGLONG passe = 0;
    if (t - passe < 350 || g_zoneScripteeVu()) return;
    passe = t;
    if (GetPrivateProfileIntW(L"police", L"cerveau", 1, g_ini.c_str()) == 0) return;
    for (Fautif& f : g_fautifs) {
        if (t - f.cvVu < 700) continue;
        f.cvVu = t;
        if (!cfg.crime && !f.complice) continue;
        if (f.niveau < 1 || t < f.appel || paisible(f) || !ENTITY::DOES_ENTITY_EXIST(f.e) || !vivant(f.e)) continue;
        if (f.blsEtat == 1 || f.terreT || f.voleur || f.fvEtat == 1 || f.fvEtat == 2 || pcSujetEst(f.e) || arEstGarde(f.e)) continue;
        if (PED::IS_PED_IN_ANY_VEHICLE(f.e, FALSE, FALSE, FALSE) || PED::IS_PED_GETTING_INTO_A_VEHICLE(f.e) || PED::IS_PED_RAGDOLL(f.e)) { f.cvInactif = 0; continue; }
        if (!f.bagarreVue && !WEAPON::IS_PED_ARMED(f.e, 6)) bagarrePro(f);  // (29/12) une seule fois par criminel sans arme
        const Vector3 ou = ouEst(f.e);
        float d = 1e9f;
        const Ped flic = flicProche(ou, &d);
        const bool police = flic.valid() && d < 70.f && f.engage;
        // ---- tir ami ----
        if (t - f.cvAmiT > 3000) {
            Ped ami;
            if (g_fou.e.valid() && !(g_fou.e == f.e) && vivant(g_fou.e) && PED::IS_PED_IN_COMBAT(f.e, g_fou.e)) ami = g_fou.e;
            for (const Fautif& o : g_fautifs)
                if (!ami.valid() && !(o.e == f.e) && o.niveau >= 1 && !paisible(o) && vivant(o.e) && dist(ouEst(o.e), ou) < 80.f && PED::IS_PED_IN_COMBAT(f.e, o.e)) ami = o.e;
            for (const Complice& c : g_complices)
                if (!ami.valid() && !(c.e == f.e) && vivant(c.e) && dist(ouEst(c.e), ou) < 80.f && PED::IS_PED_IN_COMBAT(f.e, c.e)) ami = c.e;
            if (ami.valid()) {
                f.cvAmiT = t;
                const Ped autre = police ? flic : passant(ou, 0.f, 35.f, 0, f.e);
                if (autre.valid()) cvCombattre(f, autre);
                else {
                    const Vector3 pa = ouEst(ami);
                    const float da = std::max(dist(pa, ou), 0.5f);
                    TASK::CLEAR_PED_TASKS(f.e, TRUE, FALSE);
                    perimAller(f.e, Vector3{ou.x + (ou.x - pa.x) / da * 25.f, ou.y + (ou.y - pa.y) / da * 25.f, ou.z});
                }
                f.bouge = t + 5000, f.stagT = t, f.stagOu = ou, f.cvInactif = 0;
                logf("cerveau : %s visait %s, lui aussi recherche : %s", nom(f.e), nom(ami), autre.valid() ? "il change de cible" : "il s'ecarte");
                continue;
            }
        }
        // ---- inactif ? ----
        const bool actif = dist(ou, f.cvOu) > 0.6f || PED::IS_PED_IN_COMBAT(f.e, Entity{}) || PED::IS_PED_SHOOTING(f.e) || PED::IS_PED_IN_MELEE_COMBAT(f.e);
        f.cvOu = ou;
        if (actif) { f.cvInactif = 0; continue; }
        if (!f.cvInactif) { f.cvInactif = t; continue; }
        if (t - f.cvInactif < 1500) continue;
        // ---- il decide ----
        if (f.caractere < 0) {
            const unsigned h = hasard(f.e, f.e, 9);
            const unsigned fuyards = f.grade >= 2 || f.tirs || WEAPON::IS_PED_ARMED(f.e, 6) ? 20u : 60u;
            f.caractere = h < fuyards ? 0 : h < fuyards + (100u - fuyards) / 2 ? 1 : 2;
        }
        Ped allie;
        float dAllie = 60.f;
        for (const Fautif& o : g_fautifs) {
            if (o.e == f.e || o.niveau < 1 || paisible(o) || !vivant(o.e) || PED::IS_PED_IN_ANY_VEHICLE(o.e, FALSE, FALSE, FALSE)) continue;
            const float da = dist(ouEst(o.e), ou);
            if (da > 8.f && da < dAllie) dAllie = da, allie = o.e;
        }
        const Ped victime = police || f.caractere == 0 ? Ped{} : passant(ou, 0.f, 35.f, 0, f.e);
        enum { CV_TIRER, CV_FONCER, CV_FLANC, CV_DECROCHER, CV_REJOINDRE, CV_PASSANT, CV_RUE, CV_LOIN, CV_N };
        static const char* const NOMS[CV_N] = {"il tire sur l'agent", "il fonce sur l'agent", "il prend la police de flanc", "il decroche", "il rejoint un autre criminel",
                                               "il s'en prend a un passant", "il change de rue", "il se sauve loin"};
        int poids[CV_N] = {};
        if (police) {
            if (f.caractere == 0) poids[CV_DECROCHER] = 6, poids[CV_REJOINDRE] = allie.valid() ? 2 : 0;
            else if (f.caractere == 1) poids[CV_TIRER] = 5, poids[CV_FLANC] = 4, poids[CV_REJOINDRE] = allie.valid() ? 2 : 0, poids[CV_DECROCHER] = f.blesse ? 3 : 0;
            else poids[CV_FONCER] = 6, poids[CV_FLANC] = 3, poids[CV_TIRER] = 2;
        } else if (f.caractere == 0) poids[CV_LOIN] = 5, poids[CV_RUE] = 2, poids[CV_REJOINDRE] = allie.valid() ? 2 : 0;
        else poids[CV_PASSANT] = victime.valid() ? 6 : 0, poids[CV_RUE] = 3, poids[CV_REJOINDRE] = allie.valid() ? 3 : 0;
        if (f.cvDernier >= 0 && f.cvDernier < CV_N) poids[f.cvDernier] = (poids[f.cvDernier] + 2) / 3;  // pas deux fois de suite le meme
        int somme = 0;
        for (const int w : poids) somme += w;
        if (somme <= 0) { f.cvInactif = 0; continue; }
        int tire = static_cast<int>(hasard(f.e, f.e, 41 + static_cast<unsigned>(t / 700 % 97))) % somme, quoi = 0;
        while (quoi < CV_N - 1 && tire >= poids[quoi]) tire -= poids[quoi++];
        const float angle = static_cast<float>(hasard(f.e, f.e, 17 + static_cast<unsigned>(t / 1000 % 50))) * 0.0628f;
        const Vector3 pf = flic.valid() ? ouEst(flic) : ou;
        const float ux = flic.valid() && d > 1.f && d < 500.f ? (ou.x - pf.x) / d : std::cos(angle), uy = flic.valid() && d > 1.f && d < 500.f ? (ou.y - pf.y) / d : std::sin(angle);
        Vector3 but = ou;
        ULONGLONG duree = 6000;
        bloquer(f.e, false);
        switch (quoi) {
        case CV_TIRER:
        case CV_FONCER:
            if (!f.reveille) {
                f.reveille = true;
                if (!WEAPON::IS_PED_ARMED(f.e, 6)) {
                    giveWeapon(f.e, ARME_PISTOLET);
                    if (f.grade < 2) f.grade = 2;
                }
                armerPourTuer(f.e, quoi == CV_TIRER);
            }
            cvCombattre(f, flic);
            f.riposteT = t, duree = 4000;
            break;
        case CV_FLANC: {
            const float cote = (hasard(f.e, f.e, 29 + static_cast<unsigned>(t / 3000 % 20)) & 1 ? 1.f : -1.f) * (10.f + static_cast<float>(hasard(f.e, f.e, 31) % 9));
            but.x += -uy * cote - ux * 3.f, but.y += ux * cote - uy * 3.f;
            perimAller(f.e, but);
            duree = 5000;
            break;
        }
        case CV_DECROCHER:
        case CV_LOIN: {
            const float loin = 45.f + static_cast<float>(hasard(f.e, f.e, 23) % 21);
            but.x += ux * loin - uy * 10.f * std::sin(angle), but.y += uy * loin + ux * 10.f * std::sin(angle);
            perimAller(f.e, but);
            duree = 10000;
            break;
        }
        case CV_REJOINDRE: {
            const Vector3 pa = ouEst(allie);
            but = Vector3{pa.x + (ou.x - pa.x) / dAllie * 3.f, pa.y + (ou.y - pa.y) / dAllie * 3.f, pa.z};
            perimAller(f.e, but);
            duree = 7000;
            break;
        }
        case CV_PASSANT:
            cvCombattre(f, victime);
            duree = 8000;
            break;
        default:  // CV_RUE
            but.x += std::cos(angle) * 35.f, but.y += std::sin(angle) * 35.f;
            perimAller(f.e, but);
            duree = 8000;
            break;
        }
        f.cvDernier = quoi, f.cvInactif = 0, f.bouge = t + duree, f.stagT = t, f.stagOu = ou;
        logf("cerveau : %s inactif depuis 1,5 s (%s, caractere %d, %d etoile(s)) : %s", nom(f.e), police ? "police proche" : "sans police", f.caractere, f.niveau, NOMS[quoi]);
    }
}
void criminels(ULONGLONG t) {
    if (g_zoneScripteeVu()) return;  // (22/12) rien pendant une mission, une cinematique ou une zone scriptee
    const bool ia = iaActif();  // (27/12) l'IA (pp_ia.h) donne tous les ordres : ici, seuls restent le constat, les amis et les complices
    for (Fautif& f : g_fautifs) {
        if (!cfg.crime && !f.complice) continue;  // l'option coupee : seuls les membres de gang gardent leur caractere
        if (t < f.appel || paisible(f) || !vivant(f.e)) continue;
        const Vector3 ou = ouEst(f.e);
        float d;
        const Ped flic = ia ? iaMenace(ou, &d) : flicProche(ou, &d);
        if (flic.valid() && d < 70.f && !f.engage) {
            f.engage = t;
            if (f.caractere < 0) {
                const unsigned h = hasard(f.e, f.e, 9);
                // a mains nues, il fuit le plus souvent : le mod ne fait plus d'un bagarreur un tireur 8 fois sur 10
                const unsigned fuyards = f.grade >= 2 || f.tirs || WEAPON::IS_PED_ARMED(f.e, 6) ? 20u : 60u;
                f.caractere = h < fuyards ? 0 : h < fuyards + (100u - fuyards) / 2 ? 1 : 2;
            }
            logf("%s face a la police : %s", nom(f.e), f.caractere == 0 ? "il fuit" : f.caractere == 1 ? "il riposte a couvert" : "il fonce");
            // (26/12 20:00, controle par 10 agents) "il fuit" etait ecrit sans qu'aucun ordre soit donne (18:30:38 -> premier ordre 46 s apres)
            if (!ia && f.caractere == 0 && !f.reveille && !f.voleur && !pcSujetEst(f.e) && !arEstGarde(f.e) && essai(L"fuir_personne") > 0 &&
                !PED::IS_PED_IN_ANY_VEHICLE(f.e, FALSE, FALSE, FALSE)) {
                f.reveille = true, f.bouge = t + 6000;
                bloquer(f.e, false);
                TASK::CLEAR_PED_TASKS(f.e, TRUE, FALSE);
                TASK::TASK_FLEE_PED(f.e, flic, 4, 0);
                PED::SET_PED_KEEP_TASK(f.e, TRUE);
            }
        }
        // (23/12) AVANT la police : un suspect recherche ne reste plus plante. Toutes les 2 s sa position est comparee ; a
        // pied, libre, s'il a fait moins de 2,5 m en 4 s sans se battre, il DECIDE selon son caractere : le fuyard (1 sur
        // 5) court a 50-65 m ; les autres s'en prennent au passant le plus proche (a mains nues s'ils n'ont pas d'arme),
        // et s'il n'y a personne ils changent de rue. Chaque victime compte ensuite comme d'habitude (etoiles).
        if (!f.engage) {
            if (!ia && f.niveau >= 1 && t - f.stagVu >= 2000 && f.blsEtat == 0 && !f.terreT && !f.complice && !pcSujetEst(f.e) && !arEstGarde(f.e) &&
                !PED::IS_PED_IN_ANY_VEHICLE(f.e, FALSE, FALSE, FALSE)) {
                f.stagVu = t;
                if (!f.stagT || dist(ou, f.stagOu) > 2.5f || PED::IS_PED_IN_COMBAT(f.e, Entity{})) f.stagOu = ou, f.stagT = t;
                else if (t - f.stagT > 4000 && t > f.bouge) {
                    if (f.caractere < 0) {
                        const unsigned h = hasard(f.e, f.e, 9);
                        // a mains nues, il fuit le plus souvent : le mod ne fait plus d'un bagarreur un tireur 8 fois sur 10
                        const unsigned fuyards = f.grade >= 2 || f.tirs || WEAPON::IS_PED_ARMED(f.e, 6) ? 20u : 60u;
                        f.caractere = h < fuyards ? 0 : h < fuyards + (100u - fuyards) / 2 ? 1 : 2;
                    }
                    const float angle = static_cast<float>(hasard(f.e, f.e, 17 + static_cast<int>(t / 2000 % 50))) * 0.0628f;
                    Vector3 but = ou;
                    const Ped victime = f.caractere == 0 ? Ped{} : passant(ou, 0.f, 30.f, 0, f.e);
                    bloquer(f.e, false);
                    if (victime.valid()) {
                        PED::SET_PED_COMBAT_ATTRIBUTES(f.e, 46, TRUE);
                        PED::SET_PED_COMBAT_ATTRIBUTES(f.e, 5, TRUE);
                        PED::SET_PED_FLEE_ATTRIBUTES(f.e, 0, FALSE);
                        TASK::CLEAR_PED_TASKS(f.e, TRUE, FALSE);
                        PED::REGISTER_TARGET(f.e, victime, TRUE);
                        TASK::TASK_COMBAT_PED(f.e, victime, 0, 16, 0, 0);
                        PED::SET_PED_KEEP_TASK(f.e, TRUE);
                        f.bouge = t + 8000;
                        logf("%s immobile depuis 4 s, sans police : il s'en prend a %s (a %.0f m), %s", nom(f.e), nom(victime), dist(ou, ouEst(victime)), WEAPON::IS_PED_ARMED(f.e, 6) ? "arme" : "a mains nues");
                    } else {
                        const float loin = f.caractere == 0 ? 50.f + static_cast<float>(hasard(f.e, f.e, 23) % 16) : 35.f;
                        but.x += std::cos(angle) * loin, but.y += std::sin(angle) * loin;
                        perimAller(f.e, but);
                        f.bouge = t + 10000;
                        logf("%s immobile depuis 4 s, sans police : %s (but a %.0f m)", nom(f.e), f.caractere == 0 ? "il se sauve" : "personne a attaquer, il change de rue", loin);
                    }
                    f.stagT = t, f.stagOu = ou;
                }
            }
            continue;
        }
        if (f.blsEtat == 1) continue;  // blesse, il decroche : pas de riposte ni d'otage avant l'issue (voir blsSuspect)
        // Il ne reste pas plante (21/12) : toutes les 3 s sa position est comparee ; a pied, s'il a fait moins de 3 m en 9 s,
        // il change de place. Le fuyard (ou celui qui n'a plus de police en vue) court a 45-60 m, a l'oppose du policier le
        // plus proche ; celui qui se bat se decale de 12 a 18 m sur le cote du policier (il le prend de flanc), puis reprend
        // le combat. Pendant le deplacement (6 s) l'ordre de riposte n'est pas redonne.
        if (!ia && t - f.stagVu >= 3000 && f.blsEtat != 1 && !f.voleur && !pcSujetEst(f.e) && !arEstGarde(f.e) && !f.terreT && !PED::IS_PED_IN_ANY_VEHICLE(f.e, FALSE, FALSE, FALSE)) {
            f.stagVu = t;
            // tirer a couvert pres de la police n'est pas "stagner" : il n'est plus deplace toutes les 6 s en plein combat
            if (!f.stagT || dist(ou, f.stagOu) > 3.f || (f.caractere > 0 && d < 35.f && PED::IS_PED_IN_COMBAT(f.e, Entity{}))) f.stagOu = ou, f.stagT = t;
            else if (t - f.stagT > 6000 && t > f.bouge) {  // (23/12) 6 s au lieu de 9
                const float angle = static_cast<float>(hasard(f.e, f.e, 17 + static_cast<int>(t / 3000 % 50))) * 0.0628f;
                Vector3 but = ou;
                const bool fuit = f.caractere == 0 || !flic.valid() || d > 90.f;
                if (flic.valid() && d > 1.f) {
                    const Vector3 pf = ouEst(flic);
                    const float ux = (ou.x - pf.x) / d, uy = (ou.y - pf.y) / d;
                    if (fuit) {
                        const float loin = 45.f + static_cast<float>(hasard(f.e, f.e, 23) % 16);
                        but.x += ux * loin - uy * 12.f * std::sin(angle), but.y += uy * loin + ux * 12.f * std::sin(angle);
                    } else {
                        const float cote = (hasard(f.e, f.e, 29 + static_cast<int>(t / 9000 % 20)) & 1 ? 1.f : -1.f) * (12.f + static_cast<float>(hasard(f.e, f.e, 31) % 7));
                        but.x += -uy * cote + ux * 4.f, but.y += ux * cote + uy * 4.f;
                    }
                } else but.x += std::cos(angle) * 50.f, but.y += std::sin(angle) * 50.f;
                perimAller(f.e, but);
                f.bouge = t + (fuit ? 12000 : 6000), f.stagT = t, f.stagOu = ou;
                logf("%s stagne depuis 6 s : %s (but a %.0f m)", nom(f.e), fuit ? "il se sauve" : "il change de position pour prendre la police de flanc", dist(ou, but));
            }
        }
        if (ia) {  // (27/12) la riposte est donnee par l'IA
        } else if (t < f.bouge) {
            if (!(f.caractere > 0 && !f.amisAppeles)) continue;  // il se deplace : pas de nouvel ordre de combat
        // (26/12 nuit, recherche "voitures qui freinent en mode policier") Le conducteur en DELIT DE FUITE n'est pas un
        // "voleur" : des qu'un policier du jeu etait a moins de 90 m, il recevait toutes les 3 s une arme, un
        // CLEAR_PED_TASKS (sa mission de fuite effacee : il freine) et un ordre de combat. Plus aucun ordre a un suspect
        // assis dans une voiture ; il les recevra une fois descendu.
        } else if (f.caractere > 0 && !f.voleur && flic.valid() && d < 90.f && t - f.riposteT > 3000 && !PED::IS_PED_IN_ANY_VEHICLE(f.e, FALSE, FALSE, FALSE)) {
            f.riposteT = t;
            if (!f.reveille) {
                f.reveille = true;
                if (!WEAPON::IS_PED_ARMED(f.e, 6)) {  // il sort une arme qu'il cachait
                    giveWeapon(f.e, ARME_PISTOLET);
                    if (f.grade < 2) f.grade = 2;
                }
                armerPourTuer(f.e, f.caractere == 1);
            }
            bool auxPrises = PED::IS_PED_IN_COMBAT(f.e, flic) != FALSE;  // deja aux prises avec un AUTRE agent : pas de nouvel ordre toutes les 3 s
            for (const Vu& v : g_vus) auxPrises = auxPrises || (v.police && !v.notre && dist(v.ou, ou) < 60.f && vivant(v.e) && PED::IS_PED_IN_COMBAT(f.e, v.e));
            if (!auxPrises) {
                PED::REGISTER_TARGET(f.e, flic, TRUE);
                TASK::TASK_COMBAT_PED(f.e, flic, 0, 16, 0, 0);
                PED::SET_PED_KEEP_TASK(f.e, TRUE);
            }
        }
        if (f.caractere > 0 && !f.complice && !f.amisAppeles && f.e != g_fou.e && t - f.engage > 6000 && g_complices.size() < 5) {
            f.amisAppeles = true;
            f.amis = static_cast<int>(auSort(0, 2));  // au hasard : personne, un ami ou deux
            if (f.amis > 0) {
                f.amisQuand = t + 9000;
                logf("%s appelle %d ami(s)", nom(f.e), f.amis);
                dire("Le suspect appelle ses complices");
            }
        }
        if (f.amisQuand && t > f.amisQuand) {
            f.amisQuand = 0;
            appelerComplices(f, t);
        }
    }
    for (size_t i = g_complices.size(); i-- > 0;) {
        Complice& c = g_complices[i];
        if (!vivant(c.e)) {
            if (ENTITY::DOES_ENTITY_EXIST(c.e)) g_corps.push_back({c.e, t});
            g_complices.erase(g_complices.begin() + i);
            continue;
        }
        if (t - c.vu < 2000) continue;
        c.vu = t;
        if (Fautif* chef = fautifDe(c.chef); chef && vivant(chef->e)) c.but = ouEst(chef->e);
        const Vector3 ou = ouEst(c.e);
        if (!c.descendu) {
            const float reste = dist(ou, c.but);
            if (!c.progres) c.progres = t;
            if (reste < c.dmin - 3.f) c.dmin = reste, c.progres = t;
            if (!PED::IS_PED_IN_ANY_VEHICLE(c.e, FALSE, FALSE, FALSE)) {
                c.descendu = true, bloquer(c.e, false);
                if (Fautif* chef = fautifDe(c.chef); chef && vivant(chef->e)) {  // il rejoint le chef a pied
                    c.tenu = t + 45000;
                    if (!ia) TASK::TASK_GO_TO_ENTITY(c.e, chef->e, -1, 10.f, 2.f);
                }
            }
            else if (reste < 35.f || (reste < 150.f && t - c.progres > 9000) || t - c.monte > (c.gang ? 40000u : 60000u) || !ENTITY::DOES_ENTITY_EXIST(c.v)) {
                bloquer(c.e, false);
                TASK::TASK_LEAVE_VEHICLE(c.e, c.v, 0, Entity{}, 0, 0);
            } else if (c.conducteur && t - c.monte > 3000 && t - c.seul > 4000) {  // seul sert ici de minuterie de route
                c.seul = t;
                TASK::TASK_VEHICLE_DRIVE_TO_COORD(c.e, c.v, c.but, 30.f, 0, 0, ia ? 0 : 786468, 10.f, -1.f);
            }
            if (c.descendu) c.seul = 0;
            continue;
        }
        bool connu = false;
        for (const Fautif& f : g_fautifs) connu = connu || f.e == c.e;
        float d;
        const Ped flic = flicProche(ou, &d);
        const float loin = dist(ou, g_ici);
        bool embarque = false;
        for (const Embarque& b : g_embarques) embarque = embarque || b.e == c.e;
        if (embarque) { g_complices.erase(g_complices.begin() + i); continue; }  // interpelle : la voiture de police l'emmene
        if (!connu && !c.convoi && loin > 200.f) {  // trop loin de vous pour etre poursuivi : il est retire, sans alerte ni radio
            supprimer(c.e);
            g_complices.erase(g_complices.begin() + i);
            continue;
        }
        if (!connu && flic.valid() && d < 120.f && !aTerre(c.e, t) && std::find(g_arretes.begin(), g_arretes.end(), c.e) == g_arretes.end()) {  // arme, descendu de voiture devant la police : il est recherche lui aussi
            creer(c.e, c.solo ? "agression" : "complice", 2, t, "police");
            connu = true;
        }
        if (connu || c.gang || c.convoi || t < c.tenu) { c.seul = 0; continue; }  // le reste se joue comme pour tout suspect (caractere : il fonce)
        if (!c.seul) {  // plus de police ni de chef : il s'en va, puis il est retire une fois loin de vous
            c.seul = t;
            if (!ia) TASK::CLEAR_PED_TASKS(c.e, TRUE, FALSE), TASK::TASK_WANDER_STANDARD(c.e, 10.f, 10);
        } else if (t - c.seul > 20000 && horsVue(ou, t - c.seul > 120000 ? 30.f : 70.f, t - c.seul > 120000 ? 70.f : 130.f)) {
            supprimer(c.e);
            g_complices.erase(g_complices.begin() + i);
        }
    }
}

// ---- braquages de gang -------------------------------------------------------------------------------------------
// De temps en temps (plus souvent dans un quartier chaud), une bande arrive en voitures a une centaine de metres : 6, 10
// ou 15 membres armes de la meme bande. Ils descendent, braquent les passants un par un (la victime leve les mains, 5 s),
// poursuivent ceux qui s'enfuient et leur tirent dessus. Les temoins appellent le 911 comme pour tout crime ; des que la
// police est la, tous les membres sont recherches et s'en prennent a elle. Sans police, ils repartent apres 4 minutes.
int& essai(const wchar_t* cle) {  // une fonction du jeu jamais eprouvee : 0 jamais essayee, 2 elle marche, -1 elle a fait planter le jeu
    static std::map<std::wstring, int> etats;
    auto it = etats.find(cle);
    if (it == etats.end()) {
        int e = static_cast<int>(GetPrivateProfileIntW(L"essais", cle, 0, g_ini.c_str()));
        if (e == 1) e = -1, WritePrivateProfileStringW(L"essais", cle, L"-1", g_ini.c_str()), logf("essai %ls : a fait planter le jeu, abandonne", cle);
        it = etats.emplace(cle, e).first;
    }
    return it->second;
}
void essaiDebut(const wchar_t* cle) {
    if (essai(cle) != 0) return;
    WritePrivateProfileStringW(L"essais", cle, L"1", g_ini.c_str());
    WritePrivateProfileStringW(nullptr, nullptr, nullptr, g_ini.c_str());
}
void essaiFin(const wchar_t* cle) {
    if (essai(cle) != 0) return;
    WritePrivateProfileStringW(L"essais", cle, L"2", g_ini.c_str());
    logf("essai %ls : passe sans faute", cle);
    essai(cle) = 2;
}
void mainsEnLair(Ped victime, Ped devant) {
    TASK::CLEAR_PED_TASKS(victime, TRUE, FALSE);
    if (essai(L"mains_en_l_air") < 0) return;  // sans cette fonction, la victime reste simplement figee un instant
    essaiDebut(L"mains_en_l_air");
    TASK::TASK_HANDS_UP(victime, 7000, devant, -1, 0);
    essaiFin(L"mains_en_l_air");
}
void declencherGang() { g_demandeGang = true; }  // traite dans la fibre du script, pas dans la touche

// ---- le forcene (remplace les gangs le 19/12, a la demande) -----------------------------------------------------------
// Un passant ordinaire craque. Il marche d'abord, l'air de rien, puis sort une arme et tire sur tout ce qui vit : le
// passant le plus proche, puis le suivant, sans s'arreter, sans fuir, sans se rendre, sans complice. Il ne court pas : il
// avance au pas d'une victime a l'autre. Si vous etes pres de lui, vous etes une cible comme les autres. Quand la police
// arrive, il se retourne contre elle et se bat jusqu'au bout. Les temoins et les coups de feu le font signaler comme tout
// tireur.
bool occupe(Ped e);
// (26/12 nuit, demande du joueur : "quelqu'un qui a des etoiles ne doit pas devenir un forcene, il faut un PNJ classique qui
// n'est pas en action") Jamais un suspect du mod (fiche, complice, arrete, controle, garde, retire), ni un passant qui se
// bat, fuit, tombe ou a ete blesse par vous. (27/12) La meme regle sert au forcene, au voleur a l'arrache et a l'agresseur.
bool passantOrdinaire(const Vu& v) {
    if (v.police || v.script || v.arme || !vivant(v.e) || estDuGang(v.e) || PED::IS_PED_A_PLAYER(v.e)) return false;
    if (PED::IS_PED_IN_ANY_VEHICLE(v.e, FALSE, FALSE, FALSE) || ENTITY::IS_ENTITY_A_MISSION_ENTITY(v.e) || occupe(v.e)) return false;
    bool pris = pcSujetEst(v.e) || arEstGarde(v.e) || std::find(g_arretes.begin(), g_arretes.end(), v.e) != g_arretes.end();
    for (const Fautif& f : g_fautifs) pris = pris || f.e == v.e || f.temoin == v.e;
    for (const Complice& c : g_complices) pris = pris || c.e == v.e || c.victime == v.e;
    for (const Retire& r : g_retires) pris = pris || r.e == v.e;
    return !pris && !PED::IS_PED_IN_COMBAT(v.e, Entity{}) && !PED::IS_PED_RAGDOLL(v.e) && !PED::IS_PED_FLEEING(v.e) &&
           !ENTITY::HAS_ENTITY_BEEN_DAMAGED_BY_ENTITY(v.e, PLAYER::PLAYER_PED_ID(), TRUE, TRUE);
}
Ped passantAuSort(ULONGLONG t, float mini, float maxi) {  // un passant ordinaire, tire au sort, entre MINI et MAXI m de vous
    Ped qui;
    unsigned mieux = 1000;
    for (const Vu& v : g_vus) {
        const float d = dist(v.ou, g_ici);
        if (d < mini || d > maxi || !passantOrdinaire(v)) continue;
        const unsigned h = hasard(v.e, v.e, static_cast<unsigned>(t / 1000));
        if (h < mieux) mieux = h, qui = v.e;
    }
    return qui;
}
bool lancerFou(ULONGLONG t, bool force) {
    if (g_fou.actif || !cfg.actif) return false;
    const Ped qui = passantAuSort(t, 18.f, 60.f);
    if (!qui.valid()) {
        if (force) dire("Aucun passant ici pour devenir fou");
        return false;
    }
    g_fou = Fou{};
    g_fou.actif = true, g_fou.e = qui, g_fou.debut = g_fou.vu = t;
    TASK::CLEAR_PED_TASKS(qui, TRUE, FALSE);
    TASK::TASK_WANDER_STANDARD(qui, 10.f, 10);  // six secondes a marcher parmi les autres avant de craquer
    chauffer(ouEst(qui), 2.f);
    logf("forcene : %s, a %.0f m de vous", nom(qui), dist(ouEst(qui), g_ici));
    if (force && cfg.avis) dire("Quelqu'un, tout pr\xC3\xA8s, est sur le point de craquer\xE2\x80\xA6");
    return true;
}
// Le forcene reste la ou vous etes (journal d'essai : "forcene 1 parti au loin sans cible"). Sa prochaine cible doit se
// trouver a 60 m de vous au plus. Sinon il revient au pas de course : vers le passant le plus proche de lui parmi ceux qui
// sont entre 15 et 60 m de vous, ou, s'il n'y en a pas, vers vous, jusqu'a une trentaine de metres. En chemin, il n'a pas
// de cible : des qu'un passant proche de vous (ou vous-meme) est a sa portee, fou() lui rend une cible comme avant.
// Rend true quand il est en chemin de retour : fou() ne lui donne alors ni cible au loin, ni errance.
struct FouRetour {
    Ped pour, vers;  // le forcene concerne ; celui vers qui il revient (un passant pres de vous, ou vous)
    ULONGLONG ordreT = 0;
} g_fouRetour;
bool fouRevenir(ULONGLONG t, const Vector3& ou, Ped moi, Ped& suivant) {
    FouRetour& r = g_fouRetour;
    if (r.pour != g_fou.e) r = FouRetour{}, r.pour = g_fou.e;  // un autre forcene (ou son double arme) : on repart de zero
    if (suivant == moi || (suivant.valid() && dist(ouEst(suivant), g_ici) <= 60.f)) {  // la cible prevue est pres de vous : rien a changer
        r.vers = Ped{};
        return false;
    }
    Ped vers;
    float md = 1e9f;
    for (const Vu& v : g_vus) {
        const float dv = dist(v.ou, g_ici);
        if (v.police || v.script || v.e == g_fou.e || v.e == g_fou.ancien || v.e == moi || dv < 15.f || dv > 60.f || iaIntouchable(v.e) || !vivant(v.e)) continue;
        const float d = dist(v.ou, ou);
        if (d < md) md = d, vers = v.e;
    }
    if (vers.valid() && md < 65.f) {  // un passant proche de vous est a sa portee : c'est lui, tout de suite
        suivant = vers, r.vers = Ped{};
        return false;
    }
    const float dj = dist(ou, g_ici);
    if (!vers.valid() && dj <= 40.f) {  // personne autour de vous, mais il est deja la : il cherche sur place, comme avant
        r.vers = Ped{}, suivant = Ped{};  // pas de cible au-dela de 60 m de vous
        return false;
    }
    // il garde le meme but tant que celui-ci reste pres de vous, pour ne pas changer d'ordre a chaque tour
    if (vers.valid() && r.vers.valid() && r.vers != moi && vivant(r.vers) && dist(ouEst(r.vers), g_ici) <= 70.f) vers = r.vers;
    if (!vers.valid()) vers = moi;
    const bool neuf = r.vers != vers;
    if (neuf || t - r.ordreT > 10000) {
        if (neuf) TASK::CLEAR_PED_TASKS(g_fou.e, TRUE, FALSE);
        TASK::TASK_GO_TO_ENTITY(g_fou.e, vers, -1, vers == moi ? 30.f : 25.f, 2.f);
        r.vers = vers, r.ordreT = t;
        if (neuf && vers == moi) logf("forcene : plus de cible pres de vous, il revient vers vous (il est a %.0f m, arret a 30 m)", dj);
        else if (neuf) logf("forcene : cible trop loin de vous, il revient vers %s (a %.0f m de lui, lui a %.0f m de vous)", nom(vers), md, dj);
    }
    suivant = Ped{};
    return true;
}
void fou(ULONGLONG t) {
    retirerEnAttente(t);
    Fou& g = g_fou;
    if (!g.actif) return;
    if (g_zoneScripteeVu()) {  // (22/12) mission, cinematique ou zone scriptee : le forcene s'arrete tout de suite
        logf("forcene : arrete par la pause (mission ou zone scriptee), %d victime(s)", g.victimes);
        if (ENTITY::DOES_ENTITY_EXIST(g.e)) {
            if (g.ancien.valid()) supprimer(g.e);  // le double arme cree par le mod disparait
            else if (vivant(g.e)) TASK::CLEAR_PED_TASKS(g.e, TRUE, TRUE), TASK::TASK_WANDER_STANDARD(g.e, 10.f, 10);  // un passant du jeu : il repart
        }
        g = Fou{};
        return;
    }
    if (!g.ligne.empty()) g_menace = g.ligne;
    if (t - g.vu < 1200) return;
    g.vu = t;
    const Ped moi = PLAYER::PLAYER_PED_ID();
    if (!vivant(g.e) || dist(ouEst(g.e), g_ici) > 220.f || t - g.debut > 420000) {
        logf("forcene : fin, %d victime(s)", g.victimes);
        if (g.sorti && !vivant(g.e)) radio("Central : tireur neutralis\xC3\xA9, %d victime(s) \xC3\xA0 d\xC3\xA9plorer", g.victimes);
        if (g.ancien.valid() && ENTITY::DOES_ENTITY_EXIST(g.e)) {  // le double cree par le mod ne reste pas sans suivi
            if (!vivant(g.e)) g_corps.push_back({g.e, t});
            else if (dist(ouEst(g.e), g_ici) > 220.f) supprimer(g.e);
            else {
                Complice c;
                c.e = g.e, c.descendu = true, c.solo = true, c.vu = c.monte = t;
                g_complices.push_back(c);  // la regle des criminels isoles le retire hors de vue
            }
        }
        g = Fou{};
        return;
    }
    const Vector3 ou = ouEst(g.e);
    if (!g.sorti) {  // il craque
        if (t - g.debut < 6000) return;
        g.sorti = true;
        // (26/12 nuit) plus jamais de double : l'arme est donnee au personnage lui-meme ; si le jeu ne la lui laisse pas
        // en main, elle lui est redonnee toutes les 2 s plus bas.
        const uint32_t armeFou = hasard(g.e, g.e, 31) < 50 ? ARME_SMG : ARME_FUSIL;
        if (!armerSurPlace(g.e, armeFou)) {
            if (!ENTITY::DOES_ENTITY_EXIST(g.e) || !vivant(g.e)) { g = Fou{}; return; }
            if (!giveWeapon(g.e, armeFou)) logf("forcene : arme refusee par le jeu");
        }
        armerPourTuer(g.e, false);
        PED::SET_PED_ACCURACY(g.e, 60);
        PED::SET_PED_KEEP_TASK(g.e, TRUE);
        dire("Un passant sort une arme et ouvre le feu !");
        g.sortiT = g.mainT = t, g.arme = armeFou, g.repli = g.ancien.valid();
        // (26/12 nuit, retour du joueur : "le forcene n'a pas eu d'etoile") Journal de 22:24 : arme en main a 22:24:53, fiche
        // seulement a 22:25:11, quand le jeu l'a vu frapper quelqu'un. Depuis qu'il n'y a plus de temoins, rien ne le signalait
        // a la sortie de l'arme. Il est signale tout de suite : 1 etoile, puis une de plus par meurtre comme les autres.
        marquer(g.e, "tireur fou", 2);
        logf("forcene : signale a la sortie de son arme");
    }
    // (26/12 nuit, retour du joueur : "un criminel a 2 etoiles a change de skin") Journal de 22:53:54 : le forcene, arme
    // depuis 43 s, a perdu son arme un instant (touche par la police) ; le mod l'a alors REMPLACE par un double (autre
    // apparence), et le double est reste sans arme jusqu'a la fin. Plus de remplacement : s'il n'a plus son arme, elle lui
    // est redonnee et remise en main, au plus toutes les 2 s, tant que dure la scene. Le personnage ne change jamais.
    const bool libre = !iaActif() || iaPeutOrdre(g.e, true);  // (27/12) menotte, controle, rendu, au sol : plus aucun ordre
    if (libre && g.sorti && g.arme && !WEAPON::IS_PED_ARMED(g.e, 6) && t - g.mainT > 2000 && !PED::IS_PED_RAGDOLL(g.e)) {
        g.mainT = t;
        const bool donnee = giveWeapon(g.e, g.arme);
        enMain(g.e, g.arme);
        logf("forcene : sans arme : arme redonnee (%d), en main %d", donnee ? 1 : 0, WEAPON::IS_PED_ARMED(g.e, 6) ? 1 : 0);
    }
    // sa fiche de suspect : il fonce, il n'appelle personne, il ne fuit pas, il ne vole pas de voiture
    bool police = false, pris = false;
    for (Fautif& f : g_fautifs)
        if (f.e == g.e) {
            pris = cfg.crime && t >= f.appel && !paisible(f);
            // (22/12) ses etoiles viennent naturellement, comme pour tout tireur : rien n'est force ici (ni gravite, ni bonus)
            f.caractere = 2, f.blesse = true, f.vols = 3;
            if (!f.annonce) f.annonce = true, radio("Central : TIREUR FOU, %.0f m au %s. Il tire sur les passants. Toutes unit\xC3\xA9s", dist(ou, g_ici), versOu(g_ici, ou));
        }
    // (22/12) plus de signalement d'office : il n'est signale que lorsqu'il tire vraiment (releve general des tireurs)
    float dp = 1e9f;
    const Ped flic = iaActif() ? iaMenace(ou, &dp) : flicProche(ou, &dp);  // (27/12) la meme mesure que l'IA : jamais deux ordres a la fois
    police = pris && flic.valid() && dp < 60.f;  // la police est la et criminels() l'a en charge : il se retourne contre elle
    if (g.cible.valid() && !ENTITY::DOES_ENTITY_EXIST(g.cible)) g.cible = Ped{};  // effacee par le jeu : ce n'est pas une victime
    if (g.cible.valid() && !vivant(g.cible)) {
        g.victimes++, g.cible = Ped{};
        chauffer(ou, 1.f);
        if (g.victimes == 1) radio("Central : une victime confirm\xC3\xA9" "e, le tireur continue");
        else radio("Central : %d victimes, le tireur est toujours actif", g.victimes);
    }
    if (libre && !police && (!g.cible.valid() || dist(ouEst(g.cible), ou) > 70.f || t - g.cibleT > 12000)) {
        Ped suivant;
        float md = 65.f;
        for (const Vu& v : g_vus) {
            const float d = dist(v.ou, ou);
            if (v.script || v.e == g.e || v.e == g.ancien || v.e == g.cible || d >= md || iaIntouchable(v.e) || !vivant(v.e)) continue;
            md = d, suivant = v.e;
        }
        if (dist(g_ici, ou) < std::min(md, 30.f)) suivant = moi;  // vous etes le plus proche : c'est vous
        if (fouRevenir(t, ou, moi, suivant)) g.cible = Ped{}, g.cibleT = t;  // il revient vers vous : ni cible au loin, ni errance
        if (suivant.valid()) {
            g.cible = suivant, g.cibleT = t;
            PED::REGISTER_TARGET(g.e, suivant, TRUE);
            TASK::TASK_COMBAT_PED(g.e, suivant, 0, 16, 0, 0);
        } else if (!g.cible.valid() && t - g.cibleT > 6000) {
            g.cibleT = t;
            TASK::TASK_WANDER_STANDARD(g.e, 10.f, 10);  // plus personne : il cherche
        }
    }
    char b[120];
    snprintf(b, sizeof(b), T("TIREUR FOU : %d victime(s), %.0f m au %s"), g.victimes, dist(ou, g_ici), versOu(g_ici, ou));
    g.ligne = b, g_menace = b;
    if (t - g.etatT > 6000) {
        g.etatT = t;
        logf("forcene : %s, %d victime(s), a %.0f m de vous, police a %.0f m, cible %s", WEAPON::IS_PED_ARMED(g.e, 6) ? "arme" : "SANS ARME", g.victimes, dist(ou, g_ici), dp < 1e8f ? dp : -1.f,
             g.cible.valid() ? (g.cible == moi ? "vous" : nom(g.cible)) : "aucune");
    }
}

// ---- les agressions ----------------------------------------------------------------------------------------------------
// Surtout la nuit, rarement le jour (voir evenements()), un passant sort une arme et s'en prend a un autre. Il est juge
// comme tout suspect.
bool lancerAgression(ULONGLONG t) {
    const Ped qui = passantAuSort(t, 20.f, 60.f);
    if (!qui.valid()) return false;
    const Ped victime = passant(ouEst(qui), 0.f, 30.f, 0, qui);
    if (!victime.valid() || pcSujetEst(victime) || arEstGarde(victime)) return false;
    const Ped e = doubleArme(qui, ARME_PISTOLET, true);  // (27/12) jamais de double
    if (!e.valid()) return false;
    Complice c;
    c.e = e, c.descendu = true, c.solo = true, c.tenu = t + 90000, c.vu = c.monte = t, c.victime = victime;
    g_complices.push_back(c);
    armerPourTuer(e, false);
    PED::REGISTER_TARGET(e, victime, TRUE);
    TASK::TASK_COMBAT_PED(e, victime, 0, 16, 0, 0);
    PED::SET_PED_KEEP_TASK(e, TRUE);
    chauffer(ouEst(e), 1.f);
    logf("agression : %s s'en prend a %s, a %.0f m de vous", nom(e), nom(victime), dist(ouEst(e), g_ici));
    return true;
}

// ---- le convoi de prisonnier ------------------------------------------------------------------------------------------
// Un fourgon (deux gardes, un detenu a l'arriere) et sa voiture d'escorte traversent le quartier. Une fois sur deux
// (plus souvent la nuit), une voiture se met en travers devant lui et trois hommes armes attaquent. Les gardes
// descendent et se battent ; les assaillants sont recherches comme tout suspect et les renforts arrivent. Si les gardes
// tombent, le detenu sort, tout le monde regagne la voiture et s'enfuit. Vous pouvez regarder, aider la police ou
// aider l'evasion.

// ---- la nuit qui degenere --------------------------------------------------------------------------------------------
// La nuit, un suspect abattu par la police (une fois sur trois), ou un controle qui tourne mal : les passants
// s'attroupent pendant quinze secondes, puis la foule attaque les agents. Des meneurs armes sortent de la foule, d'autres
// passants s'y joignent, les renforts arrivent, et le quartier reste hors de controle jusqu'a dix minutes. Sans police
// pres d'eux, les emeutiers s'en prennent a qui est la, vous compris.
// Le gilet pare-balles des emeutiers (20/12) : le jeu n'offre pas de fonction d'armure, la protection est donc donnee en
// doublant la vie du personnage. Essai gilet : sans cette fonction, l'emeutier garde sa vie normale.
void gilet(Ped e) {
    if (essai(L"gilet") < 0 || !vivant(e)) return;
    essaiDebut(L"gilet");
    const int maxi = ENTITY::GET_ENTITY_MAX_HEALTH(e, FALSE);
    if (maxi > 0 && maxi < 1000) {
        ENTITY::SET_ENTITY_MAX_HEALTH(e, maxi * 2);
        ENTITY::SET_ENTITY_HEALTH(e, maxi * 2, Entity{}, FALSE, FALSE);
    }
    essaiFin(L"gilet");
    static int dit = 0;
    if (dit < 3) dit++, logf("gilet : %s : vie %d -> %d (maximum %d)", nom(e), maxi, ENTITY::GET_ENTITY_HEALTH(e), ENTITY::GET_ENTITY_MAX_HEALTH(e, FALSE));
}
int g_emeutiersArmes;
// (26/12, demande du joueur) Un passant a attaquer pour un emeutier : ni vous, ni un policier, ni un autre emeutier.
Ped victimeProche(Ped p) {
    Ped qui;
    float md = 110.f;  // (26/12) 110 m (avant 45 m) : certains restaient figes quand il n'y avait personne autour
    const Vector3 ou = ouEst(p);
    for (const Vu& v : g_vus) {
        if (v.e == p || v.police || v.script || iaIntouchable(v.e) || !vivant(v.e)) continue;
        if (std::find(g_emeute.foule.begin(), g_emeute.foule.end(), v.e) != g_emeute.foule.end()) continue;
        bool meneur = false;
        for (const Complice& k : g_complices) meneur = meneur || k.e == v.e;
        if (meneur) continue;
        if (const float d = dist(v.ou, ou); d < md) md = d, qui = v.e;
    }
    return qui;
}
void enrager(Ped p, ULONGLONG t) {
    if (g_zoneScripteeVu()) return;
    if (iaActif() && !iaPeutOrdre(p, true)) return;
    gilet(p);  // tous les emeutiers ont un gilet ; un sur deux sort un fusil d'assaut
    if (g_emeutiersArmes++ % 2 == 0) {
        if (!giveWeapon(p, ARME_ASSAUT)) logf("emeute : fusil d'assaut refuse par le jeu");
        else if (vivant(p)) enMain(p, ARME_ASSAUT);  // (26/12) et il le tient
        if (!vivant(p)) return;  // (27/12) giveWeapon rend la main au jeu quelques images
    }
    for (size_t i = g_curieux.size(); i-- > 0;)
        if (g_curieux[i].e == p && !g_curieux[i].cree) g_curieux.erase(g_curieux.begin() + i);
    bloquer(p, false);
    PED::SET_PED_COMBAT_ATTRIBUTES(p, 46, TRUE);
    PED::SET_PED_COMBAT_ATTRIBUTES(p, 5, TRUE);
    PED::SET_PED_FLEE_ATTRIBUTES(p, 0, FALSE);
    float d = 1e9f;
    const Ped flic = flicProche(ouEst(p), &d);
    const Ped cible = flic.valid() && d < 90.f ? flic : cfg.tuerie ? victimeProche(p) : Ped{};  // (22/12) jamais vous ; (26/12) sans police : un passant
    if (cible.valid()) {
        TASK::CLEAR_PED_TASKS(p, TRUE, FALSE);
        PED::REGISTER_TARGET(p, cible, TRUE);
        TASK::TASK_COMBAT_PED(p, cible, 0, 16, 0, 0);
        PED::SET_PED_KEEP_TASK(p, TRUE);
    }
    int n = 0;
    bool connu = false;
    // (26/12 20:00, controle par 10 agents) la limite de deux compte aussi les emeutiers fiches pour un autre motif (celui qui a tire, le meneur)
    for (const Fautif& f : g_fautifs)
        n += !strcmp(f.pourquoi, "émeutier") || std::find(g_emeute.foule.begin(), g_emeute.foule.end(), f.e) != g_emeute.foule.end(), connu = connu || f.e == p;
    static ULONGLONG ficheT = 0;  // (26/12) deux emeutiers recherches a la fois (avant : quatre), et un seul nouveau toutes les 3 s
    if (cible.valid() && !connu && n < 2 && g_recherche == 0 && t - ficheT >= 3000) {
        ficheT = t;
        Fautif* f = creer(p, "émeutier", 1, t, "police");
        f->caractere = 2, f->reveille = true, f->amisAppeles = true;  // a mains nues, sans complices
    }
}
// ---- essai : la police du jeu (20/12) ---------------------------------------------------------------------------------
// Une experience, lancee seulement depuis le menu : demander au jeu lui-meme d'envoyer sa police a un endroit, au lieu de
// creer et de conduire nos voitures. Les fonctions LAW:: n'ont jamais ete eprouvees et leurs arguments ne sont pas
// documentes : chacune est protegee par un essai, et tout est ecrit dans le journal. A chaque appui, une autre variante.
// L'endroit : le suspect le plus proche de vous, sinon votre position. Suivi pendant 90 s : policiers du jeu a moins de
// 150 m de l'endroit, incident actif ou non, et vos propres etoiles (pour voir si l'appel vous met en cause).
void lancerEmeute(ULONGLONG t, const Vector3& centre) {
    Emeute& m = g_emeute;
    m = Emeute{};
    m.actif = true, m.centre = centre, m.debut = m.vu = t;
    g_emeuteApres = t + 60000ull * static_cast<ULONGLONG>(selonFrequence(40, 20, 12));  // le repos entre deux emeutes, selon la frequence reglee
    chauffer(centre, 4.f);
    radio("Central : attroupement hostile, %.0f m au %s. Des témoins crient à la bavure", dist(centre, g_ici), versOu(g_ici, centre));
    dire("La foule gronde : le quartier est sur le point de basculer");
    logf("emeute : debut a %.0f m de vous", dist(centre, g_ici));
}
bool emeuteIci(ULONGLONG t) {  // sans incident avant : deux agents en controle, et la foule autour
    if (g_emeute.actif) return false;
    Vector3 q = g_ici;
    int n = 0;
    for (const Vu& v : g_vus) {
        const float d = dist(v.ou, g_ici);
        if (v.police || v.script || d < 22.f || d > 55.f) continue;
        int autour = 0;
        for (const Vu& w : g_vus) autour += !w.police && dist(w.ou, v.ou) < 30.f;
        if (autour > n) n = autour, q = v.ou;
    }
    if (n < 3) return false;
    lancerEmeute(t, q);  // plus d'agents crees sur place : la foule se rassemble d'abord, la police arrive ensuite en voiture (voir emeute())
    return true;
}
void finEmeute(ULONGLONG t, bool bruit) {
    Emeute& m = g_emeute;
    if (bruit) radio("Central : le calme revient dans le secteur"), dire("L'émeute s'éteint");
    for (Ped p : m.foule) {
        if (!vivant(p)) continue;
        bool connu = false;
        for (const Fautif& f : g_fautifs) connu = connu || f.e == p;
        if (iaActif() && iaTenu(p)) continue;  // (27/12) menotte ou controle : le module policier le tient. Au sol, ou une mission commence : relache quand meme
        bloquer(p, false);
        if (!connu) TASK::CLEAR_PED_TASKS(p, TRUE, FALSE), TASK::TASK_WANDER_STANDARD(p, 10.f, 10);
    }
    for (Complice& k : g_complices)
        if (k.emeute) k.emeute = false, k.tenu = 0;
    for (Ped a : m.agents) {  // les deux agents du controle s'eloignent, puis sont retires loin de vous
        if (vivant(a)) g_curieux.push_back({a, t, true, 0});
        else if (ENTITY::DOES_ENTITY_EXIST(a)) g_corps.push_back({a, t});
    }
    chauffer(m.centre, 5.f);
    logf("emeute : fin apres %.0f s, %d recrue(s), %d meneur(s)", (t - m.debut) / 1000.f, m.recrues, m.meneurs);
    m = Emeute{};
}
void emeute(ULONGLONG t) {
    Emeute& m = g_emeute;
    if (!m.actif && m.quand && t > m.quand) {
        const Vector3 c = m.centre;
        m.quand = 0;
        if (dist(c, g_ici) < 150.f && g_recherche == 0 && !g_zoneScripteeVu() && !g_fou.actif && !g_arrache.actif) lancerEmeute(t, c);
    }
    if (!m.actif) return;
    if (g_zoneScripteeVu()) { logf("emeute : arretee par la pause (mission ou zone scriptee)"); finEmeute(t, false); return; }
    if (!m.ligne.empty()) g_menace = m.ligne;
    if (t - m.vu < 1500) return;
    m.vu = t;
    const Ped moi = PLAYER::PLAYER_PED_ID();
    const float dj = dist(m.centre, g_ici);
    for (size_t i = m.foule.size(); i-- > 0;)
        if (!vivant(m.foule[i])) m.foule.erase(m.foule.begin() + i);
    int meneurs = 0;
    for (const Complice& k : g_complices) meneurs += k.emeute && vivant(k.e);
    const ULONGLONG age = t - m.debut;
    bool action = false;
    for (Ped q : m.foule) action = action || PED::IS_PED_IN_COMBAT(q, Entity{});
    for (const Complice& k : g_complices) action = action || (k.emeute && vivant(k.e) && PED::IS_PED_IN_COMBAT(k.e, Entity{}));
    if (action) m.actionT = t;
    if (dj > 260.f || age > 600000 || (m.phase == 1 && age > 90000 && ((m.foule.empty() && meneurs == 0) || t - m.actionT > 60000))) {  // plus personne ne se bat depuis une minute
        finEmeute(t, dj < 260.f);
        return;
    }
    float df = 1e9f;
    const Ped flic = flicProche(m.centre, &df);
    if (m.phase == 0) {  // un passant de plus toutes les 1,5 s, huit au plus : ils vont vers les agents, ou vers le corps
        if (m.foule.size() < 8)
            if (const Ped p = passant(m.centre, 0.f, 60.f, 0, Ped{}); p.valid() && dist(ouEst(p), g_ici) > 5.f) {
                m.foule.push_back(p), m.recrues++;
                TASK::CLEAR_PED_TASKS(p, TRUE, FALSE);
                bloquer(p, true);
                const Ped vers = flic.valid() && df < 80.f ? flic : g_scene.active && ENTITY::DOES_ENTITY_EXIST(g_scene.corps) ? g_scene.corps : Ped{};
                if (vers.valid()) TASK::TASK_GO_TO_ENTITY(p, vers, -1, 4.f, 1.5f);  // (22/12) jamais vers vous
            }
        // la foule est rassemblee (12 s) et aucun policier n'est la : une voiture de police est envoyee, creee hors de vue
        const bool surPlace = flic.valid() && df < 35.f;
        // (26/12) la foule est rassemblee (25 s, trois personnes au moins) et la police n'est pas la : elle passe a la tuerie
        const bool tuerie = cfg.tuerie && !surPlace && age > 25000 && m.foule.size() >= 3;
        if (age > 90000 && !surPlace && !tuerie) {  // (22/12) aucune police du jeu en 90 s : l'attroupement se disperse, sans violence
            logf("emeute : aucune police du jeu en 90 s, la foule se disperse");
            finEmeute(t, false);
            return;
        }
        if ((age > 15000 && surPlace) || tuerie) {  // elle bascule a l'arrivee de la police, ou d'elle-meme une fois rassemblee
            logf("emeute : %s", surPlace ? "la police est sur place" : "la foule est rassemblee et la police n'est pas la : tuerie");
            m.phase = 1, m.fouleT = m.radioT = m.actionT = t, m.meneurT = 0;
            radio(surPlace ? "Ça dégénère ! La foule s'en prend aux agents. Renforts immédiats" : "Central : coups de feu dans la foule, plusieurs victimes. Toutes les unités");
            dire("Le quartier bascule : émeute !");
            logf("emeute : la foule attaque (%d personnes)", static_cast<int>(m.foule.size()));
            const std::vector<Ped> foule = m.foule;
            for (Ped p : foule) {
                if (iaActif()) iaEnragerPlusTard(p);  // (27/12) un par 300 ms, au lieu de tous dans la meme image
                else enrager(p, t);
            }
        }
    } else {
        // les meneurs : deux tout de suite, puis un toutes les 45 s, cinq au plus ; un passant de la foule sort une arme
        if (m.meneurs < 5 && t - m.meneurT > (m.meneurs < 2 ? 4000u : 45000u)) {
            m.meneurT = t;
            Ped e;
            if (const Ped p = passant(m.centre, 0.f, 70.f, 0, Ped{}); p.valid() && dist(ouEst(p), g_ici) > 15.f) {
                e = doubleArme(p, ARME_ASSAUT, true);  // (27/12) jamais de double
            } else if (const SpawnGroup* bande = groupe(kPeds, "Gangs"); bande && bande->count) {  // plus de passant libre : il arrive d'ailleurs
                Vector3 q;
                if (point(m.centre, g_ici, m.meneurs, &q) && spawnPed(bande->models[t / 555 % bande->count].key, q, 0.f, &e)) giveWeapon(e, ARME_ASSAUT);
            }
            if (e.valid()) {
                gilet(e);
                Complice k;
                k.e = e, k.descendu = true, k.emeute = true, k.tenu = m.debut + 600000, k.vu = k.monte = t;
                g_complices.push_back(k);
                m.meneurs++;
                armerPourTuer(e, false);
                logf("emeute : un meneur arme (%d)", m.meneurs);
            }
        }
        // les meneurs sans adversaire : le policier le plus proche, sinon vous si vous etes la
        for (const Complice& k : g_complices) {
            if (iaActif()) break;  // (27/12) l'IA leur donne toujours quelque chose a faire
            if (!k.emeute || !vivant(k.e) || PED::IS_PED_IN_COMBAT(k.e, Entity{})) continue;
            const Vector3 ou = ouEst(k.e);
            float d = 1e9f;
            const Ped f = flicProche(ou, &d);
            const Ped cible = f.valid() && d < 90.f ? f : dist(ou, g_ici) < 25.f ? moi : cfg.tuerie ? victimeProche(k.e) : Ped{};
            if (!cible.valid()) continue;
            PED::REGISTER_TARGET(k.e, cible, TRUE);
            TASK::TASK_COMBAT_PED(k.e, cible, 0, 16, 0, 0);
        }
        {  // (26/12) un emeutier sans adversaire en reprend un toutes les 4 s (avant : toutes les 20 s)
            static ULONGLONG repriseT = 0;
            if (!iaActif() && cfg.tuerie && t - repriseT > 4000) {
                repriseT = t;
                int relances = 0, sansCible = 0;
                for (Ped p : m.foule) {
                    if (PED::IS_PED_IN_COMBAT(p, Entity{})) continue;
                    float d = 1e9f;
                    const Ped f = flicProche(ouEst(p), &d);
                    const Ped cible = f.valid() && d < 90.f ? f : victimeProche(p);
                    if (!cible.valid()) {  // (26/12) personne a 110 m : il ne reste pas fige, il parcourt le quartier
                        // (26/12) relecture : seul le premier emeutier sans cible etait compte au journal ; tous le sont.
                        static ULONGLONG erreT = 0;
                        if (t - erreT > 12000 || t == erreT) erreT = t, sansCible++, bloquer(p, false), TASK::TASK_WANDER_STANDARD(p, 10.f, 10);
                        continue;
                    }
                    PED::REGISTER_TARGET(p, cible, TRUE);
                    TASK::TASK_COMBAT_PED(p, cible, 0, 16, 0, 0);
                    relances++;
                }
                static ULONGLONG ditT = 0;
                if ((relances || sansCible) && t - ditT > 15000) ditT = t, logf("emeute : %d emeutier(s) sans adversaire relance(s) sur un policier ou un passant, %s (%d dans la foule)", relances, sansCible ? "les autres parcourent le quartier faute de cible a 110 m" : "aucun sans cible", static_cast<int>(m.foule.size()));
            }
        }
        // d'autres passants se joignent a la foule : un toutes les 20 s, quatorze en tout
        if (t - m.fouleT > 20000) {
            m.fouleT = t;
            if (m.recrues < 14)
                if (const Ped p = passant(m.centre, 0.f, 70.f, 0, Ped{}); p.valid() && dist(ouEst(p), g_ici) > 5.f) m.foule.push_back(p), m.recrues++, enrager(p, t);
            const std::vector<Ped> foule = m.foule;  // ceux qui n'ont plus d'adversaire en reprennent un
            for (Ped p : foule)
                if (!iaActif() && !PED::IS_PED_IN_COMBAT(p, Entity{})) enrager(p, t);
        }
        if (t - m.radioT > 30000) {
            m.radioT = t;
            static const char* const FIL[] = {"Central : émeute en cours, évitez le secteur", "Unité %d : on recule, ils sont trop nombreux",
                                              "Central : le quartier est bouclé, toutes les unités sur place", "Unité %d : jets de projectiles, un agent blessé"};
            radio(FIL[m.tour % 4], 11 + m.tour * 7 % 60);
            m.tour++;
        }
    }
    char b[160];
    const int s = static_cast<int>(age / 1000);
    snprintf(b, sizeof(b), T(m.phase ? "ÉMEUTE : %d émeutier(s), depuis %d:%02d, %.0f m au %s" : "ATTROUPEMENT HOSTILE : %d personne(s), depuis %d:%02d, %.0f m au %s"),
             static_cast<int>(m.foule.size()) + meneurs, s / 60, s % 60, dj, versOu(g_ici, m.centre));
    m.ligne = b;
}

// ---- la respiration : une pause garantie apres chaque evenement --------------------------------------------------------
// Les delais du calendrier et du forcene partent du LANCEMENT : deux evenements pouvaient donc s'enchainer sans pause.
// g_calmeDepuis est remis a l'heure tant que quelque chose est en cours (fiche de suspect ouverte, forcene, gang, convoi
// avant son depart final, emeute en cours ou annoncee, prise d'otage, ou vous-meme recherche). Aucun lancement automatique
// ne part avant 90 s de calme la nuit, 3 min le jour (reglage "Parfois" ; moitie moins en "Souvent", davantage en
// "Rarement"), comptees depuis la FIN. Les declenchements du menu ne sont pas concernes. Apres plus de 4 min d'accalmie de
// nuit, la tension monte : l'evenement suivant est plus souvent une emeute (voir evenements()).
ULONGLONG g_calmeDepuis;  // la derniere fois que quelque chose etait en cours (0 : pas encore mesure)
ULONGLONG g_calmeDit;     // la pause deja journalisee (la valeur de g_calmeDepuis a ce moment-la)
bool g_calmePris;         // l'etat au passage precedent, pour journaliser la fin de l'activite
ULONGLONG calmePause() { return 1000ull * static_cast<ULONGLONG>(nuit() ? selonFrequence(150, 90, 45) : selonFrequence(300, 180, 90)); }
void calmeSuivre(ULONGLONG t) {
    const bool pris = !g_fautifs.empty() || g_recherche > 0 || g_fou.actif || g_gang.actif || g_emeute.actif || g_emeute.quand != 0;
    if (pris || !g_calmeDepuis) g_calmeDepuis = t;
    if (g_calmePris && !pris) logf("respiration : tout est fini, au moins %d s de calme avant le prochain evenement", static_cast<int>(calmePause() / 1000));
    g_calmePris = pris;
}
bool calmeAssez(ULONGLONG t, const char* quoi) {  // vrai si la pause depuis la fin du dernier evenement est ecoulee
    calmeSuivre(t);
    if (g_calmePris) return false;
    const ULONGLONG ecoule = t - g_calmeDepuis, pause = calmePause();
    if (ecoule >= pause) return true;
    if (g_calmeDit != g_calmeDepuis) {  // une seule ligne au journal par pause
        g_calmeDit = g_calmeDepuis;
        logf("respiration : %s retenu, encore %.0f s de calme", quoi, (pause - ecoule) / 1000.f);
    }
    return false;
}

// ---- le calendrier des evenements ------------------------------------------------------------------------------------
// (27/12) UNE seule minuterie (g_evt.apres) pour tout ce qui arrive au hasard : forcene, vol a l'arrache, agression, emeute,
// conducteur ivre. A l'heure dite un seul evenement est tire, selon des poids differents le jour et la nuit. Le reglage
// "Frequence des evenements" change les delais, les pauses et les chances. La nuit (21 h - 6 h), beaucoup plus de crimes.
// Rien ne part tant qu'une affaire est en cours, que vous etes recherche, pendant un controle ou pendant une mission.
bool evtGrosEnCours() { return g_fou.actif || g_gang.actif || g_emeute.actif || g_emeute.quand != 0 || g_arrache.actif; }
ULONGLONG evtDelai(bool n) {
    static const ULONGLONG S[2][3][2] = {{{720, 1500}, {180, 540}, {90, 240}}, {{240, 540}, {45, 150}, {30, 90}}};  // secondes : [nuit][frequence]
    const ULONGLONG* b = S[n ? 1 : 0][std::clamp(cfg.frequence, 0, 2)];
    return auSort(b[0] * 1000, b[1] * 1000);
}
bool evtLancer(int quoi, ULONGLONG t) {
    switch (quoi) {
    case EV_FORCENE: return lancerFou(t, false);
    case EV_ARRACHE: return lancerArrache(t, false);
    case EV_AGRESSION: return lancerAgression(t);
    case EV_EMEUTE: return emeuteIci(t);
    case EV_IVRE: return caIvreLancer(t);
    }
    return false;
}
void evenements(ULONGLONG t) {
    calmeSuivre(t);
    if (t - g_heureT > 5000 && essai(L"heure_du_jeu") >= 0) {
        g_heureT = t;
        essaiDebut(L"heure_du_jeu");
        const int h = CLOCK::GET_CLOCK_HOURS();
        essaiFin(L"heure_du_jeu");
        if (h >= 0 && h < 24) g_heure = h;
    }
    static int etat = -1;
    const int n = nuit() ? 1 : 0;
    if (n != etat) {
        logf("%s (heure du jeu : %d h)", n ? "nuit" : "jour", g_heure);
        if (n && etat >= 0) radio("Central : la nuit tombe, toutes les patrouilles en alerte"), dire("La nuit tombe : les rues deviennent dangereuses");
        if (n && etat >= 0 && cfg.frequence > 0) g_evt.apres = t + auSort(20000, 60000), g_evt.nuit = 1, g_evt.freq = cfg.frequence;  // la nuit tombe : bientot quelque chose
        etat = n;
    }
    emeute(t);
    if (g_demandeEmeute) {
        g_demandeEmeute = false;
        if (evtGrosEnCours()) dire("Un événement est déjà en cours");
        else if (!emeuteIci(t)) dire("Pas assez de monde ici pour une émeute");
    }
    if (g_demandeEvt) {  // (28/12, demande du joueur) "Lancer un evenement aleatoire" au menu F5 : un tirage tout de suite, parmi ceux possibles ici
        g_demandeEvt = false;
        if (evtGrosEnCours()) dire("Un événement est déjà en cours");
        else {
            int w[EV_N] = {30, 25, 20, 15, 10};
            if (!cfg.arrache || !iaActif()) w[EV_ARRACHE] = 0;
            if (!serviceEnCours() || caIvreActif()) w[EV_IVRE] = 0;
            int fait = -1;
            for (int coup = 0; coup < EV_N && fait < 0; coup++) {
                int somme = 0;
                for (const int x : w) somme += x;
                if (somme <= 0) break;
                int tire = static_cast<int>(auSort(0, static_cast<ULONGLONG>(somme) - 1)), c = 0;
                while (c < EV_N - 1 && tire >= w[c]) tire -= w[c++];
                const bool ok = c == EV_FORCENE ? lancerFou(t, true) : evtLancer(c, t);
                if (ok) fait = c;
                else w[c] = 0;
            }
            logf("evenements : demande au menu : %s", fait >= 0 ? EV_NOMS[fait] : "rien de possible ici");
            if (fait >= 0) g_evt.dernier = fait, g_evt.apres = t + evtDelai(n != 0), dire("Un événement commence près de vous");
            else dire("Aucun événement possible ici pour l'instant");
        }
    }
    if (!cfg.evts) { g_evt.apres = 0; return; }  // "Evenements au hasard : non" : plus aucun tirage (la demande du menu reste possible)
    if (!g_evt.apres || g_evt.freq != cfg.frequence || g_evt.nuit != n) {  // premier passage, reglage change au menu, jour <-> nuit
        g_evt.freq = cfg.frequence, g_evt.nuit = n, g_evt.apres = t + evtDelai(n != 0);
        logf("evenements : frequence %d, %s : prochain dans %.1f min", cfg.frequence, n ? "nuit" : "jour", (g_evt.apres - t) / 60000.f);
    }
    if (t < g_evt.apres || evtGrosEnCours() || !g_fautifs.empty() || g_recherche > 0) return;
    if (g_zoneScripteeVu() || (g_missionT && t - g_missionT < 20000) || pcControleEnCours()) return;  // ni dans une mission, ni pendant un de vos controles
    if (!calmeAssez(t, "evenement")) return;  // la respiration : la pause se compte depuis la fin du precedent
    const bool tendu = n && t - g_calmeDepuis > 240000;  // plus de 4 min d'accalmie de nuit : l'emeute devient probable
    int poids[EV_N] = {n ? 20 : 50, n ? 20 : 40, n ? 30 : cfg.nuit ? 10 : 0, n ? (tendu ? 50 : 20) : 0, n ? 10 : 15};
    if (!cfg.gangs) poids[EV_FORCENE] = 0;
    if (!cfg.arrache || !iaActif()) poids[EV_ARRACHE] = 0;
    if (!cfg.scenes || t <= g_emeuteApres) poids[EV_EMEUTE] = 0;
    if (!cfg.ivre || !serviceEnCours() || caIvreActif()) poids[EV_IVRE] = 0;  // un conducteur ivre deja la ne retient pas les autres evenements
    if (g_evt.dernier >= 0) poids[g_evt.dernier] = (poids[g_evt.dernier] + 1) / 2;  // pas toujours la meme chose
    int fait = -1;
    for (int essaiN = 0; essaiN < 2 && fait < 0; essaiN++) {  // deux tentatives au plus par passage
        int somme = 0;
        for (const int w : poids) somme += w;
        if (somme <= 0) break;
        int tire = static_cast<int>(auSort(0, static_cast<ULONGLONG>(somme) - 1)), c = 0;
        while (c < EV_N - 1 && tire >= poids[c]) tire -= poids[c++];
        if (evtLancer(c, t)) fait = c;
        else logf("evenements : %s impossible ici", EV_NOMS[c]), poids[c] = 0;
    }
    if (fait >= 0) g_evt.dernier = fait;
    g_evt.apres = t + (fait >= 0 ? evtDelai(n != 0) : 30000);  // personne ici : nouvel essai dans 30 s
    logf("evenements (%s, frequence %d%s) : %s ; prochain tirage dans %.1f min", n ? "nuit" : "jour", cfg.frequence, tendu ? ", tension" : "", fait >= 0 ? EV_NOMS[fait] : "rien", (g_evt.apres - t) / 60000.f);
}

void gang(ULONGLONG t) {
    Gang& g = g_gang;
    const Ped moi = PLAYER::PLAYER_PED_ID();
    fou(t);  // (27/12) le forcene est lance par evenements(), avec les autres
    if (!g.actif) return;
    // l'arrivee : une voiture toutes les 2 s, un membre toutes les 300 ms, quatre par voiture
    if (g.phase == 0 && t < g.pas) return;
    if (g.phase == 0) {
        g.pas = t + 300;
        const SpawnGroup* bande = groupe(kPeds, "Gangs");
        const SpawnGroup* autos = groupe(kVehicles, g.bande % 2 ? "Cars suv" : "Cars sedan");
        auto partir = [&] {  // la voiture est pleine : elle demarre
            if (g.pilote.valid() && vivant(g.pilote)) TASK::TASK_VEHICLE_DRIVE_TO_COORD(g.pilote, g.auto_, g.but, 26.f, 0, 0, 786468, 12.f, -1.f);
            g.pilote = Ped{}, g.place = 0, g.pas = t + 1500;
        };
        if (g.crees >= g.a_creer || !bande || !autos || !autos->count) {
            if (g.place) partir();
            g.phase = 1;
        } else if (g.place == 0) {
            Vector3 n;
            float cap;
            bool libre;
            if (g.autos == 0) {
                n = g.tete, cap = g.capTete;
                libre = dist(n, g_ici) > 45.f;
            } else {  // meme route, meme sens, 8 m derriere la precedente : elles partent et arrivent ensemble
                const float rad = g.capTete * 0.0174533f;
                n = g.tete, cap = g.capTete;
                n.x += std::sin(rad) * 8.f * (g.autos + g.vols), n.y -= std::cos(rad) * 8.f * (g.autos + g.vols);
                libre = dist(n, g_ici) > 45.f;
            }
            for (const Voiture& c : g_voitures) libre = libre && !(ENTITY::DOES_ENTITY_EXIST(c.v) && dist(ouEst(c.v), n) < 7.f);
            n.z += 0.5f;
            if (libre && spawnVehicle(autos->models[(g.bande + g.autos) % autos->count].key, n, cap, &g.auto_)) {
                g_voitures.push_back({g.auto_, t});
                g.place = 1, g.pas = t + 300, g.vols = 0, g.autos++;
                g.sieges = 2;  // sans reponse du jeu : conducteur et passager avant
                if (essai(L"nombre_de_places") >= 0) {
                    essaiDebut(L"nombre_de_places");
                    const int passagers = VEHICLE::GET_VEHICLE_MAX_NUMBER_OF_PASSENGERS(g.auto_);
                    essaiFin(L"nombre_de_places");
                    if (passagers >= 1 && passagers <= 8) g.sieges = std::min(4, passagers + 1);
                }
                logf("gang : voiture %d (%s), %d places", g.autos, autos->models[(g.bande + g.autos - 1) % autos->count].name, g.sieges);
            } else if (++g.vols > 8) {  // pas de place pour d'autres voitures : on fait avec ceux qui sont la
                g.vols = 0, g.phase = 1;
            } else {
                g.pas = t + 700;
            }
        } else {
            Ped e;
            Vector3 q = ouEst(g.auto_);
            q.z += 1.5f;
            bool assis = false;
            if (spawnPed(bande->models[(g.bande + g.crees % 3) % bande->count].key, q, 0.f, &e)) {
                PED::SET_PED_INTO_VEHICLE(e, g.auto_, g.place - 2);
                assis = PED::IS_PED_IN_ANY_VEHICLE(e, FALSE, FALSE, FALSE) != FALSE;
                if (!assis) {  // pas de siege pour lui : il n'est pas laisse a cote de la voiture
                    supprimer(e);
                    logf("gang : place %d refusee par la voiture", g.place);
                } else {
                    giveWeapon(e, g.crees % 3 == 1 ? ARME_SMG : g.crees % 5 == 4 ? ARME_FUSIL : ARME_PISTOLET);
                    bloquer(e, true);
                    PED::SET_PED_FLEE_ATTRIBUTES(e, 0, FALSE);  // il ne s'enfuit pas au volant quand ca tire
                    PED::SET_PED_COMBAT_ATTRIBUTES(e, 46, TRUE);
                    PED::SET_PED_KEEP_TASK(e, TRUE);
                    Complice c;
                    c.e = e, c.v = g.auto_, c.gang = true, c.conducteur = g.place == 1, c.monte = c.vu = t, c.but = g.but;
                    c.guet = g.place >= 2 && g.place == g.sieges && g.autos <= 2;  // le dernier monte des deux premieres voitures fait le guet
                    if (!g.chef.valid()) g.chef = e;  // le premier arrive est le chef
                    if (g.place == 1) g.pilote = e;
                    g_complices.push_back(c);
                    g.crees++;
                }
            }
            if (!assis && g.place == 1) g.place = 0, g.pas = t + 500;      // pas de conducteur : une autre voiture
            else if (!assis || ++g.place > g.sieges || g.crees >= g.a_creer) partir();
        }
        if (g.phase == 1) {
            g.vols = 0;
            logf("gang : %d membres en route", g.crees);
            if (!g.crees) {  // aucune voiture n'a trouve de place : la bande renonce, nouvel essai dans 2 minutes
                g.actif = false, g_evt.apres = t + 120000;
                dire("Le gang a renonc\xC3\xA9 : pas de route libre");
            }
        }
        return;
    }
    if (t - g.vu < 1500) return;
    g.vu = t;
    if (dist(g.but, g_ici) > 70.f) {  // vous etes parti : la bande vous suit
        g.but = g_ici;
        for (Complice& c : g_complices)
            if (c.gang) c.but = g.but, c.monte = std::max(c.monte, t - 20000);  // et 20 s de plus pour arriver
    }
    int vivants = 0, recherches = 0;
    bool joueurVise = false;
    const bool chefDebout = g.chef.valid() && vivant(g.chef);
    const Vector3 coeur = chefDebout ? ouEst(g.chef) : g.but;
    // le chef tombe : la moitie de la bande perd pied et s'enfuit
    if (g.chef.valid() && !g.chefTombe && !vivant(g.chef)) {
        g.chefTombe = true;
        radio("Le chef de la bande est \xC3\xA0 terre");
        dire("Le chef du gang est tomb\xC3\xA9 : une partie de la bande s'enfuit");
        for (Complice& c : g_complices) {
            if (!c.gang || !vivant(c.e) || hasard(c.e, g.chef, 15) >= 33) continue;
            c.gang = false, c.victime = Ped{}, g.partis++;
            for (Fautif& f : g_fautifs)
                if (f.e == c.e) f.caractere = 0;
            TASK::CLEAR_PED_TASKS(c.e, TRUE, FALSE);
            TASK::TASK_WANDER_STANDARD(c.e, 10.f, 10);
        }
    }
    // un temoin telephone : le membre libre le plus proche va le faire taire (l'appel, lui, est deja parti)
    for (const Fautif& f : g_fautifs) {
        if (!f.temoin.valid() || t >= f.appel || !estDuGang(f.e) || !vivant(f.temoin)) continue;
        Complice* qui = nullptr;
        float md = 60.f;
        for (Complice& c : g_complices) {
            if (!c.gang || !c.descendu || c.etat == 2 || c.victime == f.temoin || !vivant(c.e)) continue;
            const float d = dist(ouEst(c.e), ouEst(f.temoin));
            if (d < md) md = d, qui = &c;
        }
        if (qui) {
            qui->victime = f.temoin, qui->etat = 2, qui->vicT = t;
            PED::REGISTER_TARGET(qui->e, f.temoin, TRUE);
            TASK::TASK_COMBAT_PED(qui->e, f.temoin, 0, 16, 0, 0);
            logf("gang : un membre s'en prend au temoin qui appelle");
        }
        break;
    }
    for (const Complice& c : g_complices) joueurVise = joueurVise || (c.gang && c.victime == moi);
    for (Complice& c : g_complices) {
        if (!c.gang || !vivant(c.e)) continue;
        vivants++;
        bool connu = false;
        for (const Fautif& f : g_fautifs) connu = connu || f.e == c.e;
        if (c.fuit) {  // la fuite : une fois au volant, il demarre en trombe
            if (c.conducteur && !c.roule && PED::IS_PED_IN_ANY_VEHICLE(c.e, FALSE, FALSE, FALSE))
                c.roule = true, TASK::TASK_VEHICLE_DRIVE_WANDER(c.e, c.v, 32.f, 786468, FALSE);
            if (connu) recherches++;
            continue;
        }
        if (connu) { recherches++; continue; }  // recherche : il se bat contre la police comme tout suspect
        if (!c.descendu) continue;
        const Vector3 ou = ouEst(c.e);
        if (c.guet) {  // le guetteur : pres des voitures, telephone en main ; il vous repere, puis il previent la bande
            if (c.etat != 5) c.etat = 5, scenario(c.e, SC_GUET, g.but);
            const float dv = dist(ou, g_ici);
            float dp;
            const Ped flic = flicProche(ou, &dp);
            if (flic.valid() && dp < 90.f) {
                c.guet = false, c.etat = 0;
                TASK::CLEAR_PED_TASKS(c.e, TRUE, FALSE);
                if (!g.alerte) {
                    g.alerte = true;
                    dire("Le guetteur du gang donne l'alerte : la police arrive");
                }
            } else if (dv < 15.f && !c.repere) {
                c.repere = t;
                dire("Un guetteur du gang vous a rep\xC3\xA9r\xC3\xA9\xE2\x80\xA6 \xC3\xA9loignez-vous");
            } else if (c.repere && t - c.repere > 6000 && dv < 18.f && !joueurVise) {  // vous etes reste : il s'en prend a vous
                c.guet = false, c.victime = moi, c.etat = 2, c.vicT = t, joueurVise = true;
                TASK::CLEAR_PED_TASKS(c.e, TRUE, FALSE);
                PED::REGISTER_TARGET(c.e, moi, TRUE);
                TASK::TASK_COMBAT_PED(c.e, moi, 0, 16, 0, 0);
            } else if (c.repere && dv > 30.f) {
                c.repere = 0;
            }
            continue;
        }
        if (c.victime.valid() && (!vivant(c.victime) || dist(ouEst(c.victime), ou) > 80.f)) c.victime = Ped{};
        if (!c.victime.valid()) {  // une nouvelle cible : le passant le plus proche que personne ne braque, parfois vous
            float md = 70.f;
            if (!joueurVise && dist(g_ici, ou) < 35.f && hasard(c.e, moi, 14) < 40) c.victime = moi, joueurVise = true;
            else
                for (const Vu& v : g_vus) {
                    const float d = dist(v.ou, ou);
                    if (v.police || d >= md || dist(v.ou, coeur) > 40.f || estDuGang(v.e) || std::find(g_voles.begin(), g_voles.end(), v.e) != g_voles.end()) continue;
                    bool prise = false;
                    for (const Complice& o : g_complices) prise = prise || o.victime == v.e;
                    if (!prise) md = d, c.victime = v.e;
                }
            if (!c.victime.valid()) {  // personne a braquer : il reste avec le chef
                if (chefDebout && c.e != g.chef && c.etat != 6 && dist(ou, coeur) > 7.f) c.etat = 6, TASK::TASK_GO_TO_ENTITY(c.e, g.chef, -1, 4.f, 2.f);
                else if (c.etat == 6 && dist(ou, coeur) <= 7.f) c.etat = 0;
                continue;
            }
            c.etat = 0, c.vicT = t;
            if (c.victime == moi) {  // vous : il vous attaque pour de bon
                PED::REGISTER_TARGET(c.e, moi, TRUE);
                TASK::TASK_COMBAT_PED(c.e, moi, 0, 16, 0, 0);
                c.etat = 2;
            } else {
                TASK::TASK_GO_TO_ENTITY(c.e, c.victime, -1, 2.5f, 3.f);
            }
            continue;
        }
        const float d = dist(ouEst(c.victime), ou);
        if (c.etat == 0 && d < 5.f) {  // il la tient en respect : elle leve les mains
            c.etat = 1, c.vicT = t;
            TASK::CLEAR_PED_TASKS(c.e, TRUE, FALSE);
            ENTITY::SET_ENTITY_HEADING(c.e, capVers(ou, ouEst(c.victime)));
            mainsEnLair(c.victime, c.e);
            marquer(c.e, "braquage", 2);  // aux temoins d'appeler
            if (!g.annonce) {
                g.annonce = true;
                dire("Un gang braque des passants !");
            }
        } else if (c.etat == 0 && t - c.vicT > 8000 && d > 12.f) {  // elle s'enfuit : il la poursuit et tire
            c.etat = 2, c.vicT = t;
            PED::REGISTER_TARGET(c.e, c.victime, TRUE);
            TASK::TASK_COMBAT_PED(c.e, c.victime, 0, 16, 0, 0);
        } else if (c.etat == 0 && t - c.vicT > 20000) {  // il ne l'atteint pas : une autre
            g_voles.push_back(c.victime);
            c.victime = Ped{};
        } else if (c.etat == 1 && t - c.vicT > 5000) {  // argent pris : il la laisse filer et passe a la suivante
            g.vols++;
            if (g_voles.size() > 80) g_voles.erase(g_voles.begin(), g_voles.begin() + 40);
            g_voles.push_back(c.victime);
            if (vivant(c.victime)) TASK::CLEAR_PED_TASKS(c.victime, TRUE, FALSE);
            c.victime = Ped{};
        } else if (c.etat == 2 && t - c.vicT > 25000) {
            g_voles.push_back(c.victime);
            c.victime = Ped{};
        }
    }
    if (t - g.etatT > 6000) {  // un etat dans le journal, pour le reglage
        g.etatT = t;
        int enAuto = 0, descendus = 0, cibles = 0, tiennent = 0;
        float dmin = 1e9f, dmax = 0;
        for (const Complice& c : g_complices) {
            if (!c.gang || !vivant(c.e)) continue;
            enAuto += PED::IS_PED_IN_ANY_VEHICLE(c.e, FALSE, FALSE, FALSE) != FALSE, descendus += c.descendu;
            cibles += c.victime.valid(), tiennent += c.etat == 1;
            const float d = dist(ouEst(c.e), g_ici);
            dmin = std::min(dmin, d), dmax = std::max(dmax, d);
        }
        logf("gang : %d debout, %d en voiture, %d descendus, %d avec une cible, %d en plein vol, %d recherches, de %.0f a %.0f m de vous, but a %.0f m",
             vivants, enAuto, descendus, cibles, tiennent, recherches, dmin < 1e9f ? dmin : 0.f, dmax, dist(g.but, g_ici));
    }
    // la fuite : quand il ne reste qu'un tiers de la bande face a la police, les survivants courent aux voitures
    if (g.phase == 1 && !g.fuite && recherches > 0 && vivants > 0 && vivants * 3 <= g.crees - g.partis) {
        g.fuite = true;
        radio("Les suspects prennent la fuite, v\xC3\xA9hicules en mouvement");
        dire("Le gang d\xC3\xA9" "croche et tente de fuir");
        const bool monter = essai(L"monter_en_voiture") >= 0;
        for (Complice& c : g_complices) {
            if (!c.gang || !vivant(c.e)) continue;
            c.fuit = true, c.victime = Ped{}, c.guet = false;
            for (Fautif& f : g_fautifs)
                if (f.e == c.e) f.caractere = 0, f.reveille = true;  // il ne riposte plus : il fuit
            TASK::CLEAR_PED_TASKS(c.e, TRUE, FALSE);
            if (monter && ENTITY::DOES_ENTITY_EXIST(c.v)) {
                essaiDebut(L"monter_en_voiture");
                TASK::TASK_ENTER_VEHICLE(c.e, c.v, 12000, c.conducteur ? -1 : 0, 2.f, 1);
                essaiFin(L"monter_en_voiture");
            } else {
                TASK::TASK_WANDER_STANDARD(c.e, 10.f, 10);
            }
        }
    }
    // la ligne d'alerte : ou est la bande par rapport a vous
    if (g.annonce && vivants) {
        char b[120];
        snprintf(b, sizeof(b), T("GANG : %d membres, %.0f m au %s"), vivants, dist(g.but, g_ici), versOu(g_ici, g.but));
        g_menace = b;
    }
    // la fin : plus personne, ou 4 minutes sans police aux trousses, ou assez de vols : ils se dispersent
    const bool assez = !recherches && (t - g.debut > 240000 || g.vols >= g.crees * 2);
    if (g.phase == 1 && (vivants == 0 || assez)) {
        for (Complice& c : g_complices)
            if (c.gang) c.gang = false, c.victime = Ped{};  // la regle des complices les retire une fois loin de vous
        logf("gang : fin, %d vols, %d membres encore debout", g.vols, vivants);
        if (g.annonce) radio(vivants ? "Central : la bande s'est dispers\xC3\xA9" "e" : "Central : bande neutralis\xC3\xA9" "e, fin d'alerte");
        if (cfg.avis && g.annonce) dire(vivants ? "Le gang se disperse" : "Le gang a \xC3\xA9t\xC3\xA9 neutralis\xC3\xA9");
        g.actif = false;
    }
}

// ---- suspect blesse ----------------------------------------------------------------------------------------------
// Sous 45 % de sa vie de depart, une seule fois : il rompt le combat et s'eloigne quelques secondes, puis le sort
// decide : il se rend (meme chemin que toute reddition : f.rendu, mains en l'air, embarque) ou il ressort pour un dernier
// tir, plus agressif. Pas pour le preneur d'otage pendant la scene, ni l'emeutier a mains nues, ni le forcene, ni les
// membres d'un gang, d'un convoi ou les meneurs d'emeute (leur scene decide pour eux). Rend vrai tant qu'il decroche.
bool blsSuspect(Fautif& f, Ped flic, float d, bool enAuto, ULONGLONG t) {
    if (f.blsEtat == 2) return false;
    const bool arme = f.armeVue || WEAPON::IS_PED_ARMED(f.e, 6) != FALSE;
    if (f.blsEtat == 0) {
        if (ENTITY::GET_ENTITY_HEALTH(f.e) * 100 >= f.vie0 * 45) return false;
        if (enAuto || f.voleur || !flic.valid() || d > 120.f) return false;  // au volant, ou sans agent pour le voir : plus tard
        bool scene = f.e == g_fou.e || (!arme && !strcmp(f.pourquoi, "\xC3\xA9meutier"));
        for (const Complice& c : g_complices) scene = scene || (c.e == f.e && (c.gang || c.convoi || c.emeute));
        if (scene) {
            f.blsEtat = 2;
            logf("blesse : %s touche, mais sa scene decide pour lui", nom(f.e));
            return false;
        }
        f.blsEtat = 1, f.blesse = true, f.loinT = t;
        f.blsT = t + 5000 + hasard(f.e, f.e, 61) * 30;  // cinq a huit secondes
        TASK::CLEAR_PED_TASKS(f.e, TRUE, FALSE);
        bool fuit = false;
        if (essai(L"fuir_personne") >= 0) {  // "fuis cette personne" : jamais essaye, protege ; les deux nombres sont inconnus, laisses a zero
            essaiDebut(L"fuir_personne");
            TASK::TASK_FLEE_PED(f.e, flic, 0, 0);
            essaiFin(L"fuir_personne");
            fuit = true;
        } else TASK::TASK_WANDER_STANDARD(f.e, 10.f, 10);  // sans elle, il s'eloigne simplement
        PED::SET_PED_KEEP_TASK(f.e, TRUE);
        radio("Unit\xC3\xA9 %d : suspect touch\xC3\xA9, il d\xC3\xA9" "croche", f.unite);
        logf("blesse : %s touche (vie %d sur %d), il decroche %.1f s (%s), agent a %.0f m", nom(f.e), ENTITY::GET_ENTITY_HEALTH(f.e), f.vie0,
             (f.blsT - t) / 1000.f, fuit ? "fuite" : "il s'eloigne", d);
        return true;
    }
    f.loinT = t;  // il decroche : pas encore "seme"
    if (t < f.blsT) return true;
    f.blsEtat = 2;
    PED::SET_PED_KEEP_TASK(f.e, FALSE);
    if (enAuto || f.voleur) {
        logf("blesse : %s est monte en voiture, pas d'issue", nom(f.e));
        return false;
    }
    const unsigned de = hasard(f.e, f.e, 62);
    if (de < (arme ? 50u : 70u) && essai(L"mains_en_l_air") > 0) {  // il se rend : la suite est celle de toute reddition
        f.rendu = true, f.renduT = f.mainsT = t;
        mainsEnLair(f.e, flic.valid() ? flic : f.e);
        radio("Unit\xC3\xA9 %d : le suspect se rend, on l'interpelle", f.unite);
        dire("Bless\xC3\xA9, le suspect se rend");
        for (Renfort& r : g_renforts)  // comme pour la prise d'otage : plus personne ne tire sur lui
            if (r.cible == f.id && vivant(r.e) && !r.voiture.valid()) PED::SET_PED_KEEP_TASK(r.e, FALSE), TASK::CLEAR_PED_TASKS(r.e, TRUE, FALSE), r.mode = 0, r.vu = 0;
        for (const Vu& v : g_vus)
            if (cfg.ordres && v.police && !v.notre && !estRenfort(v.e) && vivant(v.e) && PED::IS_PED_IN_COMBAT(v.e, f.e)) PED::SET_PED_KEEP_TASK(v.e, FALSE), TASK::CLEAR_PED_TASKS(v.e, TRUE, FALSE);
        logf("blesse : %s se rend (tirage %u)", nom(f.e), de);
        return true;
    }
    if (!arme) {  // sans arme et pas decide a se rendre : il continue de fuir
        f.caractere = 0;  // et il reste un fuyard : plus d'ordre de riposte au passage suivant
        if (essai(L"fuir_personne") > 0) PED::SET_PED_KEEP_TASK(f.e, TRUE);  // l'ordre de fuite du decrochage est garde
        else TASK::CLEAR_PED_TASKS(f.e, TRUE, FALSE);  // il ne faisait que s'eloigner en marchant : rendu au jeu
        logf("blesse : %s ne se rend pas, il reprend sa fuite (tirage %u)", nom(f.e), de);
        return false;
    }
    armerPourTuer(f.e, false);  // dernier tir : il avance et ne se couvre plus
    PED::SET_PED_ACCURACY(f.e, 60);
    f.caractere = 2, f.reveille = true, f.riposteT = t, f.vols = 3, f.fvTente = true;  // dernier tir : ni vol de voiture ni fuite en voiture ensuite
    f.fvTente = true, f.vols = 3;  // dernier tir : ni fuite en voiture ni vol de voiture ne viennent l'annuler
    if (flic.valid()) {
        PED::REGISTER_TARGET(f.e, flic, TRUE);
        TASK::TASK_COMBAT_PED(f.e, flic, 0, 16, 0, 0);
        PED::SET_PED_KEEP_TASK(f.e, TRUE);
    } else f.riposteT = 0;  // personne en vue : criminels() le relancera des qu'un agent approche
    radio("Unit\xC3\xA9 %d : il ressort et tire ! Attention", f.unite);
    logf("blesse : %s tente un dernier tir (tirage %u)", nom(f.e), de);
    return false;
}

// ---- tactique : une police qui proportionne sa reponse, des suspects qui raisonnent -------------------------------------
// Police : elle n'abat pas un suspect sans arme qu'elle rattrape, elle l'interpelle (mains en l'air, puis embarque dans
// une voiture) ; elle reste en voiture pour poursuivre un suspect qui roule ; elle perd un suspect qu'aucun agent n'a
// approche depuis 30 s. Suspects : le fuyard rattrape se rend ; le tireur blesse et encercle se rend une fois sur deux,
// sinon il passe a couvert ; le fuyard vole une voiture pour s'echapper ; hors de vue, il cesse de courir et se fond
// dans la foule.
void tactique(ULONGLONG t) {
    for (size_t i = g_embarques.size(); i-- > 0;) {
        const Embarque& b = g_embarques[i];
        if (!ENTITY::DOES_ENTITY_EXIST(b.e)) g_embarques.erase(g_embarques.begin() + i);
        else if ((t - b.quand > 25000 && horsVue(ouEst(b.e), 45.f, 100.f)) || t - b.quand > 150000) supprimer(b.e), g_embarques.erase(g_embarques.begin() + i);
    }
    for (size_t i = g_retires.size(); i-- > 0;) {
        Retire& r = g_retires[i];
        if (t - r.quand < 1500) continue;
        if (!ENTITY::DOES_ENTITY_EXIST(r.e) || r.essais >= 2) { g_retires.erase(g_retires.begin() + i); continue; }
        // toujours la : le jeu ne l'a pas retire. Il est mis hors d'etat de nuire, puis retire de nouveau.
        logf("suppression sans effet (essai %d), a %.0f m de vous : recommencee", r.essais + 1, dist(ouEst(r.e), g_ici));
        ENTITY::SET_ENTITY_HEALTH(r.e, 0, Entity{}, FALSE, FALSE);
        alignas(16) Entity d = r.e;
        ENTITY::DELETE_ENTITY(reinterpret_cast<Any>(&d));
        r.essais++, r.quand = t;
    }
    auto agents = [&](const Vector3& ou, float rayon) {  // les policiers a pied autour de lui
        int n = 0;
        for (const Renfort& r : g_renforts) n += !r.voiture.valid() && vivant(r.e) && dist(ouEst(r.e), ou) < rayon;
        for (const Vu& v : g_vus) n += v.police && !v.notre && !estRenfort(v.e) && dist(v.ou, ou) < rayon;
        return n;
    };
    for (size_t i = g_fautifs.size(); i-- > 0;) {
        Fautif& f = g_fautifs[i];
        if (t < f.appel || f.enquete || f.faux.valid() || !vivant(f.e)) continue;
        const Vector3 ou = ouEst(f.e);
        float d = 1e9f;
        const Ped flic = iaActif() ? iaMenace(ou, &d) : flicProche(ou, &d);
        if (!flic.valid()) d = 1e9f;
        const bool enAuto = PED::IS_PED_IN_ANY_VEHICLE(f.e, FALSE, FALSE, FALSE) != FALSE;
        if (!f.vie0) f.vie0 = std::max(1, ENTITY::GET_ENTITY_HEALTH(f.e));
        if (f.rendu) {  // interpelle : il garde les mains en l'air, puis il est embarque
            // (27/12) il se rend devant VOUS seul : 45 s pour le menotter, au lieu de repartir libre au bout de 10 s
            const ULONGLONG tenue = iaActif() && flic.valid() && flic == PLAYER::PLAYER_PED_ID() ? 45000 : 10000;
            if (t - f.mainsT > 6000 && t - f.renduT < tenue - 1000) f.mainsT = t, mainsEnLair(f.e, flic.valid() ? flic : f.e);
            if (t - f.renduT > tenue) {
                Vehicle car;
                float md = 45.f;
                for (const Voiture& c : g_voitures)
                    if (c.police && ENTITY::DOES_ENTITY_EXIST(c.v) && dist(ouEst(c.v), ou) < md) md = dist(ouEst(c.v), ou), car = c.v;
                TASK::CLEAR_PED_TASKS(f.e, TRUE, FALSE);
                if (car.valid() && essai(L"monter_en_voiture") > 0) {
                    TASK::TASK_ENTER_VEHICLE(f.e, car, 15000, 1, 1.f, 1);  // a l'arriere
                    g_embarques.push_back({f.e, t});
                    radio("Unit\xC3\xA9 %d : suspect embarqu\xC3\xA9, retour au poste", f.unite);
                } else {
                    TASK::TASK_WANDER_STANDARD(f.e, 10.f, 10);
                    if (f.garde) relacher(f.e);
                }
                if (g_arretes.size() > 60) g_arretes.erase(g_arretes.begin(), g_arretes.begin() + 30);
                g_arretes.push_back(f.e);
                finir(i, "interpelle", t);
            }
            continue;
        }
        if (iaActif() && iaMenottage(f.e)) { f.loinT = t; continue; }  // (27/12) fige sous vos menottes : ni decrochage ni riposte
        if (f.otage) { f.loinT = t; continue; }
        if (!f.engage) { f.loinT = t; continue; }
        const int vie = ENTITY::GET_ENTITY_HEALTH(f.e);
        const bool arme = WEAPON::IS_PED_ARMED(f.e, 6) != FALSE;
        if (arme) f.armeVue = true;
        // il se rend : le fuyard sans arme qu'un agent rattrape ; le tireur blesse et encercle, une fois sur deux
        const bool rattrape = false;  // retire le 19/12 a la demande : la police poursuit et tire, comme sur le joueur
        const bool acheve = false && agents(ou, 25.f) > 0;
        if ((rattrape || acheve) && essai(L"mains_en_l_air") > 0) {
            f.rendu = true, f.renduT = f.mainsT = t;
            mainsEnLair(f.e, flic.valid() ? flic : f.e);
            radio("Unit\xC3\xA9 %d : le suspect se rend, on l'interpelle", f.unite);
            dire(rattrape ? "Le suspect est rattrap\xC3\xA9 : il se rend" : "Bless\xC3\xA9 et encercl\xC3\xA9, le suspect se rend");
            logf("%s se rend (%s)", nom(f.e), rattrape ? "rattrape" : "blesse et encercle");
            continue;
        }
        if (!f.script && blsSuspect(f, flic, d, enAuto, t)) continue;  // blesse : il decroche, puis se rend ou tente un dernier tir
        // blesse : celui qui foncait se met a couvert
        // pas pendant la fuite en voiture, ni quand il court en voler une : armerPourTuer efface ses ordres et il freine (mesure du 26/12).
        // (27/12) l'IA n'emploie pas fvEtat : enAuto et voleur sont donc regardes aussi. Il se retranchera une fois a pied.
        if (!f.blesse && !f.script && arme && vie * 2 < f.vie0 && f.fvEtat != 1 && f.fvEtat != 2 && !enAuto && !f.voleur) {
            f.blesse = true;
            if (f.caractere == 2) f.caractere = 1, armerPourTuer(f.e, true), f.riposteT = 0;
            radio("Suspect touch\xC3\xA9, il se retranche");
            if (iaActif()) iaReprendre(f.e);
        }
        const bool iaV = iaVoiture();  // (27/12) l'IA vole les voitures et conduit elle-meme
        if (!iaV) fvFuite(f, t, ou, d, arme, enAuto);  // le suspect arme et serre de pres tente, une fois, de fuir en voiture
        // il vole une voiture pour s'echapper : le fuyard, ou le blesse
        if (!iaV && !f.voleur && !f.complice && !enAuto && (f.caractere == 0 || f.blesse) && d < 60.f && t - f.engage > 6000 && t - f.volT > 5000 &&
            f.vols < 3 && hasard(f.e, f.e, 21) < 60 && essai(L"voiture_la_plus_proche") >= 0 && essai(L"monter_en_voiture") > 0) {
            f.volT = t, f.vols++;
            essaiDebut(L"voiture_la_plus_proche");
            const Vehicle v = VEHICLE::GET_CLOSEST_VEHICLE(ou, 25.f, 0, 70);
            essaiFin(L"voiture_la_plus_proche");
            bool notre = false;
            for (const Voiture& c : g_voitures) notre = notre || c.v == v;
            if (v.valid() && ENTITY::DOES_ENTITY_EXIST(v) && !notre) {
                f.voleur = true, f.fuiteAuto = v;
                TASK::CLEAR_PED_TASKS(f.e, TRUE, FALSE);
                TASK::TASK_ENTER_VEHICLE(f.e, v, 10000, -1, 2.f, 1);
                PED::SET_PED_KEEP_TASK(f.e, TRUE);
                radio("Unit\xC3\xA9 %d : le suspect s'empare d'un v\xC3\xA9hicule !", f.unite);
                logf("%s vole une voiture", nom(f.e));
            }
        }
        if (iaV) {  // suivi par l'IA
        } else if (f.voleur && !f.roule && enAuto) {
            f.roule = true, f.bonus++;
            fvOrdre(f, f.fuiteAuto, t);
            radio("Suspect en fuite en v\xC3\xA9hicule, %s. Poursuite engag\xC3\xA9" "e", versOu(g_ici, ou));
            dire("Le suspect a vol\xC3\xA9 une voiture : poursuite !");
        } else if (f.voleur && f.roule && !enAuto && f.fvEtat != 1 && f.fvEtat != 2) {
            f.voleur = f.roule = false, f.volT = t;  // il est descendu : de nouveau a pied (il pouvait rester "au volant" pour toujours)
        } else if (f.voleur && !f.roule && t - f.volT > 15000) {
            f.voleur = false;  // il n'a pas reussi a monter : il pourra reessayer
        }
        // hors de vue : il cesse de courir et se fond dans la foule ; au bout de 30 s sans agent pres de lui, il est perdu
        if (d < 70.f) {
            f.loinT = t, f.cache = false;
        } else if (!iaActif() && !f.cache && !enAuto && f.caractere == 0 && t - f.loinT > 8000) {
            f.cache = true;
            TASK::CLEAR_PED_TASKS(f.e, TRUE, FALSE);
            TASK::TASK_WANDER_STANDARD(f.e, 10.f, 10);
            logf("%s se fond dans la foule", nom(f.e));
        }
        // (22/12) plus de cloture "seme" a 30 s ici : une seule regle d'evasion, le delai de recherche (balayage)
    }
}

// La voiture de patrouille du jeu ne figure pas dans la liste de ViceHook. Le mod l'apprend en regardant un policier du jeu
// assis dans sa voiture, garde le modele dans PoliceJustice.ini et s'en sert ensuite pour ses propres renforts.
void vsFicheComplete(Vehicle v, const char* quoi);
void apprendreAuto(Ped flic) {
    if (essai(L"voiture_du_policier") < 0) return;
    essaiDebut(L"voiture_du_policier");
    const Vehicle v = PED::GET_VEHICLE_PED_IS_USING(flic, FALSE);
    essaiFin(L"voiture_du_policier");
    if (!v.valid() || !ENTITY::DOES_ENTITY_EXIST(v)) return;
    const uint64_t m = modele(v);
    if (!m || m == cleVehicule("crake") || m == cleVehicule("polmav") || m == cleVehicule(FOURGON) || m == cleVehicule("brigade")) return;
    const Vector3 ouV = ouEst(v);
    for (const Voiture& c : g_voitures)  // pas une des notres (comparees par la place : le jeu donne parfois deux references)
        if (c.v == v || (ENTITY::DOES_ENTITY_EXIST(c.v) && dist(ouEst(c.v), ouV) < 4.f)) return;
    uint32_t pieces[400];
    const int n = getVehicleParts(v, pieces, 400);
    static uint64_t dernierVu;
    if (m != dernierVu) dernierVu = m, logf("voiture d'un policier du jeu vue : %016llX, %d pieces", static_cast<unsigned long long>(m), n);
    {  // (28/12) la fiche d'une VRAIE voiture de police du jeu, une fois par modele et par partie : la reference a comparer
        static std::vector<uint64_t> fiches;
        if (n > 0 && fiches.size() < 12 && std::find(fiches.begin(), fiches.end(), m) == fiches.end()) {
            fiches.push_back(m);
            char q[64];
            snprintf(q, sizeof(q), "VRAIE voiture de police %08X", static_cast<unsigned>(m & 0xFFFFFFFFu));
            vsFicheComplete(v, q);
        }
    }
    if (n <= 0) return;  // sans habillage, ce n'est pas une voiture de patrouille
    const char* connu = "absent de la liste";
    for (int g = 0; g < kVehicles.count; g++)
        for (int i = 0; i < kVehicles.groups[g].count; i++)
            if (kVehicles.groups[g].models[i].key == m) connu = kVehicles.groups[g].models[i].name;
    for (size_t k = 0; k < g_autosPolice.size(); k++) {
        if (!(g_autosPolice[k].modele == m)) continue;
        // (26/12 20:00, controle par 10 agents) reapprise seulement sur la moto ou VOUS etes, et si la liste differe de l'ancienne (un motard du
        // jeu redonnait les memes 97 pieces et la declarait "refaite")
        if (aRefaire(m) && n <= 400 && flic == PLAYER::PLAYER_PED_ID() && !(g_autosPolice[k].pieces.size() == static_cast<size_t>(n) && std::is_permutation(pieces, pieces + n, g_autosPolice[k].pieces.begin()))) {  // (26/12 soir) la moto : son habillage est repris, a la meme place du fichier
            const int ancien = static_cast<int>(g_autosPolice[k].pieces.size());
            g_autosPolice[k].pieces.assign(pieces, pieces + n);
            wchar_t b2[32], cle2[32];
            std::wstring liste2;
            for (uint32_t x : g_autosPolice[k].pieces) {
                swprintf(b2, 32, L"%08X,", x);
                liste2 += b2;
            }
            if (k == 0) swprintf(cle2, 32, L"pieces_voiture");
            else swprintf(cle2, 32, L"pieces_voiture%d", static_cast<int>(k) + 1);
            WritePrivateProfileStringW(L"police", cle2, liste2.c_str(), g_ini.c_str());
            WritePrivateProfileStringW(L"police", L"moto_reapprise", L"1", g_ini.c_str());
            g_motoARefaire = false;
            logf("moto de police REAPPRISE : %d pieces (avant : %d), de nouveau disponible", n, ancien);
        }
        return;  // deja connue
    }
    if (g_autosPolice.size() >= AUTOS_POLICE_MAX || n > 400) return;
    AutoPolice a;
    a.modele = m;
    a.pieces.assign(pieces, pieces + n);
    g_autosPolice.push_back(a);
    g_autoPolice = m, g_piecesPolice = a.pieces;
    const int rang = static_cast<int>(g_autosPolice.size());  // la premiere garde les cles d'origine, les suivantes sont numerotees
    wchar_t b[32], cle[32];
    swprintf(b, 32, L"%016llX", static_cast<unsigned long long>(m));
    if (rang == 1) swprintf(cle, 32, L"modele_voiture");
    else swprintf(cle, 32, L"modele_voiture%d", rang);
    WritePrivateProfileStringW(L"police", cle, b, g_ini.c_str());
    std::wstring liste;
    for (uint32_t x : a.pieces) {
        swprintf(b, 32, L"%08X,", x);
        liste += b;
    }
    if (rang == 1) swprintf(cle, 32, L"pieces_voiture");
    else swprintf(cle, 32, L"pieces_voiture%d", rang);
    WritePrivateProfileStringW(L"police", cle, liste.c_str(), g_ini.c_str());
    logf("voiture de police du jeu apprise : %s, %d pieces ; %d modele(s) connu(s), tires au sort", connu, n, rang);
}

// Le mod est coupe : tout ce qu'il a cree est retire, tout ce qu'il a mis en scene est relache.
void nettoyer() {
    const ULONGLONG maintenant = GetTickCount64();
    iaFermer();  // (27/12) victimes lachees, reactions et groupes rendus
    for (const Fautif& f : g_fautifs) dossierEffacer(f.e);  // (26/12 20:30) les suspects encore fiches ne gardent pas un dossier du jeu apres l'arret du mod
    if (g_emeute.actif) finEmeute(maintenant, false);
    g_emeute = Emeute{};
    for (const Fautif& f : g_fautifs)
        if (f.temoin.valid() && vivant(f.temoin)) TASK::CLEAR_PED_TASKS(f.temoin, TRUE, FALSE);
    for (const Curieux& c : g_curieux) {
        if (c.cree) supprimer(c.e);
        else if (vivant(c.e)) TASK::CLEAR_PED_TASKS(c.e, TRUE, FALSE);
    }
    for (const Complice& c : g_complices) {
        if (c.victime.valid() && vivant(c.victime) && !PED::IS_PED_A_PLAYER(c.victime)) TASK::CLEAR_PED_TASKS(c.victime, TRUE, FALSE);
        supprimer(c.e);
    }
    fvNettoyer();
    for (const Renfort& r : g_renforts) supprimer(r.e);
    for (const Equipe& q : g_equipes) supprimer(q.a), supprimer(q.b), supprimer(q.v);
    for (const Voiture& v : g_voitures) supprimer(v.v);
    for (const Corps& c : g_corps) supprimer(c.e);
    for (Object o : g_scene.objets) supprimer(o);
    for (const Fautif& f : g_fautifs)
        if (f.blsEtat == 1 && vivant(f.e)) PED::SET_PED_KEEP_TASK(f.e, FALSE), TASK::CLEAR_PED_TASKS(f.e, TRUE, FALSE);
    for (const Fautif& f : g_fautifs)
        if (f.garde && vivant(f.e)) relacher(f.e);
    g_dossierAttente.clear();
    g_fautifs.clear(), g_vus.clear(), g_curieux.clear(), g_complices.clear(), g_renforts.clear(), g_equipes.clear();
    for (const Embarque& b : g_embarques) supprimer(b.e);
    g_embarques.clear();
    rvVider();
    perimVider();
    g_voitures.clear(), g_corps.clear(), g_radio.clear(), g_menace.clear(), g_menaceVue.clear();
    if (g_fou.actif && g_fou.ancien.valid()) supprimer(g_fou.e);
    g_scene = Scene{}, g_gang = Gang{}, g_fou = Fou{};
    g_demandeGang = g_demandeEmeute = g_demandeEvt = false;
    g_911 = 0, g_secoursQuand = 0;
    g_ambTraites.clear(), g_ambReport = 0, g_ambDemandes = 0, g_ambDernier = Ped{};
    g_avis.clear(), g_avisT = 0;
    g_calmeDepuis = 0, g_calmeDit = 0, g_calmePris = false, g_fouRetour = FouRetour{};
    g_evt = Planif{}, g_arrache = Arrache{}, g_missionT = 0;
    logf("mod coupe : tout est retire");
}

bool seDefend(Ped e) {
    if (iaVictime(e)) return true;
    if (estDuGang(e) || e == g_fou.e) return false;
    if (e == g_fou.cible) return true;
    for (const Complice& c : g_complices)
        if (c.victime == e || (vivant(c.e) && PED::IS_PED_IN_COMBAT(e, c.e))) return true;
    if (g_fou.actif && g_fou.sorti && vivant(g_fou.e) && (PED::IS_PED_IN_COMBAT(e, g_fou.e) || ENTITY::HAS_ENTITY_BEEN_DAMAGED_BY_ENTITY(e, g_fou.e, TRUE, TRUE))) return true;
    for (const Fautif& f : g_fautifs)
        if (f.e != e && vivant(f.e) && (PED::IS_PED_IN_COMBAT(e, f.e) || ENTITY::HAS_ENTITY_BEEN_DAMAGED_BY_ENTITY(e, f.e, TRUE, TRUE))) return true;
    return false;
}
// Le suspect a terre, vivant mais inoffensif (21/12) : il gardait ses etoiles et son dossier. S'il reste au sol (corps
// inerte, a l'agonie ou blessure mortelle) 5 s de suite sans se relever, il est hors de combat.
bool horsDeCombat(Fautif& f, ULONGLONG t) {
    if (essai(L"a_terre") < 0 || PED::IS_PED_IN_ANY_VEHICLE(f.e, FALSE, FALSE, FALSE)) { f.terreT = 0; return false; }
    essaiDebut(L"a_terre");
    const bool sol = (PED::IS_PED_RAGDOLL(f.e) || TASK::IS_PED_IN_WRITHE(f.e) || PED::IS_PED_FATALLY_INJURED(f.e)) && !TASK::IS_PED_GETTING_UP(f.e);
    essaiFin(L"a_terre");
    if (!sol) { f.terreT = 0; return false; }
    if (!f.terreT) f.terreT = t;
    if (t - f.terreT < 5000) return false;
    logf("%s est a terre depuis 5 s sans se relever (vie %d) : hors de combat", nom(f.e), ENTITY::GET_ENTITY_HEALTH(f.e));
    if (g_aTerre.size() < 60) g_aTerre.push_back({f.e, t});
    return true;
}
// ---- missions et zones scriptees (22/12) -----------------------------------------------------------------------------
// Le jeu ne dit pas "une mission est en cours". Le mod le deduit de ce qui vous entoure : au moins deux personnages
// places par un script du jeu qui se battent contre vous (mission, vol de voiture, repaire), ou au moins quatre membres
// de gang a moins de 70 m (zone de gang). Tant que c'est le cas, et 20 s apres : plus de nouveau suspect, les affaires
// en cours sont closes, ni forcene, ni agression, ni emeute.
bool g_zoneScriptee = false;
ULONGLONG g_zoneScripteeT = 0, g_zoneCompteT = 0;
bool g_zoneScripteeVu() { return g_zoneScriptee; }
bool pcSujetEst(Ped e);
bool duMod(Ped e) {  // un personnage que le mod a cree ou pris en charge : jamais compte comme "script du jeu"
    if (estDuGang(e) || e == g_fou.e || e == g_fou.ancien || arEstGarde(e) || pcSujetEst(e)) return true;
    for (const Fautif& f : g_fautifs)
        if (f.e == e) return true;
    return false;
}
void balayage() {
    static std::vector<Ped> tous;
    std::vector<Vu> nouveaux;  // g_vus garde la liste complete precedente pendant le balayage : elle sert aux temoins
    const Ped moi = PLAYER::PLAYER_PED_ID();
    if (!cfg.actif || !moi.valid() || PED::IS_PED_DEAD_OR_DYING(moi, TRUE)) { g_vus.clear(); g_menaceVue.clear(); return; }
    const Vector3 ici = ouEst(moi);
    g_ici = ici;
    g_capMoi = capDeg(moi);
    g_capCam = g_capMoi;
    if (essai(L"cap_camera") >= 0) {  // la camera peut regarder ailleurs que le personnage
        essaiDebut(L"cap_camera");
        const Vector3 rot = CAM::GET_GAMEPLAY_CAM_ROT(2);
        essaiFin(L"cap_camera");
        if (rot.z == rot.z && std::fabs(rot.z) <= 360.f) g_capCam = rot.z;
    }
    const ULONGLONG t = GetTickCount64();
    // Vous etes recherche : la police a deja affaire a vous. Priorite des menaces : tant que vous n'avez qu'une ou deux
    // etoiles, un tireur reste poursuivi ; tout le reste est abandonne (marquer() refuse les nouveaux). Rien n'est gele :
    // renforts, bandes et voitures continuent d'etre suivis et retires.
    g_recherche = serviceEnCours() ? 0 : PLAYER::GET_PLAYER_WANTED_LEVEL(moi);  // en service, vous n'etes jamais recherche
    {  // (22/12) legitime defense, resserree apres l'analyse : une ou deux etoiles ne sont effacees que si, dans les 8
       // dernieres secondes, vous avez touche ou tenu en joue un suspect du mod, ou s'il se battait contre vous, a moins de
       // 100 m. Jamais pendant une mission, une cinematique ou une zone scriptee (les etoiles peuvent etre voulues par le jeu).
        static ULONGLONG menaceT = 0;
        static int avant = 0;
        if (g_zoneScriptee || g_mission == 1) menaceT = 0;
        else
            for (const Fautif& f : g_fautifs) {
                if (!ENTITY::DOES_ENTITY_EXIST(f.e) || dist(ouEst(f.e), g_ici) > 100.f) continue;
                if (ENTITY::HAS_ENTITY_BEEN_DAMAGED_BY_ENTITY(f.e, moi, TRUE, TRUE) || PED::IS_PED_IN_COMBAT(f.e, moi) ||
                    PLAYER::IS_PLAYER_FREE_AIMING_AT_ENTITY(PLAYER::GET_PLAYER_INDEX(), f.e)) { menaceT = t; g_menaceId = f.id; break; }
            }
        // (23/12) legitime defense A LA SOURCE (hors service) : tant qu'un suspect du mod vous menace (dans les 10 dernieres
        // secondes) et que vous n'aviez pas d'etoile, le jeu ne peut pas vous en donner (meme interdiction que l'option
        // "Never wanted" de ViceHook, reposee a chaque passage). Elle est levee 10 s apres la fin de la menace. L'effacement
        // apres coup, plus bas, reste pour l'agent qui arrive ensuite.
        {
            static bool bloque = false;
            // (23/12) Piste : ce n'est pas l'appel du mod qui vous vise, c'est le systeme de TEMOINS du jeu. Votre bagarre
            // avec le suspect est un delit pour le jeu ; ses temoins le gardent en attente, et les agents qui arrivent pour
            // le suspect vous le comptent (1 etoile, score 50, mesure le 22/12). Le journal dit quand le jeu a des temoins
            // contre vous et quand une intervention s'ouvre dans VOTRE dossier ; le blocage tient tant que ces temoins sont
            // actifs, 90 s au plus apres la derniere menace.
            static int temoinsAvant = -1, ouvertesAvant = -2;
            int temoins = 0;
            if (!serviceEnCours() && essai(L"sonde_temoins") >= 0) { essaiDebut(L"sonde_temoins"); temoins = LAW::ARE_WITNESSES_ACTIVE(moi) ? 1 : 0; essaiFin(L"sonde_temoins"); }
            int scoreM = 0, niveauM = 0;
            const int ouvertes = serviceEnCours() || !cfg.dossier ? ouvertesAvant : dossierEtat(moi, &scoreM, &niveauM);
            if (temoins != temoinsAvant || ouvertes != ouvertesAvant) {
                if (temoinsAvant >= 0) logf("votre dossier : temoins du jeu contre vous %d -> %d ; interventions ouvertes a votre nom %d -> %d ; score %d, etoiles %d ; derniere menace d'un suspect il y a %.1f s ; %d suspect(s) du mod",
                                            temoinsAvant, temoins, ouvertesAvant, ouvertes, scoreM, g_recherche, menaceT ? (t - menaceT) / 1000.f : -1.f, static_cast<int>(g_fautifs.size()));
                temoinsAvant = temoins, ouvertesAvant = ouvertes;
            }
            // (23/12, session de 01:01) MESURE : 22 s apres la menace, suspect parti a 236 m, un agent du jeu a 10 m devient
            // TEMOIN contre vous (0 -> 1), et 150 ms plus tard : 1 etoile, score 50, une intervention ouverte a votre nom,
            // sans que vous ayez touche personne. Le blocage, leve 12 s plus tot, est arrive trop tard. Il tient donc
            // maintenant tant que l'affaire du suspect qui vous a menace est ouverte, et 20 s apres (5 min au plus). Il
            // tombe si vous tirez alors qu'aucun suspect du mod n'est a moins de 80 m : ce crime-la est le votre.
            static ULONGLONG affaireFinT = 0;
            bool affaire = false;
            float presSuspect = 1e9f;
            for (const Fautif& f : g_fautifs) {
                affaire = affaire || (g_menaceId && f.id == g_menaceId);
                if (ENTITY::DOES_ENTITY_EXIST(f.e)) presSuspect = std::min(presSuspect, dist(ouEst(f.e), g_ici));
            }
            if (affaire) affaireFinT = t;
            const bool tirSeul = g_jeTire && t - g_jeTire < 3000 && presSuspect > 80.f;
            const bool menace = menaceT && !tirSeul && (t - menaceT < 10000 || (temoins && t - menaceT < 90000) || (t - menaceT < 300000 && affaireFinT && t - affaireFinT < 20000));
            const bool veut = cfg.defense && !serviceEnCours() && menace && (bloque || g_recherche == 0);
            if (serviceEnCours()) bloque = false;  // en service, l'interdiction est tenue par serviceVeille
            else if ((veut || bloque) && essai(L"sans_recherche_joueur") >= 0) {
                essaiDebut(L"sans_recherche_joueur");
                PLAYER::_SET_DISABLE_PLAYER_WANTED_LEVEL(moi, veut ? TRUE : FALSE);
                essaiFin(L"sans_recherche_joueur");
                if (veut != bloque) logf("legitime defense : recherche du jeu %s pour vous (%s)", veut ? "bloquee" : "retablie", veut ? "un suspect vous menace, ou son affaire est encore ouverte" : (tirSeul ? "vous tirez sans suspect a moins de 80 m" : "plus de menace, affaire close depuis 20 s"));
                bloque = veut;
            }
        }
        // (22/12) POURQUOI recevez-vous des etoiles ? Tant que vous n'en avez pas, votre dossier est copie une fois par seconde ;
        // a la premiere etoile, ce qui y a change est ecrit au journal, avec les personnes que vous avez touchees autour.
        static std::vector<uint8_t> dossierAvant(52448), dossierApres(52448);
        static bool dossierPris = false;
        static ULONGLONG dossierT = 0;
        if (g_recherche == 0 && avant == 0 && t - dossierT >= 1000 && cfg.dossier) {
            dossierT = t;
            const uint8_t* dm = dossierDe(moi, false);
            dossierPris = dm && lire(dm, dossierAvant.data(), dossierAvant.size());
        }
        if (g_recherche > avant && avant == 0) {
            int touches = 0;
            for (const Vu& v : g_vus) {
                if (touches >= 8 || !ENTITY::DOES_ENTITY_EXIST(v.e) || dist(v.ou, g_ici) > 80.f || !ENTITY::HAS_ENTITY_BEEN_DAMAGED_BY_ENTITY(v.e, moi, TRUE, TRUE)) continue;
                bool fiche = false;
                for (const Fautif& f : g_fautifs) fiche = fiche || f.e == v.e;
                touches++;
                logf("vos etoiles : vous avez touche %s a %.0f m (%s%s%s%s%s, vie %d)", nom(v.e), dist(v.ou, g_ici), v.police ? "POLICIER " : "", duMod(v.e) ? "cree par le mod " : "", fiche ? "suspect en cours " : "",
                     v.script ? "personnage de mission " : "", vivant(v.e) ? "vivant" : "MORT", ENTITY::GET_ENTITY_HEALTH(v.e));
            }
            const bool auto_ = PED::IS_PED_IN_ANY_VEHICLE(moi, FALSE, FALSE, FALSE) != FALSE;
            logf("vos etoiles : %d personne(s) touchee(s) par vous a moins de 80 m ; vous etes %s%s ; emeute du mod %s ; ambulance ou curieux du mod : %d",
                 touches, auto_ ? "en voiture" : "a pied", auto_ && ENTITY::GET_ENTITY_SPEED(moi) > 3.f ? " (en mouvement)" : "", g_emeute.actif ? "en cours" : "non", static_cast<int>(g_curieux.size()));
            const uint8_t* dm = dossierDe(moi, false);
            if (dossierPris && dm && lire(dm, dossierApres.data(), dossierApres.size())) {
                char b[900];
                int len = 0, n = 0, total = 0;
                for (size_t o = 0; o + 4 <= dossierApres.size(); o += 4) {
                    uint32_t x, y;
                    std::memcpy(&x, &dossierAvant[o], 4), std::memcpy(&y, &dossierApres[o], 4);
                    if (x == y) continue;
                    total++;
                    if (n < 44 && len < 860) n++, len += snprintf(b + len, sizeof(b) - static_cast<size_t>(len), " +%04X:%X>%X", static_cast<unsigned>(o), x, y);
                }
                logf("vos etoiles : %d valeur(s) changee(s) dans votre dossier depuis la seconde d'avant :%s", total, len ? b : " aucune");
            }
        }
        if (g_recherche > avant) {  // (22/12) chaque etoile que VOUS recevez est notee avec ce qui se passait autour
            float dp = -1.f, ds = 1e9f;
            flicProche(g_ici, &dp);
            const Fautif* pres = nullptr;
            for (const Fautif& f : g_fautifs)
                if (ENTITY::DOES_ENTITY_EXIST(f.e) && dist(ouEst(f.e), g_ici) < ds) ds = dist(ouEst(f.e), g_ici), pres = &f;
            unsigned type = 0;
            if (essai(L"sonde_type") >= 0) { essaiDebut(L"sonde_type"); type = static_cast<unsigned>(LAW::_GET_CRIME_DISPATCH_TYPE_FOR_PLAYER(moi, 0, FALSE)); essaiFin(L"sonde_type"); }
            logf("vos etoiles : %d -> %d (score du jeu %d, type %08X) ; policier le plus proche a %.0f m ; suspect du mod le plus proche : %s a %.0f m (%d etoile(s) du jeu) ; derniere altercation avec un suspect il y a %.0f s ; %d suspect(s) en cours",
                 avant, g_recherche, LAW::GET_WANTED_SCORE(moi), type, dp, pres ? nom(pres->e) : "aucun", pres ? ds : -1.f, pres ? pres->jeu : 0, menaceT ? (t - menaceT) / 1000.f : -1.f, static_cast<int>(g_fautifs.size()));
        }
        // (22/12) une seule etoile recue dans les 45 s qui suivent une altercation avec un suspect du mod est aussi effacee :
        // c'est la police du jeu qui arrive apres coup et vous compte la bagarre. Deux etoiles : toujours 8 s.
        if (cfg.defense && g_recherche >= 1 && g_recherche <= 2 && avant == 0 && menaceT && t - menaceT < (g_recherche == 1 ? 45000u : 8000u)) {
            PLAYER::CLEAR_PLAYER_WANTED_LEVEL(moi);
            logf("legitime defense : %d etoile(s) contre vous effacee(s), vous faisiez face a un suspect il y a %.1f s", g_recherche, (t - menaceT) / 1000.f);
            g_recherche = 0;
        }
        avant = g_recherche;
    }
    // (26/12 20:30) demande du joueur : "mes etoiles ne doivent pas fermer les affaires en cours". Avant, des votre premiere
    // etoile, tout suspect non tireur etait clos et ses etoiles effacees (18:32:40, suspect a 241 m). Les affaires ouvertes
    // continuent maintenant quel que soit votre niveau de recherche : la police est appelee au nom du suspect, jamais au
    // votre. Seule l'ouverture d'une NOUVELLE affaire reste filtree par marquer() pendant que vous etes recherche.
    {
        static int ditR = 0;
        if (g_recherche != ditR) {
            if (g_recherche > 0 && !g_fautifs.empty()) logf("vous avez %d etoile(s) : les %d affaire(s) en cours continuent", g_recherche, static_cast<int>(g_fautifs.size()));
            ditR = g_recherche;
        }
    }
    if (g_demandeGang) {
        g_demandeGang = false;
        if (evtGrosEnCours()) dire("Un événement est déjà en cours");
        else lancerFou(t, true);
    }
    pietons(moi, tous);
    for (Ped e : tous) {  // les morts : chacun compte une fois, pour le suspect qui l'a touche
        if (e == moi || !ENTITY::DOES_ENTITY_EXIST(e) || vivant(e) || !PED::IS_PED_HUMAN(e)) continue;
        bool connu = false;
        for (const Mort& m : g_morts) connu = connu || m.e == e;
        if (!connu && g_morts.size() < 300) g_morts.push_back({e, t, false});
    }
    // (26/12 nuit, demande du joueur : "parfois le criminel tape des gens ou vole une voiture, il faudrait lui attribuer une
    // etoile de plus") Toutes les 2 s, pour chaque suspect recherche : +1 etoile la premiere fois qu'il frappe quelqu'un
    // d'AUTRE que sa premiere victime (celui signale pour bagarre ou agression en a deja une), +1 etoile la premiere fois
    // qu'il est au volant d'une voiture volee. Deux etoiles au plus ; les meurtres gardent leur etoile chacun.
    if (static ULONGLONG delitsT = 0; t - delitsT >= 2000) {
        delitsT = t;
        for (Fautif& f : g_fautifs) {
            if (!ENTITY::DOES_ENTITY_EXIST(f.e) || !vivant(f.e) || paisible(f) || f.rendu || t < f.appel) continue;
            if (!f.volCompte && (f.voleur || f.fvEtat == 2) && PED::IS_PED_IN_ANY_VEHICLE(f.e, FALSE, FALSE, FALSE)) {
                f.volCompte = true, f.delits++;
                logf("delit : %s a vole une voiture : +1 etoile (%d)", nom(f.e), std::min(cfg.maxi, etoilesSelonCrime(f)));
            }
            if (f.coupsComptes) continue;
            const Vector3 ou = ouEst(f.e);
            for (Ped e : tous) {
                if (e == moi || e == f.e || !ENTITY::DOES_ENTITY_EXIST(e) || !vivant(e) || !PED::IS_PED_HUMAN(e) || dist(ouEst(e), ou) > 30.f) continue;
                if (std::find(f.frappes.begin(), f.frappes.end(), e) != f.frappes.end()) continue;
                bool autre = false;
                for (const Fautif& g : g_fautifs) autre = autre || g.e == e;  // deux suspects qui se battent : pas une victime
                autre = autre || (iaActif() && iaEstCriminel(e));  // un innocent que vous controlez compte comme les autres
                if (autre || !ENTITY::HAS_ENTITY_BEEN_DAMAGED_BY_ENTITY(e, f.e, TRUE, TRUE)) continue;
                f.frappes.push_back(e);
                const bool agresseur = dejaAgresseur(f);
                if (f.frappes.size() >= (agresseur ? 2u : 1u)) {
                    f.coupsComptes = true, f.delits++;
                    logf("delit : %s a frappe %s (%d personne(s) en tout) : +1 etoile (%d)", nom(f.e), nom(e), static_cast<int>(f.frappes.size()), std::min(cfg.maxi, etoilesSelonCrime(f)));
                    break;
                }
            }
        }
    }
    for (size_t i = g_morts.size(); i-- > 0;) {
        Mort& m = g_morts[i];
        if (!ENTITY::DOES_ENTITY_EXIST(m.e)) { g_morts.erase(g_morts.begin() + i); continue; }
        if (m.compte || t - m.vu > 20000) continue;  // le tueur peut n'etre signale que quelques secondes apres
        bool suspect = estDuGang(m.e) || (iaActif() && iaEstCriminel(m.e));
        for (const Fautif& g : g_fautifs) suspect = suspect || g.e == m.e;
        for (const Retire& r : g_retires) suspect = suspect || r.e == m.e;  // ni un personnage que le mod vient de retirer
        if (suspect) { m.compte = true; continue; }
        Entity tueur{};  // (22/12) le vrai tueur, donne par le jeu : une balle de la police ou la votre ne compte plus pour le suspect
        if (essai(L"pc_tueur") >= 0) {
            essaiDebut(L"pc_tueur");
            tueur = PED::GET_PED_SOURCE_OF_DEATH(m.e);
            essaiFin(L"pc_tueur");
        }
        for (Fautif& f : g_fautifs) {
            if (f.e == m.e || !ENTITY::HAS_ENTITY_BEEN_DAMAGED_BY_ENTITY(m.e, f.e, TRUE, TRUE)) continue;
            if (tueur.valid() && !(tueur == f.e)) continue;
            m.compte = true, f.meurtres++;
            if (policier(m.e)) f.flicsTues++;
            logf("meurtre : %s a tue %s (%d en tout dont %d policier(s), %d etoile(s))", nom(f.e), nom(m.e), f.meurtres, f.flicsTues, std::min(cfg.maxi, etoilesSelonCrime(f)));
            break;
        }
    }
    // (26/12 soir) CAUSE trouvee au journal de 18:01 : la liste des pietons du jeu ne contient pas les personnages ASSIS
    // dans une voiture un peu loin. Un policier arrive en voiture a 40 m du suspect n'existait donc pas pour le mod :
    // "0 policier a 80 m", pas de position signalee pour lui, pas de sommation ni d'ordre. Tant qu'il y a un suspect, les
    // policiers assis dans une voiture a portee sont ajoutes par un releve complet, refait toutes les 2 s.
    if (!g_fautifs.empty()) policiersDuMonde(t);  // fait avancer le releve etale, a chaque passage
    if (!g_fautifs.empty() && essai(L"police_assise") >= 0) {
        static std::vector<Ped> assis;
        static ULONGLONG assisT = 0;
        if (t - assisT >= 1000) {
            assisT = t;
            assis.clear();
            for (Ped e : policiersDuMonde(t))
                if (!(e == moi) && ENTITY::DOES_ENTITY_EXIST(e) && PED::IS_PED_IN_ANY_VEHICLE(e, FALSE, FALSE, FALSE) && dist(ouEst(e), ici) <= RAYON_SCAN) assis.push_back(e);
            static size_t dit = 999;
            if (assis.size() != dit) dit = assis.size(), logf("police assise : %zu policier(s) en voiture a moins de %.0f m de vous ajoutes aux personnages regardes", assis.size(), RAYON_SCAN);
        }
        for (Ped e : assis)
            if (ENTITY::DOES_ENTITY_EXIST(e) && std::find(tous.begin(), tous.end(), e) == tous.end()) tous.push_back(e);
    }
    const bool compter = t - g_zoneCompteT >= 1000;  // (27/12) meme sans la pause : le planificateur a besoin de savoir qu'une mission tourne
    int nHostiles = 0, nGang = 0;
    for (Ped e : tous) {
        if (e == moi || serviceEstMoi(e) || !PED::IS_PED_HUMAN(e) || !vivant(e) || PED::IS_PED_A_PLAYER(e)) continue;
        Vu v;
        v.e = e, v.ou = ouEst(e);
        if (dist(v.ou, ici) > RAYON_SCAN) continue;
        v.police = policier(e);
        v.notre = v.police && pcEstNotre(e);
        v.script = !v.police && ENTITY::IS_ENTITY_A_MISSION_ENTITY(e) && !duMod(e);
        if (compter && !v.police && dist(v.ou, ici) < 90.f && !duMod(e)) {
            if (ENTITY::IS_ENTITY_A_MISSION_ENTITY(e) && PED::IS_PED_IN_COMBAT(e, moi)) nHostiles++;
            const char* m = nom(e);
            if (m && m[0] == 'g' && m[1] == '_' && dist(v.ou, ici) < 70.f) nGang++;
        }
        if (!cfg.lampes && sombre() && (v.police || WEAPON::IS_PED_ARMED(e, 6))) eteindreLampe(e);
        if (v.police && g_autosPolice.size() < AUTOS_POLICE_MAX && t - g_autoPoliceT > 1500 && !estRenfort(e) && !estEquipe(e) && PED::IS_PED_IN_ANY_VEHICLE(e, FALSE, FALSE, FALSE))
            g_autoPoliceT = t, apprendreAuto(e);
        bool suspect = false;
        for (const Fautif& g : g_fautifs) suspect = suspect || (g.e == e && g.garde);
        // (22/12) les fusillades scriptees de rue : un personnage place par un script du jeu, arme, qui ne s'en prend pas a
        // vous, est regarde comme un passant. Jamais dans une mission ou une zone scriptee.
        const bool deRue = cfg.fusillades && !g_zoneScriptee && !v.police && ENTITY::IS_ENTITY_A_MISSION_ENTITY(e) && WEAPON::IS_PED_ARMED(e, 6) && !PED::IS_PED_IN_COMBAT(e, moi) &&
                           !arEstGarde(e) && !pcSujetEst(e);
        if (!v.police && (cfg.mission || suspect || estDuGang(e) || e == g_fou.e || deRue || !ENTITY::IS_ENTITY_A_MISSION_ENTITY(e))) {
            v.arme = WEAPON::IS_PED_ARMED(e, 6) != FALSE;  // armes a feu et explosifs
            const bool parVous = ENTITY::HAS_ENTITY_BEEN_DAMAGED_BY_ENTITY(e, moi, TRUE, TRUE) != FALSE;
            if ((v.arme || cfg.mains) && !parVous && PED::IS_PED_IN_COMBAT(e, moi)) {
                marquer(e, "vous attaque", v.arme ? 2 : 1);
            } else if (cfg.pnj && v.arme && !parVous && PED::IS_PED_IN_COMBAT(e, Entity{}) && !seDefend(e)) {
                bool seul = true;  // pres d'un criminel deja connu, sans tirer, c'est sans doute sa victime
                for (const Fautif& g : g_fautifs)
                    if (g.e != e && dist(ouEst(g.e), v.ou) < 40.f) { seul = false; break; }
                if (seul) marquer(e, "attaque quelqu'un", 2);
            } else if (cfg.pnj && cfg.mains && cfg.ville && !v.arme && !parVous && PED::IS_PED_IN_COMBAT(e, Entity{})) {
                bool seul = true;  // une bagarre entre passants : un seul des deux est signale
                for (const Fautif& g : g_fautifs)
                    if (g.e != e && dist(ouEst(g.e), v.ou) < 40.f) { seul = false; break; }
                if (seul) marquer(e, "bagarre", 1);
            }
        }
        nouveaux.push_back(v);
    }
    if (compter) {
        g_zoneCompteT = t;
        // (22/12) cinematique ou ecran noir : le systeme se met en pause aussi. La camera de jeu n'est crue que si elle a
        // deja ete vue en marche dans cette session (une lecture toujours fausse couperait le mod pour de bon).
        bool cine = false;
        if (essai(L"pc_cinematique") >= 0) {
            static bool vueVraie = false;
            essaiDebut(L"pc_cinematique");
            const bool jeu = CAM::IS_GAMEPLAY_CAM_RENDERING() != FALSE;
            const bool noir = CAM::IS_SCREEN_FADED_OUT() != FALSE || CAM::IS_SCREEN_FADING_OUT() != FALSE;
            essaiFin(L"pc_cinematique");
            if (jeu) vueVraie = true;
            cine = noir || (vueVraie && !jeu);
            static bool dit = false;
            if (cine != dit) dit = cine, logf("cinematique : %s (camera de jeu %d, ecran noir %d)", cine ? "debut" : "fin", jeu ? 1 : 0, noir ? 1 : 0);
        }
        // (22/12) le vrai signal de mission : le deroulement de l'histoire du jeu, lu par ViceHook (retenu = mission en
        // cours). La lecture peut etre lente : elle est chronometree, espacee de 50 fois sa duree (5 s au moins), et
        // quand elle depasse 30 ms elle n'est faite que sur un indice (objectif a l'ecran, personnage de script contre
        // vous, cinematique, mission deja en cours).
        bool objectif = false;
        const bool enService = serviceEnCours();  // (23/12) policier en service : ni mission ni zone de gang ne coupent le mod
        // (22/12, apres la session de 22:21) la lecture de l'objectif a l'ecran est retiree : ViceHook ne la trouve pas dans
        // cette version du jeu (un refus par seconde au journal), elle ne servait donc a rien.
        {
            static ULONGLONG fluxT = 0;
            static double fluxMs = 0.0;
            static int ditDuree = 0;
            // (22/12) la lecture prend 115 a 130 ms ici (mesure) : c'est une saccade. Elle n'est donc faite qu'une fois au
            // depart, puis seulement sur un indice (personnage de script contre vous, cinematique) au plus toutes les 10 s,
            // et toutes les 15 s pendant une mission pour en voir la fin.
            const bool indice = nHostiles >= 1 || cine;
            static bool ditService = false;
            if (cfg.horsScripte && enService != ditService) ditService = enService, logf("mission : %s", enService ? "en service : missions, gangs et zones scriptees ne mettent plus le mod en pause (seule une cinematique le fait), l'histoire n'est plus lue" : "service fini : la pause en mission et en zone scriptee reprend");
            const ULONGLONG ecart = g_mission == 1 ? 15000 : 10000;
            // (22/12, apres les plantages de 22:22 et 22:28) getFlowState fait EXECUTER du script du jeu par ViceHook. Les deux
            // plantages sont dans le jeu, sur une liste d'objets de script dont un pointeur etait marque (0x40...), et c'est
            // le seul appel nouveau qui touche au script du jeu. REMISE le 22/12 a 22:50 : le plantage est revenu sans elle (22:42), elle n'y etait donc pour rien. lecture_histoire=0 pour la couper ; avant :
            // remettre. Sans elle, g_mission reste a -1 (inconnu) : la pause tient aux cinematiques et aux personnages de script.
            static int lireHistoire = -1;
            if (lireHistoire < 0) lireHistoire = GetPrivateProfileIntW(L"police", L"lecture_histoire", 1, g_ini.c_str()) ? 1 : 0, logf("mission : lecture de l'histoire du jeu %s", lireHistoire ? "en marche (lecture_histoire=1)" : "coupee");
            if (cfg.horsScripte && lireHistoire && !enService && essai(L"pc_mission") >= 0 && gameStoryKnown() && (g_mission < 0 || g_mission == 1 || indice) && (!fluxT || t - fluxT >= ecart)) {
                fluxT = t;
                LARGE_INTEGER a, b, hz;
                QueryPerformanceCounter(&a);
                VhFlow fl{};
                essaiDebut(L"pc_mission");
                const BOOL lu = getFlowState(&fl);
                essaiFin(L"pc_mission");
                QueryPerformanceCounter(&b), QueryPerformanceFrequency(&hz);
                fluxMs = 1000.0 * static_cast<double>(b.QuadPart - a.QuadPart) / static_cast<double>(hz.QuadPart);
                if (ditDuree < 3 || fluxMs > 30.0) ditDuree++, logf("mission : lecture de l'histoire en %.1f ms (lue %d, en marche %d, avance %d, saut %d)", fluxMs, lu ? 1 : 0, fl.running ? 1 : 0, fl.ticking ? 1 : 0, fl.busy ? 1 : 0);
                if (lu && fl.running && !fl.busy) {
                    const int m = fl.ticking ? 0 : 1;
                    if (m != g_mission) logf("mission : %s", m ? "une mission commence" : (g_mission < 0 ? "aucune mission en cours" : "la mission est finie"));
                    g_mission = m;
                }
            }
        }
        if (cfg.horsScripte && (cine || (!enService && (nHostiles >= 2 || nGang >= 4 || g_mission == 1 || (g_mission < 0 && objectif))))) g_zoneScripteeT = t;
        if (cine || nHostiles >= 2 || (cfg.horsScripte && g_mission == 1)) g_missionT = t;  // le planificateur seul en tient compte
        const bool zone = cfg.horsScripte && g_zoneScripteeT && t - g_zoneScripteeT < (enService ? 3000u : 20000u);
        if (zone != g_zoneScriptee) logf("zone scriptee : %s (%d personnage(s) de script contre vous, %d membre(s) de gang autour)", zone ? "le systeme se met en pause" : "le systeme reprend", nHostiles, nGang), logf("zone scriptee : mission %d, cinematique %d, objectif %d", g_mission, cine ? 1 : 0, objectif ? 1 : 0);
        if (g_zoneScriptee && !zone) {  // la pause finit : rien ne part dans la minute qui suit (ni forcene, ni agression, ni emeute)
            if (g_evt.apres < t + 60000) g_evt.apres = t + 60000;
        }
        g_zoneScriptee = zone;
    } else if (!cfg.horsScripte) g_zoneScriptee = false;
    g_vus.swap(nouveaux);
    avisVeille(t);
    for (size_t i = g_fautifs.size(); i-- > 0;) {
        const Fautif& f = g_fautifs[i];
        if (vivant(f.e)) g_fautifs[i].vuOu = ouEst(f.e), g_fautifs[i].primeEtoiles = std::max(f.primeEtoiles, f.jeu >= 1 ? f.jeu : f.niveau);
        if (!ENTITY::DOES_ENTITY_EXIST(f.e)) finir(i, "suspect disparu", t);
        else if (!vivant(f.e)) finir(i, "suspect a terre", t);
        else if (horsDeCombat(g_fautifs[i], t)) finir(i, "suspect a terre", t);  // vivant mais a terre et inoffensif : l'affaire est finie, son dossier est efface
        else if (t > f.fin && t - f.debut < 900000 && ((f.engage && t - f.loinT < 30000) || PED::IS_PED_IN_COMBAT(f.e, Entity{}))) g_fautifs[i].fin = t + 60000;  // encore au contact : une minute de plus, 15 min au plus
        else if (t > f.fin) finir(i, "5 minutes ecoulees", t);
        else if (dist(ouEst(f.e), ici) > PERDU) finir(i, "perdu de vue", t);
        else if (g_zoneScriptee && !f.otage) finir(i, "zone scriptee", t);
        // (22/12) le delai part de l'arrivee probable de la police (45 s apres l'appel) ou du dernier reperage, et ne joue
        // pas pour un suspect a plus de 110 m de vous : la-bas le mod ne voit pas les agents qui le poursuivent
        else if (cfg.delaiRecherche && t >= f.appel && !paisible(f) && !f.complice && !f.otage && !PED::IS_PED_IN_COMBAT(f.e, Entity{}) && dist(ouEst(f.e), ici) <= 110.f &&
                 t > std::max(f.appel + 45000, f.repereT) && t - std::max(f.appel + 45000, f.repereT) > static_cast<ULONGLONG>(cfg.delaiRecherche) * 1000) {
            dire("Le suspect s'est \xC3\xA9" "chapp\xC3\xA9");
            finir(i, "echappe", t);  // (22/12) en recherche (etoiles vides) depuis plus d'une minute
        }
    }
    g_menace.clear();
    ville(t);
    if (iaActif()) iaTick(t);
    else iaFermer(), cerveau(t);  // [police] ia_criminels=0 : l'ancien cerveau
    criminels(t);
    tactique(t);
    perimSuivre(t);
    gang(t);
    evenements(t);
    if (g_menace.empty()) {  // sans gang : l'incident actif le plus proche de vous
        float md = 150.f;
        for (const Fautif& f : g_fautifs) {
            if (t < f.appel || paisible(f) || !vivant(f.e)) continue;
            const Vector3 ou = ouEst(f.e);
            const float d = dist(ou, ici);
            if (d >= md) continue;
            md = d;
            char b[120];
            snprintf(b, sizeof(b), T("%s à %.0f m, %s"), nature(f.grade, f.pourquoi), d, versOu(ici, ou));
            g_menace = b;
        }
    }
    g_menaceVue = g_menace;
    renforcer(t, ici);
    rvMaj(t);
    tirForce(t);
    g_ordresAgents.erase(std::remove_if(g_ordresAgents.begin(), g_ordresAgents.end(), [](const OrdreAgent& o) { return !vivant(o.agent); }), g_ordresAgents.end());
    for (Fautif& f : g_fautifs) {  // l'ordre aux policiers deja sur place : examen toutes les secondes, agent par agent
        if (t < f.appel) continue;
        if (paisible(f)) { ordresLacher(f.e); continue; }  // rendu, otage, enquete : plus personne ne tire sur ordre du mod
        if (f.ordre && t - f.ordre < 1000) continue;
        f.ordre = t;
        const Vector3 ou = ouEst(f.e);
        const bool roule = PED::IS_PED_IN_ANY_VEHICLE(f.e, FALSE, FALSE, FALSE) != FALSE;
        const bool somme = delaiSommation(f) != 0;
        if (somme && !f.somT)
            for (const Vu& v : g_vus)
                if (v.police && !v.notre && !estRenfort(v.e) && !estEquipe(v.e) && dist(v.ou, ou) < 30.f) { sommer(f, t); break; }
        const bool retenir = enSommation(f, t);
        int pres = 0, combat = 0, ordres = 0, sorties = 0, assisN = 0, routes = 0;
        for (const Vu& v : g_vus) {
            if (!v.police || v.notre || estRenfort(v.e) || estEquipe(v.e) || dist(v.ou, ou) > 60.f || !vivant(v.e)) continue;
            pres++;
            OrdreAgent& o = ordreDe(v.e);
            if (PED::IS_PED_IN_COMBAT(v.e, f.e)) { combat++, o.inactT = 0, o.sortieT = 0, o.essais = 0; continue; }
            if (PED::IS_PED_IN_COMBAT(v.e, Entity{})) { o.inactT = 0; continue; }  // occupe par un autre : on le laisse
            if (o.ordreT && !(o.suspect == f.e) && t - o.ordreT < 15000) continue;  // il vient d'etre envoye contre un autre suspect
            if (!o.inactT) o.inactT = t;
            if (retenir || (!cfg.ordres && t - o.inactT < 3000)) continue;  // le jeu a 3 s pour agir seul
            const bool assis = PED::IS_PED_IN_ANY_VEHICLE(v.e, FALSE, FALSE, FALSE) != FALSE;
            const Vehicle auto_ = assis ? PED::GET_VEHICLE_PED_IS_USING(v.e, FALSE) : Vehicle{};
            const bool arretee = assis && auto_.valid() && ENTITY::DOES_ENTITY_EXIST(auto_) && VEHICLE::IS_VEHICLE_STOPPED(auto_) != FALSE;
            assisN += assis;
            bool enRoute = false;  // envoye par patrouilleProche, pas encore arrive : il recoit son ordre a 45 m
            for (const Envoi& e : g_envois) enRoute = enRoute || (e.agent == v.e && !e.arriveT);
            if (enRoute && assis && !arretee) continue;
            // (26/12 21:30) journal de 20:33:31 : l'ordre de combat donne a un conducteur dont la voiture ROULAIT encore, a 45 m,
            // l'a fait ramper 30 s a moins de 10 km/h en s'eloignant du suspect (45 -> 83 m). Au volant d'une voiture qui
            // roule, a plus de 25 m : le conducteur recoit la route vers le suspect (au plus toutes les 8 s), ses passagers
            // rien ; l'ordre de combat vient a l'arret ou a 25 m.
            // (26/12 nuit) Tout policier du jeu a moins de 60 m d'un suspect recevait, au volant, une route "va a sa position"
            // toutes les 8 s (la voiture lache sa conduite, freine, repart, et s'arrete a une position perimee si le
            // suspect roule), puis un ordre de combat a 25 m. Au volant d'une voiture qui ROULE, le mod ne donne plus
            // rien : c'est le jeu qui conduit. L'ordre de combat ne vient qu'a pied ou voiture arretee.
            if (assis && !arretee) continue;
            const bool deja = o.ordreT && o.suspect == f.e;
            if (deja && assis) {
                if (o.sortieT && t - o.sortieT < 8000) continue;  // il descend : un ordre de combat annulerait sa descente
                if (arretee && !roule && !o.sortieT && t - o.ordreT >= 4000) {  // secours : toujours assis 4 s apres l'ordre, voiture a l'arret
                    TASK::TASK_LEAVE_VEHICLE(v.e, auto_, 0, Entity{}, 0, 0);
                    o.sortieT = t, sorties++;
                    continue;
                }
            }
            const bool descendu = deja && o.sortieT && !assis;  // sorti de voiture : le combat est redonne tout de suite
            if (deja && !descendu && t - o.ordreT < RELANCE * static_cast<ULONGLONG>(std::clamp(o.essais, 1, 3))) continue;  // relances a 8, 16 puis 24 s
            if (!deja) o.essais = 0;
            PED::REGISTER_TARGET(v.e, f.e, TRUE);
            TASK::TASK_COMBAT_PED(v.e, f.e, 0, 16, 0, 0);
            o.suspect = f.e, o.ordreT = t, o.sortieT = 0, o.essais++, ordres++;
        }
        if (ordres || sorties || routes) logf("ordre : %s (%s) : %d agent(s) a moins de 60 m, %d deja au combat, %d assis ; ordre de combat a %d, descente de voiture a %d, route vers lui a %d conducteur(s)", nom(f.e), f.pourquoi, pres, combat, assisN, ordres, sorties, routes);
        if ((combat || ordres) && !f.intervDit) {
            f.intervDit = true;
            if (cfg.avis) dire("La police intervient");
        }
    }
}

// ---- menu en jeu -----------------------------------------------------------------------------------------------
// F5, ou L1 + R1 + croix directionnelle bas : ouvre et ferme. Haut / bas : choisir. Gauche / droite, Entree ou croix :
// changer. Echap ou rond : fermer. Chaque changement est ecrit dans PoliceJustice.ini et vaut tout de suite.
// ---- SERVICE DE POLICE (mod Police Patrouille, 21/12) ------------------------------------------------------------------
// Vous prenez les commandes d'un policier. Le jeu ne sait pas changer le modele du joueur (SET_PLAYER_MODEL ne fait rien
// dans cette version) : comme ViceHook, le mod cree un agent, vous fait passer dedans (CHANGE_PLAYER_PED, la fonction du
// changement de personnage du jeu) et met votre personnage de cote, cache et protege. En fin de service il est remis ou
// vous etes et l'agent est retire. Tant que vous etes l'agent : la police vous ignore, le niveau de recherche maximal est
// 0, et les sauvegardes automatiques du jeu sont retenues (elles enregistreraient l'agent a votre place).
struct Service { bool actif = false; Ped moi{}, agent{}; ULONGLONG debut = 0; int maxAvant = 6; } g_service;
volatile bool g_demandeService = false;
bool serviceEstMoi(Ped e) { return g_service.actif && e == g_service.moi; }
bool serviceEnCours() { return g_service.actif; }
bool g_roue = false;
int g_roueChoix = 0;
struct Profil { int services = 0, amendes = 0, argent = 0, arrets = 0, xp = 0, tues = 0; } g_profil;
// ---- la carriere (28/12, demande du joueur) -----------------------------------------------------------------------------
// "Les grades donnent un % en plus sur l'argent (commencer moins haut que maintenant et augmenter au fil des grades), des
// Zombix de plus en plus jusqu'a 5, une armurerie dont les armes s'ouvrent grade par grade ; que l'XP ne soit pas trop
// facile." Huit grades. L'experience : 10 par amende encaissee, 60 par arrestation, 15/30/60/100/150/200 par criminel
// neutralise selon ses etoiles (une arrestation rapporte plus qu'un tir sur un petit delinquant). La paie est la part
// des amendes et des primes qui vous revient. Une partie deja commencee part avec 60 XP par arrestation et 10 par
// amende deja au profil. Tout est dans PolicePatrouille.ini, [policier].
#include "pp_armurerie.h"
const int CAR_NB = 8;
const char* const CAR_GRADES[CAR_NB] = {"Recrue", "Agent", "Agent de 1re classe", "Brigadier", "Sergent", "Lieutenant", "Capitaine", "Commandant"};
const int CAR_SEUILS[CAR_NB] = {0, 400, 1200, 3000, 6500, 12000, 20000, 32000};
const int CAR_PAIE[CAR_NB] = {50, 60, 75, 90, 100, 115, 130, 150};  // % des amendes et des primes
const int CAR_ZOMBIX[CAR_NB] = {1, 1, 2, 2, 3, 3, 4, 5};
const int CAR_XP_AMENDE = 10, CAR_XP_ARRET = 60;
// (28/12) la vie : celle du jeu a la base, puis un supplement par grade. Le gilet pare-balles (leger des Brigadier, lourd
// des Capitaine) est un supplement de vie : ViceHook n'expose aucune fonction d'armure.
const int CAR_VIE[CAR_NB] = {100, 105, 110, 115, 120, 130, 140, 150};
const int CAR_GILET[CAR_NB] = {0, 0, 0, 25, 25, 25, 50, 50};
int carVie(int grade) { return CAR_VIE[grade] + CAR_GILET[grade]; }
const int CAR_XP_TUE[7] = {0, 15, 30, 60, 100, 150, 200};
const int CAR_PRIME_TUE[7] = {0, 50, 150, 500, 1000, 1500, 2000};  // la prime d'un criminel neutralise, par etoile (avant la paie)
int carGradeDe(int xp) {
    int g = 0;
    for (int i = 1; i < CAR_NB; i++)
        if (xp >= CAR_SEUILS[i]) g = i;
    return g;
}
int carGrade() { return carGradeDe(g_profil.xp); }
int carGain(int base) { return base > 0 ? std::max(1, (base * CAR_PAIE[carGrade()] + 50) / 100) : 0; }
void profilEcrire();
void pcDire(const char* fmt, ...);
bool g_telSale = true;
void carXp(int n, const char* pourquoi) {
    if (n <= 0) return;
    const int avant = carGrade();
    g_profil.xp += n;
    profilEcrire();
    g_telSale = true;
    const int apres = carGrade();
    logf("carriere : +%d XP (%s) : %d XP, grade %s", n, pourquoi, g_profil.xp, CAR_GRADES[apres]);
    if (apres > avant) {
        char b[160];
        snprintf(b, sizeof(b), T("Promotion : vous \xC3\xAAtes maintenant %s"), T(CAR_GRADES[apres]));
        pcDire("%s", b);
    }
}
// l'equipement choisi a l'armurerie : [policier] armes=CLE,CLE... ; redonne a chaque prise de service si le grade l'ouvre
std::vector<uint32_t> g_armesChoisies;
const ArmeFiche* armeFiche(uint32_t cle) {
    for (const ArmeFiche& a : ARMES)
        if (a.cle == cle) return &a;
    return nullptr;
}
bool armeChoisie(uint32_t cle) { return std::find(g_armesChoisies.begin(), g_armesChoisies.end(), cle) != g_armesChoisies.end(); }
void armesLire() {
    g_armesChoisies.clear();
    wchar_t b[1200] = {};
    GetPrivateProfileStringW(L"carriere", L"armes", L"", b, 1200, g_car.c_str());
    for (const wchar_t* p = b; *p;) {
        wchar_t* fin = nullptr;
        const uint32_t cle = static_cast<uint32_t>(wcstoul(p, &fin, 16));
        if (fin == p) break;
        if (cle && armeFiche(cle) && !armeChoisie(cle) && g_armesChoisies.size() < 100) g_armesChoisies.push_back(cle);
        p = *fin == L',' ? fin + 1 : fin;
    }
}
void armesEcrire() {
    std::wstring s;
    for (const uint32_t c : g_armesChoisies) {
        wchar_t b[12];
        swprintf(b, 12, L"%08X,", c);
        s += b;
    }
    WritePrivateProfileStringW(L"carriere", L"armes", s.c_str(), g_car.c_str());
}
void profilLire() {
    g_profil.services = GetPrivateProfileIntW(L"carriere", L"services", 0, g_car.c_str());
    g_profil.amendes = GetPrivateProfileIntW(L"carriere", L"amendes", 0, g_car.c_str());
    g_profil.argent = GetPrivateProfileIntW(L"carriere", L"argent", 0, g_car.c_str());
    g_profil.arrets = GetPrivateProfileIntW(L"carriere", L"arrestations", 0, g_car.c_str());
    g_profil.tues = GetPrivateProfileIntW(L"carriere", L"neutralises", 0, g_car.c_str());
    g_profil.xp = GetPrivateProfileIntW(L"carriere", L"xp", -1, g_car.c_str());
    if (g_profil.xp < 0) {  // une partie deja commencee : ce qui est deja au profil compte
        g_profil.xp = g_profil.arrets * CAR_XP_ARRET + g_profil.amendes * CAR_XP_AMENDE;
        logf("carriere : experience de depart %d XP (%d arrestation(s), %d amende(s) deja au profil)", g_profil.xp, g_profil.arrets, g_profil.amendes);
    }
    armesLire();
}
void profilEcrire() {
    auto ecr = [](const wchar_t* k, int v) { wchar_t b[16]; swprintf(b, 16, L"%d", v); WritePrivateProfileStringW(L"carriere", k, b, g_car.c_str()); };
    ecr(L"services", g_profil.services), ecr(L"amendes", g_profil.amendes), ecr(L"argent", g_profil.argent), ecr(L"arrestations", g_profil.arrets);
    ecr(L"xp", g_profil.xp), ecr(L"neutralises", g_profil.tues);
}
void garer(Ped p, bool oui) {  // de cote : cache, sans collision, fige, intouchable
    ENTITY::SET_ENTITY_VISIBLE(p, !oui);
    ENTITY::SET_ENTITY_COLLISION(p, !oui, !oui, FALSE);
    ENTITY::FREEZE_ENTITY_POSITION(p, oui);
    ENTITY::SET_ENTITY_INVINCIBLE(p, oui);
}
bool passerDans(Ped p) {
    const BOOL dit = _UNNAMED::_0x0AB768C90340657C(PLAYER::GET_PLAYER_INDEX(), p, FALSE, TRUE, FALSE);
    for (int i = 0; i < 10 && !(PLAYER::PLAYER_PED_ID() == p); i++) WAIT(0);
    if (PLAYER::PLAYER_PED_ID() == p) return true;
    logf("service : le jeu a refuse le changement de personnage (reponse %d)", static_cast<int>(dit));
    return false;
}
// (26/12 nuit, piste du joueur : "l'anti-etoiles a chaque image fait n'importe quoi avec les voitures que gere le mod")
// En service, la recherche du jeu etait INTERDITE pour vous a chaque image et la police redite de vous ignorer deux fois
// par seconde. Constats qui vont dans ce sens : en service le jeu ne cree AUCUN policier pour l'intervention d'un suspect
// (0 pendant 111 s) alors qu'hors service il en vient 6 en 30 s, et les voitures ordonnees rampent pres de vous.
// [police] interdiction : 0 (defaut, a l'essai) rien n'est interdit, vos etoiles sont effacees a l'image ou elles
// apparaissent ; 2 l'ancienne interdiction a chaque image.
int serviceInterdiction() {
    static ULONGLONG lu = 0;
    static int v = 0;
    if (const ULONGLONG t = GetTickCount64(); !lu || t - lu >= 2000) lu = t, v = static_cast<int>(GetPrivateProfileIntW(L"police", L"interdiction", 1, g_ini.c_str()));  // (26/12 minuit, demande du joueur) de nouveau 2 par defaut : interdiction a chaque image
    return v;
}
void serviceImmunite(Ped p, bool oui) {
    if (oui && serviceInterdiction() == 0) { logf("service : recherche du jeu laissee en marche (interdiction=0) : vos etoiles seront effacees a mesure"); return; }
    // (27/12 00:00, retour du joueur : "en mode policier les voitures de police sont de nouveau au ralenti") L'anti-etoiles
    // est fait de deux choses. En mode normal, les deux ensemble n'ont pas ralenti la police (266 m en 19 s) ; en service,
    // ou vous ETES un policier, si. [police] interdiction=1 (defaut) : seule la recherche du jeu est interdite a chaque
    // image, la police n'est PLUS dite de vous ignorer. 2 : les deux, comme avant. 0 : rien, etoiles effacees a mesure.
    if (essai(L"police_ignore") >= 0 && (!oui || serviceInterdiction() >= 2)) {
        essaiDebut(L"police_ignore");
        PLAYER::SET_POLICE_IGNORE_PLAYER(p, oui ? TRUE : FALSE);
        essaiFin(L"police_ignore");
    }
    if (oui) logf("service : interdiction %d (1 : recherche interdite a chaque image ; 2 : en plus la police vous ignore)", serviceInterdiction());
    if (essai(L"sans_recherche_joueur") >= 0) {  // la recherche du jeu coupee pour ce personnage seulement (pas pour les criminels)
        essaiDebut(L"sans_recherche_joueur");
        PLAYER::_SET_DISABLE_PLAYER_WANTED_LEVEL(p, oui ? TRUE : FALSE);
        essaiFin(L"sans_recherche_joueur");
        logf("service : recherche du jeu %s pour ce personnage", oui ? "coupee" : "retablie");
    }
    // Pas de plafond de recherche a 0 : ce reglage du jeu est commun a tous les dossiers, il enleverait aussi les etoiles
    // des criminels. Vos propres etoiles sont effacees au fur et a mesure (serviceVeille).
}
// (22/12) l'equipement du policier : a la prise de service, et de nouveau quand il se releve apres une mort
void serviceEquiper(Ped a) {
    // l'arme de service : celle que le jeu donne au joueur (elle apparait dans sa roue des armes), puis prise en main
    const uint32_t ARME_SERVICE = 0x63701876;  // WEAPONSPEC_PISTOL_SERVICE_DEFAULT
    {  // (22/12) l'equipement : taser, 5 Zombix, 5 doses d'adrenaline (le jeu peut en garder moins : son plafond connu est de 3)
        const bool taser = giveWeapon(a, 0xF591E1D5) != FALSE;  // "Coil Shocker", le pistolet a impulsion du jeu
        BOOL zombix = FALSE, adre = FALSE;
        if (essai(L"pc_objets") >= 0) {
            essaiDebut(L"pc_objets");
            zombix = giveItem(a, 0x2D06662E, CAR_ZOMBIX[carGrade()]);  // consumable_pocket_pills_001
            adre = giveItem(a, 0x11B52F05, 5);    // consumable_pocket_bullshark_001
            essaiFin(L"pc_objets");
        }
        logf("service : equipement : taser %d, Zombix %d, adrenaline %d", taser ? 1 : 0, static_cast<int>(zombix), static_cast<int>(adre));
        if (essai(L"pc_objets_perso") >= 0) {
            essaiDebut(L"pc_objets_perso");
            const int inv = INVENTORY::_INVENTORY_GET_INVENTORY_ID_FROM_PED(a);
            const int z = itemCount(a, 0x2D06662E), ad = itemCount(a, 0x11B52F05);
            essaiFin(L"pc_objets_perso");
            logf("service : consommables de l'agent (inventaire %d) : Zombix %d, adrenaline %d", inv, z, ad);
        }
    }
    const bool arme = giveWeapon(a, ARME_SERVICE) != FALSE;
    if (!arme) giveWeapon(a, ARME_PISTOLET);
    else if (essai(L"arme_en_main") >= 0) {
        essaiDebut(L"arme_en_main");
        const BOOL a_la = WEAPON::HAS_PED_GOT_WEAPON(a, ARME_SERVICE, 0, FALSE);
        essaiFin(L"arme_en_main");
        logf("service : arme de service donnee, presente %d", static_cast<int>(a_la));
    }
    if (!arme) logf("service : arme de service refusee par le jeu, pistolet des agents donne a la place");
    {  // (28/12) les armes choisies a l'armurerie, si le grade les ouvre toujours ; l'arme de service reste en main
        const int grade = carGrade();
        int donnees = 0;
        for (const uint32_t cle : g_armesChoisies) {
            const ArmeFiche* f = armeFiche(cle);
            if (!f || f->service || f->grade > grade) continue;
            if (giveWeapon(a, cle)) donnees++;
        }
        if (donnees && arme && essai(L"arme_en_main") >= 0) {
            essaiDebut(L"arme_en_main");
            WEAPON::SET_CURRENT_PED_WEAPON(a, ARME_SERVICE, TRUE, 0, FALSE, FALSE, 0);
            essaiFin(L"arme_en_main");
        }
        logf("service : armurerie : %d arme(s) choisie(s), %d donnee(s) (grade %s)", static_cast<int>(g_armesChoisies.size()), donnees, CAR_GRADES[grade]);
    }
    {  // (28/12) la vie de base du jeu, augmentee selon le grade (gilet compris) ; plus de vie doublee d'office
        static Ped qui;
        static int base = 0;
        const int maxi = ENTITY::GET_ENTITY_MAX_HEALTH(a, FALSE);
        if (!(qui == a) || base <= 0) qui = a, base = maxi;  // la vie de base de ce personnage, lue une seule fois
        const int cible = base * carVie(carGrade()) / 100;
        if (base > 0) {
            ENTITY::SET_ENTITY_MAX_HEALTH(a, cible);
            ENTITY::SET_ENTITY_HEALTH(a, cible, Entity{}, FALSE, FALSE);
        }
        logf("service : vie de base %d, grade %s : %d %% -> %d (lue : %d sur %d)", base, CAR_GRADES[carGrade()], carVie(carGrade()), cible, ENTITY::GET_ENTITY_HEALTH(a), ENTITY::GET_ENTITY_MAX_HEALTH(a, FALSE));
    }
}
void servicePrendre() {
    const Ped moi = PLAYER::PLAYER_PED_ID();
    if (PED::IS_PED_IN_ANY_VEHICLE(moi, FALSE, FALSE, FALSE)) { dire("Descendez du v\xC3\xA9hicule pour prendre votre service"); return; }
    if (PLAYER::GET_PLAYER_WANTED_LEVEL(moi) > 0) { dire("Vous \xC3\xAAtes recherch\xC3\xA9 : pas de prise de service"); logf("service : refuse, le joueur est recherche"); return; }
    if (g_zoneScripteeVu() || g_mission == 1) { dire("Prise de service impossible pendant une mission"); logf("service : refuse, mission ou zone scriptee"); return; }
    if (essai(L"changer_de_personnage") < 0) { dire("Prise de service impossible dans cette version du jeu"); return; }
    if (autosaveRunning() == 1) { dire("Le jeu enregistre : r\xC3\xA9" "essayez dans un instant"); return; }
    // (22/12) l'agent selon le personnage joue : une policiere pour Lucia, un policier pour Jason. Les deux modeles se
    // changent dans l'ini : [policier] agent_femme= et agent_homme= (un nom de modele du jeu).
    bool femme = false;
    if (essai(L"pc_genre") >= 0) {
        essaiDebut(L"pc_genre");
        femme = PED::IS_PED_MALE(moi) == FALSE;
        essaiFin(L"pc_genre");
    }
    wchar_t lu16[96] = {};
    GetPrivateProfileStringW(L"policier", femme ? L"agent_femme" : L"agent_homme", L"", lu16, 96, g_ini.c_str());
    char voulu[96] = {};
    WideCharToMultiByte(CP_UTF8, 0, lu16, -1, voulu, sizeof(voulu) - 1, nullptr, nullptr);
    uint64_t key = voulu[0] ? cleDe(voulu) : 0;
    if (voulu[0] && !key) logf("service : modele %s inconnu du jeu (reglage %s), modele par defaut", voulu, femme ? "agent_femme" : "agent_homme");
    if (!key) key = cleDe(POLICE[femme ? 1 : 0]);
    if (!key) key = cleDe(POLICE[0]);
    logf("service : personnage %s (%s), agent %s", nom(moi), femme ? "femme" : "homme", voulu[0] && cleDe(voulu) ? voulu : POLICE[femme ? 1 : 0]);
    // (26/12) ViceHook 0.34 a montre que les Zombix et l'adrenaline n'arrivent pas chez l'agent : dans ce jeu les consommables
    // sont ranges dans la poche du PERSONNAGE de l'histoire (Lucia ou Jason), que l'agent n'a pas. Mesure et essai, avant de
    // changer de personnage : combien votre personnage en a, puis le plein donne a LUI (5 Zombix, 3 adrenalines : les plafonds
    // du jeu). Le journal dit si le jeu l'accepte et si l'agent a un inventaire.
    if (essai(L"pc_objets_perso") >= 0) {
        essaiDebut(L"pc_objets_perso");
        const int z0 = itemCount(moi, 0x2D06662E), a0 = itemCount(moi, 0x11B52F05);
        const int zCible = CAR_ZOMBIX[carGrade()];  // (28/12) selon le grade : de 1 (Recrue) a 5 (Commandant)
        const BOOL zOk = z0 >= 0 && z0 < zCible ? giveItem(moi, 0x2D06662E, zCible - z0) : FALSE;
        const BOOL aOk = a0 >= 0 && a0 < 3 ? giveItem(moi, 0x11B52F05, 3 - a0) : FALSE;
        const int z1 = itemCount(moi, 0x2D06662E), a1 = itemCount(moi, 0x11B52F05);
        const int inv = INVENTORY::_INVENTORY_GET_INVENTORY_ID_FROM_PED(moi);
        essaiFin(L"pc_objets_perso");
        logf("service : consommables de votre personnage (inventaire %d) : Zombix %d -> %d (don %d), adrenaline %d -> %d (don %d)", inv, z0, z1, static_cast<int>(zOk), a0, a1, static_cast<int>(aOk));
    }
    const Vector3 ou = ENTITY::GET_OFFSET_FROM_ENTITY_IN_WORLD_COORDS(moi, Vector3{0.f, 1.5f, 0.f});
    Ped a;
    if (!key || !spawnPed(key, ou, 0.f, &a)) { dire("Aucun agent disponible"); logf("service : agent non cree"); return; }
    holdGameSaves(5000);
    TASK::CLEAR_PED_TASKS_IMMEDIATELY(a, FALSE, TRUE);
    essaiDebut(L"changer_de_personnage");
    const bool ok = passerDans(a);
    essaiFin(L"changer_de_personnage");
    if (!ok) { supprimer(a); dire("Le jeu a refus\xC3\xA9 la prise de service"); return; }
    garer(moi, true);
    g_service.actif = true, g_service.moi = moi, g_service.agent = a, g_service.debut = GetTickCount64();
    serviceEquiper(a);
    serviceImmunite(a, true);
    g_profil.services++;
    profilEcrire();
    logf("service : pris (%d service(s), %d amende(s), %d $, %d arrestation(s))", g_profil.services, g_profil.amendes, g_profil.argent, g_profil.arrets);
    dire("Vous \xC3\xAAtes en service. G : roue de police. F6 : fin de service");
    pcDebut();
}
void serviceQuitter(const char* pourquoi) {
    pcFin();  // tant que vous etes encore l'agent : les modules rendent tout ce qu'ils ont pris ou cree
    Service s = g_service;
    g_service = Service{};
    g_roue = false;
    const Ped la = PLAYER::PLAYER_PED_ID();
    const bool encoreAgent = la == s.agent;
    if (ENTITY::DOES_ENTITY_EXIST(s.moi)) {
        if (encoreAgent) {
            const Vector3 ou = ouEst(s.agent);
            ENTITY::SET_ENTITY_COORDS_NO_OFFSET(s.moi, ou, FALSE, FALSE, FALSE, 0.f);
            garer(s.moi, false);
            if (!passerDans(s.moi)) {  // refus : on reste l'agent, le service continue
                garer(s.moi, true);
                g_service = s;
                pcDebut();  // les modules avaient deja tout rendu : ils repartent
                dire("Le jeu a refus\xC3\xA9 la fin de service : r\xC3\xA9" "essayez");
                return;
            }
        } else garer(s.moi, false);  // le jeu vous a deja donne un autre personnage (mort, chargement)
    }
    g_service.maxAvant = s.maxAvant;
    serviceImmunite(PLAYER::PLAYER_PED_ID(), false);
    pcVerser();
    if (ENTITY::DOES_ENTITY_EXIST(s.agent) && !(PLAYER::PLAYER_PED_ID() == s.agent)) supprimer(s.agent);
    holdGameSaves(0);
    logf("service : termine (%s)", pourquoi);
    dire("Fin de service");
}
// (26/12 minuit, demande du joueur : "mets-le aussi en mode normal lorsqu'il y a des criminels avec des etoiles, pour que
// je puisse etre en mode defense, et 1 minute apres la fin des etoiles des criminels") HORS service : tant qu'un suspect
// du mod a des etoiles, et 60 s apres le dernier, la recherche du jeu est interdite pour vous a chaque image, la police
// redite de vous ignorer deux fois par seconde, et toute etoile effacee. Pas declenche si vous etiez DEJA recherche
// quand le premier suspect apparait : ces etoiles-la sont les votres. [police] defense_criminels=0 coupe.
void defenseVeille() {
    static bool actif = false;
    static Ped qui;
    static ULONGLONG finT = 0, ignoreT = 0, luT = 0, ditT = 0;
    static int voulu = 1;
    const ULONGLONG t = GetTickCount64();
    if (!luT || t - luT >= 2000) luT = t, voulu = static_cast<int>(GetPrivateProfileIntW(L"police", L"defense_criminels", 1, g_ini.c_str()));
    const Ped moi = PLAYER::PLAYER_PED_ID();
    bool suspects = false;
    for (const Fautif& f : g_fautifs) suspects = suspects || std::max(f.niveau, f.jeu) >= 1;
    if (suspects) finT = t;
    const bool veut = voulu && cfg.actif && !g_service.actif && moi.valid() && (suspects || (finT && t - finT < 60000));
    if (actif && (!veut || !(moi == qui))) {
        actif = false;
        if (qui.valid() && ENTITY::DOES_ENTITY_EXIST(qui) && !g_service.actif) {
            if (essai(L"sans_recherche_joueur") >= 0) PLAYER::_SET_DISABLE_PLAYER_WANTED_LEVEL(qui, FALSE);
            if (essai(L"police_ignore") >= 0) PLAYER::SET_POLICE_IGNORE_PLAYER(qui, FALSE);
        }
        logf("defense : recherche du jeu retablie pour vous (%s)", g_service.actif ? "prise de service" : !(moi == qui) ? "changement de personnage" : "plus de suspect avec des etoiles depuis 60 s");
    }
    if (!veut) return;
    if (!actif) {
        if (PLAYER::GET_PLAYER_WANTED_LEVEL(moi) > 0) return;  // deja recherche avant : pas de protection
        actif = true, qui = moi;
        logf("defense : un suspect a des etoiles : recherche du jeu interdite pour vous a chaque image, jusqu'a 60 s apres le dernier suspect");
    }
    if (essai(L"sans_recherche_joueur") >= 0) PLAYER::_SET_DISABLE_PLAYER_WANTED_LEVEL(moi, TRUE);
    if (t - ignoreT >= 500 && essai(L"police_ignore") >= 0) ignoreT = t, PLAYER::SET_POLICE_IGNORE_PLAYER(moi, TRUE);
    if (const int n = PLAYER::GET_PLAYER_WANTED_LEVEL(moi); n > 0) {
        PLAYER::CLEAR_PLAYER_WANTED_LEVEL(moi);
        if (t - ditT >= 3000) ditT = t, logf("defense : %d etoile(s) contre vous malgre l'interdiction, effacee(s)", n);
    }
}
void serviceVeille() {  // a chaque image
    if (g_demandeService) {
        g_demandeService = false;
        if (g_service.actif) serviceQuitter("demande");
        else servicePrendre();
    }
    // (22/12) mort en service : si le jeu vous rend votre personnage en vous faisant reapparaitre, le service est repris
    // tout seul quelques secondes apres (avec sa voiture, comme a toute prise de service)
    static ULONGLONG mortT = 0, reprendreT = 0;
    if (!g_service.actif) {
        if (reprendreT && GetTickCount64() > reprendreT) {
            const Ped moi = PLAYER::PLAYER_PED_ID();
            if (GetTickCount64() - reprendreT > 90000) reprendreT = 0;
            else if (moi.valid() && !PED::IS_PED_DEAD_OR_DYING(moi, TRUE) && !PED::IS_PED_IN_ANY_VEHICLE(moi, FALSE, FALSE, FALSE) && autosaveRunning() != 1 && !g_zoneScripteeVu() && g_mission != 1) {
                reprendreT = 0;
                logf("service : repris apres une mort");
                servicePrendre();
            }
        }
        return;
    }
    reprendreT = 0;
    if (PED::IS_PED_DEAD_OR_DYING(g_service.agent, TRUE)) mortT = GetTickCount64();
    if (!(PLAYER::PLAYER_PED_ID() == g_service.agent)) {
        const bool apresMort = mortT && GetTickCount64() - mortT < 120000;
        serviceQuitter("le jeu a change de personnage");
        if (apresMort) reprendreT = GetTickCount64() + 5000, logf("service : le jeu a repris la main apres votre mort, reprise du service dans 5 s");
        mortT = 0;
        return;
    }
    holdGameSaves(2000);  // a redonner a chaque image : la retenue tombe d'elle-meme
    // (23/12) Vous ne pouvez pas etre recherche. L'interdiction de recherche n'etait posee qu'une fois, a la prise de service,
    // et le jeu la retire de lui-meme (session du 22/12 : posee a 23:47, 2 etoiles a 23:51 et 23:54). Elle est donc reposee
    // A CHAQUE IMAGE, comme le fait l'option "Never wanted" de ViceHook (menu/menu.cpp), et la police est redite de vous
    // ignorer deux fois par seconde. Le plafond de recherche a 0 de ViceHook n'est PAS repris : il est commun a tous les
    // dossiers et enleverait les etoiles des criminels.
    const bool interdit = serviceInterdiction() != 0;
    if (interdit && essai(L"sans_recherche_joueur") >= 0) {
        essaiDebut(L"sans_recherche_joueur");
        PLAYER::_SET_DISABLE_PLAYER_WANTED_LEVEL(g_service.agent, TRUE);
        essaiFin(L"sans_recherche_joueur");
    }
    {
        static ULONGLONG ignoreT = 0;
        if (const ULONGLONG t = GetTickCount64(); serviceInterdiction() >= 2 && t - ignoreT >= 500 && essai(L"police_ignore") >= 0) {
            ignoreT = t;
            essaiDebut(L"police_ignore");
            PLAYER::SET_POLICE_IGNORE_PLAYER(g_service.agent, TRUE);
            essaiFin(L"police_ignore");
        }
    }
    if (const int n = PLAYER::GET_PLAYER_WANTED_LEVEL(g_service.agent); n > 0) {  // ne devrait plus arriver : le journal dit quoi
        const int score = LAW::GET_WANTED_SCORE(g_service.agent);
        const unsigned type = static_cast<unsigned>(LAW::_GET_CRIME_DISPATCH_TYPE_FOR_PLAYER(g_service.agent, 0, FALSE));
        PLAYER::CLEAR_PLAYER_WANTED_LEVEL(g_service.agent);
        static ULONGLONG ditT = 0;
        if (const ULONGLONG t = GetTickCount64(); t - ditT >= 3000)
            ditT = t, logf("service : %d etoile(s) contre vous en service (interdiction %d), effacee(s) : score du jeu %d, type %08X, votre dernier tir il y a %.1f s, %s",
                           n, interdit ? 1 : 0, score, type, g_jeTire ? (t - g_jeTire) / 1000.f : -1.f, PED::IS_PED_IN_ANY_VEHICLE(g_service.agent, FALSE, FALSE, FALSE) ? "en voiture" : "a pied");
    }
}
void demanderService() { g_demandeService = true; }
#include "pp_vehicule.h"
#include "pp_pieton.h"
#include "pp_controle_auto.h"
#include "pp_arrestation.h"
#include "pp_roue.h"
#include "pp_plus.h"
#include "pp_ia.h"
// (26/12, demande du joueur) Les voitures de police ou VOUS montez sont apprises aussi (modele + habillage), comme celles vues
// avec un policier du jeu au volant : elles deviennent disponibles dans le choix du vehicule de service. Preuve que c'est
// une voiture de police : sa sirene ou ses gyrophares sont allumes. Le journal note chaque vehicule ou vous montez.
// (26/12 soir, retour du joueur : "les voitures des fuyards freinent aussi, le mod bloque quelque chose") Releve, toutes
// les 2 s, de la vitesse des voitures conduites par un suspect ou par un agent du jeu envoye : vitesse, distance a vous,
// votre sirene. Lecture seule : rien n'est ordonne ici.
void suiviVitesses(ULONGLONG t) {
    static ULONGLONG passe = 0;
    if (t - passe < 2000) return;
    passe = t;
    const bool sirene = pcExiste(g_pcAuto) && pcSireneAllumee(g_pcAuto);
    // (27/12 apres-midi, demande du joueur) "la sirene marche, fais en sorte qu'elle n'ait pas d'action sur les fuyards".
    // MESURE de 14:08 : un suspect au volant roulait a 90-128 km/h puis s'est range a 0 km/h a 5 m de vous, sirene
    // allumee : depuis que la voiture de service est une vraie voiture de police, le jeu lui fait ceder le passage comme
    // au reste du trafic. Un suspect au volant a moins de 150 m recoit donc une vraie mission de fuite et n'ecoute plus
    // ce qui l'entoure. [police] fuyards_sans_sirene=0 coupe.
    // (27/12 soir) Elle est donnee une premiere fois s'il est sous 50 km/h, puis redonnee SEULEMENT s'il reste sous 3 m/s
    // pendant 4 s (fvLent) ; apres deux ordres sans effet il abandonne la voiture. Rien ici quand l'IA (pp_ia.h) conduit, ni
    // pour un suspect que fvFuite() mene deja : un seul systeme donne des ordres a un conducteur.
    if (sirene && !iaVoiture() && GetPrivateProfileIntW(L"police", L"fuyards_sans_sirene", 1, g_ini.c_str()) != 0)
        for (Fautif& f : g_fautifs) {
            if (!ENTITY::DOES_ENTITY_EXIST(f.e) || !vivant(f.e)) continue;
            if (!pcEnAuto(f.e)) { f.sirT = 0; continue; }  // a pied : dans une autre voiture, il aura droit a un premier ordre
            if (f.fvEtat == 2 || arEstGarde(f.e) || pcSujetEst(f.e)) continue;
            const Vehicle v = PED::GET_VEHICLE_PED_IS_USING(f.e, FALSE);
            if (!pcExiste(v) || !(pcSiege(v, -1) == f.e) || dist(ouEst(v), g_ici) > 150.f) continue;
            const bool lent = fvLent(f, v, t);
            if (!lent && (f.sirT || pcVitesse(v) > 14.f)) continue;  // il roule, ou son ordre est deja donne
            // (27/12 16h, MESURE de 15:17) un fuyard arrete net a 0 km/h y est reste 60 s malgre 5 ordres de fuite (voiture
            // coincee ou accidentee). Apres deux ordres restes sans effet, il abandonne la voiture et continue a pied : le
            // cerveau des criminels le reprend.
            if (lent && f.sirN >= 2) {
                f.sirT = t, f.sirN = 0, f.lentT = 0;
                if (iaActif()) faceTirer(f, dist(ouEst(v), g_ici), true, false, t);  // (27/12) le tirage seulement ; l'arme vient une fois dehors (pp_ia.h)
                bloquer(f.e, false);
                TASK::CLEAR_PED_TASKS(f.e, TRUE, FALSE);
                TASK::TASK_LEAVE_VEHICLE(f.e, v, 0, Entity{}, 0, 0);
                logf("sirene : %s est toujours a l'arret apres deux ordres de fuite : il abandonne la voiture et %s", nom(f.e), f.face == 1 ? "sortira arme" : "fuit a pied");
                continue;
            }
            bloquer(f.e, true);
            fvOrdre(f, v, t);
            PED::SET_PED_KEEP_TASK(f.e, TRUE);
            logf("sirene : %s au volant ne cede plus le passage (mission de fuite, %.0f km/h, %s)", nom(f.e), pcVitesse(v) * 3.6f, lent ? "sous 3 m/s depuis 4 s" : "premier ordre");
        }
    // (26/12 21:30) MESURE ("en mode policier les voitures sont ralenties") : toutes les 10 s, au volant de la voiture de
    // service, la vitesse des voitures OCCUPEES a moins de 60 m (le mod ne leur donne aucun ordre ici).
    if (!g_journal) return;  // tout ce qui suit ne sert qu'au journal
    if (static ULONGLONG traficT = 0; g_service.actif && t - traficT >= 10000 && pcExiste(g_pcAuto) && pcAutoDe(PLAYER::PLAYER_PED_ID()) == g_pcAuto) {
        traficT = t;
        std::vector<Vehicle> pres;
        pcVehiculesPres(ouEst(g_pcAuto), 60.f, pres);
        int n = 0, arret = 0, lentes = 0;
        float somme = 0.f;
        for (const Vehicle w : pres) {
            if (w == g_pcAuto || !pcExiste(w) || VEHICLE::IS_VEHICLE_SEAT_FREE(w, -1)) continue;
            const float k = pcVitesse(w) * 3.6f;
            n++, somme += k, arret += k < 2.f, lentes += k >= 2.f && k < 20.f;
        }
        logf("trafic : %d voiture(s) occupee(s) a 60 m : moyenne %.0f km/h, %d a l'arret, %d a moins de 20 km/h ; vous : %.0f km/h, sirene %d, suspects %d", n, n ? somme / n : 0.f, arret, lentes,
             pcVitesse(g_pcAuto) * 3.6f, sirene ? 1 : 0, static_cast<int>(g_fautifs.size()));
    }
    int dit = 0;
    for (const Fautif& f : g_fautifs) {
        if (dit >= 3 || !ENTITY::DOES_ENTITY_EXIST(f.e) || !vivant(f.e) || !pcEnAuto(f.e)) continue;
        const Vehicle v = PED::GET_VEHICLE_PED_IS_USING(f.e, FALSE);
        if (!pcExiste(v)) continue;
        dit++;
        logf("vitesses : suspect %s au volant : %.0f km/h, a %.0f m de vous, votre sirene %d, fuite du mod %d, voleur %d", nom(f.e), pcVitesse(v) * 3.6f, dist(ouEst(v), g_ici), sirene ? 1 : 0, f.fvEtat, f.voleur ? 1 : 0);
    }
    int flics = 0;
    for (const Vu& v : g_vus) {  // les voitures de police du jeu a moins de 200 m d'un suspect
        if (flics >= 3 || !v.police || v.notre || !ENTITY::DOES_ENTITY_EXIST(v.e) || !pcEnAuto(v.e)) continue;
        const Vehicle w = PED::GET_VEHICLE_PED_IS_USING(v.e, FALSE);
        if (!pcExiste(w) || !(pcSiege(w, -1) == v.e)) continue;
        for (const Fautif& f : g_fautifs) {
            if (!ENTITY::DOES_ENTITY_EXIST(f.e) || dist(ouEst(w), ouEst(f.e)) > 200.f) continue;
            flics++;
            logf("vitesses : voiture de police du jeu : %.0f km/h, a %.0f m du suspect %s (%d etoile(s) du jeu), a %.0f m de vous, votre sirene %d, au combat %d", pcVitesse(w) * 3.6f, dist(ouEst(w), ouEst(f.e)), nom(f.e), f.jeu,
                 dist(ouEst(w), g_ici), sirene ? 1 : 0, PED::IS_PED_IN_COMBAT(v.e, f.e) ? 1 : 0);
            break;
        }
    }
    for (const Envoi& n : g_envois) {
        if (dit >= 5 || !ENTITY::DOES_ENTITY_EXIST(n.agent) || !pcEnAuto(n.agent)) continue;
        const Vehicle v = PED::GET_VEHICLE_PED_IS_USING(n.agent, FALSE);
        if (!pcExiste(v)) continue;
        dit++;
        logf("vitesses : voiture de police envoyee (mode %d) : %.0f km/h, a %.0f m de vous, votre sirene %d", n.mode, pcVitesse(v) * 3.6f, dist(ouEst(v), g_ici), sirene ? 1 : 0);
    }
}
// ---- freinage assiste des fuyards (27/12 soir, demande du joueur) -------------------------------------------------------
// La conduite de fuite n'attend personne : les fuyards s'ecrasaient dans chaque voiture. Pour un suspect en fuite au volant, le
// mod regarde devant lui (2 fois sa vitesse + 10 m, couloir de 2,2 m de chaque cote) ; si un vehicule plus lent s'y trouve et
// qu'il arrive nettement trop vite pour l'eviter, sa vitesse baisse par petits paliers (1,2 a 2,4 m/s, au plus toutes les
// 300 ms), jamais sous 10 m/s. Un seul suspect regarde par passage de 100 ms, une seule liste de voitures par seconde pour tous.
// Jamais une voiture de police, la votre, ni une voiture du mod ; et il ne freine pas pour VOTRE voiture.
// [police] freinage_fuyards=0 coupe. Cles d'essai : fuyard_freinage, fuyard_roues. Journal : "freinage fuyard :".
struct FreinFuyard { Ped e; Vector3 ou{}; ULONGLONG vuT = 0, capT = 0; float depart = 0.f; bool dit = false; };
bool enFuiteAuVolant(const Fautif& f) {
    if (iaVoiture()) {
        const IaActeur* a = iaActeur(f.e);
        return a && (a->c == IA_A_FUITE || a->c == IA_A_SEMER);
    }
    return f.fvEtat == 2 || (f.voleur && f.roule) || f.sirT != 0;
}
void freinerFuyards(ULONGLONG t) {
    struct Auto { Vehicle v; Vector3 ou; };
    static std::vector<Auto> autos;
    static std::vector<FreinFuyard> etats;
    static ULONGLONG passeT = 0, reglageT = 0, listeT = 0;
    static size_t tour = 0;
    static bool actif = true;
    if (t - passeT < 100) return;
    passeT = t;
    if (!reglageT || t - reglageT > 5000) reglageT = t, actif = GetPrivateProfileIntW(L"police", L"freinage_fuyards", 1, g_ini.c_str()) != 0;
    if (!actif || g_fautifs.empty() || g_zoneScripteeVu() || (g_missionT && t - g_missionT < 20000) || essai(L"fuyard_freinage") < 0 || essai(L"fuyard_roues") < 0) return;
    const Ped moi = PLAYER::PLAYER_PED_ID();
    const Vehicle mienne = moi.valid() ? pcAutoDe(moi) : Vehicle{};
    for (size_t k = 0; k < g_fautifs.size(); k++) {
        const size_t i = (tour + k) % g_fautifs.size();
        const Fautif& f = g_fautifs[i];
        auto it = std::find_if(etats.begin(), etats.end(), [&f](const FreinFuyard& s) { return s.e == f.e; });
        if (it != etats.end() && t - it->vuT < 300) continue;
        if (f.script || f.rendu || !enFuiteAuVolant(f) || !vivant(f.e) || !pcEnAuto(f.e) || arEstGarde(f.e) || pcSujetEst(f.e)) continue;
        const Vehicle v = PED::GET_VEHICLE_PED_IS_USING(f.e, FALSE);
        if (!pcExiste(v) || v == mienne || iaAutoNotre(v) || _UNNAMED::VI_IS_LAW_VEHICLE(v) != FALSE) continue;
        const Ped cond = iaVolant(v);
        if (cond.valid() ? !(cond == f.e) : iaSiegePassager(f.e, v) >= 0) continue;
        tour = i + 1;
        if (it == etats.end()) {
            etats.erase(std::remove_if(etats.begin(), etats.end(), [t](const FreinFuyard& s) { return t - s.vuT > 10000; }), etats.end());
            etats.push_back({f.e});
            it = etats.end() - 1;
        }
        FreinFuyard& s = *it;
        const Vector3 o = ouEst(v), av = ENTITY::GET_ENTITY_FORWARD_VECTOR(v), avant = s.ou;
        const float dt = static_cast<float>(t - s.vuT) / 1000.f, vit = pcVitesse(v);
        s.ou = o, s.vuT = t;
        if (dt > 1.2f || vit < 13.f) return;
        const float n = std::max(std::sqrt(av.x * av.x + av.y * av.y), 0.01f), ax = av.x / n, ay = av.y / n;
        if ((o.x - avant.x) * ax + (o.y - avant.y) * ay < 0.8f * vit * dt) return;  // il glisse, recule, ou le jeu est au ralenti : on n'y touche pas
        if (t - listeT >= 1000) {
            listeT = t;
            static Vehicle tous[700];
            const int nb = pcVehicules(tous, 700);
            autos.clear();
            for (int j = 0; j < nb; j++)
                if (pcExiste(tous[j])) autos.push_back({tous[j], ouEst(tous[j])});
        }
        const float loin = 2.f * vit + 10.f;
        float devant = loin;
        Vehicle obstacle{};
        for (const Auto& a : autos) {
            const float lx = a.ou.x - o.x, ly = a.ou.y - o.y;
            if (lx * lx + ly * ly > (loin + 45.f) * (loin + 45.f) || lx * ax + ly * ay < -45.f || std::fabs(lx * ay - ly * ax) > 47.f) continue;  // position d'il y a une seconde au plus
            if (a.v == v || a.v == mienne || a.v == g_pcAuto || !pcExiste(a.v)) continue;
            const Vector3 p = ouEst(a.v);
            const float dx = p.x - o.x, dy = p.y - o.y, d = dx * ax + dy * ay;
            if (d < 3.f || d >= devant || std::fabs(dx * ay - dy * ax) > 2.2f || std::fabs(p.z - o.z - av.z * d) > 2.5f) continue;
            devant = d, obstacle = a.v;
        }
        if (!obstacle.valid()) return;
        const Vector3 ao = ENTITY::GET_ENTITY_FORWARD_VECTOR(obstacle);
        const float vo = std::max(pcVitesse(obstacle) * (ao.x * ax + ao.y * ay), 0.f);  // ce qu'il avance dans le meme sens
        const float plafond = std::max(10.f, std::sqrt(vo * vo + 10.f * std::max(devant - 6.f, 0.f)));  // de quoi ralentir a 5 m/s2 avant de le toucher
        if (vit <= plafond + 3.f) return;
        essaiDebut(L"fuyard_roues");
        const bool roues = VEHICLE::IS_VEHICLE_ON_ALL_WHEELS(v) != FALSE;
        essaiFin(L"fuyard_roues");
        if (!roues) return;
        const float vise = std::max(plafond, vit - std::clamp(vit * 0.08f, 1.2f, 2.4f));
        essaiDebut(L"fuyard_freinage");
        VEHICLE::SET_VEHICLE_FORWARD_SPEED(v, vise, FALSE);
        essaiFin(L"fuyard_freinage");
        if (t - s.capT > 2000) s.depart = vit, s.dit = false;  // un nouvel obstacle
        s.capT = t;
        if (!s.dit && s.depart - vise >= 4.f) {
            s.dit = true;
            logf("freinage fuyard : %s ralenti de %.0f a %.0f km/h, vehicule a %.0f m devant lui (%.0f km/h), plafond %.0f km/h", nom(f.e), s.depart * 3.6f, vise * 3.6f, devant, vo * 3.6f, plafond * 3.6f);
        }
        return;
    }
}
void apprendreAutoJoueur(ULONGLONG t) {
    static ULONGLONG passe = 0;
    static uint64_t dernier = 0;
    if (t - passe < 1500) return;
    passe = t;
    const Ped moi = PLAYER::PLAYER_PED_ID();
    if (!moi.valid() || !PED::IS_PED_IN_ANY_VEHICLE(moi, FALSE, FALSE, FALSE)) { dernier = 0; return; }
    const Vehicle v = PED::GET_VEHICLE_PED_IS_USING(moi, FALSE);
    if (!v.valid() || !ENTITY::DOES_ENTITY_EXIST(v) || v == g_pcAuto || pcEstNotre(v)) return;
    const uint64_t m = modele(v);
    bool connue = false;
    for (const AutoPolice& o : g_autosPolice) connue = connue || (o.modele == m && !aRefaire(m));
    const bool sirene = VEHICLE::IS_VEHICLE_SIREN_ON(v) != FALSE;
    if (m != dernier) {
        dernier = m;
        const char* nomM = "absent de la liste";
        for (int g = 0; g < kVehicles.count; g++)
            for (int i = 0; i < kVehicles.groups[g].count; i++)
                if (kVehicles.groups[g].models[i].key == m) nomM = kVehicles.groups[g].models[i].name;
        uint32_t pieces[400];
        logf("vous montez dans : %s (%016llX), %d pieces, sirene %d, vehicule de police pour le jeu : %d, %s", nomM, static_cast<unsigned long long>(m), getVehicleParts(v, pieces, 400), sirene ? 1 : 0,
             _UNNAMED::VI_IS_LAW_VEHICLE(v) != FALSE ? 1 : 0, connue ? "voiture de police deja connue" : "pas encore connue comme voiture de police (allumez la sirene pour l'apprendre)");
    }
    // (26/12 20:00, controle par 10 agents) ce modele de moto existe aussi en version civile : pour la reapprendre il faut que le jeu la tienne
    // pour un vehicule de police, ou que sa sirene soit allumee
    const bool loi = aRefaire(m) && _UNNAMED::VI_IS_LAW_VEHICLE(v) != FALSE;
    if (aRefaire(m) && !sirene && !loi) {
        static ULONGLONG ditMoto = 0;
        if (t - ditMoto > 20000) ditMoto = t, logf("moto : pas reconnue comme vehicule de police par le jeu et sirene eteinte : allumez la sirene pour la reapprendre");
        return;
    }
    if (connue || (!sirene && !aRefaire(m))) return;  // la moto a refaire s'apprend en montant dessus, sans la sirene
    const size_t avant = g_autosPolice.size();
    const bool refaire = aRefaire(m);
    apprendreAuto(moi);
    if (g_autosPolice.size() > avant || (refaire && !aRefaire(m))) dire("Voiture de police apprise : disponible dans le choix du v\xC3\xA9hicule de service");
}
bool pcSujetEst(Ped e) { return g_pcSujet.tenu != PC_T_LIBRE && g_pcSujet.ped == e; }
bool pcControleEnCours() { return serviceEnCours() && g_pcSujet.tenu != PC_T_LIBRE; }
struct Option { const char* titre; const wchar_t* cle; int* v; int n; const char* const* noms; int mini; void (*action)(); };
const char* const OUI_NON[] = {"non", "oui"};
const char* const NIVEAUX[] = {"1", "2", "3", "4", "5", "6"};
const char* const BAREME[] = {"R\xC3\xA9glage manuel", "Comme le joueur"};
const char* const FREQ[] = {"non", "rares", "fr\xC3\xA9quents"};
const char* const LANGUES[] = {"auto (langue de Windows)", "français", "English", "Español", "Português", "Deutsch", "Italiano", "Русский", "Polski", "Türkçe", "日本語", "한국어", "中文"};
const char* const TAILLES[] = {"6", "10", "15"};
const char* const FREQUENCES[] = {"Rarement", "Parfois", "Souvent"};
const char* const COULEURS[] = {"d'origine", "blanche"};
const char* const PHARES[] = {"laiss\xC3\xA9s au jeu", "m\xC3\xA9thode 1", "m\xC3\xA9thode 2", "m\xC3\xA9thode 3", "m\xC3\xA9thode 4"};
void declencherEmeute() { g_demandeEmeute = true; }
void carriereBasculer();
void declencherEvenement() { g_demandeEvt = true; }
const Option OPTIONS[] = {
    // Menu court (21/12) : seulement les reglages utiles en jeu. Les autres (pnj, mains, mission, dur, temoins, etoiles,
    // voiture, police_jeu, ville, crime, radio, nuit, lampes, dossier_suspect) restent reglables dans PoliceJustice.ini.
    {"Appeler le 911", nullptr, nullptr, 0, nullptr, 0, appeler911},
    {"V\xC3\xA9hicule de service", L"vehicule_service", &cfg.vehService, 30, NOMS_AUTOS_SERVICE},
    {"Prendre / quitter le service", nullptr, nullptr, 0, nullptr, 0, demanderService},
    {"Mod actif", L"actif", &cfg.actif, 2, OUI_NON},
    {"\xC3\x89toiles des criminels", L"bareme_joueur", &cfg.bareme, 2, BAREME},
    {"\xC3\x89toiles au maximum", L"maxi", &cfg.maxi, 6, NIVEAUX, 1},
    {"Fr\xC3\xA9quence des \xC3\xA9v\xC3\xA9nements", L"frequence_evenements", &cfg.frequence, 3, FREQUENCES},
    {"Événements au hasard", L"evenements", &cfg.evts, 2, OUI_NON},
    {"Lancer un événement aléatoire", nullptr, nullptr, 0, nullptr, 0, declencherEvenement},
    {"Carri\xC3\xA8re (F3)", nullptr, nullptr, 0, nullptr, 0, carriereBasculer},  // (29/12) le terminal sans passer par le telephone
    {"\xC3\x89toiles au-dessus des suspects", L"etoiles_sur_tete", &cfg.surTete, 2, OUI_NON},
    {"Calage des \xC3\xA9toiles", L"calage_images", &g_calage, 41, nullptr},  // une barre, pas une liste
    {"Pause en mission et zone de gang", L"pause_zones_scriptees", &cfg.horsScripte, 2, OUI_NON},
    {"Fusillades de rue du jeu", L"fusillades_scriptees", &cfg.fusillades, 2, OUI_NON},
    {"L\xC3\xA9gitime d\xC3\xA9" "fense (pas d'\xC3\xA9toiles pour vous)", L"legitime_defense", &cfg.defense, 2, OUI_NON},
    {"Affichage du mod à l'écran", L"avis", &cfg.avis, 2, OUI_NON},
    {"Langue", L"langue", &cfg.langue, 13, LANGUES},
};
const int NB_OPTIONS = static_cast<int>(std::size(OPTIONS));
bool g_menu;
int g_choix;

void changer(int sens) {
    const Option& o = OPTIONS[g_choix];
    if (o.action) { o.action(); g_menu = false; return; }
    if (!o.noms) *o.v = std::clamp(*o.v + sens, 0, o.n - 1);  // une barre : elle bute aux deux bouts
    else *o.v = o.mini + ((*o.v - o.mini + sens) % o.n + o.n) % o.n;
    // (26/12 soir, demande du joueur) "ne propose pas ceux qui sont en rouge, non disponibles ; la moto n'est pas entiere" :
    // le choix du vehicule de service saute les vehicules que le mod ne sait pas creer (jamais vus conduits par la police
    // du jeu, ou sans modele), et la moto, creee incomplete ([police] moto_reapprise=1 la remet, ecrit quand vous montez sur une moto de police).
    if (o.v == &cfg.vehService)
        for (int i = 0; i < o.n && cfg.vehService > 0 && !autoServiceChoisie(); i++)
            *o.v = o.mini + ((*o.v - o.mini + (sens ? sens : 1)) % o.n + o.n) % o.n;
    wchar_t b[8];
    swprintf(b, 8, L"%d", *o.v);
    WritePrivateProfileStringW(L"police", o.cle, b, g_ini.c_str());
    logf("option %ls = %d", o.cle, *o.v);
    if (o.v == &cfg.vehService && cfg.vehService > 0)
        direNom(autoServiceChoisie() ? "%s : disponible" : "%s : pas encore vu en jeu (indisponible pour l'instant)", AUTOS_SERVICE[cfg.vehService].nom);
    if (!cfg.actif) g_demandeNettoyage = true;
}
bool telTouche(DWORD key, bool avant);
bool telGardeTouche(DWORD key);
void telGarder();
void telDessin();
void touche(DWORD key, WORD, BYTE, BOOL, BOOL, BOOL avant, BOOL haut) {
    // R3, appui court (moins de 0,4 s) : la roue de police, comme G
    if (key == VK_GAMEPAD_RIGHT_THUMBSTICK_BUTTON && g_service.actif && !g_menu) {
        static ULONGLONG r3T = 0;
        if (!haut) { if (!avant) r3T = GetTickCount64(); }
        else if (r3T && GetTickCount64() - r3T < 400) r3T = 0, rpTouche('G', FALSE);
        return;
    }
    if (haut) return;
    if (telTouche(key, avant != FALSE)) return;
    if (!avant && telGardeTouche(key)) return;  // (29/12) en service : les applications du jeu ne s'ouvrent pas  // (28/12) l'application Police du telephone est ouverte
    VhPad pad{};
    getPadState(&pad);
    const bool gachettes = (pad.buttons & 0x0300) == 0x0300;  // L1 et R1 tenus
    if (key == VK_F3 && !avant) { carriereBasculer(); return; }  // (29/12) le terminal de carriere, sans le telephone
    if ((key == VK_F5 && !avant) || (key == VK_GAMEPAD_DPAD_DOWN && !avant && gachettes)) { g_menu = !g_menu; if (g_menu) g_roue = false; return; }
    if ((key == VK_F6 && !avant) || (key == VK_GAMEPAD_DPAD_LEFT && !avant && gachettes && !g_menu)) { g_demandeService = true; return; }
    if (g_service.actif && !g_menu && rpTouche(key, avant)) return;
    if ((key == VK_F8 && !avant) || (key == VK_GAMEPAD_DPAD_UP && !avant && gachettes && !g_menu)) { appeler911(); return; }
    if (!g_menu) return;
    switch (key) {
    case VK_UP: case VK_GAMEPAD_DPAD_UP: g_choix = (g_choix + NB_OPTIONS - 1) % NB_OPTIONS; break;
    case VK_DOWN: case VK_GAMEPAD_DPAD_DOWN: g_choix = (g_choix + 1) % NB_OPTIONS; break;
    case VK_LEFT: case VK_GAMEPAD_DPAD_LEFT: if (!OPTIONS[g_choix].action) changer(-1); break;
    case VK_RIGHT: case VK_GAMEPAD_DPAD_RIGHT: case VK_RETURN: case VK_GAMEPAD_A: changer(1); break;
    case VK_ESCAPE: case VK_GAMEPAD_B: if (!avant) g_menu = false; break;
    }
}
void dessinerMenu() {
    blockGameInput(VH_BLOCK_KEYBOARD | VH_BLOCK_PAD_NAV);  // le jeu ne recoit pas ces touches tant que le menu est ouvert
    const float x = 0.035f, y = 0.105f, w = 0.315f, h = 0.0315f, tete = 0.060f, pied = 0.082f;
    stPanneau(x, y, w, tete + h * NB_OPTIONS + pied, 0.011f);
    stLisere(x, y, w);
    stTitre(T("POLICE PATROUILLE"), x + 0.015f, y + 0.016f, 0.030f, ST_TEXTE, 0);
    stTitre(T(g_service.actif ? "EN SERVICE" : "HORS SERVICE"), x + w - 0.015f, y + 0.025f, 0.0155f, g_service.actif ? ST_VERT : ST_SOURD, 2);
    drawRect(x + 0.013f, y + tete - 0.007f, w - 0.026f, 0.0011f, 0xFFFFFF22);
    for (int i = 0; i < NB_OPTIONS; i++) {
        const Option& o = OPTIONS[i];
        const float ly = y + tete + h * i;
        const bool sel = i == g_choix;
        if (sel) stChoix(x + 0.006f, ly, w - 0.012f, h);
        ecrire(o.titre, x + 0.017f, ly + 0.0058f, 0.0212f, sel ? ST_TEXTE : 0xD3DCEAFF, 0);
        if (o.action) {
            ecrire(o.action == appeler911 ? (getPadKind() == VH_PAD_XBOX ? "F8  /  LB + RB + haut" : "F8  /  L1 + R1 + haut") : "\xE2\x96\xB6", x + w - 0.016f, ly + 0.0078f, 0.0175f, 0x8FC7FFFF, 2);
            continue;
        }
        // vert : oui / disponible ; rouge : non / pas encore vu en jeu ; or : un choix parmi plusieurs
        if (!o.noms) {  // (27/12 22h) la barre de calage : un rail, un curseur, la valeur en millisecondes
            const float bx = x + w - 0.150f, bw = 0.092f, by = ly + h * 0.5f, k = static_cast<float>(*o.v) / static_cast<float>(o.n - 1);
            drawRect(bx, by - 0.0011f, bw, 0.0022f, 0xFFFFFF38);
                        drawGradient(bx + bw * k - 0.0028f, by - 0.0075f, 0.0056f, 0.015f, sel ? ST_OR : 0xD3DCEAFF, sel ? ST_OR : 0xD3DCEAFF, 0, 0.0028f, 0.f);
            char b[32];
            snprintf(b, sizeof(b), "%.2f img", static_cast<double>(*o.v) * 0.125);
            drawText(b, x + w - 0.016f, ly + 0.0058f, 0.0212f, ST_OR, 2);
            continue;
        }
        const bool auto_ = o.v == &cfg.vehService;
        const char* val = T(auto_ ? o.noms[*o.v] : o.noms[*o.v - o.mini]);
        const uint32_t c = auto_ ? (!*o.v ? ST_OR : autoServiceChoisie() ? ST_VERT : 0xFF6B6BFF) : (o.mini || o.v == &cfg.frequence || o.v == &g_couleurService ? ST_OR : *o.v ? ST_VERT : 0xFF6B6BFF);
        if (sel && stBeau()) {  // les chevrons : gauche / droite changent la valeur
            char b[160];
            snprintf(b, sizeof(b), "\xE2\x80\xB9  %s  \xE2\x80\xBA", val);
            drawText(b, x + w - 0.016f, ly + 0.0058f, 0.0212f, c, 2);
        } else drawText(val, x + w - 0.016f, ly + 0.0058f, 0.0212f, c, 2);
    }
    const float py = y + tete + h * NB_OPTIONS;
    drawRect(x + 0.013f, py + 0.008f, w - 0.026f, 0.0011f, 0xFFFFFF22);
    const float c = chaleur(g_ici);
    char q[96];
    snprintf(q, sizeof(q), T("Quartier : %s (chaleur %.1f)"), T(c >= 5.f ? "sous tension, patrouilles renforc\xC3\xA9" "es" : c >= 3.f ? "sous surveillance" : "calme"), c);
    drawGradient(x + 0.016f, py + 0.0235f, 0.0045f, 0.008f, c >= 5.f ? 0xFF6B6BFF : c >= 3.f ? ST_OR : ST_VERT, c >= 5.f ? 0xFF6B6BFF : c >= 3.f ? ST_OR : ST_VERT, 0, 0.004f, 0.f);
    drawText(q, x + 0.026f, py + 0.018f, 0.0172f, c >= 5.f ? 0xFF6B6BFF : c >= 3.f ? ST_OR : ST_VERT, 0);
    if (OPTIONS[g_choix].v == &g_calage) {
        ecrire("Tournez la cam\xC3\xA9ra : l'\xC3\xA9toile d'essai doit rester sur la voiture", x + 0.016f, py + 0.043f, 0.0152f, ST_OR, 0);
        ecrire("L'\xC3\xA9toile part du c\xC3\xB4t\xC3\xA9 o\xC3\xB9 vous tournez : gauche. De l'autre : droite", x + 0.016f, py + 0.058f, 0.0152f, ST_OR, 0);
    } else
    ecrire("Haut / bas : choisir   Gauche / droite : changer   F5 ou rond : fermer", x + 0.016f, py + 0.043f, 0.0152f, ST_SOURD, 0);
}

// L'affichage a sa propre fibre : faire apparaitre un PNJ ou une voiture rend la main au jeu pendant quelques images,
// et le menu comme les etoiles clignotaient pendant l'arrivee d'un gang. Cette fibre ne fait que lire l'etat.
// Une etoile a cinq branches, pleine (polygone) ou vide (contour). R : rayon en fraction de la hauteur de l'ecran.
void dessinerEtoile(float cx, float cy, float r, uint32_t rgba, bool pleine) {
    float xy[20];
    for (int i = 0; i < 10; i++) {
        const float a = -1.5707963f + 0.6283185f * static_cast<float>(i), rr = (i & 1) ? r * 0.42f : r;
        xy[i * 2] = cx + std::cos(a) * rr * 0.5625f, xy[i * 2 + 1] = cy + std::sin(a) * rr;
    }
    if (pleine) { drawPoly(xy, 10, rgba); return; }
    for (int i = 0; i < 10; i++) {
        const int j = (i + 1) % 10;
        drawLine(xy[i * 2], xy[i * 2 + 1], xy[j * 2], xy[j * 2 + 1], 0.0012f, rgba);
    }
}
// (27/12 15h, demande du joueur) "les etoiles et le pointeur bougent dans tous les sens quand je tourne la camera".
// La position a l'ecran est calculee avec la camera de l'image en cours, mais le dessin n'apparait qu'a l'image suivante :
// pendant une rotation, la marque traine derriere sa cible. Le mod n'a pas de fonction pour dessiner dans le monde ;
// il ANTICIPE donc : la position est avancee du deplacement mesure depuis l'image precedente (une image d'avance).
// Sans rotation, rien ne change. [policier] avance_affichage (en centiemes d'image, defaut 100 ; 0 coupe).
// (27/12 soir, demande du joueur : "garde les etoiles et le selecteur de voiture mais ameliore leur rafraichissement")
// Trois changements : la position vient de worldToScreen de ViceHook (la camera de l'image, sans passer par le jeu), le
// temps est mesure au compteur fin (GetTickCount64 avance par pas de 15 ms : l'avance calculee sautait), et la vitesse a
// l'ecran est lissee sur quelques images au lieu de reprendre le dernier ecart brut (qui tremblait).
struct EcranVu { Entity e; float x, y, vx, vy; double t; };
EcranVu g_ecranBrut;  // la derniere mesure brute (position, vitesse a l'ecran par seconde, instant), pour le dessin a chaque image
double ecranTemps() {  // secondes, compteur fin
    static double inv = 0.;
    LARGE_INTEGER q;
    if (inv == 0.) QueryPerformanceFrequency(&q), inv = 1. / static_cast<double>(q.QuadPart);
    QueryPerformanceCounter(&q);
    return static_cast<double>(q.QuadPart) * inv;
}
bool ecranStable(Entity e, const Vector3& p, float* ox, float* oy) {
    float x = -1.f, y = -1.f;
    bool vu = false;
    static int parVh = -1;
    if (parVh < 0) parVh = GetPrivateProfileIntW(L"policier", L"ecran_vicehook", 1, g_ini.c_str()) ? 1 : 0;
    if (parVh == 1) vu = worldToScreen(&p, &x, &y) != FALSE;
    if (!vu) {  // repli : la fonction du jeu
        alignas(16) uint64_t sx[2] = {}, sy[2] = {};
        essaiDebut(L"coord_ecran");
        vu = GRAPHICS::GET_SCREEN_COORD_FROM_WORLD_COORD(p, reinterpret_cast<Any>(sx), reinterpret_cast<Any>(sy)) != FALSE;
        essaiFin(L"coord_ecran");
        std::memcpy(&x, sx, 4), std::memcpy(&y, sy, 4);
    }
    *ox = x, *oy = y;
    if (!vu || !(x > 0.f && x < 1.f && y > 0.f && y < 1.f)) return false;
    static std::vector<EcranVu> vus;
    static int avance = -1;
    static double luT = 0.;
    const double t = ecranTemps();
    if (avance < 0 || t - luT > 5.) luT = t, avance = static_cast<int>(GetPrivateProfileIntW(L"policier", L"avance_affichage", 100, g_ini.c_str()));
    EcranVu* a = nullptr;
    for (EcranVu& k : vus)
        if (k.e == e) a = &k;
    if (!a) {
        if (vus.size() >= 24) vus.erase(std::remove_if(vus.begin(), vus.end(), [t](const EcranVu& k) { return t - k.t > 1.; }), vus.end());
        if (vus.size() < 24) vus.push_back({e, x, y, 0.f, 0.f, t});
        g_ecranBrut = {e, x, y, 0.f, 0.f, t};
        return true;
    }
    const float dt = static_cast<float>(t - a->t), dx = x - a->x, dy = y - a->y;
    const bool suite = dt > 0.0005f && dt <= 0.060f && std::fabs(dx) < 0.06f && std::fabs(dy) < 0.06f;  // l'image d'avant, sans saut
    if (suite) a->vx = a->vx * 0.45f + (dx / dt) * 0.55f, a->vy = a->vy * 0.45f + (dy / dt) * 0.55f;
    else a->vx = 0.f, a->vy = 0.f;
    a->x = x, a->y = y, a->t = t;
    g_ecranBrut = *a;
    if (suite && avance > 0) {  // une image d'avance, a la vitesse lissee
        const float k = static_cast<float>(avance) * 0.01f * dt;
        *ox = std::clamp(x + a->vx * k, 0.f, 1.f), *oy = std::clamp(y + a->vy * k, 0.f, 1.f);
    }
    return true;
}
// (27/12 19h30) MESURE du journal : "script ticks: 30.0 per second". Les fibres du mod tournent 30 fois par seconde alors
// que le jeu affiche 144 images : une marque placee par la fibre restait immobile 4 a 5 images pendant que le monde
// bougeait dessous, d'ou le tremblement. Les etoiles et le pointeur sont donc DESSINES A CHAQUE IMAGE, dans le rappel de
// presentation de ViceHook (presentRegister) : la fibre ne fait plus que mesurer (position et vitesse a l'ecran), et le
// rappel avance chaque marque du temps ecoule depuis la mesure. [policier] etoiles_par_image=0 rend le dessin par la fibre.
#include "pp_image.h"
struct Marque { int genre; float x, y, vx, vy, ax, ay; double t; int nb; float r; uint32_t c; bool pleine; uint64_t cle = 0; };  // genre 0 : etoiles ; 1 : pointeur
uint64_t marqueCle(int genre, Entity e) {
    // (28/12, RETOUR DU JOUEUR : "quand 2 criminels sont cote a cote, les etoiles se mettent sur un seul personnage")
    // CAUSE : l'identifiant d'un personnage fait 16 octets (deux nombres de 64 bits, types.h de ViceHook) et la cle
    // n'en prenait que les 8 premiers : deux personnages qui ne different que par la seconde moitie avaient la MEME cle,
    // donc un seul suivi de position pour les deux (leurs etoiles se dessinaient au meme endroit). La cle melange
    // maintenant les deux moities.
    uint64_t k = e.a * 0x9E3779B97F4A7C15ull;
    k ^= k >> 32;
    k = (k ^ e.b) * 0xC2B2AE3D27D4EB4Full;
    k ^= k >> 29;
    return (k & ~0xFull) | static_cast<uint64_t>(genre + 1);
}
// (27/12 22h30, RETOUR DU JOUEUR : "a -60 ms c'est mieux mais quand je tourne ca fait gauche droite tres vite, pas
// fluide ; peut-etre la generation d'images x2 ?") MESURES : le jeu presente 60 vraies images par seconde (7170 en
// 120 s ; la generation d'images double ensuite, apres ce dessin), les scripts mesurent 30 fois par seconde, et le bon
// calage trouve par le joueur est un RETARD de 60 ms. Avec un retard, la marque etait reculee le long de sa vitesse
// estimee : la moindre erreur de vitesse, multipliee par 60 ms, la faisait battre d'une image a l'autre.
// CORRECTION : plus aucune vitesse. Le rappel garde les dernieres mesures de chaque marque (instant, position) et, a
// chaque image, prend la position a l'instant "maintenant + calage" ENTRE les deux mesures qui l'encadrent. Le retard
// de 60 ms depasse l'ecart entre deux mesures (33 ms) : il y a toujours deux vraies mesures de part et d'autre.
// (La frequence des mesures ne peut pas etre augmentee : c'est celle des scripts du jeu.)
struct MarqueSuivi { uint64_t cle = 0; int n = 0; double t[8] = {}; float x[8] = {}, y[8] = {}; double vuT = 0.; float ox = 0.f, oy = 0.f, alpha = 0.f; bool sorti = false; long long vuP = 0; Marque der{}; };
MarqueSuivi g_mqSuivi[48];
long long g_mqP = 0;  // numero de l'image presentee
float g_mqAlpha = 1.f;
// (28/12 23h, RETOUR DU JOUEUR : "beaucoup mieux ; eviter les teleportations des etoiles dans le vide et lier une image
// a l'autre pour que ce soit lisse") Chaque marque garde sa derniere position DESSINEE : la suivante s'en approche de
// 60 % par image (les images sont liees entre elles), une marque neuve ou qui a saute APPARAIT en fondu la ou elle est
// (5 images) au lieu de traverser l'ecran, et une marque qui disparait s'efface en fondu sur place.
bool marqueLisse(MarqueSuivi* s, const Marque& m, float* ox, float* oy) {
    if (!s->sorti) s->ox = *ox, s->oy = *oy, s->sorti = true;
    else s->ox += (*ox - s->ox) * 0.6f, s->oy += (*oy - s->oy) * 0.6f;
    *ox = s->ox, *oy = s->oy;
    s->alpha = std::min(1.f, s->alpha + 0.2f), g_mqAlpha = s->alpha;
    s->der = m, s->vuP = g_mqP;
    return true;
}
bool marqueOu(const Marque& m, double maintenant, double mesure, double D, float* ox, float* oy) {  // MESURE : numero de la mesure publiee ; D : numero (fractionnaire) a montrer  // fil de presentation seulement
    MarqueSuivi* s = nullptr;
    MarqueSuivi* libre = nullptr;
    for (MarqueSuivi& k : g_mqSuivi) {
        if (k.cle == m.cle && k.n) { s = &k; break; }
        if (!libre && (!k.n || maintenant - k.vuT > 0.5)) libre = &k;
    }
    if (!s) {
        if (!libre) { *ox = m.x, *oy = m.y, g_mqAlpha = 1.f; return true; }
        s = libre, *s = MarqueSuivi{}, s->cle = m.cle;
    }
    s->vuT = maintenant;
    if (s->n && (mesure - s->t[s->n - 1] > 4.5 || std::fabs(m.x - s->x[s->n - 1]) > 0.12f || std::fabs(m.y - s->y[s->n - 1]) > 0.12f)) s->n = 0, s->sorti = false, s->alpha = 0.f;  // trou ou saut : on repart, en fondu
    if (!s->n || mesure > s->t[s->n - 1]) {  // une mesure neuve
        if (s->n == 8) {
            for (int i = 1; i < 8; i++) s->t[i - 1] = s->t[i], s->x[i - 1] = s->x[i], s->y[i - 1] = s->y[i];
            s->n = 7;
        }
        s->t[s->n] = mesure, s->x[s->n] = m.x, s->y[s->n] = m.y, s->n++;
    }
    const double T = D;
    const int n = s->n;
    if (n == 1 || T <= s->t[0]) { *ox = s->x[0], *oy = s->y[0]; return marqueLisse(s, m, ox, oy); }
    int j = n - 1;  // les deux mesures qui encadrent T ; au-dela de la derniere, les deux dernieres prolongees (50 ms au plus)
    while (j > 1 && s->t[j - 1] > T) j--;
    const double span = s->t[j] - s->t[j - 1];
    double k = span > 1e-4 ? (T - s->t[j - 1]) / span : 1.;
    if (k > 1.) k = 1.;  // jamais au-dela de la derniere mesure
    *ox = s->x[j - 1] + (s->x[j] - s->x[j - 1]) * static_cast<float>(k), *oy = s->y[j - 1] + (s->y[j] - s->y[j - 1]) * static_cast<float>(k);
    return marqueLisse(s, m, ox, oy);
}
SRWLOCK g_mqVerrou = SRWLOCK_INIT;
Marque g_mq[40];
int g_mqN = 0, g_mqPresent = -1;
long long g_mqSeq = 0;  // numero de la derniere mesure publiee (une par tour de script, donc une par vraie image du jeu)
std::atomic<int> g_mqRatio{0};  // images presentees par mesure, en centiemes (journal)
double g_mqT = 0.;
float g_mqDecalage = 0.f;
void marqueDessiner(const Marque& m, float x, float y) {
    if (!(x > 0.f && x < 1.f && y > 0.f && y < 1.f)) return;
    if (m.genre == 1) {  // une pointe vers le bas, en trois traits qui retrecissent
        const float w = 0.0090f, h = 0.0030f;
        drawRect(x - w * 0.5f, y - 0.012f, w, h, m.c);
        drawRect(x - w * 0.30f, y - 0.012f + h, w * 0.60f, h, m.c);
        drawRect(x - w * 0.12f, y - 0.012f + h * 2.f, w * 0.24f, h, m.c);
        return;
    }
    const float pas = m.r * 2.4f * 0.5625f;
    for (int k = 0; k < m.nb; k++) dessinerEtoile(x + (static_cast<float>(k) - static_cast<float>(m.nb - 1) * 0.5f) * pas, y - 0.012f, m.r, m.c, m.pleine);
}
float g_mqLum = 1.f;
void marquesImage(const VhPresent* info, void*) {  // sur le fil qui presente l'image : aucune fonction du jeu ici, seulement du dessin Direct3D 12 (pp_image.h)
    img::appels++;
    if (img::etat < 0 || !info || info->width <= 0 || info->height <= 0) return;
    img::formatVu = info->format;
    img::luminosite = g_mqLum * (info->format == 10u ? 2.5f : 1.f);  // 10 : image en virgule flottante (HDR scRGB), ou 1.0 est sombre
    Marque l[40];
    AcquireSRWLockShared(&g_mqVerrou);
    const int n = std::clamp(g_mqN, 0, 40);
    const double tp = g_mqT;
    const long long seq = g_mqSeq;
    for (int i = 0; i < n; i++) l[i] = g_mq[i];
    ReleaseSRWLockShared(&g_mqVerrou);
    const double t = ecranTemps();
    // (28/12, RETOUR DU JOUEUR : "les etoiles scintillent et ne sont pas stables") FAITS MESURES dans les journaux de
    // l'essai de 21h35 : le generateur d'images calcule 30,2 images par seconde (9745 en 323 s), les scripts font 30,0
    // tours par seconde, et ce rappel voit 60 images par seconde. Le jeu calcule donc 30 VRAIES images, et une image sur
    // deux qui passe ici est une image FABRIQUEE entre deux vraies. Les deux images d'une paire sont remises a l'ecran
    // a des instants irreguliers : placer les etoiles d'apres L'HEURE (ce que je faisais) les faisait sauter d'une image
    // a l'autre, d'ou le scintillement. CORRECTION : plus aucune heure. Chaque mesure porte un numero ; a chaque image
    // presentee le numero a montrer avance d'un pas FIXE (une demi-mesure quand il passe deux images par mesure, pas
    // mesure sur les huit dernieres mesures), recale sans a-coup sur "derniere mesure - retard". Le retard se regle au
    // menu F5 (barre "Calage des etoiles", en images, par huitiemes).
    static long long seqVu = -1;
    static int depuis = 0, hist[8] = {2, 2, 2, 2, 2, 2, 2, 2}, histN = 0;
    static double D = 0., pasD = 0.5;
    const double retard = static_cast<double>(g_calage) * 0.125;
    D += pasD;
    depuis++;
    if (seq != seqVu) {
        if (seqVu >= 0 && seq == seqVu + 1 && depuis >= 1 && depuis <= 8) {
            hist[histN++ & 7] = depuis;
            int tri[8];
            std::copy(hist, hist + 8, tri);
            std::sort(tri, tri + 8);
            pasD = 1. / static_cast<double>(tri[4]);
            g_mqRatio = (tri[0] + tri[1] + tri[2] + tri[3] + tri[4] + tri[5] + tri[6] + tri[7]) * 100 / 8;
        }
        const double e = static_cast<double>(seq) - retard - D;
        if (std::fabs(e) > 0.75) D = static_cast<double>(seq) - retard;  // saut (pause, image perdue) : on se recale d'un coup
        else D += e * 0.05;
        seqVu = seq, depuis = 0;
    }
    if (D > static_cast<double>(seq)) D = static_cast<double>(seq);
    static ImgSommet sommets[img::kSommets];
    img::Trace tr{sommets, 0, img::kSommets, static_cast<float>(info->width) / static_cast<float>(info->height), 1.f / static_cast<float>(info->height), 1, 1, 1, 1};
    g_mqP++;
    const auto dessine = [&tr](const Marque& m, float x, float y, float a) {
        if (!(x > 0.f && x < 1.f && y > 0.f && y < 1.f) || a <= 0.f) return;
        const float X = x * tr.aspect, Y = y - 0.012f;
        img::couleur(tr, (m.c & 0xFFFFFF00u) | static_cast<uint32_t>(static_cast<float>(m.c & 0xFFu) * std::min(a, 1.f)));
        if (m.genre == 1) {  // le pointeur : une pointe vers le bas
            const float w = 0.0080f, h = 0.0095f;
            const float xy[6] = {X - w, Y, X + w, Y, X, Y + h};
            img::plein(tr, X, Y + h * 0.33f, xy, 3);
            return;
        }
        const float pas = m.r * 2.4f;
        for (int k = 0; k < m.nb; k++) img::etoile(tr, X + (static_cast<float>(k) - static_cast<float>(m.nb - 1) * 0.5f) * pas, Y, m.r, m.pleine);
    };
    if (t - tp <= 0.12) {  // sinon la fibre ne mesure plus (menu, pause, chargement) : rien
        for (int i = 0; i < n; i++) {
            const Marque& m = l[i];
            float x = m.x, y = m.y;
            g_mqAlpha = 1.f;
            marqueOu(m, t, static_cast<double>(seq), D, &x, &y);
            dessine(m, x, y, g_mqAlpha);
        }
        for (MarqueSuivi& k : g_mqSuivi)  // celles qui viennent de disparaitre : fondu sur place
            if (k.n && k.sorti && k.vuP != g_mqP && k.alpha > 0.f) {
                k.alpha -= 0.2f;
                if (k.alpha <= 0.f) k.n = 0, k.sorti = false, k.alpha = 0.f;
                else dessine(k.der, k.ox, k.oy, k.alpha);
            }
    }
    if (img::dessiner(info, sommets, tr.n)) img::vivantT = t;
}
bool marquesParImage() {
    static int veut = -1;
    if (veut < 0) {
        // (27/12 21h30) etoiles et pointeur dessines dans l'image du jeu, a chaque image (pp_image.h). La fibre dessine
        // elle-meme tant que ce dessin n'est pas pret, et le reprend s'il s'arrete. etoiles_par_image=0 le coupe.
        veut = GetPrivateProfileIntW(L"policier", L"etoiles_par_image", 1, g_ini.c_str()) ? 1 : 0;
        g_mqLum = std::clamp(static_cast<float>(GetPrivateProfileIntW(L"policier", L"luminosite_image", 100, g_ini.c_str())) * 0.01f, 0.05f, 20.f);
        if (veut) g_mqPresent = presentRegister(marquesImage, nullptr);
        logf("affichage : etoiles et pointeur %s (presentRegister : %d)", veut && g_mqPresent > 0 ? "dessines dans l'image du jeu, a chaque image, des que le dessin est pret" : "dessines par la fibre, 30 fois par seconde", g_mqPresent);
    }
    static int dit = 0;
    static double ditT = 0.;
    const int e = img::etat;
    const double t = ecranTemps();
    const bool vivant = veut == 1 && g_mqPresent > 0 && e == 1 && t - img::vivantT.load() < 0.25;
    if (veut == 1 && (dit != (vivant ? 1 : e < 0 ? -1 : 2) || t - ditT > 120.)) {
        const bool change = dit != (vivant ? 1 : e < 0 ? -1 : 2);
        dit = vivant ? 1 : e < 0 ? -1 : 2, ditT = t;
        if (e < 0) { if (change) logf("affichage : dessin dans l'image du jeu IMPOSSIBLE (etape %d) : la fibre dessine, 30 fois par seconde", img::raison.load()); }
        else if (vivant) logf("affichage : dessin dans l'image du jeu %s : %lld images vues, %lld dessinees, format %u", change ? "EN MARCHE" : "toujours en marche", img::appels.load(), img::dessins.load(), img::formatVu.load()), logf("affichage : %.2f images presentees par mesure (2 = generation d'images x2) ; retard regle : %.2f image", g_mqRatio.load() * 0.01, g_calage * 0.125);
        else if (change) logf("affichage : aucune image ne passe par le rappel pour l'instant (%lld vues) : la fibre dessine", img::appels.load());
    }
    return vivant;
}
void affichage() {
    for (;;) {
        Marque marques[40];
        int nMarques = 0;
        if (g_menu) dessinerMenu();
        telGarder();
        telDessin();
        if (g_service.actif && !g_menu) pcDessin();
        if (!g_service.actif && cfg.actif && !g_menu) apprendreAutoJoueur(GetTickCount64());  // les voitures de police s'apprennent aussi hors service
        if (g_service.actif && !g_menu) {  // (26/12) un petit marqueur sur le vehicule que la roue prendrait (blanc), ou sur celui du controle (jaune)
            pcMarqueTick(GetTickCount64());
            apprendreAutoJoueur(GetTickCount64());
            suiviVitesses(GetTickCount64());
            if (g_pcMarque.valid() && ENTITY::DOES_ENTITY_EXIST(g_pcMarque)) {
                Vector3 p = ouEst(g_pcMarque);
                p.z += 1.55f;
                float x = 0.f, y = 0.f;
                const bool vuEcran = ecranStable(g_pcMarque, p, &x, &y);
                if (vuEcran && x > 0.f && x < 1.f && y > 0.f && y < 1.f && nMarques < 40)
                    marques[nMarques++] = {1, g_ecranBrut.x, g_ecranBrut.y, g_ecranBrut.vx, g_ecranBrut.vy, x, y, g_ecranBrut.t, 0, 0.f, g_pcMarqueTenu ? 0xFFD030E0u : 0xFFFFFFE0u, false, marqueCle(1, g_pcMarque)};
            }
        }
        if (g_menu && OPTIONS[g_choix].v == &g_calage) {  // (27/12 22h) reglage du calage : trois etoiles d'essai sur la voiture la plus proche
            static std::vector<Vehicle> pres;
            static ULONGLONG cherT = 0;
            static Vehicle essaiV;
            const ULONGLONG te = GetTickCount64();
            const Ped moiE = PLAYER::PLAYER_PED_ID();
            if (te - cherT > 1500 || !essaiV.valid() || !ENTITY::DOES_ENTITY_EXIST(essaiV)) {
                cherT = te, essaiV = Vehicle{};
                const Vehicle mien = vivant(moiE) ? pcAutoDe(moiE) : Vehicle{};
                pcVehiculesPres(g_ici, 45.f, pres);
                float mieux = 1e9f;
                for (const Vehicle w : pres) {
                    if (!pcExiste(w) || w == mien) continue;
                    const float d = dist(ouEst(w), g_ici);
                    if (d > 4.f && d < mieux) mieux = d, essaiV = w;
                }
            }
            if (essaiV.valid() && ENTITY::DOES_ENTITY_EXIST(essaiV)) {
                Vector3 p = ouEst(essaiV);
                p.z += 1.55f;
                float x = 0.f, y = 0.f;
                if (ecranStable(essaiV, p, &x, &y) && x > 0.f && x < 1.f && y > 0.f && y < 1.f && nMarques < 40)
                    marques[nMarques++] = {0, g_ecranBrut.x, g_ecranBrut.y, g_ecranBrut.vx, g_ecranBrut.vy, x, y, g_ecranBrut.t, 3, 0.0085f, 0xFFD030FFu, true, marqueCle(2, essaiV)};
            }
        }
        if (g_telPretAff() && g_telCurseurAff()) {  // la tuile 911 a le curseur : son nom, que le jeu n'affiche pas
            stPanneau(0.395f, 0.840f, 0.21f, 0.066f);
            stLisere(0.395f, 0.840f, 0.21f);
            stTitre(T("911  -  POLICE"), 0.5f, 0.851f, 0.027f, ST_TEXTE, 1);
            ecrire("Validez pour appeler la police", 0.5f, 0.882f, 0.016f, ST_SOURD, 1);
        }
        if (cfg.actif) {
            const ULONGLONG t = GetTickCount64();
            if (cfg.avis) {
                // (21/12) le bandeau du haut (etoiles, enquete, appel au 911, menace) est retire : il reste les etoiles sur les suspects
                // les etoiles au-dessus de chaque suspect (20/12) : utile quand il y en a plusieurs
                if (cfg.surTete && essai(L"coord_ecran") >= 0)
                    for (const Fautif& f : g_fautifs) {
                        const int montre = f.jeu >= 1 ? f.jeu : f.niveau;  // les etoiles de son dossier du jeu ; sans dossier, celles du mod
                        if (montre < 1 || !ENTITY::DOES_ENTITY_EXIST(f.e)) continue;
                        Vector3 p = ouEst(f.e);
                        const float d = dist(p, g_ici);
                        if (d > 120.f) continue;
                        p.z += 1.15f;
                        float x = 0.f, y = 0.f;
                        const bool vuEcran = ecranStable(f.e, p, &x, &y);
                        static int dit = 0;
                        if (dit < 3) dit++, logf("etoiles sur la tete : %s a %.0f m : visible %d, ecran %.3f %.3f", nom(f.e), d, static_cast<int>(vuEcran), x, y);
                        if (!vuEcran || !(x > 0.f && x < 1.f && y > 0.f && y < 1.f)) continue;
                        const bool repere = f.repereT && t - f.repereT < 5000;  // vides : recherche ; pleines : repere par la police
                        const int nb = std::min(6, montre);
                        // (27/12 soir) taille continue avec la distance (plus de saut a 15 et 40 m) et fondu au loin
                        const float r = 0.0050f + 0.0025f * std::clamp((45.f - d) / 35.f, 0.f, 1.f);
                        const uint32_t ce = 0xFFFFFF00u | static_cast<uint32_t>(216.f * std::clamp((120.f - d) / 20.f, 0.f, 1.f));
                        if (nMarques < 40)  // dessinees en polygones (22/12), par marqueDessiner
                            marques[nMarques++] = {0, g_ecranBrut.x, g_ecranBrut.y, g_ecranBrut.vx, g_ecranBrut.vy, x, y, g_ecranBrut.t, nb, r, ce, repere, marqueCle(0, f.e)};
                        // (22/12) le delai de 60 s avant "echappe" court toujours, mais il n'est pas affiche
                    }
            }
            // (21/12) le fil radio a l'ecran est retire : les annonces restent dans le journal
        }
        if (marquesParImage()) {  // la fibre publie ses mesures ; le rappel de presentation dessine a chaque image
            AcquireSRWLockExclusive(&g_mqVerrou);
            for (int i = 0; i < nMarques; i++) g_mq[i] = marques[i];
            g_mqN = nMarques, g_mqT = ecranTemps(), g_mqSeq++;
            ReleaseSRWLockExclusive(&g_mqVerrou);
        } else
            for (int i = 0; i < nMarques; i++) marqueDessiner(marques[i], marques[i].ax, marques[i].ay);
        WAIT(0);
    }
}

// ---- enregistreur de la recherche du jeu (lecture seule) -------------------------------------------------------------
// Pour calquer la police du mod sur celle du jeu : tant que VOUS etes recherche, le journal note vos etoiles, le score
// que le jeu vous compte, les policiers du jeu autour de vous (combien, a pied ou en voiture, a quelle distance) et ce
// que vous faites. Rien n'est modifie. Chaque fonction de lecture jamais essayee est protegee.
ULONGLONG g_jeTire;  // la derniere image ou vous avez tire
int lireProtege(const wchar_t* cle, int (*f)(int), int arg) {
    if (essai(cle) < 0) return -1;
    essaiDebut(cle);
    const int v = f(arg);
    essaiFin(cle);
    return v;
}
void enregistrer(ULONGLONG t) {
    static ULONGLONG vu = 0, depuis = 0, debut = 0, sansFlic = 0;
    static int avant = 0, scoreAvant = -2, flicsAvant = -1;
    static bool seuils = false;
    const Ped moi = PLAYER::PLAYER_PED_ID();
    const int n = g_recherche;
    if (!seuils) {  // le bareme du jeu, une fois
        seuils = true;
        const int maxi = lireProtege(L"lire_maxi_recherche", [](int) { return PLAYER::GET_MAX_WANTED_LEVEL(); }, 0);
        int s[7] = {};
        for (int i = 1; i <= 6; i++) s[i] = lireProtege(L"lire_seuils", [](int k) { return PLAYER::GET_WANTED_LEVEL_THRESHOLD(k); }, i);
        logf("recherche : bareme du jeu : maximum %d etoiles ; seuils de score : %d, %d, %d, %d, %d, %d", maxi, s[1], s[2], s[3], s[4], s[5], s[6]);
    }
    if (n == 0 && avant == 0) return;
    static Ped lui;
    lui = moi;
    const int score = lireProtege(L"lire_score", [](int) { return LAW::GET_WANTED_SCORE(lui); }, 0);
    int pied = 0, autoN = 0, combat = 0;
    float pres = 1e9f, loin = 0.f;
    for (const Vu& v : g_vus) {
        if (!v.police || v.notre || estRenfort(v.e)) continue;  // les policiers du jeu seulement, pas ceux du mod
        const float d = dist(v.ou, g_ici);
        PED::IS_PED_IN_ANY_VEHICLE(v.e, FALSE, FALSE, FALSE) ? autoN++ : pied++;
        combat += PED::IS_PED_IN_COMBAT(v.e, moi) != FALSE;
        pres = std::min(pres, d), loin = std::max(loin, d);
    }
    const int flics = pied + autoN;
    if (n != avant) {
        if (avant == 0) debut = t;
        logf("recherche : ETOILES %d -> %d (score %d), %.0f s apres la premiere etoile, %.0f s a %d etoile(s) ; police du jeu : %d a pied, %d en voiture",
             avant, n, score, (t - debut) / 1000.f, depuis ? (t - depuis) / 1000.f : 0.f, avant, pied, autoN);
        depuis = t, avant = n;
        if (n == 0) return;
    }
    if (flics > flicsAvant && flicsAvant >= 0) logf("recherche : un policier du jeu de plus (%d -> %d), le plus proche a %.0f m, le plus loin a %.0f m", flicsAvant, flics, pres, loin);
    flicsAvant = flics;
    if (combat) sansFlic = t;
    const bool tir = t - g_jeTire < 2000;
    if (t - vu < 2000 && score == scoreAvant) return;
    vu = t, scoreAvant = score;
    const bool enAuto = PED::IS_PED_IN_ANY_VEHICLE(moi, FALSE, FALSE, FALSE) != FALSE;
    logf("recherche : %d etoile(s), score %d, police du jeu %d a pied + %d en voiture (%d sur vous), de %.0f a %.0f m ; vous : %s%s, hors combat depuis %.0f s",
         n, score, pied, autoN, combat, flics ? pres : -1.f, loin, enAuto ? "en voiture" : "a pied", tir ? ", vous tirez" : "", sansFlic ? (t - sansFlic) / 1000.f : 0.f);
}

// ---- le 911 sur le telephone du jeu (21/12) ---------------------------------------------------------------------------
// Une tuile de plus sur l'ecran d'accueil du telephone (phoneAppAdd de ViceHook, icone grise du jeu : le jeu n'affiche
// pas de nom pour elle). Le jeu annonce sur son canal "cellphone" quelle tuile a le curseur (item_focused) et quand une
// tuile est validee (item_selected) ; ces annonces sont seulement lues au passage (nativeWatch), jamais retirees. Quand
// la tuile 911 a le curseur, le mod l'ecrit a l'ecran ; validee, elle appelle la police comme F8.
constexpr uint32_t TEL_APP = hachage("policepatrouille911");
constexpr uint64_t TEL_ICONE = 0x9F9F2856EB95939Eull;  // APP_ICON_POLICE_SCANNER, une icone de police du jeu (22/12 ; avant : APP_ICON_DEFAULT 0x7F76BAFA77B67264, grise)
constexpr uint64_t TEL_LIRE = 0x0D8086C86FDC8EFCull;   // EVENTS_UI_PEEK_MESSAGE(canal, sortie)
constexpr uint32_t TEL_CANAL = hachage("cellphone"), TEL_CURSEUR = hachage("item_focused"), TEL_VALIDE = hachage("item_selected"), TEL_SORTIE = hachage("temp_exit_screen");
std::atomic<uint32_t> g_telCurseur{0}, g_telEvt{0}, g_telParam{0};
std::atomic<int> g_telValide{0}, g_telNb{0};
bool g_telPret = false;
void telLu(uint64_t, const uint64_t* args, int argc, const uint64_t* ret) {  // fil du jeu : copier et rendre la main
    if (argc < 2 || !ret || !(ret[0] & 0xFF) || static_cast<uint32_t>(args[0]) != TEL_CANAL) return;
    uint64_t c[2];
    __try {
        memcpy(c, reinterpret_cast<const void*>(args[1]), sizeof(c));
    } __except (EXCEPTION_EXECUTE_HANDLER) {
        return;
    }
    const uint32_t evt = static_cast<uint32_t>(c[0]), param = static_cast<uint32_t>(c[1]);
    if (evt == TEL_CURSEUR) g_telCurseur = param;
    else if (evt == TEL_VALIDE && param == TEL_SORTIE) g_telCurseur = 0;
    else if (evt == TEL_VALIDE && g_telCurseur == TEL_APP) g_telValide++;
    if (evt != g_telEvt || param != g_telParam) g_telEvt = evt, g_telParam = param, g_telNb++;
}
bool g_telPretAff() { return g_telPret; }
bool g_telCurseurAff() { return g_telCurseur == TEL_APP; }
void telInstaller() {
    if (!cfg.telephone || essai(L"telephone") < 0) return;
    essaiDebut(L"telephone");
    g_telPret = nativeWatch(TEL_LIRE, &telLu) && phoneAppAdd(TEL_APP, TEL_ICONE);
    essaiFin(L"telephone");
    logf("telephone : tuile 911 %s", g_telPret ? "ajoutee (elle apparait a la prochaine ouverture du telephone)" : "refusee par ViceHook ou par cette version du jeu");
}
bool arAmbulance(ULONGLONG t);
// ---- l'application Police du telephone (28/12, demande du joueur) -------------------------------------------------------
// "Dans le telephone, en mode policier : la police, l'ambulance, le medecin, un profil de metier (grade, barre d'XP,
// arretes, tues...) et une armurerie dont les armes sont grisees tant que le grade ne les ouvre pas."
// EN SERVICE, valider la tuile Police n'appelle plus directement : elle ouvre une application DESSINEE SUR L'ECRAN DU
// TELEPHONE (phoneScreenShow de ViceHook, image de 512 x 1024). Tant qu'elle est ouverte, la croix, A et B de la manette
// et le clavier sont gardes pour elle (blockGameInput, comme le menu F5) : le telephone ne bouge pas derriere.
// B / Echap : retour, puis fermeture (le telephone reste ouvert sur son accueil). Hors service, la tuile appelle la
// police comme avant. ViceHook ne sait ni retirer ni renommer les tuiles du jeu : une seule tuile, celle du mod.
// Si le telephone refuse le dessin, la meme page est dessinee a droite de l'ecran. [police] tel_app=0 : ancien appel
// direct ; [police] tel_ecran=0 : toujours a droite de l'ecran.
// (28/12 soir, RETOUR DU JOUEUR : "que l'application ouvre une fenetre qui fait les 2/4 de l'ecran, au centre, avec toutes
// les infos, stylee comme un systeme de police high-tech, les grades et l'armurerie bien classes") L'application n'est
// plus dessinee sur le petit ecran du telephone : c'est un TERMINAL au centre de l'ecran (la moitie de la largeur), avec
// en haut le profil (grade, barre d'XP, paie, Zombix, compteurs), a gauche le menu (police, ambulance, medecin, grades,
// armurerie) et a droite le detail : bareme REEL des primes au grade en cours, tableau des grades, armurerie par famille.
enum { TA_FERME = 0, TA_OUVERT };
int g_telApp = TA_FERME, g_telSel = 0, g_telZone = 0, g_telFam = 0, g_telArme = 0;
ULONGLONG g_telOuvertT = 0, g_telMedecinT = 0;
bool g_telVuOuvert = false;
int g_telFaire = 0;        // 1 police, 2 ambulance, 3 pompiers, 4 medecin : fait par la fibre principale
uint32_t g_telDonner = 0;  // une arme a donner par la fibre principale
struct TelCadre { float x, y, w, h; } g_tc{0.25f, 0.14f, 0.50f, 0.72f};
const uint32_t TC_FOND = 0x07101CF4, TC_TETE = 0x0E2238FF, TC_CARTE = 0x122036FF, TC_CHOIX = 0x1B4F8FFF, TC_CYAN = 0x35D0FFFF, TC_BLANC = 0xF4F7FBFF,
               TC_GRIS = 0x9AA7BDFF, TC_SOMBRE = 0x55627AFF, TC_OR = 0xFFC940FF, TC_VERT = 0x53E08AFF, TC_ROUGE = 0xE5484DFF, TC_RAIL = 0x1C2B44FF, TC_TRAIT = 0x35D0FF50;
void tR(float x, float y, float w, float h, uint32_t c) { drawRect(g_tc.x + x * g_tc.w, g_tc.y + y * g_tc.h, w * g_tc.w, h * g_tc.h, c); }
void tT(const char* s, float x, float y, float taille, uint32_t c, int al) { drawText(s, g_tc.x + x * g_tc.w, g_tc.y + y * g_tc.h, taille * g_tc.h, c, al); }
void tP(const float* xy, int n, uint32_t c) {
    float q[32];
    n = std::min(n, 16);
    for (int i = 0; i < n; i++) q[i * 2] = g_tc.x + xy[i * 2] * g_tc.w, q[i * 2 + 1] = g_tc.y + xy[i * 2 + 1] * g_tc.h;
    drawPoly(q, n, c);
}
void tCadre(float x, float y, float w, float h, uint32_t c) {  // un contour fin
    const float ex = 0.0016f, ey = 0.0026f;
    tR(x, y, w, ey, c), tR(x, y + h - ey, w, ey, c), tR(x, y, ex, h, c), tR(x + w - ex, y, ex, h, c);
}
void tIcone(int quoi, float cx, float cy, float r, uint32_t c) {  // r en hauteur de fenetre ; rx : le meme rayon en largeur
    const float rx = r * (g_tc.h * 9.f) / (g_tc.w * 16.f);
    switch (quoi) {
    case 0: {  // police : l'ecusson
        const float e[10] = {cx - rx * 0.8f, cy - r, cx + rx * 0.8f, cy - r, cx + rx * 0.8f, cy + r * 0.25f, cx, cy + r * 1.1f, cx - rx * 0.8f, cy + r * 0.25f};
        const float i[10] = {cx - rx * 0.5f, cy - r * 0.68f, cx + rx * 0.5f, cy - r * 0.68f, cx + rx * 0.5f, cy + r * 0.1f, cx, cy + r * 0.72f, cx - rx * 0.5f, cy + r * 0.1f};
        tP(e, 5, c), tP(i, 5, TC_TETE);
        tR(cx - rx * 0.3f, cy - r * 0.28f, rx * 0.6f, r * 0.16f, c);
        break;
    }
    case 1:  // ambulance : croix rouge sur fond blanc
        tR(cx - rx, cy - r, rx * 2.f, r * 2.f, TC_BLANC);
        tR(cx - rx * 0.24f, cy - r * 0.72f, rx * 0.48f, r * 1.44f, TC_ROUGE), tR(cx - rx * 0.72f, cy - r * 0.24f, rx * 1.44f, r * 0.48f, TC_ROUGE);
        break;
    case 2:  // medecin : croix blanche sur fond vert
        tR(cx - rx, cy - r, rx * 2.f, r * 2.f, 0x2FB673FF);
        tR(cx - rx * 0.2f, cy - r * 0.66f, rx * 0.4f, r * 1.32f, TC_BLANC), tR(cx - rx * 0.66f, cy - r * 0.2f, rx * 1.32f, r * 0.4f, TC_BLANC);
        break;
    case 5: {  // pompiers : la flamme
        const float f[8] = {cx, cy - r * 1.1f, cx + rx * 0.85f, cy + r * 0.45f, cx, cy + r, cx - rx * 0.85f, cy + r * 0.45f};
        const float d[8] = {cx, cy - r * 0.25f, cx + rx * 0.42f, cy + r * 0.5f, cx, cy + r * 0.85f, cx - rx * 0.42f, cy + r * 0.5f};
        tP(f, 4, 0xFF5A1FFF), tP(d, 4, TC_OR);
        break;
    }
    case 3:  // grades : les barrettes
        for (int k = 0; k < 3; k++) tR(cx - rx * 0.8f, cy - r * 0.85f + static_cast<float>(k) * r * 0.66f, rx * 1.6f, r * 0.38f, c);
        break;
    default:  // armurerie : la mire
        tR(cx - rx, cy - r, rx * 2.f, r * 0.14f, c), tR(cx - rx, cy + r * 0.86f, rx * 2.f, r * 0.14f, c);
        tR(cx - rx, cy - r, rx * 0.14f, r * 2.f, c), tR(cx + rx * 0.86f, cy - r, rx * 0.14f, r * 2.f, c);
        tR(cx - rx * 0.07f, cy - r * 0.62f, rx * 0.14f, r * 1.24f, c), tR(cx - rx * 0.62f, cy - r * 0.07f, rx * 1.24f, r * 0.14f, c);
        break;
    }
}
void tBarreXp(float x, float y, float w, float h) {
    const int g = carGrade();
    const float part = g + 1 < CAR_NB ? std::clamp(static_cast<float>(g_profil.xp - CAR_SEUILS[g]) / static_cast<float>(CAR_SEUILS[g + 1] - CAR_SEUILS[g]), 0.f, 1.f) : 1.f;
    tR(x, y, w, h, TC_RAIL);
    if (part > 0.f) tR(x, y, w * part, h, g + 1 < CAR_NB ? TC_CYAN : TC_OR);
    for (int i = 1; i < 10; i++) tR(x + w * static_cast<float>(i) * 0.1f, y, 0.001f, h, TC_FOND);  // graduations
}
int telArmesDe(int famille, const ArmeFiche** out, int cap) {
    int n = 0;
    for (const ArmeFiche& a : ARMES)
        if (a.famille == famille && n < cap) out[n++] = &a;
    return n;
}
void telPage() {
    char b[200];
    const int g = carGrade();
    drawRect(0.f, 0.f, 1.f, 1.f, 0x00000070);  // le jeu derriere est assombri
    tR(0.f, 0.f, 1.f, 1.f, TC_FOND);
    tCadre(0.f, 0.f, 1.f, 1.f, TC_CYAN);
    // ---- l'en-tete ----
    tR(0.0016f, 0.0026f, 0.9968f, 0.072f, TC_TETE);
    tR(0.f, 0.075f, 1.f, 0.003f, TC_CYAN);
    tIcone(0, 0.030f, 0.037f, 0.023f, TC_OR);
    tT("POLICE  //  TERMINAL", 0.058f, 0.020f, 0.036f, TC_BLANC, 0);
    snprintf(b, sizeof(b), "%s   |   %d XP   |   %d $", T(CAR_GRADES[g]), g_profil.xp, g_pcGainsService);
    tT(b, 0.982f, 0.026f, 0.024f, TC_CYAN, 2);
    // ---- le profil ----
    tR(0.02f, 0.095f, 0.40f, 0.275f, TC_CARTE), tCadre(0.02f, 0.095f, 0.40f, 0.275f, TC_TRAIT);
    tT(T("Profil"), 0.035f, 0.104f, 0.018f, TC_CYAN, 0);
    tT(T(CAR_GRADES[g]), 0.035f, 0.132f, 0.050f, TC_OR, 0);
    for (int i = 0; i < CAR_NB; i++) tR(0.035f + static_cast<float>(i) * 0.0465f, 0.208f, 0.041f, 0.013f, i <= g ? TC_OR : TC_RAIL);
    tBarreXp(0.035f, 0.240f, 0.370f, 0.030f);
    if (g + 1 < CAR_NB) snprintf(b, sizeof(b), "%d / %d XP", g_profil.xp, CAR_SEUILS[g + 1]);
    else snprintf(b, sizeof(b), "%d XP", g_profil.xp);
    tT(b, 0.035f, 0.282f, 0.026f, TC_BLANC, 0);
    if (g + 1 < CAR_NB) snprintf(b, sizeof(b), T("Prochain grade : %s"), T(CAR_GRADES[g + 1]));
    else snprintf(b, sizeof(b), "%s", T("Grade maximal"));
    tT(b, 0.035f, 0.325f, 0.020f, TC_GRIS, 0);
    static const char* const TUILES[10] = {"Paie", "Vie", "Gilet", "Zombix", "Services", "Arrestations", "Neutralis\xC3\xA9s", "Amendes", "Argent gagn\xC3\xA9", "Gains de ce service"};
    for (int i = 0; i < 10; i++) {
        const float x = 0.435f + static_cast<float>(i % 5) * 0.110f, y = 0.095f + static_cast<float>(i / 5) * 0.142f, w = 0.105f;
        tR(x, y, w, 0.133f, TC_CARTE), tR(x, y, w, 0.004f, i == 0 ? TC_OR : TC_TRAIT);
        tT(i == 3 ? "Zombix" : T(TUILES[i]), x + 0.007f, y + 0.014f, 0.0160f, TC_GRIS, 0);
        const int v[10] = {CAR_PAIE[g], carVie(g), 0, CAR_ZOMBIX[g], g_profil.services, g_profil.arrets, g_profil.tues, g_profil.amendes, g_profil.argent, g_pcGainsService};
        if (i <= 1) snprintf(b, sizeof(b), "%d %%", v[i]);
        else if (i == 2) snprintf(b, sizeof(b), "%s", T(CAR_GILET[g] >= 50 ? "Lourd" : CAR_GILET[g] ? "L\xC3\xA9ger" : "Aucun"));
        else if (i == 3) snprintf(b, sizeof(b), "%d / 5", v[i]);
        else snprintf(b, sizeof(b), i >= 8 ? "%d $" : "%d", v[i]);
        tT(b, x + 0.007f, y + 0.062f, i == 2 || i >= 8 ? 0.030f : 0.040f, i == 0 ? TC_OR : i == 9 ? TC_VERT : i == 2 && !CAR_GILET[g] ? TC_SOMBRE : TC_BLANC, 0);
    }
    // ---- le menu ----
    static const char* const MENU[3] = {"Appeler la police", "Grades", "Armurerie"};  // (29/12) pompiers, ambulance et medecin retires a la demande du joueur
    static const int ICONES[3] = {0, 3, 4};
    for (int i = 0; i < 3; i++) {
        const float y = 0.395f + static_cast<float>(i) * 0.100f, h = 0.090f;
        const bool choisi = i == g_telSel;
        tR(0.02f, y, 0.225f, h, choisi ? (g_telZone == 0 ? TC_CHOIX : TC_RAIL) : TC_CARTE);
        if (choisi) tR(0.02f, y, 0.005f, h, TC_CYAN);
        if (choisi && g_telZone == 0) tCadre(0.02f, y, 0.225f, h, TC_CYAN);
        tIcone(ICONES[i], 0.052f, y + h * 0.5f, 0.024f, i <= 1 ? TC_OR : TC_BLANC);
        tT(T(MENU[i]), 0.085f, y + 0.030f, 0.0235f, TC_BLANC, 0);
    }
    // ---- le detail ----
    const float cx = 0.26f, cw = 0.72f, cy = 0.395f, ch = 0.490f;
    tR(cx, cy, cw, ch, TC_CARTE), tCadre(cx, cy, cw, ch, TC_TRAIT);
    if (g_telSel == 0) {  // le bareme reel, au grade en cours
        snprintf(b, sizeof(b), "%s  -  %s %d %%", T("Primes"), T("Paie"), CAR_PAIE[g]);
        tT(b, cx + 0.015f, cy + 0.012f, 0.024f, TC_CYAN, 0);
        for (int i = 0; i < 8; i++) {
            const float y = cy + 0.058f + static_cast<float>(i) * 0.053f;
            if (i % 2 == 0) tR(cx + 0.008f, y, cw - 0.016f, 0.050f, TC_RAIL);
            char nom[80];
            if (i == 0) snprintf(nom, sizeof(nom), "%s", T("Amendes"));
            else if (i == 1) snprintf(nom, sizeof(nom), "%s", T("Arrestation"));
            else snprintf(nom, sizeof(nom), T("%d \xC3\xA9toile(s)"), i - 1);
            tT(nom, cx + 0.020f, y + 0.012f, 0.0225f, i >= 2 ? TC_GRIS : TC_BLANC, 0);
            if (i == 0) snprintf(b, sizeof(b), "%d - %d $", carGain(25), carGain(5000));
            else snprintf(b, sizeof(b), "%d $", carGain(i == 1 ? PC_PRIME_ARRESTATION : CAR_PRIME_TUE[i - 1]));
            tT(b, cx + cw - 0.020f, y + 0.010f, 0.025f, i == 1 ? TC_VERT : TC_BLANC, 2);
        }
    } else if (g_telSel == 1) {  // le tableau des grades
        tT(T("Grades"), cx + 0.015f, cy + 0.012f, 0.024f, TC_CYAN, 0);
        tT("XP", cx + 0.360f, cy + 0.016f, 0.019f, TC_GRIS, 2), tT(T("Paie"), cx + 0.440f, cy + 0.016f, 0.019f, TC_GRIS, 2), tT(T("Vie"), cx + 0.520f, cy + 0.016f, 0.019f, TC_GRIS, 2);
        tT("Zombix", cx + 0.600f, cy + 0.016f, 0.019f, TC_GRIS, 2), tT(T("Armurerie"), cx + cw - 0.015f, cy + 0.016f, 0.019f, TC_GRIS, 2);
        for (int i = 0; i < CAR_NB; i++) {
            const float y = cy + 0.058f + static_cast<float>(i) * 0.053f;
            const uint32_t c = i == g ? TC_BLANC : i < g ? TC_GRIS : TC_SOMBRE;
            if (i == g) tR(cx + 0.008f, y, cw - 0.016f, 0.050f, TC_CHOIX), tR(cx + 0.008f, y, 0.005f, 0.050f, TC_OR);
            else if (i % 2 == 0) tR(cx + 0.008f, y, cw - 0.016f, 0.050f, TC_RAIL);
            for (int k = 0; k <= i; k++) tR(cx + 0.022f + static_cast<float>(k) * 0.008f, y + 0.014f, 0.005f, 0.022f, i <= g ? TC_OR : TC_SOMBRE);
            tT(T(CAR_GRADES[i]), cx + 0.100f, y + 0.012f, 0.0225f, i == g ? TC_OR : c, 0);
            snprintf(b, sizeof(b), "%d", CAR_SEUILS[i]);
            tT(b, cx + 0.360f, y + 0.012f, 0.0225f, c, 2);
            snprintf(b, sizeof(b), "%d %%", CAR_PAIE[i]);
            tT(b, cx + 0.440f, y + 0.012f, 0.0225f, c, 2);
            snprintf(b, sizeof(b), "%d %%", carVie(i));
            tT(b, cx + 0.520f, y + 0.012f, 0.0225f, CAR_GILET[i] && i <= g ? TC_VERT : c, 2);
            snprintf(b, sizeof(b), "%d", CAR_ZOMBIX[i]);
            tT(b, cx + 0.600f, y + 0.012f, 0.0225f, c, 2);
            int ouvertes = 0;
            for (const ArmeFiche& a : ARMES) ouvertes += a.grade <= i;
            snprintf(b, sizeof(b), "%d / %d", ouvertes, ARMES_NB);
            tT(b, cx + cw - 0.015f, y + 0.012f, 0.0225f, c, 2);
        }
    } else {  // l'armurerie : les familles, puis les armes de la famille
        const int nf = static_cast<int>(std::size(ARMES_FAMILLES));
        const ArmeFiche* liste[40];
        for (int f = 0; f < nf; f++) {
            const float y = cy + 0.008f + static_cast<float>(f) * 0.0316f;
            const bool choisi = f == g_telFam;
            if (choisi) tR(cx + 0.006f, y, 0.232f, 0.0296f, g_telZone == 1 ? TC_CHOIX : TC_RAIL), tR(cx + 0.006f, y, 0.004f, 0.0296f, TC_CYAN);
            const int n = telArmesDe(f, liste, 40);
            int ouvertes = 0;
            for (int k = 0; k < n; k++) ouvertes += liste[k]->grade <= g;
            tT(T(ARMES_FAMILLES[f]), cx + 0.018f, y + 0.005f, 0.0185f, ouvertes ? TC_BLANC : TC_SOMBRE, 0);
            snprintf(b, sizeof(b), "%d/%d", ouvertes, n);
            tT(b, cx + 0.232f, y + 0.006f, 0.0165f, ouvertes == n ? TC_VERT : ouvertes ? TC_GRIS : TC_SOMBRE, 2);
        }
        tR(cx + 0.246f, cy + 0.008f, 0.0016f, ch - 0.016f, TC_TRAIT);
        const int n = telArmesDe(g_telFam, liste, 40);
        g_telArme = std::clamp(g_telArme, 0, std::max(n - 1, 0));
        const int vues = 11, debut = std::clamp(g_telArme - 5, 0, std::max(n - vues, 0));
        for (int k = 0; k < vues && debut + k < n; k++) {
            const ArmeFiche& a = *liste[debut + k];
            const bool choisi = debut + k == g_telArme && g_telZone == 2, ferme = a.grade > g, prise = armeChoisie(a.cle);
            const float x = cx + 0.256f, w = cw - 0.264f, y = cy + 0.008f + static_cast<float>(k) * 0.0405f;
            tR(x, y, w, 0.0375f, choisi ? TC_CHOIX : k % 2 ? TC_CARTE : TC_RAIL);
            tR(x, y, 0.004f, 0.0375f, ferme ? TC_SOMBRE : a.service ? TC_OR : prise ? TC_VERT : TC_CYAN);
            if (choisi) tCadre(x, y, w, 0.0375f, TC_CYAN);
            tT(a.nom, x + 0.012f, y + 0.008f, 0.0205f, ferme ? TC_SOMBRE : TC_BLANC, 0);
            const char* etat = ferme ? T(CAR_GRADES[a.grade]) : a.service ? T("DE SERVICE") : prise ? T("\xC3\x89QUIP\xC3\x89" "E") : T("DISPONIBLE");
            tT(etat, x + w - 0.010f, y + 0.010f, 0.0165f, ferme ? TC_SOMBRE : a.service ? TC_OR : prise ? TC_VERT : TC_GRIS, 2);
        }
        snprintf(b, sizeof(b), "%d / %d", n ? g_telArme + 1 : 0, n);
        tT(b, cx + cw - 0.012f, cy + ch - 0.030f, 0.017f, TC_GRIS, 2);
    }
    // ---- le pied ----
    tR(0.02f, 0.905f, 0.96f, 0.002f, TC_TRAIT);
    snprintf(b, sizeof(b), "A : %s      B : %s", T(g_telZone == 2 ? "Prendre / retirer" : "Choisir"), T("Retour"));
    tT(b, 0.5f, 0.930f, 0.022f, TC_GRIS, 1);
}
void telFermer() {
    g_telApp = TA_FERME;
    logf("telephone : terminal de police ferme");
}
void telOuvrir() {
    g_telApp = TA_OUVERT, g_telSel = 0, g_telZone = 0, g_telOuvertT = GetTickCount64(), g_telVuOuvert = false;
    logf("telephone : terminal de police ouvert");
}
void carriereBasculer() {  // F3, ou la ligne du menu F5 : ouvre ou ferme le terminal
    if (g_telApp) { telFermer(); return; }
    if (!g_service.actif) { pcDire("Carri\xC3\xA8re : disponible en service"); return; }
    g_menu = false, g_roue = false;
    telOuvrir();
}
bool telTouche(DWORD key, bool avant) {  // gestionnaire de touches : vrai = la touche est pour le terminal
    if (!g_telApp) return false;
    const bool haut = key == VK_UP || key == VK_GAMEPAD_DPAD_UP, bas = key == VK_DOWN || key == VK_GAMEPAD_DPAD_DOWN;
    const bool gauche = key == VK_LEFT || key == VK_GAMEPAD_DPAD_LEFT, droite = key == VK_RIGHT || key == VK_GAMEPAD_DPAD_RIGHT;
    const bool ok = key == VK_RETURN || key == VK_GAMEPAD_A, retour = key == VK_ESCAPE || key == VK_BACK || key == VK_GAMEPAD_B;
    if (!(haut || bas || gauche || droite || ok || retour)) return true;
    if ((ok || retour) && (avant || GetTickCount64() - g_telOuvertT < 300)) return true;  // l'appui qui a ouvert le terminal ne compte pas
    const ArmeFiche* liste[40];
    const int n = telArmesDe(g_telFam, liste, 40), nf = static_cast<int>(std::size(ARMES_FAMILLES));
    if (g_telZone == 0) {
        if (retour) telFermer();
        else if (haut) g_telSel = (g_telSel + 2) % 3;
        else if (bas) g_telSel = (g_telSel + 1) % 3;
        else if ((ok || droite) && g_telSel == 2) g_telZone = 1;
        else if (ok && g_telSel == 0) g_telFaire = 1, telFermer();
    } else if (g_telZone == 1) {
        if (retour || gauche) g_telZone = 0;
        else if (haut) g_telFam = (g_telFam + nf - 1) % nf, g_telArme = 0;
        else if (bas) g_telFam = (g_telFam + 1) % nf, g_telArme = 0;
        else if ((ok || droite) && n) g_telZone = 2, g_telArme = 0;
    } else {
        if (retour || gauche) g_telZone = 1;
        else if (haut && n) g_telArme = (g_telArme + n - 1) % n;
        else if (bas && n) g_telArme = (g_telArme + 1) % n;
        else if (ok && n && g_telArme < n) {
            const ArmeFiche& a = *liste[g_telArme];
            if (a.service) return true;
            if (a.grade > carGrade()) { pcDire("%s : grade %s requis", a.nom, T(CAR_GRADES[a.grade])); return true; }
            if (armeChoisie(a.cle)) {
                g_armesChoisies.erase(std::remove(g_armesChoisies.begin(), g_armesChoisies.end(), a.cle), g_armesChoisies.end());
                armesEcrire();
                pcDire("%s : retir\xC3\xA9 de votre \xC3\xA9quipement", a.nom);
            } else {
                g_armesChoisies.push_back(a.cle);
                armesEcrire();
                g_telDonner = a.cle;  // donnee tout de suite, par la fibre principale
            }
        }
    }
    return true;
}
// (29/12, PISTE DU JOUEUR : "il doit y avoir des bugs dans les tuiles vu que je suis en policier et pas le joueur
// principal") En service vous etes un agent cree par le mod, plus Jason ni Lucia : la recherche de ViceHook
// (docs/research/player-model.md) etablit qu'alors le jeu "ne voit plus de personnage principal"
// (VI_GET_PLAYER_CHARACTER_HASH rend 0). Les deux plantages du telephone (27/12 22:14, 28/12 17:56) sont le meme : un
// objet vide dans un script du jeu. Les applications du jeu (messages, contacts, reseau social...) lisent les donnees du
// personnage principal. EN SERVICE, telephone ouvert, la validation (A, Entree) est donc retenue tant que le curseur
// n'est pas sur la tuile Police ; se deplacer et fermer (B) restent libres. [police] tel_garde=0 rend la validation.
std::atomic<bool> g_telGarde{false};
ULONGLONG g_telGardeDitT = 0;
void telGarder() {  // fibre d'affichage, a chaque image
    bool garde = false;
    if (g_service.actif && g_telPret && !g_telApp && GetPrivateProfileIntW(L"police", L"tel_garde", 1, g_ini.c_str()) != 0)
        garde = phoneScreenOpen() != FALSE && g_telCurseur != TEL_APP;
    g_telGarde = garde;
    if (!garde) return;
    holdGamePad(g_module, "telephone en service", 0x1000);  // XINPUT_GAMEPAD_A (la croix d'une manette PlayStation)
    blockGameKey(VK_RETURN);
}
bool telGardeTouche(DWORD key) {  // l'appui retenu est explique, une fois toutes les 4 secondes
    if (!g_telGarde || (key != VK_GAMEPAD_A && key != VK_RETURN)) return false;
    const ULONGLONG t = GetTickCount64();
    if (t - g_telGardeDitT > 4000) g_telGardeDitT = t, pcDire("En service, seule l'application Police du t\xC3\xA9l\xC3\xA9phone est disponible");
    return true;
}
void telDessin() {  // fibre d'affichage, a chaque image tant que le terminal est ouvert
    if (!g_telApp) return;
    if (!g_service.actif) { telFermer(); return; }
    const bool ouvert = phoneScreenOpen() != FALSE;
    if (ouvert) g_telVuOuvert = true;
    else if (g_telVuOuvert && GetTickCount64() - g_telOuvertT > 1000) { telFermer(); return; }  // le telephone a ete ferme
    blockGameInput(VH_BLOCK_KEYBOARD | VH_BLOCK_PAD_NAV);
    telPage();
}
void telPompiers(ULONGLONG t) {  // un camion de pompiers vient par la route jusqu'a vous et eteint les feux alentour
    const Ped moi = PLAYER::PLAYER_PED_ID();
    if (!moi.valid()) return;
    const Vector3 ici = ouEst(moi);
    g_equipeFeu = true;
    bool cree = false;
    for (int k = 0; k < 8 && !cree; k++) cree = creerEquipe(SECOURS, ici, 90.f, static_cast<float>(auSort(0, 628)) / 100.f, t);
    g_equipeFeu = false;
    logf("telephone : pompiers %s (%d feu(x) a 45 m)", cree ? "accordes" : "refuses (8 routes essayees)", FIRE::GET_NUMBER_OF_FIRES_IN_RANGE(ici, 45.f));
    pcDire(cree ? "Pompiers en route" : "Pompiers indisponibles pour l'instant");
}
void telMedecin(ULONGLONG t) {  // un medecin vous remet sur pied : la vie au maximum, une fois toutes les 3 minutes
    const Ped moi = PLAYER::PLAYER_PED_ID();
    if (!moi.valid() || !vivant(moi)) return;
    if (t < g_telMedecinT) { pcDire("M\xC3\xA9" "decin indisponible (%d s)", static_cast<int>((g_telMedecinT - t) / 1000) + 1); return; }
    const int maxi = ENTITY::GET_ENTITY_MAX_HEALTH(moi, FALSE);
    if (maxi > 0) ENTITY::SET_ENTITY_HEALTH(moi, maxi, Entity{}, FALSE, FALSE);
    g_telMedecinT = t + 180000;
    pcDire("M\xC3\xA9" "decin : vous \xC3\xAAtes soign\xC3\xA9");
    logf("telephone : medecin : vie remise a %d", maxi);
}
// (29/12, RETOUR DU JOUEUR : "quand je selectionne une arme d'une sorte que j'ai deja en poche, l'ajout est impossible :
// il faut retirer l'arme en poche, qui sera remplacee") Le jeu ne porte que 2 armes de poing, 2 armes longues et 1 de la
// troisieme sorte (documentation de ViceHook). Quand il refuse l'arme demandee, le mod fait lacher une arme deja portee
// (SET_PED_DROPS_INVENTORY_WEAPON, la fonction du jeu), d'abord de la meme famille, puis de la meme sorte, puis une autre,
// jamais une arme de service, deux au plus, et redonne l'arme demandee. L'arme lachee tombe derriere vous.
int armeSorte(int famille) { return famille <= 1 ? 0 : famille <= 8 ? 1 : 2; }  // de poing, longue, autre
bool armeRemplacer(Ped moi, const ArmeFiche& voulue, char* lachees, size_t cap) {
    if (essai(L"arme_lacher") < 0) return false;  // faire lacher une arme a deja plante le jeu : plus tente
    int n = 0;
    for (int passe = 0; passe < 3 && n < 2; passe++)
        for (const ArmeFiche& a : ARMES) {
            if (n >= 2) break;
            if (a.service || a.cle == voulue.cle) continue;
            const bool memeFamille = a.famille == voulue.famille, memeSorte = armeSorte(a.famille) == armeSorte(voulue.famille);
            if (passe == 0 ? !memeFamille : passe == 1 ? (memeFamille || !memeSorte) : memeSorte) continue;
            if (!WEAPON::HAS_PED_GOT_WEAPON(moi, a.cle, 0, FALSE)) continue;
            essaiDebut(L"arme_lacher");
            WEAPON::SET_PED_DROPS_INVENTORY_WEAPON(moi, a.cle, Vector3{0.f, -1.2f, 0.f}, FALSE);
            essaiFin(L"arme_lacher");
            for (int i = 0; i < 20; i++) WAIT(0);
            const bool partie = !WEAPON::HAS_PED_GOT_WEAPON(moi, a.cle, 0, FALSE);
            logf("armurerie : %s lachee pour faire de la place : %s", a.nom, partie ? "partie" : "TOUJOURS LA");
            if (!partie) continue;
            n++;
            g_armesChoisies.erase(std::remove(g_armesChoisies.begin(), g_armesChoisies.end(), a.cle), g_armesChoisies.end());
            if (lachees[0]) strncat_s(lachees, cap, ", ", _TRUNCATE);
            strncat_s(lachees, cap, a.nom, _TRUNCATE);
            if (giveWeapon(moi, voulue.cle) != FALSE) return true;
        }
    return false;
}
void telActions() {  // fibre principale : ce que le terminal a demande
    if (g_telFaire) {
        g_telFaire = 0;
        appeler911();
    }
    if (const uint32_t cle = g_telDonner) {
        g_telDonner = 0;
        const ArmeFiche* a = armeFiche(cle);
        const Ped moi = PLAYER::PLAYER_PED_ID();
        char lachees[160] = "";
        bool ok = a && moi.valid() && vivant(moi) && giveWeapon(moi, cle) != FALSE;
        if (!ok && a && moi.valid() && vivant(moi)) ok = armeRemplacer(moi, *a, lachees, sizeof(lachees));
        logf("armurerie : %s : %s%s%s", a ? a->nom : "?", ok ? "donnee" : "refusee par le jeu", lachees[0] ? ", lachee(s) : " : "", lachees);
        if (ok && lachees[0]) pcDire("%s remplace %s", a->nom, lachees);
        else if (ok) pcDire("%s : ajout\xC3\xA9 \xC3\xA0 votre \xC3\xA9quipement", a->nom);
        else {
            g_armesChoisies.erase(std::remove(g_armesChoisies.begin(), g_armesChoisies.end(), cle), g_armesChoisies.end());
            pcDire("Le jeu a refus\xC3\xA9 cette arme");
        }
        armesEcrire();
        g_telSale = true;
    }
}
void telSuivre() {
    telActions();
    if (!g_telPret) return;
    static int valide = 0, nb = 0, dits = 0, montre = -2;
    if (const int n = g_telNb; n != nb) {
        nb = n;
        if (dits < 40) dits++, logf("telephone : annonce %08X, parametre %08X%s", g_telEvt.load(), g_telParam.load(), g_telCurseur == TEL_APP ? " (curseur sur le 911)" : "");
    }
    if (const int m = phoneAppShown(TEL_APP); m != montre) montre = m, logf("telephone : tuile 911 placee %d fois", m);
    if (const int v = g_telValide; v != valide) {
        valide = v;
        logf("telephone : tuile Police validee");
        if (g_telApp) return;
        if (g_service.actif && GetPrivateProfileIntW(L"police", L"tel_app", 1, g_ini.c_str()) != 0) telOuvrir();  // (28/12) en service : l'application
        else appeler911();
    }
}
// ---- apercu reel du vehicule de service (27/12 16h30, demande du joueur : "apercu reel") ------------------------------
// Dans le menu, sur la ligne "Vehicule de service", la voiture choisie est posee 7 m devant vous, de profil, avec sa
// livree officielle. Elle change 0,4 s apres chaque changement de choix et disparait quand vous quittez la ligne ou le
// menu. "Au hasard" montre la voiture du secteur. Pas d'apercu quand vous etes dans un vehicule. Elle n'appartient pas
// au service : personne ne peut la conduire (portes verrouillees) et elle est retiree. [police] apercu_vehicule=0 coupe.
Vehicle g_apercu{};
void apercuRetirer() {
    if (g_apercu.valid() && ENTITY::DOES_ENTITY_EXIST(g_apercu)) {
        ENTITY::SET_ENTITY_AS_MISSION_ENTITY(g_apercu, TRUE, TRUE);
        alignas(16) Entity d = g_apercu;
        ENTITY::DELETE_ENTITY(reinterpret_cast<Any>(&d));
    }
    g_apercu = Vehicle{};
}
void apercuTick(ULONGLONG t) {
    static int montre = -1, voulu = -1;
    static ULONGLONG voulT = 0;
    static Vector3 ou{};
    const Ped moi = PLAYER::PLAYER_PED_ID();
    int veut = -1;
    if (g_menu && OPTIONS[g_choix].v == &cfg.vehService && livreesActives() && moi.valid() && vivant(moi) && !PED::IS_PED_IN_ANY_VEHICLE(moi, FALSE, FALSE, FALSE) &&
        GetPrivateProfileIntW(L"police", L"apercu_vehicule", 1, g_ini.c_str()) != 0 && essai(L"vs_apercu") >= 0)
        veut = cfg.vehService;
    if (veut != voulu) voulu = veut, voulT = t;
    if (g_apercu.valid() && (voulu != montre || !ENTITY::DOES_ENTITY_EXIST(g_apercu) || dist(ouEst(moi), ou) > 25.f)) {
        apercuRetirer();
        if (voulu == montre) voulT = t;  // vous vous etes eloigne : il sera repose devant vous
        montre = -1;
    }
    if (voulu < 0 || voulu == montre || t - voulT < 220) return;  // (27/12 soir) 0,22 s au lieu de 0,4 : l'apercu suit plus vite le choix
    montre = voulu;
    uint64_t modele = AUTOS_SERVICE[voulu].modele;
    uint32_t preset = AUTOS_SERVICE[voulu].preset;
    const char* nomAuto = AUTOS_SERVICE[voulu].nom;
    if (voulu == 0) {
        const ZonePolice* z = zonePoliceIci();
        if (!z) return;
        modele = z->modele, preset = z->preset, nomAuto = z->nom;
    }
    const Vector3 f = ENTITY::GET_ENTITY_FORWARD_VECTOR(moi);
    Vector3 p = ouEst(moi);
    p.x += f.x * 7.f, p.y += f.y * 7.f, p.z += 0.5f;
    essaiDebut(L"vs_apercu");
    Vehicle v{};
    const bool cree = spawnVehicle(modele, p, capDeg(moi) + 90.f, &v) && v.valid() && ENTITY::DOES_ENTITY_EXIST(v);
    if (cree) {
        if (preset) vh::invoke<void>(0x6641A3E95C5A9BCFull, v, preset);
        else
            for (const AutoPolice& a : g_autosPolice)
                if (a.modele == modele)
                    for (const uint32_t piece : a.pieces) addVehiclePart(v, piece);
        VEHICLE::SET_VEHICLE_DOORS_LOCKED(v, 2);
        g_apercu = v, ou = ouEst(moi);
    }
    essaiFin(L"vs_apercu");
    logf("apercu : %s (livree %08X) : %s", nomAuto, preset, cree ? "pose devant vous" : "le jeu a refuse ce modele");
    if (!cree) direNom("%s : aper\xC3\xA7u indisponible", nomAuto);
}
void scriptMain() {
    chargerModeles();
    lireReglages();
    lireZones();
    keyboardHandlerRegister(touche);
    langueDuJeu();
    telInstaller();
    profilLire();
    ULONGLONG dernier = 0;
    for (;;) {
        if (g_demandeNettoyage) g_demandeNettoyage = false, nettoyer();
        if (cfg.actif) telSuivre();
        serviceVeille();
        defenseVeille();
        pcTick(GetTickCount64());
        apercuTick(GetTickCount64());
        if (cfg.actif) {
            const ULONGLONG t = GetTickCount64();
            if (t - dernier >= 150) dernier = t, balayage(), enregistrer(t);
            freinerFuyards(t);
            if (PED::IS_PED_SHOOTING(PLAYER::PLAYER_PED_ID())) g_jeTire = t;
            if (cfg.pnj || iaActif())  // (27/12) l'IA doit savoir qui tire, meme si les PNJ ne sont pas fiches ; un tir ne dure qu'une image : les PNJ armes sont regardes a chaque image
                for (size_t i = 0; i < g_vus.size(); i++) {
                    const Vu v = g_vus[i];
                    if (v.arme && ENTITY::DOES_ENTITY_EXIST(v.e) && PED::IS_PED_SHOOTING(v.e)) {
                        iaATire(v.e, t);
                        if (cfg.pnj && !seDefend(v.e)) marquer(v.e, "a tire", 3);
                    }
                }
        }
        WAIT(0);
    }
}
}  // namespace

BOOL APIENTRY DllMain(HMODULE module, DWORD reason, LPVOID) {
    if (reason == DLL_PROCESS_ATTACH) {
        g_module = module;
        scriptRegister(module, scriptMain);
        scriptRegisterAdditionalThread(module, affichage);
    } else if (reason == DLL_PROCESS_DETACH) {
        keyboardHandlerUnregister(touche);
        scriptUnregister(module);
    }
    return TRUE;
}
