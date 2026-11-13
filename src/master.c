/*
 * étudiants : Tao Guichard, Clément Jallageas
 */

#if defined HAVE_CONFIG_H
#include "config.h"
#endif

#include <stdio.h>
#include <stdlib.h>
#include <stdbool.h>
#include <unistd.h>
#include <sys/types.h>
#include <sys/wait.h>
#include <fcntl.h>
#include <sys/types.h>
#include <sys/stat.h>

#include "utils.h"
#include "myassert.h"

#include "client_master.h"
#include "master_worker.h"

/************************************************************************
 * Données persistantes d'un master
 ************************************************************************/
typedef struct
{
    // communication avec le client
    // données internes
    // communication avec le premier worker (double tubes)
    // communication en provenance de tous les workers (un seul tube en lecture)
    //TODO (fait)
    int masterToClient;     //fd en ecriture : tube nommé pour envoyer des informations au client.
    int clientToMaster;     //fd en lecture : tube nommé pour recevoir des informations du client.
    int masterToWorker;     //fd en ecriture : tube anonyme pour envoyer des informations au premier worker.
    int workerToMaster;     //fd en lecture : tube anonyme pour recevoir des informations premier worker.
    int allWorkersToMaster; //fd en lecture : tube anonyme en provenance de tous les workers.
    // données internes
    int order;              // ordre de l'utilisateur (cf. CM_ORDER_* dans client_master.h)
    float elt;              // pour CM_ORDER_EXIST, CM_ORDER_INSERT, CM_ORDER_LOCAL
    int nb;                 // pour CM_ORDER_INSERT_MANY, CM_ORDER_LOCAL
    float min;              // pour CM_ORDER_INSERT_MANY, CM_ORDER_LOCAL
    float max;              // pour CM_ORDER_INSERT_MANY, CM_ORDER_LOCAL
    int nbThreads;          // pour CM_ORDER_LOCAL
} Data;


/************************************************************************
 * Usage et analyse des arguments passés en ligne de commande
 ************************************************************************/
static void usage(const char *exeName, const char *message)
{
    fprintf(stderr, "usage : %s\n", exeName);
    if (message != NULL)
        fprintf(stderr, "message : %s\n", message);
    exit(EXIT_FAILURE);
}


/************************************************************************
 * initialisation complète
 ************************************************************************/
void init(Data *data)
{
    myassert(data != NULL, "il faut l'environnement d'exécution");

    //TODO initialisation data
    data->masterToClient     = -1;
    data->clientToMaster     = -1;
    data->masterToWorker     = -1;
    data->workerToMaster     = -1;
    data->allWorkersToMaster = -1;

    data->order     = -1; 
    data->elt       = 0.0f;
    data->nb        = 0;
    data->min       = 0.0f;
    data->max       = 0.0f;
    data->nbThreads = 0;
}


/************************************************************************
 * fin du master
 ************************************************************************/
void orderStop(Data *data)
{
    TRACE0("[master] ordre stop\n");
    myassert(data != NULL, "il faut l'environnement d'exécution");

    //TODO
    // - traiter le cas ensemble vide (pas de premier worker)
    // - envoyer au premier worker ordre de fin (cf. master_worker.h)
    // - attendre sa fin
    // - envoyer l'accusé de réception au client (cf. client_master.h)
    //END TODO
    int ret;
    int answer = CM_ANSWER_STOP_OK;
    ret = write(data->masterToClient, &answer, sizeof(int));
    myassert(ret == sizeof(int), "erreur ecriture reponse stop");
}


/************************************************************************
 * quel est la cardinalité de l'ensemble
 ************************************************************************/
void orderHowMany(Data *data)
{
    TRACE0("[master] ordre how many\n");
    myassert(data != NULL, "il faut l'environnement d'exécution");

    //TODO
    // - traiter le cas ensemble vide (pas de premier worker)
    // - envoyer au premier worker ordre howmany (cf. master_worker.h)
    // - recevoir accusé de réception venant du premier worker (cf. master_worker.h)
    // - recevoir résultats (deux quantités) venant du premier worker
    // - envoyer l'accusé de réception au client (cf. client_master.h)
    // - envoyer les résultats au client
    //END TODO
    int ret;
    int answer;
    answer = CM_ANSWER_HOW_MANY_OK;
    ret = write(data->masterToClient, &answer, sizeof(int));
    myassert(ret == sizeof(int), "erreur ecriture reponse how many");
    //3 et 5 : exemples pour tester la communication entre client et master, sans les workers.
    answer = 5;
    ret = write(data->masterToClient, &answer, sizeof(int));
    myassert(ret == sizeof(int), "erreur ecriture quantite 1");
    answer = 3;
    ret = write(data->masterToClient, &answer, sizeof(int));
    myassert(ret == sizeof(int), "erreur ecriture quantite 2");
}


/************************************************************************
 * quel est la minimum de l'ensemble
 ************************************************************************/
void orderMinimum(Data *data)
{
    TRACE0("[master] ordre minimum\n");
    myassert(data != NULL, "il faut l'environnement d'exécution");

    //TODO
    // - si ensemble vide (pas de premier worker)
    //       . envoyer l'accusé de réception dédié au client (cf. client_master.h)
    // - sinon
    //       . envoyer au premier worker ordre minimum (cf. master_worker.h)
    //       . recevoir accusé de réception venant du worker concerné (cf. master_worker.h)
    //       . recevoir résultat (la valeur) venant du worker concerné
    //       . envoyer l'accusé de réception au client (cf. client_master.h)
    //       . envoyer le résultat au client
    //END TODO
    int ret;
    int answer;
    answer = CM_ANSWER_MINIMUM_EMPTY;
    ret = write(data->masterToClient, &answer, sizeof(int));
    printf("ret data sended : %d\n", ret);
    myassert(ret == sizeof(int), "erreur ecriture reponse minimum empty");
}


/************************************************************************
 * quel est la maximum de l'ensemble
 ************************************************************************/
void orderMaximum(Data *data)
{
    TRACE0("[master] ordre maximum\n");
    myassert(data != NULL, "il faut l'environnement d'exécution");

    //TODO
    // cf. explications pour le minimum
    //END TODO
    int ret;
    int answer;
    answer = CM_ANSWER_MAXIMUM_EMPTY;
    ret = write(data->masterToClient, &answer, sizeof(int));
    myassert(ret == sizeof(int), "erreur ecriture reponse maximum empty");
}


/************************************************************************
 * test d'existence
 ************************************************************************/
void orderExist(Data *data)
{
    TRACE0("[master] ordre existence\n");
    myassert(data != NULL, "il faut l'environnement d'exécution");

    //TODO
    // - recevoir l'élément à tester en provenance du client
    // - si ensemble vide (pas de premier worker)
    //       . envoyer l'accusé de réception dédié au client (cf. client_master.h)
    // - sinon
    //       . envoyer au premier worker ordre existence (cf. master_worker.h)
    //       . envoyer au premier worker l'élément à tester
    //       . recevoir accusé de réception venant du worker concerné (cf. master_worker.h)
    //       . si élément non présent
    //             . envoyer l'accusé de réception dédié au client (cf. client_master.h)
    //       . sinon
    //             . recevoir résultat (une quantité) venant du worker concerné
    //             . envoyer l'accusé de réception au client (cf. client_master.h)
    //             . envoyer le résultat au client
    //END TODO
    int ret;
    int answer;
    answer = CM_ANSWER_EXIST_NO;
    ret = write(data->masterToClient, &answer, sizeof(int));
    myassert(ret == sizeof(int), "erreur ecriture reponse exist no");
}

/************************************************************************
 * somme
 ************************************************************************/
void orderSum(Data *data)
{
    TRACE0("[master] ordre somme\n");
    myassert(data != NULL, "il faut l'environnement d'exécution");

    //TODO
    // - traiter le cas ensemble vide (pas de premier worker) : la somme est alors 0
    // - envoyer au premier worker ordre sum (cf. master_worker.h)
    // - recevoir accusé de réception venant du premier worker (cf. master_worker.h)
    // - recevoir résultat (la somme) venant du premier worker
    // - envoyer l'accusé de réception au client (cf. client_master.h)
    // - envoyer le résultat au client
    //END TODO
    int ret;
    int answer;
    answer = CM_ANSWER_SUM_OK;
    ret = write(data->masterToClient, &answer, sizeof(int));
    myassert(ret == sizeof(int), "erreur ecriture reponse sum ok");
    answer = 0;
    ret = write(data->masterToClient, &answer, sizeof(int));
    myassert(ret == sizeof(int), "erreur ecriture somme = 0");
}

/************************************************************************
 * insertion d'un élément
 ************************************************************************/

//TODO voir si une fonction annexe commune à orderInsert et orderInsertMany est justifiée

void orderInsert(Data *data)
{
    TRACE0("[master] ordre insertion\n");
    myassert(data != NULL, "il faut l'environnement d'exécution");

    //TODO
    // - recevoir l'élément à insérer en provenance du client
    // - si ensemble vide (pas de premier worker)
    //       . créer le premier worker avec l'élément reçu du client
    // - sinon
    //       . envoyer au premier worker ordre insertion (cf. master_worker.h)
    //       . envoyer au premier worker l'élément à insérer
    // - recevoir accusé de réception venant du worker concerné (cf. master_worker.h)
    // - envoyer l'accusé de réception au client (cf. client_master.h)
    //END TODO
    int ret;
    int answer;
    answer = CM_ANSWER_INSERT_OK;
    ret = write(data->masterToClient, &answer, sizeof(int));
    myassert(ret == sizeof(int), "erreur ecriture reponse insert ok");
}


/************************************************************************
 * insertion d'un tableau d'éléments
 ************************************************************************/
void orderInsertMany(Data *data)
{
    TRACE0("[master] ordre insertion tableau\n");
    myassert(data != NULL, "il faut l'environnement d'exécution");

    //TODO
    // - recevoir le tableau d'éléments à insérer en provenance du client
    // - pour chaque élément du tableau
    //       . l'insérer selon l'algo vu dans orderInsert (penser à factoriser le code)
    // - envoyer l'accusé de réception au client (cf. client_master.h)
    //END TODO
    int ret;
    int answer;
    answer = CM_ANSWER_INSERT_MANY_OK;
    ret = write(data->masterToClient, &answer, sizeof(int));
    myassert(ret == sizeof(int), "erreur ecriture reponse insert many ok");
}


/************************************************************************
 * affichage ordonné
 ************************************************************************/
void orderPrint(Data *data)
{
    TRACE0("[master] ordre affichage\n");
    myassert(data != NULL, "il faut l'environnement d'exécution");

    //TODO
    // - traiter le cas ensemble vide (pas de premier worker)
    // - envoyer au premier worker ordre print (cf. master_worker.h)
    // - recevoir accusé de réception venant du premier worker (cf. master_worker.h)
    //   note : ce sont les workers qui font les affichages
    // - envoyer l'accusé de réception au client (cf. client_master.h)
    //END TODO
    int ret;
    int answer;
    answer = CM_ANSWER_PRINT_OK;
    ret = write(data->masterToClient, &answer, sizeof(int));
    myassert(ret == sizeof(int), "erreur ecriture reponse print ok");
}


/************************************************************************
 * Fonctions auxilières de loop
 ************************************************************************/

/************************************************************************
 * Ouverture des tubes nommés.
 ************************************************************************/
void open_loop(Data *data){
    data->clientToMaster = open(CLIENT_TO_MASTER, O_RDONLY);
    myassert(data->clientToMaster != -1, "Erreur ouverture tube");
    data->masterToClient = open(MASTER_TO_CLIENT, O_WRONLY);
    myassert(data->masterToClient != -1, "Erreur ouverture tube");
}

/************************************************************************
 * Réception des données.
 ************************************************************************/
void receiveData(Data *data){
    int ret;

    ret = read(data->clientToMaster, &(data->order), sizeof(int));
    printf("ret : %d\n", ret);
    myassert(ret == sizeof(int), "Erreur lecture : order");

    if(data->order == CM_ORDER_EXIST || data->order == CM_ORDER_INSERT || data->order == CM_ORDER_INSERT_MANY || data->order == CM_ORDER_LOCAL){
        switch (data->order){
            case CM_ORDER_EXIST:
                ret = read(data->clientToMaster, &(data->elt), sizeof(float));
                myassert(ret == sizeof(float), "Erreur lecture : elt");
                break;
            case CM_ORDER_INSERT:
                ret = read(data->clientToMaster, &(data->elt), sizeof(float));
                myassert(ret == sizeof(float), "Erreur lecture : elt");
                break;
            case CM_ORDER_INSERT_MANY:
                ret = read(data->clientToMaster, &(data->nb), sizeof(int));
                myassert(ret == sizeof(int), "Erreur lecture : nb");
                ret = read(data->clientToMaster, &(data->min), sizeof(float));
                myassert(ret == sizeof(float), "Erreur lecture : min");
                ret = read(data->clientToMaster, &(data->max), sizeof(float));
                myassert(ret == sizeof(float), "Erreur lecture : max");
                break;
            case CM_ORDER_LOCAL:
                ret = read(data->clientToMaster, &(data->elt), sizeof(float));
                myassert(ret == sizeof(float), "Erreur lecture : elt");
                ret = read(data->clientToMaster, &(data->nb), sizeof(int));
                myassert(ret == sizeof(int), "Erreur lecture : nb");
                ret = read(data->clientToMaster, &(data->min), sizeof(float));
                myassert(ret == sizeof(float), "Erreur lecture : min");
                ret = read(data->clientToMaster, &(data->max), sizeof(float));
                myassert(ret == sizeof(float), "Erreur lecture : max");
                ret = read(data->clientToMaster, &(data->nbThreads), sizeof(int));
                myassert(ret == sizeof(int), "Erreur lecture : nbThreads");
                break;
            default:
                myassert(false, "Erreur switch case");
                break;
        }
    }
}

void close_loop(Data *data){
    int ret;
    ret = close(data->clientToMaster);
    myassert(ret == 0, "Erreur fermeture tube");
    ret = close(data->masterToClient);
    myassert(ret == 0, "Erreur fermeture tube");
}


/************************************************************************
 * boucle principale de communication avec le client
 ************************************************************************/
void loop(Data *data)
{
    bool end = false;

    init(data);

    while (! end)
    {
        //TODO ouverture des tubes avec le client (cf. explications dans client.c)
        open_loop(data);

        receiveData(data);
        
        int order = data->order;   //TODO pour que ça ne boucle pas, mais recevoir l'ordre du client (fait)
        switch(order)
        {
          case CM_ORDER_STOP:
            orderStop(data);
            end = true;
            break;
          case CM_ORDER_HOW_MANY:
            orderHowMany(data);
            break;
          case CM_ORDER_MINIMUM:
            orderMinimum(data);
            break;
          case CM_ORDER_MAXIMUM:
            orderMaximum(data);
            break;
          case CM_ORDER_EXIST:
            orderExist(data);
            break;
          case CM_ORDER_SUM:
            orderSum(data);
            break;
          case CM_ORDER_INSERT:
            orderInsert(data);
            break;
          case CM_ORDER_INSERT_MANY:
            orderInsertMany(data);
            break;
          case CM_ORDER_PRINT:
            orderPrint(data);
            break;
          default:
            myassert(false, "ordre inconnu");
            exit(EXIT_FAILURE);
            break;
        }

        //TODO fermer les tubes nommés
        //     il est important d'ouvrir et fermer les tubes nommés à chaque itération
        //     voyez-vous pourquoi ?
        //TODO attendre ordre du client avant de continuer (sémaphore pour une précédence) (a faire)
        close_loop(data);

        TRACE0("[master] fin ordre\n");
    }
}

/************************************************************************
 * Fonctions auxilières de main
 ************************************************************************/

/************************************************************************
 * Création (des semaphores et) tubes nommés.
 ************************************************************************/
void creation_main(){
    int ret;
    ret = mkfifo(CLIENT_TO_MASTER, 0644); // 644 = rw-r--r--
    myassert(ret == 0, "Erreur creation tube nomme");
    ret = mkfifo(MASTER_TO_CLIENT, 0644);
    myassert(ret == 0, "Erreur creation tube nomme");
}

/************************************************************************
 * Destruction (des semaphores et) tubes nommés.
 ************************************************************************/
void destruction_main(){
    int ret;
    ret = unlink(CLIENT_TO_MASTER);
    myassert(ret == 0, "Erreur suppression tube nomme");
    ret = unlink(MASTER_TO_CLIENT);
    myassert(ret == 0, "Erreur suppression tube nomme");
}


/************************************************************************
 * Fonction principale
 ************************************************************************/

//TODO N'hésitez pas à faire des fonctions annexes ; si les fonctions main
//TODO et loop pouvaient être "courtes", ce serait bien

int main(int argc, char * argv[])
{
    if (argc != 1)
        usage(argv[0], NULL);

    TRACE0("[master] début\n");

    Data data;
    init(&data);

    //TODO
    // - création des sémaphores (a faire)
    // - création des tubes nommés
    //END TODO
    creation_main();

    loop(&data);

    //TODO destruction des tubes nommés, des sémaphores, ... (sema a faire)
    destruction_main();

    TRACE0("[master] terminaison\n");
    return EXIT_SUCCESS;
}