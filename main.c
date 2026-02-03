#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <ctype.h>

// --- CONFIGURATION ---
// 1 = C, 2 = Java, 3 = Python
#define LANG_C 1
#define LANG_JAVA 2
#define LANG_PYTHON 3

int LANGUE_CIBLE = LANG_C; // Par defaut
int INDENT = 0;            // Compteur pour l'indentation (Python)
int NUM_LIGNE = 1;

// --- 1. LEXIQUE (TOKENS) ---
typedef enum {
    PROGRAM_TOKEN,    // LANGAGE
    VAR_TOKEN,        // VAR
    BEGIN_TOKEN,      // DEBUT
    END_TOKEN,        // FIN

    // Types (Regle R4)
    ENTIER_TOKEN, REEL_TOKEN, BOOLEEN_TOKEN, CARACTERE_TOKEN,CHAINE_TYPE_TOKEN,

    // Valeurs (Atomes R19)
    ID_TOKEN, NUM_TOKEN, CHAINE_TOKEN,
    VRAI_TOKEN, FAUX_TOKEN,

    // Structures de controle
    IF_TOKEN, THEN_TOKEN, ELSE_TOKEN, ENDIF_TOKEN,      // SI
    WHILE_TOKEN, DO_TOKEN, ENDWHILE_TOKEN,              // TANTQUE
    FOR_TOKEN, FROM_TOKEN, TO_TOKEN, ENDFOR_TOKEN,      // POUR

    // Entrees / Sorties
    READ_TOKEN, WRITE_TOKEN,                            // LIRE / AFFICHER

    // Symboles
    PV_TOKEN,       // ;
    COLON_TOKEN,    // :
    PLUS_TOKEN, MOINS_TOKEN, MULT_TOKEN, DIV_TOKEN,     // + - * /
    VIR_TOKEN,      // ,
    AFF_TOKEN,      // <- (Affectation)

    // Comparaisons (Regle R14)
    INF_TOKEN, INFEG_TOKEN, SUP_TOKEN, SUPEG_TOKEN, EG_TOKEN, DIFF_TOKEN,

    // Parentheses
    PO_TOKEN, PF_TOKEN,

    // Logique (R8, R10, R12)
    AND_TOKEN, OR_TOKEN, NOT_TOKEN,

    EOF_TOKEN, ERREUR_TOKEN,
    TABLEAU_TOKEN, DE_TOKEN, // Mots-clés
    CROCH_OUV_TOKEN, CROCH_FER_TOKEN, // [ et ]
    FUNC_TOKEN,     // mot-clé: FONCTION
    RET_TOKEN ,       // mot-clé: RETOURNER
    CAR_VAL_TOKEN
} CODES_LEX;

// --- VARIABLES GLOBALES ---
FILE * fichier;
int Car_Cour; // Utilisation de INT pour gerer EOF correctement
typedef struct { CODES_LEX CODE; char NOM[200]; } TSym_Cour;
TSym_Cour SYM_COUR;

// --- NOUVELLE TABLE DES SYMBOLES ---
typedef struct {
    char nom[50];
    CODES_LEX type; // On retient si c'est ENTIER_TOKEN, REEL_TOKEN, CHAINE...
} Variable;

Variable tabVars[200]; // Tableau de structures
int varCount = 0;

void Ajouter_Variable(char *nom, CODES_LEX type) {
    strcpy(tabVars[varCount].nom, nom);
    tabVars[varCount].type = type; // On sauvegarde le type !
    varCount++;
}

// Fonction pour récupérer le type d'une variable par son nom
CODES_LEX Get_Type_Var(char *nom) {
    for(int i=0; i<varCount; i++) {
        if(strcasecmp(tabVars[i].nom, nom) == 0) return tabVars[i].type;
    }
    return ENTIER_TOKEN; // Par défaut
}

// On garde cette fonction pour vérifier l'existence
int Variable_Existe(char *nom) {
    for(int i=0; i<varCount; i++) if(strcasecmp(tabVars[i].nom, nom)==0) return 1;
    return 0;
}

char declaredFuncs[100][50];
int funcCount = 0;

// Vérifie si une fonction a été déclarée
int Fonction_Existe(char *nom) {
    for(int i=0; i<funcCount; i++) {
        if(strcasecmp(declaredFuncs[i], nom) == 0) return 1;
    }
    return 0;
}




void Ajouter_Fonction(char *nom) {
    strcpy(declaredFuncs[funcCount++], nom);
}

// --- PROTOTYPES ---
void Lire_Car();
void Sym_Suiv();
void Test_Symbole(CODES_LEX code);
void Programme();
void Declarations();
void Instructions();
void Instruction();
void Expression();      // R8 (OU)
void TermBool();        // R10 (ET)
void FactBool();        // R12 (NON)
void ExprComp();        // R13 (Comparaisons)
void ExprArith();       // R15 (Additions)
void Terme();           // R17 (Multiplications)
void Facteur();         // R19 (Atomes)

// --- UTILITAIRES ---
void print_indent() {
    for (int i = 0; i < INDENT; i++) printf("    ");
}


// --- 2. SCANNER (ANALYSE LEXICALE) ---

void Lire_Car() {
    Car_Cour = fgetc(fichier);
    if (Car_Cour == '\n') {
        NUM_LIGNE++;}

}

void lire_chaine() {
    char chaine[200];
    int indice = 0;
    Lire_Car(); // Sauter le " d'ouverture
    while (Car_Cour != '"' && Car_Cour != EOF) {
        chaine[indice++] = Car_Cour;
        Lire_Car();
    }
    chaine[indice] = '\0';
    Lire_Car(); // Sauter le " de fermeture
    SYM_COUR.CODE = CHAINE_TOKEN;
    strcpy(SYM_COUR.NOM, chaine);
}

void lire_mot() {
    char mot[100];
    int indice = 0;
    mot[indice++] = Car_Cour;
    Lire_Car();
    while (isalnum(Car_Cour) || Car_Cour == '_') {
        mot[indice++] = Car_Cour;
        Lire_Car();
    }
    mot[indice] = '\0';

    // --- MODIFICATION ICI : Gestion intelligente du A ---

    // Comparaison STRICTE pour "A" (Seul "A" majuscule est le mot-clé)
    if (strcmp(mot, "A") == 0) SYM_COUR.CODE = TO_TOKEN;

    // Comparaison SOUPLE pour le reste (Peu importe la casse)
    else if (strcasecmp(mot, "LANGAGE") == 0) SYM_COUR.CODE = PROGRAM_TOKEN;
    else if (strcasecmp(mot, "VAR") == 0) SYM_COUR.CODE = VAR_TOKEN;
    else if (strcasecmp(mot, "DEBUT") == 0) SYM_COUR.CODE = BEGIN_TOKEN;
    else if (strcasecmp(mot, "FIN") == 0) SYM_COUR.CODE = END_TOKEN;

    else if (strcasecmp(mot, "ENTIER") == 0) SYM_COUR.CODE = ENTIER_TOKEN;
    else if (strcasecmp(mot, "REEL") == 0) SYM_COUR.CODE = REEL_TOKEN;
    else if (strcasecmp(mot, "BOOLEEN") == 0) SYM_COUR.CODE = BOOLEEN_TOKEN;
    else if (strcasecmp(mot, "CARACTERE") == 0) SYM_COUR.CODE = CARACTERE_TOKEN;
    else if (strcasecmp(mot, "CHAINE") == 0) SYM_COUR.CODE = CHAINE_TYPE_TOKEN;

    else if (strcasecmp(mot, "VRAI") == 0) SYM_COUR.CODE = VRAI_TOKEN;
    else if (strcasecmp(mot, "FAUX") == 0) SYM_COUR.CODE = FAUX_TOKEN;

    else if (strcasecmp(mot, "SI") == 0) SYM_COUR.CODE = IF_TOKEN;
    else if (strcasecmp(mot, "ALORS") == 0) SYM_COUR.CODE = THEN_TOKEN;
    else if (strcasecmp(mot, "SINON") == 0) SYM_COUR.CODE = ELSE_TOKEN;
    else if (strcasecmp(mot, "FINSI") == 0) SYM_COUR.CODE = ENDIF_TOKEN;
    else if (strcasecmp(mot, "TANTQUE") == 0) SYM_COUR.CODE = WHILE_TOKEN;
    else if (strcasecmp(mot, "FAIRE") == 0) SYM_COUR.CODE = DO_TOKEN;
    else if (strcasecmp(mot, "FINTQ") == 0) SYM_COUR.CODE = ENDWHILE_TOKEN;

    else if (strcasecmp(mot, "POUR") == 0) SYM_COUR.CODE = FOR_TOKEN;
    else if (strcasecmp(mot, "DE") == 0) SYM_COUR.CODE = FROM_TOKEN;
    else if (strcasecmp(mot, "FINPOUR") == 0) SYM_COUR.CODE = ENDFOR_TOKEN;

    else if (strcasecmp(mot, "LIRE") == 0) SYM_COUR.CODE = READ_TOKEN;
    else if (strcasecmp(mot, "AFFICHER") == 0) SYM_COUR.CODE = WRITE_TOKEN;

    else if (strcasecmp(mot, "ET") == 0) SYM_COUR.CODE = AND_TOKEN;
    else if (strcasecmp(mot, "OU") == 0) SYM_COUR.CODE = OR_TOKEN;
    else if (strcasecmp(mot, "NON") == 0) SYM_COUR.CODE = NOT_TOKEN;
    else if (strcasecmp(mot, "TABLEAU") == 0) SYM_COUR.CODE = TABLEAU_TOKEN;

    else if (strcasecmp(mot, "FONCTION") == 0) SYM_COUR.CODE = FUNC_TOKEN;
    else if (strcasecmp(mot, "RETOURNER") == 0) SYM_COUR.CODE = RET_TOKEN;

    else {
        SYM_COUR.CODE = ID_TOKEN;
        strcpy(SYM_COUR.NOM, mot);
    }

}

void lire_nombre() {
    char nombre[20];
    int indice = 0;
    nombre[indice++] = Car_Cour;
    Lire_Car();
    while (isdigit(Car_Cour) || Car_Cour == '.') {
        nombre[indice++] = Car_Cour;
        Lire_Car();
    }
    nombre[indice] = '\0';
    SYM_COUR.CODE = NUM_TOKEN;
    strcpy(SYM_COUR.NOM, nombre);
}

void Sym_Suiv() {
    while (Car_Cour == ' ' || Car_Cour == '\n' || Car_Cour == '\t' || Car_Cour == '\r') Lire_Car();

    if (isalpha(Car_Cour)) lire_mot();
    else if (isdigit(Car_Cour)) lire_nombre();
    else {
        switch (Car_Cour) {
            case '"': lire_chaine(); break;
            case ';': SYM_COUR.CODE = PV_TOKEN; Lire_Car(); break;
            case ':': SYM_COUR.CODE = COLON_TOKEN; Lire_Car(); break;
            case '+': SYM_COUR.CODE = PLUS_TOKEN; Lire_Car(); break;
            case '-': SYM_COUR.CODE = MOINS_TOKEN; Lire_Car(); break;
            case '*': SYM_COUR.CODE = MULT_TOKEN; Lire_Car(); break;
            case '/':
                    Lire_Car();
                    if (Car_Cour == '/') { // Détection de commentaire //
                        while (Car_Cour != '\n' && Car_Cour != EOF) {
                            Lire_Car();
                        }
                        Sym_Suiv(); // On recommence pour trouver le vrai prochain token
                    } else {
                        // C'était une division
                        ungetc(Car_Cour, fichier); // On remet le caractère
                        SYM_COUR.CODE = DIV_TOKEN;
                    }
                    break;
            case ',': SYM_COUR.CODE = VIR_TOKEN; Lire_Car(); break;
            case '(': SYM_COUR.CODE = PO_TOKEN; Lire_Car(); break;
            case ')': SYM_COUR.CODE = PF_TOKEN; Lire_Car(); break;
            case '<':
                Lire_Car();
                if (Car_Cour == '-') { SYM_COUR.CODE = AFF_TOKEN; Lire_Car(); }     // <-
                else if (Car_Cour == '=') { SYM_COUR.CODE = INFEG_TOKEN; Lire_Car(); } // <=
                else if (Car_Cour == '>') { SYM_COUR.CODE = DIFF_TOKEN; Lire_Car(); }  // <>
                else SYM_COUR.CODE = INF_TOKEN; // <
                break;
            case '>':
                Lire_Car();
                if (Car_Cour == '=') { SYM_COUR.CODE = SUPEG_TOKEN; Lire_Car(); } // >=
                else SYM_COUR.CODE = SUP_TOKEN; // >
                break;
            case '=':
                SYM_COUR.CODE = EG_TOKEN; Lire_Car();
                if (Car_Cour == '=') Lire_Car(); // Accepte = ou ==
                break;
            case EOF: SYM_COUR.CODE = EOF_TOKEN; break;
            case '[': SYM_COUR.CODE = CROCH_OUV_TOKEN; Lire_Car(); break;
            case ']': SYM_COUR.CODE = CROCH_FER_TOKEN; Lire_Car(); break;

             case '\'':
                    Lire_Car(); // Lit le caractère
                    char c = Car_Cour;
                    Lire_Car(); // Lit l'apostrophe fermante '

                    // On stocke "'A'" dans le nom pour l'imprimer tel quel
                    sprintf(SYM_COUR.NOM, "'%c'", c);
                    SYM_COUR.CODE = CAR_VAL_TOKEN;
                    Lire_Car(); // Prépare le prochain
                    break;
            default: SYM_COUR.CODE = ERREUR_TOKEN; Lire_Car();
        }
    }
}

void Test_Symbole(CODES_LEX code) {
    if (SYM_COUR.CODE == code) {
        Sym_Suiv();
    } else {
        printf("\n--- ERREUR SYNTAXIQUE ---\n");
        printf("Attendu code: %d, Recu code: %d\n",NUM_LIGNE, code, SYM_COUR.CODE);
        printf("Symbole actuel: %s\n", SYM_COUR.NOM);
        // On n'exit pas tout de suite pour voir l'erreur
        system("pause");
        exit(1);
    }
}

// --- 3. PARSEUR ET GENERATEUR (GRAMMAIRE LL(1)) ---

// R19: Facteur -> ID | NUM | CHAINE | VRAI | FAUX | ( Expression )
// R22, R23: Liste paramètres appel (a, b+2, 5)
void ListeParams() {
    Expression();
    while (SYM_COUR.CODE == VIR_TOKEN) {
        printf(", ");
        Test_Symbole(VIR_TOKEN);
        Expression();
    }
}

// R20, R21: Facteur avec Factorisation
// R20, R21: Facteur avec Factorisation COMPLETE
// R20, R21: Facteur avec Factorisation COMPLETE et SURETE
void Facteur() {
    // 1. Identifiants
    if (SYM_COUR.CODE == ID_TOKEN) {
        char nom[50];
        strcpy(nom, SYM_COUR.NOM);
        Test_Symbole(ID_TOKEN); // On avance pour voir ce qu'il y a après

        // CAS 1 : C'est un Appel de Fonction -> nom(...)
        if (SYM_COUR.CODE == PO_TOKEN) {
             // Vérification Sémantique : Est-ce que la fonction existe ?
             if (!Fonction_Existe(nom)) {
                 printf("\nERREUR Semantique Ligne %d: Fonction '%s' inconnue !\n", NUM_LIGNE, nom);
                 exit(1);
             }

             printf("%s(", nom);
             Test_Symbole(PO_TOKEN);
             if (SYM_COUR.CODE != PF_TOKEN) ListeParams();
             printf(")");
             Test_Symbole(PF_TOKEN);
        }
        // CAS 2 : C'est une Variable (Tableau ou Simple)
        else {
            // --- AJOUT IMPORTANT ICI ---
            // Si ce n'est pas une fonction, c'est forcément une variable.
            // Elle DOIT exister.
            if (!Variable_Existe(nom)) {
                printf("\nERREUR Semantique Ligne %d: Variable '%s' non declaree !\n", NUM_LIGNE, nom);
                exit(1);
            }
            // ---------------------------

            if (SYM_COUR.CODE == CROCH_OUV_TOKEN) { // Tableau
                printf("%s[", nom);
                Test_Symbole(CROCH_OUV_TOKEN);
                Expression();
                printf("]");
                Test_Symbole(CROCH_FER_TOKEN);
            }
            else { // Variable simple
                printf("%s", nom);
            }
        }
    }
    // ... (Le reste de la fonction : NUM_TOKEN, CHAINE, etc. ne change pas) ...
    else if (SYM_COUR.CODE == NUM_TOKEN) { printf("%s", SYM_COUR.NOM); Test_Symbole(NUM_TOKEN); }
    else if (SYM_COUR.CODE == CHAINE_TOKEN) { printf("\"%s\"", SYM_COUR.NOM); Test_Symbole(CHAINE_TOKEN); }
    else if (SYM_COUR.CODE == CAR_VAL_TOKEN) { printf("%s", SYM_COUR.NOM); Test_Symbole(CAR_VAL_TOKEN); }
    else if (SYM_COUR.CODE == VRAI_TOKEN) { printf(LANGUE_CIBLE==LANG_PYTHON?"True":"1"); Test_Symbole(VRAI_TOKEN); }
    else if (SYM_COUR.CODE == FAUX_TOKEN) { printf(LANGUE_CIBLE==LANG_PYTHON?"False":"0"); Test_Symbole(FAUX_TOKEN); }
    else if (SYM_COUR.CODE == MOINS_TOKEN) { printf("-"); Test_Symbole(MOINS_TOKEN); Facteur(); }
    else if (SYM_COUR.CODE == PO_TOKEN) { printf("("); Test_Symbole(PO_TOKEN); Expression(); printf(")"); Test_Symbole(PF_TOKEN); }
}
// R17, R18: Terme (Multiplication, Division)
void Terme() {
    Facteur();
    while (SYM_COUR.CODE == MULT_TOKEN || SYM_COUR.CODE == DIV_TOKEN) {
        printf(SYM_COUR.CODE == MULT_TOKEN ? " * " : " / ");
        Sym_Suiv();
        Facteur();
    }
}

// R15, R16: Arithmetique (Addition, Soustraction)
void ExprArith() {
    Terme();
    while (SYM_COUR.CODE == PLUS_TOKEN || SYM_COUR.CODE == MOINS_TOKEN) {
        printf(SYM_COUR.CODE == PLUS_TOKEN ? " + " : " - ");
        Sym_Suiv();
        Terme();
    }
}

// R13, R14: Comparaisons (==, <, >, <=, >=, !=)
void ExprComp() {
    ExprArith();
    if (SYM_COUR.CODE >= INF_TOKEN && SYM_COUR.CODE <= DIFF_TOKEN) {
        switch(SYM_COUR.CODE) {
            case EG_TOKEN: printf(" == "); break;
            case DIFF_TOKEN: printf(" != "); break;
            case INF_TOKEN: printf(" < "); break;
            case SUP_TOKEN: printf(" > "); break;
            case INFEG_TOKEN: printf(" <= "); break;
            case SUPEG_TOKEN: printf(" >= "); break;
            default: break;
        }
        Sym_Suiv();
        ExprArith();
    }
}

// R12: Facteur Booleen (NON)
void FactBool() {
    if (SYM_COUR.CODE == NOT_TOKEN) {
        if (LANGUE_CIBLE == LANG_PYTHON) printf(" not "); else printf(" ! ");
        Test_Symbole(NOT_TOKEN);
        FactBool();
    } else {
        ExprComp();
    }
}

// R10, R11: Terme Booleen (ET)
void TermBool() {
    FactBool();
    while (SYM_COUR.CODE == AND_TOKEN) {
        if (LANGUE_CIBLE == LANG_PYTHON) printf(" and "); else printf(" && ");
        Test_Symbole(AND_TOKEN);
        FactBool();
    }
}

// R8, R9: Expression Globale (OU)
void Expression() {
    TermBool();
    while (SYM_COUR.CODE == OR_TOKEN) {
        if (LANGUE_CIBLE == LANG_PYTHON) printf(" or "); else printf(" || ");
        Test_Symbole(OR_TOKEN);
        TermBool();
    }
}

// R4, R5: Arguments (x : ENTIER, y : REEL)
void Arguments() {
    if (SYM_COUR.CODE == ID_TOKEN) {
        char argNom[50];
        strcpy(argNom, SYM_COUR.NOM);
        Test_Symbole(ID_TOKEN);
        Test_Symbole(COLON_TOKEN);

        CODES_LEX type = SYM_COUR.CODE;
        Sym_Suiv();
        Ajouter_Variable(argNom, type);

        // Génération Code Argument
        if (LANGUE_CIBLE == LANG_C || LANGUE_CIBLE == LANG_JAVA) {
             if (type == ENTIER_TOKEN) printf("int %s", argNom);
             else if (type == REEL_TOKEN) {
                 if(LANGUE_CIBLE==LANG_C) printf("float %s", argNom);
                 else printf("double %s", argNom);
             }
             else if (type == BOOLEEN_TOKEN) {
                 if(LANGUE_CIBLE==LANG_C) printf("int %s", argNom);
                 else printf("boolean %s", argNom);
             }
             else if (type == CARACTERE_TOKEN) printf("char %s", argNom);

             // --- AJOUT POUR CHAINE ---
             else if (type == CHAINE_TYPE_TOKEN) {
                 if(LANGUE_CIBLE==LANG_C) printf("char * %s", argNom); // Pointeur en C pour les args
                 else printf("String %s", argNom); // String en Java
             }
        } else { // Python
            printf("%s", argNom);
        }

        if (SYM_COUR.CODE == VIR_TOKEN) {
            printf(", ");
            Test_Symbole(VIR_TOKEN);
            Arguments();
        }
    }
}

// Fonction magique pour trouver le type de retour avant de l'atteindre
// Fonction magique pour trouver le type de retour avant de l'atteindre (Version Robuste)
// Fonction magique pour trouver le type de retour avant de l'atteindre (Version Corrigée)
CODES_LEX Deviner_Type_Retour() {
    long position_sauvegarde = ftell(fichier); // Sauvegarde position fichier
    int car_sauvegarde = Car_Cour;             // Sauvegarde caractère en mémoire

    // Si Car_Cour est déjà un caractère lu qui n'est pas encore traité par Sym_Suiv completement,
    // on doit reculer de 1 car fgetc a déjà avancé.
    // Cependant, dans ton architecture, Car_Cour est le "lookahead".
    // La position ftell est APRES Car_Cour.
    // Donc si on restaure ftell, on doit restaurer Car_Cour.

    int p_count = 0;
    int c;
    char mot[100];
    int found = 0;

    // Lecture anticipée
    // On commence par ignorer le reste de la ligne courante ou des espaces si besoin
    while ((c = fgetc(fichier)) != EOF) {
        if (c == '(') p_count++;
        else if (c == ')') {
            p_count--;
        }
        else if (c == ':' && p_count <= 0) {
            // On a trouvé le ':'
            found = 1;
            // On saute les espaces après le ':'
            while(isspace(c = fgetc(fichier)));

            // On lit le type
            int i = 0;
            mot[i++] = c;
            while(isalnum(c = fgetc(fichier))) mot[i++] = c;
            mot[i] = '\0';
            break;
        }
        else if (c == '\n') {
             // Sécurité : ne pas aller trop loin
             if (p_count <= 0 && found == 0) break;
        }
    }

    // --- RESTAURATION CRITIQUE ---
    fseek(fichier, position_sauvegarde, SEEK_SET); // Revient exactement au départ
    Car_Cour = car_sauvegarde; // Restaure le caractère en cours

    // Pas besoin de Lire_Car() ici car Car_Cour est restauré manuellement
    // et fseek a remis le curseur pour le prochain fgetc.

    if (found) {
        if (strcasecmp(mot, "ENTIER") == 0) return ENTIER_TOKEN;
        if (strcasecmp(mot, "REEL") == 0) return REEL_TOKEN;
        if (strcasecmp(mot, "BOOLEEN") == 0) return BOOLEEN_TOKEN;
        if (strcasecmp(mot, "CARACTERE") == 0) return CARACTERE_TOKEN;
    }

    return ENTIER_TOKEN; // Valeur par défaut
}

// R3: Une Fonction Unique (Version Corrigée pour Type Retour C)
void UneFonction() {
    Test_Symbole(FUNC_TOKEN); // "FONCTION"

    char nomFonc[50];
    strcpy(nomFonc, SYM_COUR.NOM);
    Ajouter_Fonction(nomFonc);
    Test_Symbole(ID_TOKEN);

    // --- DETECTION DU TYPE DE RETOUR ---
    CODES_LEX typeRetour = ERREUR_TOKEN;
    if (LANGUE_CIBLE != LANG_PYTHON) {
        // On va regarder en avant quel est le type
        typeRetour = Deviner_Type_Retour();
    }
    // -----------------------------------

    // En-tête selon le langage
    if (LANGUE_CIBLE == LANG_PYTHON) {
        printf("def %s(", nomFonc);
    }
    else if (LANGUE_CIBLE == LANG_JAVA) {
        printf("    public static ");
        if (typeRetour == REEL_TOKEN) printf("double ");
        else if (typeRetour == BOOLEEN_TOKEN) printf("boolean ");
        else if (typeRetour == CARACTERE_TOKEN) printf("char ");
        else if (typeRetour == ENTIER_TOKEN) printf("int ");
        else printf("void "); // Si pas de type trouvé
        printf("%s(", nomFonc);
    }
    else { // LANGUE_CIBLE == LANG_C
        if (typeRetour == REEL_TOKEN) printf("float ");
        else if (typeRetour == BOOLEEN_TOKEN) printf("int "); // Pas de bool natif strict en vieux C
        else if (typeRetour == CARACTERE_TOKEN) printf("char ");
        else if (typeRetour == ENTIER_TOKEN) printf("int ");
        else printf("void "); // Procédure
        printf("%s(", nomFonc);
    }

    // Le reste ne change pas, on continue l'analyse normale
    // Le parser va re-lire les arguments normalement

    // Note: Test_Symbole(PO_TOKEN) a déjà été fait ou doit l'être ?
    // Dans ton code précédent tu appelais PO_TOKEN après.

    Test_Symbole(PO_TOKEN);
    Arguments();
    Test_Symbole(PF_TOKEN);

    Test_Symbole(COLON_TOKEN); // :
    Sym_Suiv(); // On consomme le type de retour (ENTIER/REEL) car on l'a déjà géré manuellement

    if (LANGUE_CIBLE == LANG_PYTHON) printf("):\n");
    else printf(") {\n");

    // Variables locales
    if (SYM_COUR.CODE == VAR_TOKEN) {
        Test_Symbole(VAR_TOKEN);
        INDENT++;
        Declarations();
        INDENT--;
    }

    Test_Symbole(BEGIN_TOKEN);
    INDENT++;
    Instructions();
    INDENT--;

    Test_Symbole(END_TOKEN);

    if (LANGUE_CIBLE != LANG_PYTHON) printf("}\n\n");
    else printf("\n");
}


// R2: Bloc de fonctions
void BlocFonctions() {
    while (SYM_COUR.CODE == FUNC_TOKEN) {
        UneFonction();
    }
}


// R6: Instruction Unique
void Instruction() {
    print_indent();

    if (SYM_COUR.CODE == ID_TOKEN) {
        char nom[50];
        strcpy(nom, SYM_COUR.NOM);
        Test_Symbole(ID_TOKEN);

        // ========================================
        // CAS 1 : APPEL DE FONCTION/PROCÉDURE
        // ========================================
        if (SYM_COUR.CODE == PO_TOKEN) {
            if (!Fonction_Existe(nom)) {
                 printf("\nERREUR Semantique Ligne %d: Fonction '%s' inconnue !\n", NUM_LIGNE, nom);
                 exit(1);
             }
            printf("%s(", nom);
            Test_Symbole(PO_TOKEN);
            if (SYM_COUR.CODE != PF_TOKEN) ListeParams();
            printf(")");
            Test_Symbole(PF_TOKEN);
            if (LANGUE_CIBLE != LANG_PYTHON) printf(";\n");
            else printf("\n");
        }
        // ========================================
        // CAS 2 : AFFECTATION
        // ========================================
        else {
            if (!Variable_Existe(nom)) {
                printf("\nERREUR Semantique Ligne %d: Variable '%s' non declaree impossible de l'utiliser !\n", NUM_LIGNE, nom);
                exit(1);
            }
            CODES_LEX type_var = Get_Type_Var(nom);

            // CAS 2A : Affectation Tableau tab[i] <- valeur
            if (SYM_COUR.CODE == CROCH_OUV_TOKEN) {
                printf("%s[", nom);
                Test_Symbole(CROCH_OUV_TOKEN);
                Expression();
                printf("]");
                Test_Symbole(CROCH_FER_TOKEN);
                Test_Symbole(AFF_TOKEN);
                printf(" = ");
                Expression();
            }
            // CAS 2B : Affectation Chaîne en C → strcpy
            else if (LANGUE_CIBLE == LANG_C && type_var == CHAINE_TYPE_TOKEN) {
                Test_Symbole(AFF_TOKEN);
                printf("strcpy(%s, ", nom);
                Expression();
                printf(")");
            }
            // CAS 2C : Affectation Normale
            else {
                printf("%s", nom);
                Test_Symbole(AFF_TOKEN);
                printf(" = ");
                Expression();
            }

            if (LANGUE_CIBLE != LANG_PYTHON) printf(";\n");
            else printf("\n");
        }
    }
    else if (SYM_COUR.CODE == RET_TOKEN) {
        Test_Symbole(RET_TOKEN);
        printf("return ");
        Expression();
        if (LANGUE_CIBLE != LANG_PYTHON) printf(";\n"); else printf("\n");
    }
    else if (SYM_COUR.CODE == WRITE_TOKEN) {
        Test_Symbole(WRITE_TOKEN);
        Test_Symbole(PO_TOKEN);

        char format[10] = "%d\\n";

        if (LANGUE_CIBLE == LANG_C) {
            if (SYM_COUR.CODE == CHAINE_TOKEN) strcpy(format, "%s\\n");
            else if (SYM_COUR.CODE == CAR_VAL_TOKEN) strcpy(format, "%c\\n");
            else if (SYM_COUR.CODE == NUM_TOKEN && strchr(SYM_COUR.NOM, '.')) strcpy(format, "%f\\n");
            else if (SYM_COUR.CODE == ID_TOKEN) {
                CODES_LEX type = Get_Type_Var(SYM_COUR.NOM);
                if (type == CHAINE_TYPE_TOKEN) strcpy(format, "%s\\n");
                else if (type == CARACTERE_TOKEN) strcpy(format, "%c\\n");
                else if (type == REEL_TOKEN) strcpy(format, "%f\\n");
            }
        }

        if (LANGUE_CIBLE == LANG_PYTHON) printf("print(");
        else if (LANGUE_CIBLE == LANG_JAVA) printf("System.out.println(");
        else printf("printf(\"%s\", ", format);

        Expression();
        Test_Symbole(PF_TOKEN);

        if (LANGUE_CIBLE == LANG_PYTHON) printf(")\n");
        else printf(");\n");
    }
    else if (SYM_COUR.CODE == READ_TOKEN) {
        Test_Symbole(READ_TOKEN); Test_Symbole(PO_TOKEN);
        char nom[50]; strcpy(nom, SYM_COUR.NOM);
        if(!Variable_Existe(nom)) { printf("Erreur var\n"); exit(1); }
        CODES_LEX typeVar = Get_Type_Var(nom);
        Test_Symbole(ID_TOKEN); Test_Symbole(PF_TOKEN);
        if (LANGUE_CIBLE == LANG_PYTHON) printf("%s = input()\n", nom);
        else if (LANGUE_CIBLE == LANG_JAVA) printf("%s = scanner.next();\n", nom);
        else {
            if (typeVar == REEL_TOKEN) printf("scanf(\"%%f\", &%s);\n", nom);
            else if (typeVar == CHAINE_TYPE_TOKEN) printf("scanf(\"%%s\", %s);\n", nom);
            else printf("scanf(\"%%d\", &%s);\n", nom);
        }
    }
    else if (SYM_COUR.CODE == IF_TOKEN) {
        Test_Symbole(IF_TOKEN); printf("if ("); if(LANGUE_CIBLE==LANG_PYTHON) printf(""); Expression();
        printf(LANGUE_CIBLE==LANG_PYTHON? "):\n" : ") {\n");
        Test_Symbole(THEN_TOKEN); INDENT++; Instructions(); INDENT--;
        if (SYM_COUR.CODE == ELSE_TOKEN) {
            Test_Symbole(ELSE_TOKEN); print_indent();
            printf(LANGUE_CIBLE==LANG_PYTHON? "else:\n" : "} else {\n");
            INDENT++; Instructions(); INDENT--;
        }
        Test_Symbole(ENDIF_TOKEN); if(LANGUE_CIBLE!=LANG_PYTHON) { print_indent(); printf("}\n"); }
    }
    else if (SYM_COUR.CODE == WHILE_TOKEN) {
        Test_Symbole(WHILE_TOKEN); printf("while ("); Expression();
        printf(LANGUE_CIBLE==LANG_PYTHON? "):\n" : ") {\n");
        Test_Symbole(DO_TOKEN); INDENT++; Instructions(); INDENT--;
        Test_Symbole(ENDWHILE_TOKEN); if(LANGUE_CIBLE!=LANG_PYTHON) { print_indent(); printf("}\n"); }
    }
    else if (SYM_COUR.CODE == FOR_TOKEN) {
        Test_Symbole(FOR_TOKEN);
        char v[50];
        strcpy(v, SYM_COUR.NOM);
        Test_Symbole(ID_TOKEN);
        Test_Symbole(FROM_TOKEN);

        if(LANGUE_CIBLE==LANG_PYTHON) printf("for %s in range(", v);
        else printf("for (%s=", v);

        Expression();
        Test_Symbole(TO_TOKEN);

        if(LANGUE_CIBLE==LANG_PYTHON) printf(", ");
        else printf("; %s<=", v);

        Expression();

        if(LANGUE_CIBLE==LANG_PYTHON) printf("+1):\n");
        else printf("; %s++) {\n", v);

        Test_Symbole(DO_TOKEN);
        INDENT++;
        Instructions();
        INDENT--;

        Test_Symbole(ENDFOR_TOKEN);
        if(LANGUE_CIBLE!=LANG_PYTHON) { print_indent(); printf("}\n"); }
    }
}

// R5: Liste d'instructions
void Instructions() {
    while (SYM_COUR.CODE == ID_TOKEN || SYM_COUR.CODE == WRITE_TOKEN ||
           SYM_COUR.CODE == READ_TOKEN || SYM_COUR.CODE == IF_TOKEN ||
           SYM_COUR.CODE == WHILE_TOKEN || SYM_COUR.CODE == FOR_TOKEN || SYM_COUR.CODE == RET_TOKEN ) {
        Instruction();
        if (SYM_COUR.CODE == PV_TOKEN) Test_Symbole(PV_TOKEN);
    }
}

// R2, R3, R4: Declarations
void Declarations() {
    while (SYM_COUR.CODE == ID_TOKEN) {
        char nom[50];
        strcpy(nom, SYM_COUR.NOM);
        Test_Symbole(ID_TOKEN);
        Test_Symbole(COLON_TOKEN); // :

        // --- CAS 1 : C'EST UN TABLEAU ---
        if (SYM_COUR.CODE == TABLEAU_TOKEN) {
            Test_Symbole(TABLEAU_TOKEN);
            Test_Symbole(CROCH_OUV_TOKEN); // [

            char taille[20];
            strcpy(taille, SYM_COUR.NOM);
            Test_Symbole(NUM_TOKEN);

            Test_Symbole(CROCH_FER_TOKEN); // ]

            if(SYM_COUR.CODE == FROM_TOKEN) Sym_Suiv();
            else { printf("Erreur: Attendu DE\n"); exit(1); }

            CODES_LEX type = SYM_COUR.CODE;
            Sym_Suiv(); // On mange le TYPE

            Ajouter_Variable(nom, type);

            print_indent();
            // Génération Code Tableau
            if (LANGUE_CIBLE == LANG_C) {
                if (type == ENTIER_TOKEN) printf("int %s[%s];\n", nom, taille);
                else if (type == REEL_TOKEN) printf("float %s[%s];\n", nom, taille);
            }
            else if (LANGUE_CIBLE == LANG_JAVA) {
                if (type == ENTIER_TOKEN) printf("int[] %s = new int[%s];\n", nom, taille);
                else if (type == REEL_TOKEN) printf("double[] %s = new double[%s];\n", nom, taille);
            }
            else { // PYTHON
                if (type == ENTIER_TOKEN) printf("%s = [0] * %s\n", nom, taille);
                else if (type == REEL_TOKEN) printf("%s = [0.0] * %s\n", nom, taille);
            }
        }
        // --- CAS 2 : C'EST UNE VARIABLE SIMPLE ---
        else {
            CODES_LEX type = SYM_COUR.CODE;

            // Verification Type
            if(type == ENTIER_TOKEN || type == REEL_TOKEN ||
               type == BOOLEEN_TOKEN || type == CARACTERE_TOKEN  || type == CHAINE_TYPE_TOKEN) {
                Sym_Suiv();
            } else {
                printf("Erreur: Type attendu\n");
                system("pause"); exit(1);
            }

            Ajouter_Variable(nom, type);

            print_indent();
            // Generation Code Variable Simple
            if (LANGUE_CIBLE == LANG_C) {
                if (type == ENTIER_TOKEN) printf("int %s;\n", nom);
                else if (type == CHAINE_TYPE_TOKEN) printf("char %s[100];\n", nom);
                else if (type == REEL_TOKEN) printf("float %s;\n", nom);
                else if (type == BOOLEEN_TOKEN) printf("int %s;\n", nom);
                else if (type == CARACTERE_TOKEN) printf("char %s;\n", nom);
            } else if (LANGUE_CIBLE == LANG_JAVA) {
                if (type == ENTIER_TOKEN) printf("int %s;\n", nom);
                else if (type == CHAINE_TYPE_TOKEN) printf("String %s;\n", nom);
                else if (type == REEL_TOKEN) printf("double %s;\n", nom);
                else if (type == BOOLEEN_TOKEN) printf("boolean %s;\n", nom);
                else if (type == CARACTERE_TOKEN) printf("char %s;\n", nom);
            } else { // Python
                if (type == ENTIER_TOKEN) printf("%s = 0\n", nom);
                else if (type == CHAINE_TYPE_TOKEN) printf("%s = \"\"\n", nom);
                else if (type == REEL_TOKEN) printf("%s = 0.0\n", nom);
                else if (type == BOOLEEN_TOKEN) printf("%s = False\n", nom);
                else if (type == CARACTERE_TOKEN) printf("%s = \"\"\n", nom);
            }
        } // Fin du ELSE

        // IMPORTANT : Le point-virgule doit être testé ICI,
        // après le if/else, pour marcher dans les deux cas.
        Test_Symbole(PV_TOKEN);

    } // Fin du WHILE
} // Fin de la Fonction
// R1: Structure du Programme
void Programme() {
    Test_Symbole(PROGRAM_TOKEN);
    Test_Symbole(COLON_TOKEN);

    // Gestion choix langage (inchangé)
    if (SYM_COUR.CODE == ID_TOKEN) {
        // ... ton code de detection C/JAVA/PYTHON ...
        char choixLangue[50];
        strcpy(choixLangue, SYM_COUR.NOM);
        if (strcasecmp(choixLangue, "JAVA") == 0) LANGUE_CIBLE = LANG_JAVA;
        else if (strcasecmp(choixLangue, "PYTHON") == 0) LANGUE_CIBLE = LANG_PYTHON;
        else LANGUE_CIBLE = LANG_C;
        Test_Symbole(ID_TOKEN);
    }

    // En-têtes (Includes / Imports)
     // En-têtes (Includes / Imports)
    if (LANGUE_CIBLE == LANG_C) {
        printf("#include <stdio.h>\n#include <stdlib.h>\n");
        printf("#include <string.h>\n\n"); // On garde string.h pour strcpy
    }



    else if (LANGUE_CIBLE == LANG_JAVA) printf("import java.util.Scanner;\npublic class Output {\n");

    // 1. Variables Globales
    if (SYM_COUR.CODE == VAR_TOKEN) {
        Test_Symbole(VAR_TOKEN);
        Declarations();
    }

    // 2. Fonctions (AVANT le Main pour C/Java)
    BlocFonctions();

    // 3. Programme Principal (Main)
    if (LANGUE_CIBLE == LANG_C) {
        printf("int main() {\n");
        INDENT = 1;
    } else if (LANGUE_CIBLE == LANG_JAVA) {
        printf("    public static void main(String[] args) {\n");
        printf("        Scanner scanner = new Scanner(System.in);\n");
        INDENT = 2;
    } else {
        //printf("if __name__ == \"__main__\":\n");
        INDENT = 1;
    }

    Test_Symbole(BEGIN_TOKEN);
    Instructions();
    Test_Symbole(END_TOKEN);

    // Fermetures
    if (LANGUE_CIBLE == LANG_C) printf("    return 0;\n}\n");
    else if (LANGUE_CIBLE == LANG_JAVA) printf("    }\n}\n");
}

int main() {
    setbuf(stdout, NULL);
    fichier = fopen("text.txt", "rb");
    if (fichier == NULL) {
        perror("ERREUR CRITIQUE");
        printf("Le fichier 'text.txt' est introuvable.\n");
        printf("Assurez-vous qu'il est dans le meme dossier que l'executable.\n");
        system("pause");
        return 1;
    }

    Lire_Car();
    Sym_Suiv();

    Programme();

    printf("\n\n--- COMPILATION REUSSIE ---\n");
    fclose(fichier);

    // IMPORTANT : Empêche la console de se fermer
    system("pause");
    return 0;
}
