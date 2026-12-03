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
#include <sys/ipc.h>
#include <sys/sem.h>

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

    int semSyncroClient_id; // id sémaphore pour la synchronisation (attente) avec le client 
    int mutexClientSC_id;    // id mutex pour la section critique des clients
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

    data->semSyncroClient_id = -1;
    data->mutexClientSC_id = -1;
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
    if (data->allWorkersToMaster != -1){        //Si des workers existent
        int orderWorker = MW_ORDER_STOP;
        ret = write(data->masterToWorker, &orderWorker, sizeof(int));
        myassert(ret == sizeof(int), "erreur envoi ordre stop au worker");
        wait(NULL);
    }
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
    int answer = CM_ANSWER_HOW_MANY_OK;
    if (data->allWorkersToMaster == -1){        //Ensemble vide
        ret = write(data->masterToClient, &answer, sizeof(int));
        myassert(ret == sizeof(int), "erreur ecriture ack how many");
        answer = 0;
        ret = write(data->masterToClient, &answer, sizeof(int));
        myassert(ret == sizeof(int), "erreur ecriture element how many");
        ret = write(data->masterToClient, &answer, sizeof(int));
        myassert(ret == sizeof(int), "erreur ecriture element how many");
    }
    else{                                       //Ensemble non vide
        int orderWorker = MW_ORDER_HOW_MANY;    //Envoi de l'ordre
        int ackWorker, elts, dist_elts;
        ret = write(data->masterToWorker, &orderWorker, sizeof(int));
        myassert(ret == sizeof(int), "erreur ecriture ordre how many");

        ret = read(data->workerToMaster, &ackWorker, sizeof(int));      //reception
        myassert(ret == sizeof(int), "erreur reception ack how many");
        if (ackWorker == MW_ANSWER_HOW_MANY){ 
            ret = read(data->workerToMaster, &elts, sizeof(int));
            myassert(ret == sizeof(int), "erreur reception elts how many");
            ret = read(data->workerToMaster, &dist_elts, sizeof(int));
            myassert(ret == sizeof(int), "erreur reception dist_elts how many");

            ret = write(data->masterToClient, &answer, sizeof(int));        //envoi au client
            myassert(ret == sizeof(int), "erreur ecriture ack how many");
            ret = write(data->masterToClient, &elts, sizeof(int));
            myassert(ret == sizeof(int), "erreur ecriture elts how many");
            ret = write(data->masterToClient, &dist_elts, sizeof(int));
            myassert(ret == sizeof(int), "erreur ecriture dist_elts how many");
        }
        else
            myassert(false, "Erreur reception ack how many");
    }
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
    if (data->allWorkersToMaster == -1){        //Ensemble vide
        answer = CM_ANSWER_MINIMUM_EMPTY;
        ret = write(data->masterToClient, &answer, sizeof(int));
        myassert(ret == sizeof(int), "erreur ecriture reponse minimum empty");
    }
    else{
        int orderWorker = MW_ORDER_MINIMUM;    //Envoi de l'ordre
        int ackWorker;
        ret = write(data->masterToWorker, &orderWorker, sizeof(int));
        myassert(ret == sizeof(int), "erreur ecriture ordre minimum");

        ret = read(data->allWorkersToMaster, &ackWorker, sizeof(int));      //reception
        myassert(ret == sizeof(int), "erreur reception ack minimum");
        if (ackWorker == MW_ANSWER_MINIMUM){
            float min;
            ret = read(data->allWorkersToMaster, &min, sizeof(float));
            myassert(ret == sizeof(float), "erreur reception minimum");

            answer = CM_ANSWER_MINIMUM_OK;
            printf("%d : %d", CM_ANSWER_MINIMUM_OK, answer);
            ret = write(data->masterToClient, &answer, sizeof(int));
            myassert(ret == sizeof(int), "erreur ecriture reponse minimum ok");
            ret = write(data->masterToClient, &min, sizeof(float));
            myassert(ret == sizeof(float), "erreur ecriture minimum");
        }
        else myassert(false, "Erreur reception ack minimum");
    }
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
    if (data->allWorkersToMaster == -1){        //Ensemble vide
        answer = CM_ANSWER_MAXIMUM_EMPTY;
        ret = write(data->masterToClient, &answer, sizeof(int));
        myassert(ret == sizeof(int), "erreur ecriture reponse maximum empty");
    }
    else{
        int orderWorker = MW_ORDER_MAXIMUM;    //Envoi de l'ordre
        int ackWorker;
        ret = write(data->masterToWorker, &orderWorker, sizeof(int));
        myassert(ret == sizeof(int), "erreur ecriture ordre maximum");

        ret = read(data->allWorkersToMaster, &ackWorker, sizeof(int));      //reception
        myassert(ret == sizeof(int), "erreur reception ack maximum");
        if (ackWorker == MW_ANSWER_MAXIMUM){
            float max;
            ret = read(data->allWorkersToMaster, &max, sizeof(float));
            myassert(ret == sizeof(float), "erreur reception maximum");

            answer = CM_ANSWER_MAXIMUM_OK;
            ret = write(data->masterToClient, &answer, sizeof(int));
            myassert(ret == sizeof(int), "erreur ecriture reponse maximum ok");
            ret = write(data->masterToClient, &max, sizeof(float));
            myassert(ret == sizeof(float), "erreur ecriture maximum");
        }
        else myassert(false, "Erreur reception ack maximum");
    }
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
    ret = read(data->clientToMaster, &(data->elt), sizeof(float));
    myassert(ret == sizeof(float), "Erreur lecture : elt");
    if (data->allWorkersToMaster == -1){        //Ensemble vide
        answer = CM_ANSWER_EXIST_NO;
        ret = write(data->masterToClient, &answer, sizeof(int));
        myassert(ret == sizeof(int), "erreur ecriture ack exist");
    }
    else{
        int orderWorker = MW_ORDER_EXIST;
        ret = write(data->masterToWorker, &orderWorker, sizeof(int));
        myassert(ret == sizeof(int), "erreur ecriture ordre exist au worker");

        ret = write(data->masterToWorker, &(data->elt), sizeof(float));
        myassert(ret == sizeof(float), "erreur ecriture element a tester au worker");

        int ackWorker;
        ret = read(data->allWorkersToMaster, &ackWorker, sizeof(int));
        myassert(ret == sizeof(int), "erreur reception ack exist du worker");

        if (ackWorker == MW_ANSWER_EXIST_NO) 
        {
            answer = CM_ANSWER_EXIST_NO;
            ret = write(data->masterToClient, &answer, sizeof(int));
            myassert(ret == sizeof(int), "erreur ecriture reponse exist no");
        } 
        else if (ackWorker == MW_ANSWER_EXIST_YES)
        {
            int nbOccurrences;
            ret = read(data->allWorkersToMaster, &nbOccurrences, sizeof(int));
            myassert(ret == sizeof(int), "erreur reception nb occurrences exist");

            answer = CM_ANSWER_EXIST_YES;
            ret = write(data->masterToClient, &answer, sizeof(int));
            myassert(ret == sizeof(int), "erreur ecriture reponse exist yes");

            ret = write(data->masterToClient, &nbOccurrences, sizeof(int));
            myassert(ret == sizeof(int), "erreur ecriture nb occurrences au client");
        }
        else
            myassert(false, "erreur reception ack exist");
    }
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
    int answer = CM_ANSWER_SUM_OK;
    if (data->allWorkersToMaster == -1){            //Cas ensemble vide
        ret = write(data->masterToClient, &answer, sizeof(int));
        myassert(ret == sizeof(int), "erreur ecriture reponse sum ok");

        answer = 0;
        ret = write(data->masterToClient, &answer, sizeof(int));
        myassert(ret == sizeof(int), "erreur ecriture somme = 0");
    }
    else{
        int orderWorker = MW_ORDER_SUM;
        int ackWorker, sum;
        ret = write(data->masterToWorker, &orderWorker, sizeof(int));
        myassert(ret == sizeof(int), "erreur ecriture ordre sum");

        ret = read(data->workerToMaster, &ackWorker, sizeof(int));
        myassert(ret == sizeof(int), "erreur lecture ackWorker sum");
        ret = read(data->workerToMaster, &sum, sizeof(float));
        myassert(ret == sizeof(float), "erreur lecture resultat sum");

        if (ackWorker == MW_ANSWER_SUM){
            ret = write(data->masterToClient, &answer, sizeof(int));
            myassert(ret == sizeof(int), "erreur ecriture ack sum");
            ret = write(data->masterToClient, &sum, sizeof(float));
            myassert(ret == sizeof(float), "erreur ecriture resultat sum");
        }
        else myassert(false, "Erreur reception ack sum");

    }
}

/************************************************************************
 * insertion d'un élément
 ************************************************************************/

 //Crée un fils avec un fork, puis fais un exec sur worker, en lui donnant les données et file descriptors dont il a besoin.
void creation_fils(Data *data){
    int ret;
    int pereToFils[2];
    int filsToPere[2];
    int allWorkersToMaster[2];
    pid_t retFork;

    ret = pipe(pereToFils);             //Creation des tubes anonymes pere - fils
    myassert(ret == 0, "erreur pipe pereToFils");
    ret = pipe(filsToPere);
    myassert(ret == 0, "erreur pipe filstoPere");

    ret = pipe(allWorkersToMaster);     //Creation des tubes anonymes workers -> master
    myassert(ret == 0, "erreur pipe allWorkersToMaster");

    retFork = fork();                   //On duplique le processus
    myassert(retFork != -1, "erreur fork fils");

    if (retFork == 0)                   // on est dans le fils
    {
        ret = close(pereToFils[1]);           // On ferme les extrémités des tubes inutiles (0 = lecture, 1 = ecriture)
        myassert(ret == 0, "Erreur close fd tube anonyme.");
        ret = close(filsToPere[0]);
        myassert(ret == 0, "Erreur close fd tube anonyme.");
        ret = close(allWorkersToMaster[0]);
        myassert(ret == 0, "Erreur close fd tube anonyme.");
                                        //On crée le fils (worker) en lui donnant les bonnes données
        char value[1000];
        char fatherToWorker[1000];
        char workerToFather[1000];
        char workersToMaster[1000];

        char *argv[6];

        sprintf(value, "%f", data->elt);
        sprintf(fatherToWorker, "%d", pereToFils[0]);
        sprintf(workerToFather, "%d", filsToPere[1]);
        sprintf(workersToMaster, "%d", allWorkersToMaster[1]);

        argv[0] = "worker";
        argv[1] = value;
        argv[2] = fatherToWorker;
        argv[3] = workerToFather;
        argv[4] = workersToMaster;
        argv[5] = NULL;

        execv(argv[0], argv);
        myassert(false, "Erreur execv");
    }
    else                                // on est dans le père
    {
        ret = close(pereToFils[0]);           // On ferme les extrémités des tubes inutiles (0 = lecture, 1 = ecriture)
        myassert(ret == 0, "Erreur close fd tube anonyme.");
        ret = close(filsToPere[1]);
        myassert(ret == 0, "Erreur close fd tube anonyme.");
        ret = close(allWorkersToMaster[1]);
        myassert(ret == 0, "Erreur close fd tube anonyme.");
                                        //On met à jour data
        data->masterToWorker = pereToFils[1];
        data->workerToMaster = filsToPere[0];
        data->allWorkersToMaster = allWorkersToMaster[0];
    }
}

 //Envoi de l'ordre d'insertion au 1er worker.
void envoiInsertWorker(Data *data){
    int ordreWorker = MW_ORDER_INSERT;
    int ret;
    ret = write(data->masterToWorker, &ordreWorker, sizeof(int));
    myassert(ret == sizeof(int), "erreur ecriture ordre insert");
    ret = write(data->masterToWorker, &(data->elt), sizeof(float));
    myassert(ret == sizeof(float), "erreur ecriture element à inserer");
}

//Reception de la réponse du worker inséré (creation ou incrementation du cardinal) et envoi de la réponse au client.
void insertReceiveAndSendAnswer(Data *data){
    int ret, answer, answerWorker;
    ret = read(data->allWorkersToMaster, &answerWorker, sizeof(int));
    myassert(ret == sizeof(int), "erreur reception ack insert worker");
    //Envoi accusé de reception au client
    if(answerWorker == MW_ANSWER_INSERT){   //Insertion OK
        answer = CM_ANSWER_INSERT_OK;
        ret = write(data->masterToClient, &answer, sizeof(int));
        myassert(ret == sizeof(int), "erreur ecriture reponse insert ok");
    }
    else                                    //Insertion KO
        myassert(false, "Erreur ack insertion");
}

//TODO voir si une fonction annexe commune à orderInsert et orderInsertMany est justifiée

//Fonction ordre Insert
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
    //int answer, answerWorker;
    //On recoit l'élément à insérer
    ret = read(data->clientToMaster, &(data->elt), sizeof(float));
    myassert(ret == sizeof(float), "Erreur lecture : elt");

    if (data->masterToWorker == -1)         //Cas ensemble vide
        creation_fils(data);
    else {                                  //Envoi ordre insertion au premier worker
        envoiInsertWorker(data);
    }

    int answer, answerWorker;
    //Reponse du worker
    ret = read(data->allWorkersToMaster, &answerWorker, sizeof(int));
    myassert(ret == sizeof(int), "erreur reception ack creation worker");
    //Envoi accusé de reception au client
    if(answerWorker == MW_ANSWER_INSERT){   //Insertion OK
        answer = CM_ANSWER_INSERT_OK;
        ret = write(data->masterToClient, &answer, sizeof(int));
        myassert(ret == sizeof(int), "erreur ecriture reponse insert ok");
    }
    else                                    //Insertion KO
        myassert(false, "Erreur ack insertion");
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
    int answer, answerWorker;
    int nb;
    float * tab;
    
    ret = read(data->clientToMaster, &nb, sizeof(int));
    myassert(ret == sizeof(int), "Erreur lecture : nb");
    tab = malloc(nb * sizeof(float));
    ret = read(data->clientToMaster, tab, nb * sizeof(float));
    myassert(ret == nb * (int)sizeof(float), "Erreur lecture : tab");

    for (int i = 0; i < nb; i++){
        data->elt = tab[i];
        if (data->masterToWorker == -1)         //Cas ensemble vide
            creation_fils(data);
        else {                                  //Envoi ordre insertion au premier worker
            envoiInsertWorker(data);
        }
        ret = read(data->allWorkersToMaster, &answerWorker, sizeof(int));
        myassert(ret == sizeof(int), "erreur reception ack insert worker (insertMany)");
        myassert(answerWorker == MW_ANSWER_INSERT, "erreur reception ack insert worker (insertMany)");
    }
    free(tab);
    //Envoi accusé de reception au client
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

    if(data->allWorkersToMaster == -1)
        printf("Aucun élément.\n");
    else{
        int orderWorker = MW_ORDER_PRINT;
        int ackWorker;
        ret = write(data->masterToWorker, &orderWorker, sizeof(int));
        myassert(ret == sizeof(int), "Erreur envoie orderWorker print");

        ret = read(data->workerToMaster, &ackWorker, sizeof(int));
        myassert(ret == sizeof(int), "Erreur reception ackWorker print");
        myassert(ackWorker == MW_ANSWER_PRINT, "Erreur reception ackWorker print (valeur)");
    }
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
    myassert(ret == sizeof(int), "Erreur lecture : order");
}

/************************************************************************
 * Fermeture des tubes de communication avec le Client
 ************************************************************************/
void close_loop(Data *data){
    int ret;
    ret = close(data->clientToMaster);
    myassert(ret == 0, "Erreur fermeture tube");
    ret = close(data->masterToClient);
    myassert(ret == 0, "Erreur fermeture tube");
}

/************************************************************************
 * Attente de la fin d'un client (synchronisation avec un semaphore)
 ************************************************************************/
void attendre_finClient(Data data){
    int ret;
    struct sembuf operation;
    operation.sem_num = 0;
    operation.sem_op = -1;
    operation.sem_flg = 0;

    ret = semop(data.semSyncroClient_id, &operation, 1);
    myassert(ret != -1, "Erreur vendre sema");
}


/************************************************************************
 * boucle principale de communication avec le client
 ************************************************************************/
void loop(Data *data)
{
    bool end = false;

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
        attendre_finClient(*data);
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
void creation_main(Data *data){
    int ret;
    ret = mkfifo(CLIENT_TO_MASTER, 0644); // 644 = rw-r--r--
    myassert(ret == 0, "Erreur creation tube nomme");
    ret = mkfifo(MASTER_TO_CLIENT, 0644);
    myassert(ret == 0, "Erreur creation tube nomme");

    key_t key_sema, key_mutex;
    key_sema = ftok(SEM_KEY_PATH, SEM_KEY_ID);
    myassert(key_sema != -1, "Erreur creation clé sema");
    data->semSyncroClient_id = semget(key_sema, 1, IPC_CREAT | IPC_EXCL | 0664);
    myassert(data->semSyncroClient_id != -1, "Erreur semget");
    ret = semctl(data->semSyncroClient_id, 0, SETVAL, 0);

    key_mutex = ftok(SEM_MUTEX_KEY_PATH, SEM_KEY_ID);
    myassert(key_mutex != -1, "Erreur creation clé mutex");
    data->mutexClientSC_id = semget(key_mutex, 1, IPC_CREAT | IPC_EXCL | 0664);
    myassert(data->mutexClientSC_id != -1, "Erreur semget");
    ret = semctl(data->mutexClientSC_id, 0, SETVAL, 1);
}

/************************************************************************
 * Destruction (des semaphores et) tubes nommés.
 ************************************************************************/
void destruction_main(Data data){
    int ret;
    ret = unlink(CLIENT_TO_MASTER);
    myassert(ret == 0, "Erreur suppression tube nomme");
    ret = unlink(MASTER_TO_CLIENT);
    myassert(ret == 0, "Erreur suppression tube nomme");
    
    ret = semctl(data.semSyncroClient_id, -1, IPC_RMID);
    myassert(ret != -1, "Erreur suppression semaphore");

    ret = semctl(data.mutexClientSC_id, -1, IPC_RMID);
    myassert(ret != -1, "Erreur suppression mutex");

    if (data.allWorkersToMaster != -1){
        ret = close(data.workerToMaster);
        myassert(ret != -1, "Fermeture tube worker to master");
        ret = close(data.masterToWorker);
        myassert(ret != -1, "Fermeture tube master to worker");
        ret = close(data.allWorkersToMaster);
        myassert(ret != -1, "Fermeture tube workers to master");
    }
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
    creation_main(&data);

    loop(&data);

    //TODO destruction des tubes nommés, des sémaphores, ... (sema a faire)
    destruction_main(data);

    TRACE0("[master] terminaison\n");
    return EXIT_SUCCESS;
}