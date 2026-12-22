#include <math.h>
#include "car.h"
#include <stdio.h>
#include <string.h>

// ---- Conventions de signes ----
// Écran : x vers la droite, y vers le BAS.
// heading = 0 : la voiture regarde vers la droite de l'écran.
// avant  = ( cos h, sin h )        droite = ( -sin h, cos h )
// heading, yaw_rate, steer > 0  =>  vers la droite (sens des aiguilles d'une montre)
// v_long > 0 : la voiture avance      v_lat > 0 : elle glisse vers sa droite

#define GRAVITY 9.81f

// ============================================================
//  OUTILS
// ============================================================

// Garde x entre min et max
static float clampf(float x, float min, float max)
{
    return fminf(fmaxf(x, min), max);
}

// ============================================================
//  RÉGLAGES
// ============================================================

// Pose la voiture à l'arrêt en pos, tournée vers heading, avec les réglages par défaut (la GT)
void car_init(Car *c, Vec2 pos, float heading)
{
    c->pos = pos;
    c->heading = heading;
    c->vel = (Vec2){ 0.0f, 0.0f };
    c->yaw_rate = 0.0f;
    c->steer = 0.0f;
    c->force = 0.0f;
    c->slip_front = 0.0f;
    c->slip_rear =0.0f;
    c->accel = 0.0f;
    c->load_front = 0.0f;
    c->load_rear = 0.0f;
    c->fx_front = 0.0f;
    c->fy_front = 0.0f;
    c->fx_rear = 0.0f;
    c->fy_rear = 0.0f;
    c->sliding_front = false;
    c->sliding_rear = false;    
    c->ground_grip_front = 1.0f;     // asphalte tant qu'on ne sait pas
    c->ground_grip_rear  = 1.0f;
    c->ground_resist     = 0.0f;

    // Caractéristiques de la voiture
    strcpy(c->params.name, "Voiture");
    c->params.color[0]  = 230; c->params.color[1]  = 41;  c->params.color[2]  = 55;    // rouge
    c->params.stripe[0] = 245; c->params.stripe[1] = 245; c->params.stripe[2] = 245;   // blanc

    c->params.mass = 1200.0f;
    c->params.cg_to_front = 1.2f;
    c->params.cg_to_rear = 1.4f;
    c->params.max_steer = 0.6f;
    c->params.steer_speed = 2.5f;
    c->params.steer_ref_speed = 8.0f;
    c->params.engine_force = 9000.0f;
    c->params.brake_force = 12000.0f;
    c->params.reverse_force = 4000.0f;
    c->params.max_reverse = 5.0f;
    c->params.drag = 3.1f;
    c->params.rolling = 1200.0f;
    c->params.inertia = 1800.0f;
    c->params.cornering_front = 60000.0f;
    c->params.cornering_rear = 60000.0f;
    c->params.grip_front = 1.0f;
    c->params.grip_rear = 1.1f;
    c->params.cg_height = 0.5f;
    c->params.drive_rear = 0.5f;
    c->params.handbrake_grip = 0.8f;
    c->params.turn_reserve = 0.4f;    
}

// Un réglage du fichier : son nom, et l'adresse du champ où ranger la valeur
typedef struct {
    const char *nom;
    float      *champ;
} Reglage;

// Lit "mot rouge vert bleu" ; false s'il manque un nombre ou s'il n'est pas entre 0 et 255
static bool read_color(const char *ligne, int rgb[3])
{
    if (sscanf(ligne, "%*s %d %d %d", &rgb[0], &rgb[1], &rgb[2]) != 3) return false;
    for (int i = 0; i < 3; i++) {
        if (rgb[i] < 0 || rgb[i] > 255) return false;         // hors de 0..255
    }
    return true;
}

// Lit les réglages d'une voiture dans un fichier. En cas d'erreur : false, et p ne change pas
bool car_params_load(CarParams *p, const char *path)
{
    FILE *f = fopen(path, "r");
    if (f == NULL) {
        fprintf(stderr, "Erreur : impossible d'ouvrir %s\n", path);
        return false;
    }

    CarParams lu = *p;                          // une copie : p ne change que si TOUT est bon
    const Reglage reglages[] = {
        { "mass",            &lu.mass },            { "inertia",         &lu.inertia },
        { "cg_to_front",     &lu.cg_to_front },     { "cg_to_rear",      &lu.cg_to_rear },
        { "cg_height",       &lu.cg_height },       { "engine_force",    &lu.engine_force },
        { "brake_force",     &lu.brake_force },     { "reverse_force",   &lu.reverse_force },
        { "max_reverse",     &lu.max_reverse },     { "drive_rear",      &lu.drive_rear },
        { "drag",            &lu.drag },            { "rolling",         &lu.rolling },
        { "max_steer",       &lu.max_steer },       { "steer_speed",     &lu.steer_speed },
        { "steer_ref_speed", &lu.steer_ref_speed }, { "grip_front",      &lu.grip_front },
        { "grip_rear",       &lu.grip_rear },       { "cornering_front", &lu.cornering_front },
        { "cornering_rear",  &lu.cornering_rear },  { "handbrake_grip",  &lu.handbrake_grip },
        { "turn_reserve",    &lu.turn_reserve },
    };
    const int n = sizeof reglages / sizeof reglages[0];   // nombre de cases du tableau

    char ligne[256];
    int  num = 0;
    bool ok  = true;
    while (ok && fgets(ligne, sizeof ligne, f) != NULL) {
        num++;
        ligne[strcspn(ligne, "#\n")] = '\0';             // on coupe au commentaire ou à la fin de ligne
        char mot[32];
        if (sscanf(ligne, "%31s", mot) != 1) continue;   // ligne vide

        if (strcmp(mot, "name") == 0) {                  // les 3 mots qui ne sont pas un simple nombre
            ok = (sscanf(ligne, "%*s %31s", lu.name) == 1);
        } else if (strcmp(mot, "color") == 0) {
            ok = read_color(ligne, lu.color);
        } else if (strcmp(mot, "stripe") == 0) {                        // la bande
            ok = read_color(ligne, lu.stripe);
        } else {                                         // tous les autres : on cherche dans le tableau
            int i = 0;
            while (i < n && strcmp(mot, reglages[i].nom) != 0) i++;            // avancer tant que ce n'est pas le bon nom
            float v;
            if (i == n) ok = false; // nom inconnu : arrivé au bout
            else if (sscanf(ligne, "%*s %f", &v) != 1)    ok = false;  // pas de nombre
            else if (!isfinite(v) || v < 0.0f) ok = false; // nan, infini ou négatif
            else *reglages[i].champ = v;                                       // ranger v dans le bon champ
        }
        if (!ok) fprintf(stderr, "Erreur : %s, ligne %d : %s\n", path, num, ligne);
    }
    fclose(f);

    // La physique divise par ces valeurs : elles ne peuvent pas être nulles
    if (ok && (lu.mass <= 0.0f || lu.inertia <= 0.0f || lu.steer_ref_speed <= 0.0f
               || lu.cg_to_front + lu.cg_to_rear <= 0.0f)) {
        fprintf(stderr, "Erreur : %s : mass, inertia, steer_ref_speed et cg_to_front + cg_to_rear doivent être > 0\n", path);
        ok = false;
    }
    if (ok) *p = lu;                      // tout est bon : on applique la copie
    return ok;
}

// ============================================================
//  PHYSIQUE
// ============================================================

// La vitesse vers l'avant, en m/s (négative en marche arrière)
float car_forward_speed(const Car *c)
{
    return vec2_dot(c->vel, vec2_from_angle(c->heading));
}

// Fait avancer la voiture de dt secondes : volant, moteur, freins, pneus, glisse, position
void car_update(Car *c, CarInput in, float dt)
{
    const CarParams *p = &c->params;
    float a = p->cg_to_front;          // centre de gravité → essieu avant
    float b = p->cg_to_rear;           // centre de gravité → essieu arrière
    float empattement = a + b;

    // ---- 1. Repère local ----
    Vec2  avant  = vec2_from_angle(c->heading);
    Vec2  droite = { -avant.y, avant.x };     // « avant » tourné de 90° vers la droite
    float v_long = vec2_dot(c->vel, avant);
    float v_lat  = vec2_dot(c->vel, droite);                // vitesse de glisse vers la droite
    float w      = c->yaw_rate;
    float vitesse = vec2_len(c->vel);            // vitesse totale, dans n'importe quelle direction 

    // ---- 2. Volant progressif ----
    float rapport      = fabsf(v_long) / p->steer_ref_speed;
    float braquage_max = p->max_steer / (1.0f + rapport * rapport);
    float cible        = in.steer * braquage_max;
    float ecart        = cible - c->steer;
    float pas_max      = p->steer_speed * dt;
    if (ecart >  pas_max) ecart =  pas_max;
    if (ecart < -pas_max) ecart = -pas_max;
    c->steer += ecart;

    // ---- 3. Forces longitudinales, séparées par origine ----
    float F_moteur = in.throttle * p->engine_force;       // passe par les pneus moteurs
    float F_frein  = 0.0f;                                 // passe par les 4 pneus (positif = freine)
    if (in.brake > 0.0f) {
        if      (v_long > 0.5f)                    F_frein   =  in.brake * p->brake_force;     // on avance : on freine
        else if (v_long < -p->max_reverse - 0.5f)  F_frein   = -in.brake * p->brake_force;     // on recule trop vite : on freine aussi
        else if (v_long > -p->max_reverse)         F_moteur -=  in.brake * p->reverse_force;   // marche arrière
    }
    float F_resist = -p->drag * v_long * fabsf(v_long);   // air + roulement : agit sur la caisse
    if (v_long > 0.0f) F_resist -= p->rolling;
    if (v_long < 0.0f) F_resist += p->rolling;
    F_resist -= c->ground_resist * v_long;                 // herbe, sable : le sol freine 

    // ---- 4. Poids sur chaque essieu, avec transfert de charge ----
    float transfert     = p->mass * c->accel * p->cg_height / empattement;
    float poids_avant   = fmaxf(p->mass * GRAVITY * b / empattement - transfert, 0.0f);
    float poids_arriere = fmaxf(p->mass * GRAVITY * a / empattement + transfert, 0.0f);
    c->load_front = poids_avant;
    c->load_rear  = poids_arriere;

    // ---- 5. Angles de dérive ----
    float sens = (v_long >= 0.0f) ? 1.0f : -1.0f;   // +1 en avant, -1 en marche arrière
    float derive_avant   = atan2f(v_lat + a * w, fabsf(v_long)) - sens * c->steer;
    float derive_arriere = atan2f(v_lat - b * w, fabsf(v_long));
    c->slip_front = derive_avant;
    c->slip_rear  = derive_arriere;

    // ---- 6. Forces des pneus ----
    // a) ce que chaque essieu doit transmettre vers l'avant / l'arrière
    float part_avant = poids_avant / (poids_avant + poids_arriere);                     // part du freinage pour l'avant (0 à 1)
    float Fx_avant   = F_moteur * (1.0f - p->drive_rear) - F_frein * part_avant;
    float Fx_arriere = F_moteur * p->drive_rear          - F_frein * (1.0f - part_avant);

    // b) cercle de friction
    float max_avant   = p->grip_front * c->ground_grip_front * poids_avant;
    float max_arriere = p->grip_rear  * c->ground_grip_rear  * poids_arriere;
    float reserve      = p->turn_reserve * fabsf(in.steer);             // 0 en ligne droite : on garde tout le freinage
    float part_avant_x = clampf(1.0f - reserve, 0.0f, 1.0f);
    float part_arr_x   = (F_frein > 0.0f) ? clampf(1.0f - 2.0f * reserve, 0.0f, 1.0f) : 1.0f;
    Fx_avant   = clampf(Fx_avant,   -max_avant   * part_avant_x, max_avant   * part_avant_x);
    Fx_arriere = clampf(Fx_arriere, -max_arriere * part_arr_x,   max_arriere * part_arr_x);
    float lat_max_avant   = sqrtf(fmaxf(max_avant   * max_avant   - Fx_avant   * Fx_avant,   0.0f));
    float lat_max_arriere = sqrtf(fmaxf(max_arriere * max_arriere - Fx_arriere * Fx_arriere, 0.0f));

    // c) forces latérales : comme avant, mais limitées par ce qui reste
    float F_avant   = clampf(-p->cornering_front * derive_avant,   -lat_max_avant,   lat_max_avant);
    float F_arriere = clampf(-p->cornering_rear  * derive_arriere, -lat_max_arriere, lat_max_arriere);

    // d) frein à main : les roues arrière sont bloquées, le pneu frotte comme une gomme
    bool bloque = false;
    if (in.handbrake) {
        float vx  = v_long;                             // vitesse du pneu arrière vers l'avant
        float vy  = v_lat - b * w;                      // vitesse du pneu arrière vers la droite
        float vit = sqrtf(vx * vx + vy * vy);           // sa vitesse totale
        if (vit > 0.5f) {
            float frottement = p->handbrake_grip * max_arriere;
            Fx_arriere = -frottement * vx / vit;        // opposé au mouvement du pneu
            F_arriere  = -frottement * vy / vit;
            bloque = true;
        }
    }

    // e) on garde les forces et l'état des pneus pour l'affichage
    c->fx_front = Fx_avant;    c->fy_front = F_avant;
    c->fx_rear  = Fx_arriere;  c->fy_rear  = F_arriere;
    bool assez_vite = vitesse > 2.0f; // en dessous : modèle de l'étape 2, pas de vraie glisse
    c->sliding_front = assez_vite && (Fx_avant * Fx_avant + F_avant * F_avant > 0.98f * max_avant * max_avant);
    c->sliding_rear  = assez_vite && (bloque || Fx_arriere * Fx_arriere + F_arriere * F_arriere > 0.98f * max_arriere * max_arriere);

    // ---- 7. Force latérale totale et couple ----
    float F_lat  = F_avant * cosf(c->steer) + F_arriere;
    float couple = a * F_avant * cosf(c->steer) - b * F_arriere;
    float F_long = Fx_avant + Fx_arriere + F_resist;
    c->force = F_long;    

    // ---- 8. Nouvelles vitesses ----
    float ancienne = v_long;
    v_long += F_long / p->mass * dt;
    bool lache           = (in.throttle == 0.0f && in.brake == 0.0f);
    bool change_de_signe = (ancienne > 0.0f && v_long < 0.0f) || (ancienne < 0.0f && v_long > 0.0f);
    if (lache && change_de_signe) v_long = 0.0f;
    c->accel = (v_long - ancienne) / dt;
    v_lat += F_lat / c->params.mass * dt;
    w     += couple / c->params.inertia * dt;

    // ---- 9. Basse vitesse : on reprend le modèle de l'étape 2 ----
    float k = clampf((vitesse - 1.0f) / 2.0f, 0.0f, 1.0f);   // 0 sous 1 m/s, 1 au-dessus de 3 m/s
    float w_etape2 = v_long * tanf(c->steer) / empattement;
    w     = k * w + (1.0f - k) * w_etape2;
    v_lat = k * v_lat;

    // ---- 10. Retour dans le repère du monde ----
    c->yaw_rate = w;
    c->vel      = vec2_add(vec2_scale(avant, v_long), vec2_scale(droite, v_lat));
    c->heading += w * dt;
    c->pos      = vec2_add(c->pos, vec2_scale(c->vel, dt));
}

// ============================================================
//  GÉOMÉTRIE
// ============================================================

// Position des 4 roues : 0 = AV gauche, 1 = AV droite, 2 = AR gauche, 3 = AR droite
void car_wheels(const Car *c, Vec2 out[4])
{
    Vec2 avant  = vec2_from_angle(c->heading);
    Vec2 droite = { -avant.y, avant.x };
    Vec2 essieu_av = vec2_add(c->pos, vec2_scale(avant, c->params.cg_to_front));
    Vec2 essieu_ar = vec2_sub(c->pos, vec2_scale(avant, c->params.cg_to_rear));
    Vec2 demi_voie = vec2_scale(droite, CAR_TRACK / 2.0f);

    out[0] = vec2_sub(essieu_av, demi_voie);
    out[1] = vec2_add(essieu_av, demi_voie);
    out[2] = vec2_sub(essieu_ar, demi_voie);
    out[3] = vec2_add(essieu_ar, demi_voie);
}

// Les 4 coins de la carrosserie : 0 = AV gauche, 1 = AV droit, 2 = AR gauche, 3 = AR droit
void car_corners(const Car *c, Vec2 out[4])
{
    Vec2 avant  = vec2_from_angle(c->heading);
    Vec2 droite = { -avant.y, avant.x };
    Vec2 demi_l = vec2_scale(avant,  CAR_LENGTH / 2.0f);   // du centre au pare-chocs avant
    Vec2 demi_w = vec2_scale(droite, CAR_WIDTH  / 2.0f);   // du centre au flanc droit

    out[0] = vec2_sub(vec2_add(c->pos, demi_l), demi_w);   // avant gauche : on avance, puis on va à gauche
    out[1] = vec2_add(vec2_add(c->pos, demi_l), demi_w);   // avant droit
    out[2] = vec2_sub(vec2_sub(c->pos, demi_l), demi_w);   // arrière gauche
    out[3] = vec2_add(vec2_sub(c->pos, demi_l), demi_w);   // arrière droit : on recule, puis on va à droite
}
