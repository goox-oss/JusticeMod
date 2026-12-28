// pp_image.h - (27/12 21h30) dessin des etoiles et du pointeur A CHAQUE IMAGE DU JEU, en Direct3D 12.
// Retour du joueur : "les etoiles bougent encore plus qu'avant quand je tourne la camera, il faut synchroniser au max".
// CAUSE (lue dans le code de ViceHook, overlay.cpp : overlayEndFrame) : tout ce que dessinent drawRect / drawPoly /
// drawLine n'est publie qu'a la fin d'un tour de script, donc 30 fois par seconde, puis peint dans une fenetre posee
// SUR le jeu. Le jeu, lui, sort 144 images par seconde : une marque restait donc immobile 4 a 5 images pendant que le
// monde tournait dessous. Aucune fonction de dessin de ViceHook ne peut faire mieux, d'ou qu'on l'appelle (c'est pour
// cela que l'essai "etoiles_par_image" de 19h30 n'affichait plus rien).
// SOLUTION : presentRegister donne, a chaque image, la liste de commandes Direct3D 12 du jeu avec l'image comme cible.
// Les marques y sont dessinees directement, en triangles, dans l'image elle-meme (plus dans la fenetre du dessus) :
// une position neuve par image affichee. La fibre ne fait plus que mesurer (position et vitesse a l'ecran) ; ici, chaque
// marque est avancee du temps ecoule depuis sa mesure.
// Securite : tout echec (appareil, shader, tampon) coupe ce dessin pour la partie et la fibre reprend le dessin
// d'avant ; un plantage dans le rappel est rattrape par ViceHook, qui le retire : la fibre reprend aussi.
// Aucune fonction du jeu ici (fil de presentation). [policier] etoiles_par_image=0 coupe ; luminosite_image (defaut 100).
#pragma once
#include <d3d12.h>
#include <d3dcommon.h>
#include <atomic>

struct ImgSommet { float x, y, r, g, b, a; };  // x, y de 0 a 1 depuis le coin haut gauche ; converti a l'envoi

namespace img {
const int kTampons = 8, kSommets = 24000;
ID3D12Device* appareil = nullptr;
ID3D12RootSignature* racine = nullptr;
ID3D12PipelineState* etatDessin = nullptr;
uint32_t formatFait = 0;
ID3D12Resource* tampon[kTampons] = {};
ImgSommet* vue[kTampons] = {};
ID3DBlob* vsCode = nullptr;
ID3DBlob* psCode = nullptr;
int tour = 0;
std::atomic<int> etat{0};         // 0 : pas encore pret ; 1 : pret ; -1 : echec, coupe pour la partie
std::atomic<int> raison{0};       // ou l'echec s'est produit (pour le journal, ecrit par la fibre)
std::atomic<long long> appels{0}; // images passees par le rappel
std::atomic<long long> dessins{0};
std::atomic<uint32_t> formatVu{0};
std::atomic<double> vivantT{0.};  // dernier passage reussi du rappel (compteur fin)
float luminosite = 1.f;

typedef HRESULT(WINAPI* CompilerFn)(LPCVOID, SIZE_T, LPCSTR, const D3D_SHADER_MACRO*, ID3DInclude*, LPCSTR, LPCSTR, UINT, UINT, ID3DBlob**, ID3DBlob**);
typedef HRESULT(WINAPI* SerialiserFn)(const D3D12_ROOT_SIGNATURE_DESC*, D3D_ROOT_SIGNATURE_VERSION, ID3DBlob**, ID3DBlob**);

template <class T> void lacher(T*& p) {
    if (p) p->Release();
    p = nullptr;
}
bool echec(int ou) {
    raison = ou;
    etat = -1;
    return false;
}
bool faireEtat(uint32_t format) {  // l'etat de dessin depend du format de l'image
    lacher(etatDessin);
    static const D3D12_INPUT_ELEMENT_DESC entree[] = {
        {"POSITION", 0, DXGI_FORMAT_R32G32_FLOAT, 0, 0, D3D12_INPUT_CLASSIFICATION_PER_VERTEX_DATA, 0},
        {"COLOR", 0, DXGI_FORMAT_R32G32B32A32_FLOAT, 0, 8, D3D12_INPUT_CLASSIFICATION_PER_VERTEX_DATA, 0},
    };
    D3D12_GRAPHICS_PIPELINE_STATE_DESC d{};
    d.pRootSignature = racine;
    d.VS = {vsCode->GetBufferPointer(), vsCode->GetBufferSize()};
    d.PS = {psCode->GetBufferPointer(), psCode->GetBufferSize()};
    d.BlendState.RenderTarget[0].BlendEnable = TRUE;
    d.BlendState.RenderTarget[0].SrcBlend = D3D12_BLEND_SRC_ALPHA;
    d.BlendState.RenderTarget[0].DestBlend = D3D12_BLEND_INV_SRC_ALPHA;
    d.BlendState.RenderTarget[0].BlendOp = D3D12_BLEND_OP_ADD;
    d.BlendState.RenderTarget[0].SrcBlendAlpha = D3D12_BLEND_ZERO;  // l'alpha de l'image du jeu n'est pas touche
    d.BlendState.RenderTarget[0].DestBlendAlpha = D3D12_BLEND_ONE;
    d.BlendState.RenderTarget[0].BlendOpAlpha = D3D12_BLEND_OP_ADD;
    d.BlendState.RenderTarget[0].RenderTargetWriteMask = D3D12_COLOR_WRITE_ENABLE_ALL;
    d.SampleMask = 0xFFFFFFFFu;
    d.RasterizerState.FillMode = D3D12_FILL_MODE_SOLID;
    d.RasterizerState.CullMode = D3D12_CULL_MODE_NONE;
    d.RasterizerState.DepthClipEnable = TRUE;
    d.DepthStencilState.DepthEnable = FALSE;
    d.DepthStencilState.StencilEnable = FALSE;
    d.InputLayout = {entree, 2};
    d.PrimitiveTopologyType = D3D12_PRIMITIVE_TOPOLOGY_TYPE_TRIANGLE;
    d.NumRenderTargets = 1;
    d.RTVFormats[0] = static_cast<DXGI_FORMAT>(format);
    d.SampleDesc.Count = 1;
    if (FAILED(appareil->CreateGraphicsPipelineState(&d, IID_PPV_ARGS(&etatDessin)))) return echec(5);
    formatFait = format;
    return true;
}
bool preparer(const VhPresent* info) {
    if (etat == 1 && appareil == info->device && formatFait == info->format) return true;
    if (etat < 0) return false;
    if (etat == 1 && appareil == info->device) return faireEtat(info->format);  // seul le format a change
    if (etat == 1) return echec(9);  // un autre appareil en cours de partie : on ne recommence pas
    appareil = static_cast<ID3D12Device*>(info->device);
    if (!appareil) return echec(1);
    const HMODULE compilateur = LoadLibraryW(L"d3dcompiler_47.dll");
    const HMODULE d3d = LoadLibraryW(L"d3d12.dll");
    const CompilerFn compiler = compilateur ? reinterpret_cast<CompilerFn>(GetProcAddress(compilateur, "D3DCompile")) : nullptr;
    const SerialiserFn serialiser = d3d ? reinterpret_cast<SerialiserFn>(GetProcAddress(d3d, "D3D12SerializeRootSignature")) : nullptr;
    if (!compiler || !serialiser) return echec(2);
    static const char code[] =
        "struct V { float4 p : SV_Position; float4 c : COLOR; };\n"
        "V vs(float2 p : POSITION, float4 c : COLOR) { V o; o.p = float4(p.x * 2.0 - 1.0, 1.0 - p.y * 2.0, 0.0, 1.0); o.c = c; return o; }\n"
        "float4 ps(V i) : SV_Target { return i.c; }\n";
    if (FAILED(compiler(code, sizeof(code) - 1, nullptr, nullptr, nullptr, "vs", "vs_5_0", 0, 0, &vsCode, nullptr)) ||
        FAILED(compiler(code, sizeof(code) - 1, nullptr, nullptr, nullptr, "ps", "ps_5_0", 0, 0, &psCode, nullptr)))
        return echec(3);
    D3D12_ROOT_SIGNATURE_DESC rd{};
    rd.Flags = D3D12_ROOT_SIGNATURE_FLAG_ALLOW_INPUT_ASSEMBLER_INPUT_LAYOUT;
    ID3DBlob* rb = nullptr;
    if (FAILED(serialiser(&rd, D3D_ROOT_SIGNATURE_VERSION_1, &rb, nullptr)) || !rb) return echec(4);
    const HRESULT hr = appareil->CreateRootSignature(0, rb->GetBufferPointer(), rb->GetBufferSize(), IID_PPV_ARGS(&racine));
    rb->Release();
    if (FAILED(hr)) return echec(4);
    if (!faireEtat(info->format)) return false;
    D3D12_HEAP_PROPERTIES tas{};
    tas.Type = D3D12_HEAP_TYPE_UPLOAD;
    D3D12_RESOURCE_DESC res{};
    res.Dimension = D3D12_RESOURCE_DIMENSION_BUFFER;
    res.Width = static_cast<UINT64>(kSommets) * sizeof(ImgSommet);
    res.Height = 1, res.DepthOrArraySize = 1, res.MipLevels = 1;
    res.SampleDesc.Count = 1;
    res.Layout = D3D12_TEXTURE_LAYOUT_ROW_MAJOR;
    for (int i = 0; i < kTampons; i++) {
        if (FAILED(appareil->CreateCommittedResource(&tas, D3D12_HEAP_FLAG_NONE, &res, D3D12_RESOURCE_STATE_GENERIC_READ, nullptr, IID_PPV_ARGS(&tampon[i])))) return echec(6);
        void* p = nullptr;
        const D3D12_RANGE rien{0, 0};
        if (FAILED(tampon[i]->Map(0, &rien, &p)) || !p) return echec(7);
        vue[i] = static_cast<ImgSommet*>(p);
    }
    etat = 1;
    return true;
}
// Envoie N sommets (des triangles, trois par trois) dans l'image en cours. Faux si rien n'a pu etre dessine.
bool dessiner(const VhPresent* info, const ImgSommet* s, int n) {
    if (!info || info->size < sizeof(VhPresent) || !info->commandList || !preparer(info)) return false;
    n = (n < kSommets ? n : kSommets) / 3 * 3;
    if (n <= 0) return true;
    tour = (tour + 1) % kTampons;  // huit tampons a tour de role : celui d'une image encore en route n'est jamais reecrit
    std::memcpy(vue[tour], s, static_cast<size_t>(n) * sizeof(ImgSommet));
    ID3D12GraphicsCommandList* l = static_cast<ID3D12GraphicsCommandList*>(info->commandList);
    D3D12_VERTEX_BUFFER_VIEW v{tampon[tour]->GetGPUVirtualAddress(), static_cast<UINT>(n) * static_cast<UINT>(sizeof(ImgSommet)), static_cast<UINT>(sizeof(ImgSommet))};
    l->SetGraphicsRootSignature(racine);
    l->SetPipelineState(etatDessin);
    l->IASetPrimitiveTopology(D3D_PRIMITIVE_TOPOLOGY_TRIANGLELIST);
    l->IASetVertexBuffers(0, 1, &v);
    l->DrawInstanced(static_cast<UINT>(n), 1, 0, 0);
    dessins++;
    return true;
}

// ---- les formes : des triangles, avec un bord fondu d'un pixel (pas de crenelage) ----
struct Trace {
    ImgSommet* s;
    int n, max;
    float aspect, pixel;  // largeur / hauteur de l'image ; un pixel, en part de la hauteur
    float r, g, b, a;
};
inline void point(Trace& t, float x, float y, float alpha) {  // x, y en "hauteurs d'image" (x deja multiplie par l'aspect)
    if (t.n < t.max) t.s[t.n++] = {x / t.aspect, y, t.r, t.g, t.b, t.a * alpha};
}
inline void tri(Trace& t, float ax, float ay, float aa, float bx, float by, float ba, float cx, float cy, float ca) {
    point(t, ax, ay, aa), point(t, bx, by, ba), point(t, cx, cy, ca);
}
inline void couleur(Trace& t, uint32_t rgba) {
    t.r = static_cast<float>((rgba >> 24) & 255) / 255.f * luminosite, t.g = static_cast<float>((rgba >> 16) & 255) / 255.f * luminosite;
    t.b = static_cast<float>((rgba >> 8) & 255) / 255.f * luminosite, t.a = static_cast<float>(rgba & 255) / 255.f;
}
// Un trait de A a B, de demi-epaisseur E : un coeur plein et deux bords qui s'effacent sur un pixel.
inline void trait(Trace& t, float ax, float ay, float bx, float by, float e) {
    const float dx = bx - ax, dy = by - ay, len = std::sqrt(dx * dx + dy * dy);
    if (!(len > 1e-6f)) return;
    const float nx = -dy / len, ny = dx / len, f = e + t.pixel;
    const float a1x = ax + nx * e, a1y = ay + ny * e, a2x = ax - nx * e, a2y = ay - ny * e;
    const float b1x = bx + nx * e, b1y = by + ny * e, b2x = bx - nx * e, b2y = by - ny * e;
    tri(t, a1x, a1y, 1, b1x, b1y, 1, b2x, b2y, 1), tri(t, a1x, a1y, 1, b2x, b2y, 1, a2x, a2y, 1);
    const float a0x = ax + nx * f, a0y = ay + ny * f, b0x = bx + nx * f, b0y = by + ny * f;
    tri(t, a0x, a0y, 0, b0x, b0y, 0, b1x, b1y, 1), tri(t, a0x, a0y, 0, b1x, b1y, 1, a1x, a1y, 1);
    const float a3x = ax - nx * f, a3y = ay - ny * f, b3x = bx - nx * f, b3y = by - ny * f;
    tri(t, a2x, a2y, 1, b2x, b2y, 1, b3x, b3y, 0), tri(t, a2x, a2y, 1, b3x, b3y, 0, a3x, a3y, 0);
}
// Une forme pleine autour de son centre (etoile, pointe) : un eventail, puis un bord fondu vers l'exterieur.
inline void plein(Trace& t, float cx, float cy, const float* xy, int n) {
    for (int i = 0; i < n; i++) {
        const int j = (i + 1) % n;
        const float ax = xy[i * 2], ay = xy[i * 2 + 1], bx = xy[j * 2], by = xy[j * 2 + 1];
        tri(t, cx, cy, 1, ax, ay, 1, bx, by, 1);
        const float dx = bx - ax, dy = by - ay, len = std::sqrt(dx * dx + dy * dy);
        if (!(len > 1e-6f)) continue;
        float nx = -dy / len, ny = dx / len;
        if (nx * ((ax + bx) * 0.5f - cx) + ny * ((ay + by) * 0.5f - cy) < 0.f) nx = -nx, ny = -ny;  // vers l'exterieur
        const float ox = nx * t.pixel, oy = ny * t.pixel;
        tri(t, ax, ay, 1, bx, by, 1, bx + ox, by + oy, 0), tri(t, ax, ay, 1, bx + ox, by + oy, 0, ax + ox, ay + oy, 0);
    }
}
// Une etoile a cinq branches de rayon R (en part de la hauteur), pleine ou en contour.
inline void etoile(Trace& t, float cx, float cy, float r, bool pleine) {
    float xy[20];
    for (int i = 0; i < 10; i++) {
        const float a = -1.5707963f + 0.6283185f * static_cast<float>(i), rr = (i & 1) ? r * 0.42f : r;
        xy[i * 2] = cx + std::cos(a) * rr, xy[i * 2 + 1] = cy + std::sin(a) * rr;
    }
    if (pleine) { plein(t, cx, cy, xy, 10); return; }
    for (int i = 0; i < 10; i++) {
        const int j = (i + 1) % 10;
        trait(t, xy[i * 2], xy[i * 2 + 1], xy[j * 2], xy[j * 2 + 1], 0.0009f);  // (28/12) 0.0006 : moins d'un pixel, le trait scintillait en bougeant
    }
}
}  // namespace img
