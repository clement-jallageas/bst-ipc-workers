/*
 * étudiants : Tao Guichard, Clément Jallageas
 */

#if defined HAVE_CONFIG_H
#include "config.h"
#endif

#include <stdio.h>
#include <stdlib.h>
#include <stdbool.h>
#include <string.h>
#include <math.h>
#include <pthread.h>
#include <sys/types.h>
#include <unistd.h>
#include <fcntl.h>
#include <sys/ipc.h>
#include <sys/sem.h>

#include "utils.h"
#include "myassert.h"

#include "client_master.h"


/************************************************************************
 * chaines possibles pour le premier paramètre de la ligne de commande
 ************************************************************************/
#define TK_STOP        "stop"             // arrêter le master
#define TK_HOW_MANY    "howmany"          // combien d'éléments dans l'ensemble
#define TK_MINIMUM     "min"              // valeur minimale de l'ensemble
#define TK_MAXIMUM     "max"              // valeur maximale de l'ensemble
#define TK_EXIST       "exist"            // test d'existence d'un élément, et nombre d'exemplaires
#define TK_SUM         "sum"              // somme de tous les éléments
#define TK_INSERT      "insert"           // insertion d'un élément
#define TK_INSERT_MANY "insertmany"       // insertions de plusieurs éléments aléatoires
#define TK_PRINT       "print"            // debug : demande aux master/workers d'afficher les éléments
#define TK_LOCAL       "local"            // lancer un calcul local (sans master) en multi-thread


/************************************************************************
 * structure stockant les paramètres du client
 * - les infos pour communiquer avec le master
 * - les infos pour effectuer le travail (cf. ligne de commande)
 *   (note : une union permettrait d'optimiser la place mémoire)
 ************************************************************************/
typedef struct {
    // communication avec le master
    //TODO (fait)
    int clientToMaster;         //fd en ecriture : tube nommé pour envoyer des informations au master
    int masterToClient;         //fd en lecture : tube nommé pour recevoir des informations du master
    // infos pour le travail à faire (récupérées sur la ligne de commande)
    int order;                  // ordre de l'utilisateur (cf. CM_ORDER_* dans client_master.h)
    float elt;                  // pour CM_ORDER_EXIST, CM_ORDER_INSERT, CM_ORDER_LOCAL
    int nb;                     // pour CM_ORDER_INSERT_MANY, CM_ORDER_LOCAL
    float min;                  // pour CM_ORDER_INSERT_MANY, CM_ORDER_LOCAL
    float max;                  // pour CM_ORDER_INSERT_MANY, CM_ORDER_LOCAL
    int nbThreads;              // pour CM_ORDER_LOCAL
    int mutexId;                // pour mutex et SC
 } Data;

 /************************************************************************
 * structure stockant les arguments du thread (Data d'un thread)
 ************************************************************************/
typedef struct {
    const float *tab;       //pointeur vers le tableau ou on recherche
    int min;                //index minium ou le thread cherche
    int max;                //index maximum ou le thread cherche
    float elt;              //element que le thread cherche
    int *result;            //pointeur vers le total de elt dans le tab
    pthread_mutex_t *mutex; //mutex pour section critique a l'acces au result
} ThreadData;

/************************************************************************
 * Usage
 ************************************************************************/
static void usage(const char *exeName, const char *message)
{
    fprintf(stderr, "usages : %s <ordre> [[[<param1>] [<param2>] ...]]\n", exeName);
    fprintf(stderr, "   $ %s " TK_STOP "\n", exeName);
    fprintf(stderr, "          arrêt master\n");
    fprintf(stderr, "   $ %s " TK_HOW_MANY "\n", exeName);
    fprintf(stderr, "          combien d'éléments dans l'ensemble\n");
    fprintf(stderr, "   $ %s " TK_MINIMUM "\n", exeName);
    fprintf(stderr, "          plus petite valeur de l'ensemble\n");
    fprintf(stderr, "   $ %s " TK_MAXIMUM "\n", exeName);
    fprintf(stderr, "          plus grande valeur de l'ensemble\n");
    fprintf(stderr, "   $ %s " TK_EXIST " <elt>\n", exeName);
    fprintf(stderr, "          l'élement <elt> est-il présent dans l'ensemble ?\n");
    fprintf(stderr, "   $ %s " TK_SUM "\n", exeName);
    fprintf(stderr, "           somme des éléments de l'ensemble\n");
    fprintf(stderr, "   $ %s " TK_INSERT " <elt>\n", exeName);
    fprintf(stderr, "          ajout de l'élement <elt> dans l'ensemble\n");
    fprintf(stderr, "   $ %s " TK_INSERT_MANY " <nb> <min> <max>\n", exeName);
    fprintf(stderr, "          ajout de <nb> élements (dans [<min>,<max>[) aléatoires dans l'ensemble\n");
    fprintf(stderr, "   $ %s " TK_PRINT "\n", exeName);
    fprintf(stderr, "          affichage trié (dans la console du master)\n");
    fprintf(stderr, "   $ %s " TK_LOCAL " <nbThreads> <elt> <nb> <min> <max>\n", exeName);
    fprintf(stderr, "          combien d'exemplaires de <elt> dans <nb> éléments (dans [<min>,<max>[)\n"
                    "          aléatoires avec <nbThreads> threads\n");

    if (message != NULL)
        fprintf(stderr, "message :\n    %s\n", message);

    exit(EXIT_FAILURE);
}


/************************************************************************
 * Analyse des arguments passés en ligne de commande
 ************************************************************************/
static void parseArgs(int argc, char * argv[], Data *data)
{
    data->order = CM_ORDER_NONE;

    if (argc == 1)
        usage(argv[0], "Il faut préciser une commande");

    // première vérification : la commande est-elle correcte ?
    if (strcmp(argv[1], TK_STOP) == 0)
        data->order = CM_ORDER_STOP;
    else if (strcmp(argv[1], TK_HOW_MANY) == 0)
        data->order = CM_ORDER_HOW_MANY;
    else if (strcmp(argv[1], TK_MINIMUM) == 0)
        data->order = CM_ORDER_MINIMUM;
    else if (strcmp(argv[1], TK_MAXIMUM) == 0)
        data->order = CM_ORDER_MAXIMUM;
    else if (strcmp(argv[1], TK_EXIST) == 0)
        data->order = CM_ORDER_EXIST;
    else if (strcmp(argv[1], TK_SUM) == 0)
        data->order = CM_ORDER_SUM;
    else if (strcmp(argv[1], TK_INSERT) == 0)
        data->order = CM_ORDER_INSERT;
    else if (strcmp(argv[1], TK_INSERT_MANY) == 0)
        data->order = CM_ORDER_INSERT_MANY;
    else if (strcmp(argv[1], TK_PRINT) == 0)
        data->order = CM_ORDER_PRINT;
    else if (strcmp(argv[1], TK_LOCAL) == 0)
        data->order = CM_ORDER_LOCAL;
    else
        usage(argv[0], "commande inconnue");

    // deuxième vérification : nombre de paramètres correct ?
    if ((data->order == CM_ORDER_STOP) && (argc != 2))
        usage(argv[0], TK_STOP " : il ne faut pas d'argument après la commande");
    if ((data->order == CM_ORDER_HOW_MANY) && (argc != 2))
        usage(argv[0], TK_HOW_MANY " : il ne faut pas d'argument après la commande");
    if ((data->order == CM_ORDER_MINIMUM) && (argc != 2))
        usage(argv[0], TK_MINIMUM " : il ne faut pas d'argument après la commande");
    if ((data->order == CM_ORDER_MAXIMUM) && (argc != 2))
        usage(argv[0], TK_MAXIMUM " : il ne faut pas d'argument après la commande");
    if ((data->order == CM_ORDER_EXIST) && (argc != 3))
        usage(argv[0], TK_EXIST " : il faut un et un seul argument après la commande");
    if ((data->order == CM_ORDER_SUM) && (argc != 2))
        usage(argv[0], TK_SUM " : il ne faut pas d'argument après la commande");
    if ((data->order == CM_ORDER_INSERT) && (argc != 3))
        usage(argv[0], TK_INSERT " : il faut un et un seul argument après la commande");
    if ((data->order == CM_ORDER_INSERT_MANY) && (argc != 5))
        usage(argv[0], TK_INSERT_MANY " : il faut 3 arguments après la commande");
    if ((data->order == CM_ORDER_PRINT) && (argc != 2))
        usage(argv[0], TK_PRINT " : il ne faut pas d'argument après la commande");
    if ((data->order == CM_ORDER_LOCAL) && (argc != 7))
        usage(argv[0], TK_LOCAL " : il faut 5 arguments après la commande");

    // extraction des arguments
    if (data->order == CM_ORDER_EXIST)
    {
        data->elt = strtof(argv[2], NULL);
    }
    else if (data->order == CM_ORDER_INSERT)
    {
        data->elt = strtof(argv[2], NULL);
    }
    else if (data->order == CM_ORDER_INSERT_MANY)
    {
        data->nb = strtol(argv[2], NULL, 10);
        data->min = strtof(argv[3], NULL);
        data->max = strtof(argv[4], NULL);
        if (data->nb < 1)
            usage(argv[0], TK_INSERT_MANY " : nb doit être strictement positif");
        if (data->max < data->min)
            usage(argv[0], TK_INSERT_MANY " : max ne doit pas être inférieur à min");
    }
    else if (data->order == CM_ORDER_LOCAL)
    {
        data->nbThreads = strtol(argv[2], NULL, 10);
        data->elt = strtof(argv[3], NULL);
        data->nb = strtol(argv[4], NULL, 10);
        data->min = strtof(argv[5], NULL);
        data->max = strtof(argv[6], NULL);
        if (data->nbThreads < 1)
            usage(argv[0], TK_LOCAL " : nbThreads doit être strictement positif");
        if (data->nb < 1)
            usage(argv[0], TK_LOCAL " : nb doit être strictement positif");
        if (data->max <= data->min)
            usage(argv[0], TK_LOCAL " : max ne doit être strictement supérieur à min");
    }
}


/************************************************************************
 * Partie multi-thread
 ************************************************************************/
//TODO Une structure pour les arguments à passer à un thread (aucune variable globale autorisée)

//TODO
// Code commun à tous les threads
// Un thread s'occupe d'une portion du tableau et compte en interne le nombre de fois
// où l'élément recherché est présent dans cette portion. On ajoute alors,
// en section critique, ce nombre au compteur partagé par tous les threads.
// Le compteur partagé est la variable "result" de "launchThreads".
// A vous de voir les paramètres nécessaires  (aucune variable globale autorisée)
//END TODO

/************************************************************************
 * Partie multi-thread
 ************************************************************************/
static void *workThread(void *arg){
    ThreadData *data = (ThreadData *) arg;
    
    int count = 0;
    
    for (int i = data->min; i < data->max; i++){
        if (data->tab[i] == data->elt){
            count++;
        }
    }

    //on prend et on vend le mutex pour modifier la valeur commune totale
    pthread_mutex_lock(data->mutex);
    *(data->result) += count;
    pthread_mutex_unlock(data->mutex);

    return NULL;
}

void launchThreads(const Data *data)
{
    //TODO déclarations nécessaires : mutex, ...
    int result = 0;

    pthread_mutex_t mutex;
    pthread_mutex_init(&mutex, NULL);

    float * tab = ut_generateTab(data->nb, data->min, data->max, 0);  // cf. utils.h

    pthread_t *threads = malloc(data->nbThreads * sizeof(pthread_t));
    ThreadData *threadDatas = malloc(data->nbThreads * sizeof(ThreadData));

    //TODO lancement des threads
    int nbEltSearch = data->nb / data->nbThreads;
    int remainder = data->nb % data->nbThreads;

    int currentMin, currentMax;
    currentMin = 0; 

    for (int i = 0; i < data->nbThreads; i++){
        currentMax = currentMin + nbEltSearch;
        //repartir le reste de la division du tableau le plus equitable possible
        if (i < remainder) currentMax++;

        //on rempli les valeurs des arguments pour chaque threads
        threadDatas[i].tab = tab;
        threadDatas[i].min = currentMin;
        threadDatas[i].max = currentMax;
        threadDatas[i].elt = data->elt;
        threadDatas[i].result = &result;
        threadDatas[i].mutex = &mutex;

        //on créé le thread en lui donnant sa fonction puis ses arguments
        int ret = pthread_create(&threads[i], NULL, workThread, &threadDatas[i]);
        myassert(ret == 0, "erreru creation thread");

        currentMin = currentMax;
    }

    //TODO attente de la fin des threads
    for (int i = 0; i < data->nbThreads; i++) {
        //attends les threads 1 par 1
        pthread_join(threads[i], NULL);
    }

    // résultat (result a été rempli par les threads)
    // affichage du tableau si pas trop gros
    if (data->nb <= 20)
    {
        printf("[");
        for (int i = 0; i < data->nb; i++)
        {
            if (i != 0)
                printf(" ");
            printf("%g", tab[i]);
        }
        printf("]\n");
    }
    // recherche linéaire pour vérifier
    int nbVerif = 0;
    for (int i = 0; i < data->nb; i++)
    {
        if (tab[i] == data->elt)
            nbVerif ++;
    }
    printf("Elément %g présent %d fois (%d attendu)\n", data->elt, result, nbVerif);
    if (result == nbVerif)
        printf("=> ok ! le résultat calculé par les threads est correct\n");
    else
        printf("=> PB ! le résultat calculé par les threads est incorrect\n");

    //TODO libération des ressources
    free(threads);
    free(threadDatas);
    free(tab);
    pthread_mutex_destroy(&mutex);
}


/************************************************************************
 * Partie communication avec le master
 ************************************************************************/

 //Creation et envoi du tableau de float
static void sendTab(const Data* data){
    int ret;
    float *tab = ut_generateTab(data->nb, data->min, data->max, 2);
    ret = write(data->clientToMaster, &(data->nb), sizeof(int));
    myassert(ret == sizeof(int), "Erreur envoi nb");
    ret = write(data->clientToMaster, tab, data->nb * sizeof(float));
    myassert(ret == data->nb * (int)sizeof(float), "Erreur envoi tab");
    free(tab);
}

// envoi des données au master
void sendData(const Data *data)
{
    //myassert(data != NULL, "pb !");   //TODO à enlever (présent pour éviter le warning)

    //TODO (fait)
    // - envoi de l'ordre au master (cf. CM_ORDER_* dans client_master.h)
    // - envoi des paramètres supplémentaires au master (pour CM_ORDER_EXIST,
    //   CM_ORDER_INSERT et CM_ORDER_INSERT_MANY)
    //END TODO
    int ret;

    ret = write(data->clientToMaster, &(data->order), sizeof(int));
    myassert(ret == sizeof(int), "erreur ecriture : order");

    if(data->order == CM_ORDER_EXIST || data->order == CM_ORDER_INSERT || data->order == CM_ORDER_INSERT_MANY || data->order == CM_ORDER_LOCAL){
        switch (data->order){
        case CM_ORDER_EXIST:
            ret = write(data->clientToMaster, &(data->elt), sizeof(float));
            myassert(ret == sizeof(float), "erreur ecriture : elt");
            break;
        case CM_ORDER_INSERT:
            ret = write(data->clientToMaster, &(data->elt), sizeof(float));
            myassert(ret == sizeof(float), "erreur ecriture : elt");
            break;
        case CM_ORDER_INSERT_MANY:
            sendTab(data);
            break;
        default:
            myassert(false, "erreur switch case");
            break;
        }
    }
}

// attente de la réponse du master
void receiveAnswer(const Data *data)
{
    //myassert(data != NULL, "pb !");   //TODO à enlever (présent pour éviter le warning)

    //TODO
    // - récupération de l'accusé de réception du master (cf. CM_ANSWER_* dans client_master.h)
    // - selon l'ordre et l'accusé de réception :
    //      . récupération de données supplémentaires du master si nécessaire
    // - affichage du résultat
    //END TODO
    int ret;
    int ack;
    int res;
    int res2;
    float elt;

    ret = read(data->masterToClient, &ack, sizeof(int));
    myassert(ret == sizeof(int), "erreur lecture : ack");

    switch (ack){
        case CM_ANSWER_STOP_OK:
            printf("master stoppé\n");
            break;
        case CM_ANSWER_HOW_MANY_OK:
            ret = read(data->masterToClient, &res, sizeof(int));
            myassert(ret == sizeof(int), "erreur lecture : res");
            ret = read(data->masterToClient, &res2, sizeof(int));
            myassert(ret == sizeof(int), "erreur lecture : res2");
            printf("Il y a %d elements (%d distincts).\n", res, res2);
            break;
        case CM_ANSWER_MINIMUM_OK:
            ret = read(data->masterToClient, &elt, sizeof(float));
            myassert(ret == sizeof(float), "erreur lecture : elt");
            printf("Le minimum est %f.\n", elt);
            break;
        case CM_ANSWER_MAXIMUM_OK:
            ret = read(data->masterToClient, &elt, sizeof(float));
            myassert(ret == sizeof(float), "erreur lecture : elt");
            printf("Le maximum est %f.\n", elt);
            break;
        case CM_ANSWER_MINIMUM_EMPTY:
            printf("L'ensemble est vide\n");
            break;
        case CM_ANSWER_MAXIMUM_EMPTY:
            printf("L'ensemble est vide\n");
            break;
        case CM_ANSWER_EXIST_YES:
            ret = read(data->masterToClient, &res, sizeof(int));
            myassert(ret == sizeof(int), "erreur lecture : res");
            printf("L'element existe : card = %d\n", res);
            break;
        case CM_ANSWER_EXIST_NO:
            printf("L'element n'existe pas\n");
            break;
        case CM_ANSWER_SUM_OK:
            ret = read(data->masterToClient, &elt, sizeof(float));
            myassert(ret == sizeof(float), "erreur lecture : elt");
            printf("La somme des elements est %f.\n", elt);
            break;
        case CM_ANSWER_INSERT_OK:
            printf("L'element a bien été inséré.\n");
            break;
        case CM_ANSWER_INSERT_MANY_OK:
            printf("Les elements ont bien été inseres.\n");
            break;
        case CM_ANSWER_PRINT_OK:
            printf("Affichage effectue.\n");
            break;
        default:
            myassert(false, "erreur switch case");
            break;
    }
}

/************************************************************************
 * Fonctions annexes
 ************************************************************************/

/************************************************************************
 * Fonction ouvrir tube
 ************************************************************************/
void ouvertureTubeClient(Data *data){
    data->clientToMaster = open(CLIENT_TO_MASTER, O_WRONLY);
    myassert(data->clientToMaster != -1, "erreur ouverture");
    data->masterToClient = open(MASTER_TO_CLIENT, O_RDONLY);
    myassert(data->masterToClient != -1, "erreur ouverture");
}

/************************************************************************
 * Fonction fermer tube
 ************************************************************************/
void fermetureTubeClient(Data data){
    int ret;
    ret = close(data.clientToMaster);
    myassert(ret == 0, "erreur fermeture");
    ret = close(data.masterToClient);
    myassert(ret == 0, "erreur fermeture");
}

/************************************************************************
 * Fonction ouvrir semaphore
 ************************************************************************/
static void unlockMaster(){
    key_t key;
    int semId, ret;

    key = ftok(SEM_KEY_PATH, SEM_KEY_ID);
    myassert(key != -1, "erreur creation cle");
    semId = semget(key, 1, 0664);
    myassert(semId != -1, "Erreur recuperation semaphore client");

    struct sembuf operation;
    operation.sem_num = 0;
    operation.sem_op = 1;
    operation.sem_flg = 0;

    ret = semop(semId, &operation, 1);
    myassert(ret != -1, "erreur operation semaphore client");
}

/************************************************************************
 * Fonction recup mutex
 ************************************************************************/
static void recupererMutex(Data *data){
    key_t key;
    int mutexId;

    key = ftok(SEM_MUTEX_KEY_PATH, SEM_KEY_ID);
    myassert(key != -1, "erreur creation cle");
    mutexId = semget(key, 1, 0);
    myassert(mutexId != -1, "Erreur recuperation semaphore client");

    data->mutexId = mutexId;
}

/************************************************************************
 * Fonction entrer de section critique
 ************************************************************************/
static void enterSC(Data *data){
    recupererMutex(data);
    int ret;

    struct sembuf operation;
    operation.sem_num = 0;
    operation.sem_op = -1;
    operation.sem_flg = 0;

    ret = semop(data->mutexId, &operation, 1);
    myassert(ret != -1, "erreur entrerSC mutex client");
}

/************************************************************************
 * Fonction sortir de section critique
 ************************************************************************/
static void sortirSC(Data data){
    int ret;

    struct sembuf operation;
    operation.sem_num = 0;
    operation.sem_op = 1;
    operation.sem_flg = 0;

    ret = semop(data.mutexId, &operation, 1);
    myassert(ret != -1, "erreur sortirSC mutex client");
}


/************************************************************************
 * Fonction principale
 ************************************************************************/
int main(int argc, char * argv[])
{
    Data data;
    parseArgs(argc, argv, &data);

    if (data.order == CM_ORDER_LOCAL)
        launchThreads(&data);
    else
    {
        //TODO
        // - entrer en section critique :
        //       . pour empêcher que 2 clients communiquent simultanément
        //       . le mutex est déjà créé par le master
        // - ouvrir les tubes nommés (ils sont déjà créés par le master)
        //       . les ouvertures sont bloquantes, il faut s'assurer que
        //         le master ouvre les tubes dans le même ordre
        //END TODO
        enterSC(&data);
        ouvertureTubeClient(&data);

        sendData(&data);
        receiveAnswer(&data);

        //TODO
        // - sortir de la section critique
        // - libérer les ressources (fermeture des tubes, ...)
        // - débloquer le master grâce à un second sémaphore (cf. ci-dessous)
        //
        // Une fois que le master a envoyé la réponse au client, il se bloque
        // sur un sémaphore ; le dernier point permet donc au master de continuer
        //
        // N'hésitez pas à faire des fonctions annexes ; si la fonction main
        // ne dépassait pas une trentaine de lignes, ce serait bien.
        fermetureTubeClient(data);
        sortirSC(data);

        unlockMaster();        
    }
    
    return EXIT_SUCCESS;
}