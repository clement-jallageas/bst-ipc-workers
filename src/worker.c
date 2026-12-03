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

#include "utils.h"
#include "myassert.h"

#include "master_worker.h"


/************************************************************************
 * Données persistantes d'un worker
 ************************************************************************/
typedef struct
{
    // données internes (valeur de l'élément, cardinalité)
    // communication avec le père (2 tubes) et avec le master (1 tube en écriture)
    // communication avec le fils gauche s'il existe (2 tubes)
    // communication avec le fils droit s'il existe (2 tubes)
    //TODO
    float value;
    int card;

    int order;
    
    int workerToFather;
    int fatherToWorker;

    int workersToMaster;

    int workerToRightSon;
    int rightSonToWorker;

    int workerToLeftSon;
    int leftSonToWorker;
} Data;


/************************************************************************
 * Usage et analyse des arguments passés en ligne de commande
 ************************************************************************/
static void usage(const char *exeName, const char *message)
{
    fprintf(stderr, "usage : %s <elt> <fdIn> <fdOut> <fdToMaster>\n", exeName);
    fprintf(stderr, "   <elt> : élément géré par le worker\n");
    fprintf(stderr, "   <fdIn> : canal d'entrée (en provenance du père)\n");
    fprintf(stderr, "   <fdOut> : canal de sortie (vers le père)\n");
    fprintf(stderr, "   <fdToMaster> : canal de sortie directement vers le master\n");
    if (message != NULL)
        fprintf(stderr, "message : %s\n", message);
    exit(EXIT_FAILURE);
}

static void parseArgs(int argc, char * argv[], Data *data)
{
    myassert(data != NULL, "il faut l'environnement d'exécution");

    if (argc != 5)
        usage(argv[0], "Nombre d'arguments incorrect");

    //TODO initialisation data
    //Initialisation avec les données recues
    data->value = atof(argv[1]);
    data->fatherToWorker = atoi(argv[2]);
    data->workerToFather = atoi(argv[3]);
    data->workersToMaster = atoi(argv[4]);

    //Initialisation des autres données de data
    data->card = 1;
    data->order = -1;
    data->workerToRightSon = -1;
    data->rightSonToWorker = -1;
    data->workerToLeftSon = -1;
    data->leftSonToWorker = -1;
    //END TODO
}


/************************************************************************
 * Stop 
 ************************************************************************/
void stopAction(Data *data)
{
    TRACE3("    [worker (%d, %d) {%g}] : ordre stop\n", getpid(), getppid(), data->value /*TODO élément*/);
    myassert(data != NULL, "il faut l'environnement d'exécution");

    //TODO
    // - traiter les cas où les fils n'existent pas
    // - envoyer au worker gauche ordre de fin (cf. master_worker.h)
    // - envoyer au worker droit ordre de fin (cf. master_worker.h)
    // - attendre la fin des deux fils
    //END TODO
    int ret;
    //on envoie l'ordre au fils droit si il existe
    if (data->workerToRightSon != -1){
        ret = write(data->workerToRightSon, &(data->order), sizeof(int));
        myassert(ret == sizeof(int), "erreur ecritur worker a fils droit");
        wait(NULL); //on attend sa fermeture
        
    }
    //on envoie l'ordre au fils gauche si il existe 
    if (data->workerToLeftSon != -1){
        ret = write(data->workerToLeftSon, &(data->order), sizeof(int));
        myassert(ret == sizeof(int), "erreur ecriture worker a fils gauche");
        wait(NULL); //on attend sa fermeture
    }

}


/************************************************************************
 * Combien d'éléments
 ************************************************************************/
static void howManyAction(Data *data)
{
    TRACE3("    [worker (%d, %d) {%g}] : ordre how many\n", getpid(), getppid(), data->value /*TODO élément*/);
    myassert(data != NULL, "il faut l'environnement d'exécution");

    //TODO
    // - traiter les cas où les fils n'existent pas
    // - pour chaque fils
    //       . envoyer ordre howmany (cf. master_worker.h)
    //       . recevoir accusé de réception (cf. master_worker.h)
    //       . recevoir deux résultats (nb elts, nb elts distincts) venant du fils
    // - envoyer l'accusé de réception au père (cf. master_worker.h)
    // - envoyer les résultats (les cumuls des deux quantités + la valeur locale) au père
    //END TODO
    int ret, answer;
    int rightElts = 0;
    int rightDistElts = 0;
    int leftElts = 0;
    int leftDistElts = 0;
    int totalElts = 0;
    int toalDistElts = 0;

    if (data->workerToLeftSon != -1){
        //envoir l'ordre au fils gauche
        ret = write(data->workerToLeftSon, &(data->order), sizeof(int));
        myassert(ret == sizeof(int), "erreur ecriture worker a fils gauche");

        //on lit la réponse ack du fils gauche
        ret = read(data->leftSonToWorker, &answer, sizeof(int));
        myassert(ret == sizeof(int), "erreur lecture fils gauche a worker");

        //on vérifie si la réponse est bonne
        myassert(answer == MW_ANSWER_HOW_MANY, "erreur lecture answer fils gauche");

        //on lit le cumul de elts du fils gauche
        ret = read(data->leftSonToWorker, &leftElts, sizeof(int));
        myassert(ret == sizeof(int), "erreur lecture fils gauche a worker");

        //on lit le cumul de distElts du fils gauche
        ret = read(data->leftSonToWorker, &leftDistElts, sizeof(int));
        myassert(ret == sizeof(int), "erreur lecture fils gauche a worker");
    } if (data->workerToRightSon != -1){
        //envoir l'ordre au fils droit
        ret = write(data->workerToRightSon, &(data->order), sizeof(int));
        myassert(ret == sizeof(int), "erreur ecriture worker a fils droit");

        //on lit la réponse ack du fils droit
        ret = read(data->rightSonToWorker, &answer, sizeof(int));
        myassert(ret == sizeof(int), "erreur lecture fils droit a worker");

        //on vérifie si la réponse est bonne
        myassert(answer == MW_ANSWER_HOW_MANY, "erreur lecture answer fils droit");

        //on lit le cumul de elts du fils droit
        ret = read(data->rightSonToWorker, &rightElts, sizeof(int));
        myassert(ret == sizeof(int), "erreur lecture fils droit a worker");

        //on lit le cumul de distElts du fils droit
        ret = read(data->rightSonToWorker, &rightDistElts, sizeof(int));
        myassert(ret == sizeof(int), "erreur lecture fils droit a worker");


    } 
    //envoie du ack au pere
    answer = MW_ANSWER_HOW_MANY;
    ret = write(data->workerToFather, &answer, sizeof(int));
    myassert(ret == sizeof(int), "erreur ecriture reponse how many");

    //on envoie le cumul des elts reçus
    totalElts += leftElts + rightElts + data->card;
    ret = write(data->workerToFather, &totalElts, sizeof(int));
    myassert(ret == sizeof(int), "erreur ecriture valeur how many");
    
    //dist elts
    toalDistElts += leftDistElts + rightDistElts + 1;
    ret = write(data->workerToFather, &toalDistElts, sizeof(int));
    myassert(ret == sizeof(int), "erreur ecriture valeur how many");
}


/************************************************************************
 * Minimum
 ************************************************************************/
static void minimumAction(Data *data)
{
    TRACE3("    [worker (%d, %d) {%g}] : ordre minimum\n", getpid(), getppid(), data->value /*TODO élément*/);
    myassert(data != NULL, "il faut l'environnement d'exécution");

    //TODO
    // - si le fils gauche n'existe pas (on est sur le minimum)
    //       . envoyer l'accusé de réception au master (cf. master_worker.h)
    //       . envoyer l'élément du worker courant au master
    // - sinon
    //       . envoyer au worker gauche ordre minimum (cf. master_worker.h)
    //       . note : c'est un des descendants qui enverra le résultat au master
    //END TODO
    int ret;

    if (data->workerToLeftSon == -1){
        int answer = MW_ANSWER_MINIMUM;
        ret = write(data->workersToMaster, &answer, sizeof(int));
        myassert(ret == sizeof(int), "erreur ecriture reponse minimum");
        ret = write(data->workersToMaster, &(data->value), sizeof(float));
        myassert(ret == sizeof(float), "erreur ecriture valeur minimum");
    } 
    else{
        ret = write(data->workerToLeftSon, &(data->order), sizeof(int));
        myassert(ret == sizeof(int), "erreur ecriture ordre minimum");
    }
}


/************************************************************************
 * Maximum
 ************************************************************************/
static void maximumAction(Data *data)
{
    TRACE3("    [worker (%d, %d) {%g}] : ordre maximum\n", getpid(), getppid(), data->value /*TODO élément*/);
    myassert(data != NULL, "il faut l'environnement d'exécution");

    //TODO
    // cf. explications pour le minimum
    //END TODO
    int ret;
    
    if (data->workerToRightSon == -1){
        int answer = MW_ANSWER_MAXIMUM;
        ret = write(data->workersToMaster, &answer, sizeof(int));
        myassert(ret == sizeof(int), "erreur ecriture reponse maximum");
        ret = write(data->workersToMaster, &(data->value), sizeof(float));
        myassert(ret == sizeof(float), "erreur ecriture valeur maximum");
    } 
    else{
        ret = write(data->workerToRightSon, &(data->order), sizeof(int));
        myassert(ret == sizeof(int), "erreur ecriture ordre maximum");
    }
}


/************************************************************************
 * Existence
 ************************************************************************/
static void existAction(Data *data)
{
    TRACE3("    [worker (%d, %d) {%g}] : ordre exist\n", getpid(), getppid(), data->value /*TODO élément*/);
    myassert(data != NULL, "il faut l'environnement d'exécution");

    //TODO
    // - recevoir l'élément à tester en provenance du père
    // - si élément courant == élément à tester
    //       . envoyer au master l'accusé de réception de réussite (cf. master_worker.h)
    //       . envoyer cardinalité de l'élément courant au master
    // - sinon si (elt à tester < elt courant) et (pas de fils gauche)
    //       . envoyer au master l'accusé de réception d'échec (cf. master_worker.h)
    // - sinon si (elt à tester > elt courant) et (pas de fils droit)
    //       . envoyer au master l'accusé de réception d'échec (cf. master_worker.h)
    // - sinon si (elt à tester < elt courant)
    //       . envoyer au worker gauche ordre exist (cf. master_worker.h)
    //       . envoyer au worker gauche élément à tester
    //       . note : c'est un des descendants qui enverra le résultat au master
    // - sinon (donc elt à tester > elt courant)
    //       . envoyer au worker droit ordre exist (cf. master_worker.h)
    //       . envoyer au worker droit élément à tester
    //       . note : c'est un des descendants qui enverra le résultat au master
    //END TODO
    int ret;
    int answer;
    float elt;
    
    ret = read(data->fatherToWorker, &elt, sizeof(float));
    myassert(ret == sizeof(float), "erreur reception elt exist");

    if (elt == data->value){
        answer = MW_ANSWER_EXIST_YES;
        ret = write(data->workersToMaster, &answer, sizeof(int));
        myassert(ret == sizeof(int), "erreur ecriture reponse exist");
        ret = write(data->workersToMaster, &(data->card), sizeof(int));
        myassert(ret == sizeof(int), "erreur ecriture reponse exist");
    }
    else if (elt < data->value){
        if (data->workerToLeftSon == -1){
            answer = MW_ANSWER_EXIST_NO;
            ret = write(data->workersToMaster, &answer, sizeof(int));
            myassert(ret == sizeof(int), "erreur ecriture reponse exist");
        }
        else{
            ret = write(data->workerToLeftSon, &(data->order), sizeof(int));
            myassert(ret == sizeof(int), "erreur ecriture ordre exist");
            ret = write(data->workerToLeftSon, &elt, sizeof(float));
            myassert(ret == sizeof(float), "erreur ecriture element exist");
        }
    }
    else{
        if (data->workerToRightSon == -1){
            answer = MW_ANSWER_EXIST_NO;
            ret = write(data->workersToMaster, &answer, sizeof(int));
            myassert(ret == sizeof(int), "erreur ecriture reponse exist");
        }
        else{
            ret = write(data->workerToRightSon, &(data->order), sizeof(int));
            myassert(ret == sizeof(int), "erreur ecriture ordre exist");
            ret = write(data->workerToRightSon, &elt, sizeof(float));
            myassert(ret == sizeof(float), "erreur ecriture element exist");
        }
    }
}


/************************************************************************
 * Somme
 ************************************************************************/
static void sumAction(Data *data)
{
    TRACE3("    [worker (%d, %d) {%g}] : ordre sum\n", getpid(), getppid(), data->value /*TODO élément*/);
    myassert(data != NULL, "il faut l'environnement d'exécution");

    //TODO
    // - traiter les cas où les fils n'existent pas
    // - pour chaque fils
    //       . envoyer ordre sum (cf. master_worker.h)
    //       . recevoir accusé de réception (cf. master_worker.h)
    //       . recevoir résultat (somme du fils) venant du fils
    // - envoyer l'accusé de réception au père (cf. master_worker.h)
    // - envoyer le résultat (le cumul des deux quantités + la valeur locale) au père
    //END TODO
    int ret;
    int answer = MW_ANSWER_SUM;
    float leftSum = 0.;
    float rightSum = 0.;
    int ackSon;
    float totalSum = data->value;

    if (data->workerToLeftSon != -1){
        ret = write(data->workerToLeftSon, &(data->order), sizeof(int));
        myassert(ret == sizeof(int), "erreur ecriture ordre sum");
        ret = read(data->leftSonToWorker, &ackSon, sizeof(int));
        myassert(ret == sizeof(int), "erreur lecture ackSon sum");
        ret = read(data->leftSonToWorker, &leftSum, sizeof(float));
        myassert(ret == sizeof(float), "erreur lecture leftSum sum");
    }
    if (data->workerToRightSon != -1){
        ret = write(data->workerToRightSon, &(data->order), sizeof(int));
        myassert(ret == sizeof(int), "erreur ecriture ordre sum");
        ret = read(data->rightSonToWorker, &ackSon, sizeof(int));
        myassert(ret == sizeof(int), "erreur lecture ackSon sum");
        ret = read(data->rightSonToWorker, &rightSum, sizeof(float));
        myassert(ret == sizeof(float), "erreur lecture rightSum sum");
    }

    totalSum += leftSum + rightSum;

    ret = write(data->workerToFather, &answer, sizeof(int));
    myassert(ret == sizeof(int), "erreur ecriture reponse sum");
    ret = write(data->workerToFather, &totalSum, sizeof(float));
    myassert(ret == sizeof(float), "erreur ecriture valeur sum");
}


/************************************************************************
 * Insertion d'un nouvel élément
 ************************************************************************/

 void creationWorkerGauche(Data *data, float elt){
    int ret;
    int pereToFils[2];
    int filsToPere[2];
    pid_t retFork;

    ret = pipe(pereToFils);             //Creation des tubes anonymes pere - fils
    myassert(ret == 0, "erreur pipe pereToFils");
    ret = pipe(filsToPere);
    myassert(ret == 0, "erreur pipe filstoPere");

    retFork = fork();                   //On duplique le processus
    myassert(retFork != -1, "erreur fork fils");

    if (retFork == 0)                   // on est dans le fils
    {
        ret = close(pereToFils[1]);           // On ferme les extrémités des tubes inutiles (0 = lecture, 1 = ecriture)
        myassert(ret == 0, "Erreur close fd tube anonyme.");
        ret = close(filsToPere[0]);
        myassert(ret == 0, "Erreur close fd tube anonyme.");
                                        //On crée le fils (worker) en lui donnant les bonnes données
        char value[1000];
        char fatherToWorker[1000];
        char workerToFather[1000];
        char workersToMaster[1000];

        char *argv[6];

        sprintf(value, "%f", elt);
        sprintf(fatherToWorker, "%d", pereToFils[0]);
        sprintf(workerToFather, "%d", filsToPere[1]);
        sprintf(workersToMaster, "%d", data->workersToMaster);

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
                                        //On met à jour data
        data->workerToLeftSon= pereToFils[1];
        data->leftSonToWorker = filsToPere[0];
    }
 }

 //Crée le fils droit.
 void creationWorkerDroit(Data *data, float elt){
    int ret;
    int pereToFils[2];
    int filsToPere[2];
    pid_t retFork;

    ret = pipe(pereToFils);             //Creation des tubes anonymes pere - fils
    myassert(ret == 0, "erreur pipe pereToFils");
    ret = pipe(filsToPere);
    myassert(ret == 0, "erreur pipe filstoPere");

    retFork = fork();                   //On duplique le processus
    myassert(retFork != -1, "erreur fork fils");

    if (retFork == 0)                   // on est dans le fils
    {
        ret = close(pereToFils[1]);           // On ferme les extrémités des tubes inutiles (0 = lecture, 1 = ecriture)
        myassert(ret == 0, "Erreur close fd tube anonyme.");
        ret = close(filsToPere[0]);
        myassert(ret == 0, "Erreur close fd tube anonyme.");
                                        //On crée le fils (worker) en lui donnant les bonnes données
        char value[1000];
        char fatherToWorker[1000];
        char workerToFather[1000];
        char workersToMaster[1000];

        char *argv[6];

        sprintf(value, "%f", elt);
        sprintf(fatherToWorker, "%d", pereToFils[0]);
        sprintf(workerToFather, "%d", filsToPere[1]);
        sprintf(workersToMaster, "%d", data->workersToMaster);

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
                                        //On met à jour data
        data->workerToRightSon= pereToFils[1];
        data->rightSonToWorker = filsToPere[0];
    }
 }

 //Crée le fils gauche.
static void insertAction(Data *data)
{
    TRACE3("    [worker (%d, %d) {%g}] : ordre insert\n", getpid(), getppid(), data->value /*TODO élément*/);
    myassert(data != NULL, "il faut l'environnement d'exécution");

    //TODO
    // - recevoir l'élément à insérer en provenance du père
    // - si élément courant == élément à tester
    //       . incrémenter la cardinalité courante
    //       . envoyer au master l'accusé de réception (cf. master_worker.h)
    // - sinon si (elt à tester < elt courant) et (pas de fils gauche)
    //       . créer un worker à gauche avec l'élément reçu du client
    //       . note : c'est ce worker qui enverra l'accusé de réception au master
    // - sinon si (elt à tester > elt courant) et (pas de fils droit)
    //       . créer un worker à droite avec l'élément reçu du client
    //       . note : c'est ce worker qui enverra l'accusé de réception au master
    // - sinon si (elt à insérer < elt courant)
    //       . envoyer au worker gauche ordre insert (cf. master_worker.h)
    //       . envoyer au worker gauche élément à insérer
    //       . note : c'est un des descendants qui enverra l'accusé de réception au master
    // - sinon (donc elt à insérer > elt courant)
    //       . envoyer au worker droit ordre insert (cf. master_worker.h)
    //       . envoyer au worker droit élément à insérer
    //       . note : c'est un des descendants qui enverra l'accusé de réception au master
    //END TODO
    int ret;
    float elt;
    int answer = MW_ANSWER_INSERT;

    ret = read(data->fatherToWorker, &elt, sizeof(float));
    myassert(ret == sizeof(int), "erreur lecture element insert");
    
    if (data->value == elt){
        data->card++;
        ret = write(data->workersToMaster, &answer, sizeof(int));
        myassert(ret == sizeof(int), "erreur ecriture reponse insert");
    }
    else if(elt < data->value){
        if(data->workerToLeftSon == -1){
            creationWorkerGauche(data, elt);
        }
        else{
            ret = write(data->workerToLeftSon, &(data->order), sizeof(int));
            myassert(ret == sizeof(int), "erreur envoi ordre insert");
            ret = write(data->workerToLeftSon, &elt, sizeof(float));
            myassert(ret == sizeof(float), "erreur envoi element a tester insert");
        }
    }
    else {
        if(data->workerToRightSon == -1){
            creationWorkerDroit(data, elt);
        }
        else{
            ret = write(data->workerToRightSon, &(data->order), sizeof(int));
            myassert(ret == sizeof(int), "erreur envoi ordre insert");
            ret = write(data->workerToRightSon, &elt, sizeof(float));
            myassert(ret == sizeof(float), "erreur envoi element a tester insert");
        }
    }
}


/************************************************************************
 * Affichage
 ************************************************************************/
static void printAction(Data *data)
{
    TRACE3("    [worker (%d, %d) {%g}] : ordre print\n", getpid(), getppid(), data->value /*TODO élément*/);
    myassert(data != NULL, "il faut l'environnement d'exécution");

    //TODO
    // - si le fils gauche existe
    //       . envoyer ordre print (cf. master_worker.h)
    //       . recevoir accusé de réception (cf. master_worker.h)
    // - afficher l'élément courant avec sa cardinalité
    // - si le fils droit existe
    //       . envoyer ordre print (cf. master_worker.h)
    //       . recevoir accusé de réception (cf. master_worker.h)
    // - envoyer l'accusé de réception au père (cf. master_worker.h)
    //END TODO
    int ret;
    int answer = MW_ANSWER_PRINT;
    int ackSon;

    if (data->workerToLeftSon != -1){
        ret = write(data->workerToLeftSon, &(data->order), sizeof(int));
        myassert(ret == sizeof(int), "erreur ecriture ordre print");
        ret = read(data->leftSonToWorker, &ackSon, sizeof(int));
        myassert(ret == sizeof(int), "erreur lecture ackSon print");
    }

    printf("{elt = %f, card = %d}\n", data->value, data->card);

    if (data->workerToRightSon != -1){
        ret = write(data->workerToRightSon, &(data->order), sizeof(int));
        myassert(ret == sizeof(int), "erreur ecriture ordre print");
        ret = read(data->rightSonToWorker, &ackSon, sizeof(int));
        myassert(ret == sizeof(int), "erreur lecture ackSon print");
    }

    ret = write(data->workerToFather, &answer, sizeof(int));
    myassert(ret == sizeof(int), "erreur ecriture reponse print");
}

/************************************************************************
 * Reception de l'ordre envoyé par le père
 ************************************************************************/
void receiveOrder(Data *data){
    int ret;
    ret = read(data->fatherToWorker, &(data->order), sizeof(int));
    myassert(ret == sizeof(int), "Erreur lecture : order");
}

/************************************************************************
 * Boucle principale de traitement
 ************************************************************************/
void loop(Data *data)
{
    bool end = false;

    while (! end)
    {
        receiveOrder(data);
        int order = data->order;   //TODO pour que ça ne boucle pas, mais recevoir l'ordre du père

        switch(order)
        {
          case MW_ORDER_STOP:
            stopAction(data);
            end = true;
            break;
          case MW_ORDER_HOW_MANY:
            howManyAction(data);
            break;
          case MW_ORDER_MINIMUM:
            minimumAction(data);
            break;
          case MW_ORDER_MAXIMUM:
            maximumAction(data);
            break;
          case MW_ORDER_EXIST:
            existAction(data);
            break;
          case MW_ORDER_SUM:
            sumAction(data);
            break;
          case MW_ORDER_INSERT:
            insertAction(data);
            break;
          case MW_ORDER_PRINT:
            printAction(data);
            break;
          default:
            myassert(false, "ordre inconnu");
            exit(EXIT_FAILURE);
            break;
        }

        TRACE3("    [worker (%d, %d) {%g}] : fin ordre\n", getpid(), getppid(), data->value /*TODO élément*/);
    }
}



/************************************************************************
 * Envoi accusé de reception d'insertion au master apres la creation (debut du main)
 ************************************************************************/
void send_created(Data* data){
    int ret;
    int answer = MW_ANSWER_INSERT;
    //Envoi accusé de réception d'insertion
    ret = write(data->workersToMaster, &answer, sizeof(int));
    myassert(ret == sizeof(int), "erreur ecriture reponse creation");
}

/************************************************************************
 * Fermeture des tubes (à la fin du main)
 ************************************************************************/
void main_closePipes(Data* data){
    int ret;
    ret = close(data->fatherToWorker);
    myassert(ret == 0, "Erreur close pipe");
    ret = close(data->workerToFather);
    myassert(ret == 0, "Erreur close pipe");
    ret = close(data->workersToMaster);
    myassert(ret == 0, "Erreur close pipe");

    if (data->workerToLeftSon != -1){
        ret = close(data->workerToLeftSon);
        myassert(ret == 0, "Erreur close pipe");
        ret = close(data->leftSonToWorker);
        myassert(ret == 0, "Erreur close pipe");
    }
    if (data->workerToRightSon != -1){
        ret = close(data->workerToRightSon);
        myassert(ret == 0, "Erreur close pipe");
        ret = close(data->rightSonToWorker);
        myassert(ret == 0, "Erreur close pipe");
    }
}

/************************************************************************
 * Programme principal
 ************************************************************************/
int main(int argc, char * argv[])
{
    Data data;
    parseArgs(argc, argv, &data);
    TRACE3("    [worker (%d, %d) {%g}] : début worker\n", getpid(), getppid(), data.value /*TODO élément*/);

    //TODO envoyer au master l'accusé de réception d'insertion (cf. master_worker.h)
    //TODO note : en effet si je suis créé c'est qu'on vient d'insérer un élément : moi
    send_created(&data);

    loop(&data);

    //TODO libérer les ressources : fermer les tubes, ...
    main_closePipes(&data);

    TRACE3("    [worker (%d, %d) {%g}] : fin worker\n", getpid(), getppid(), data.value /*TODO élément*/);
    return EXIT_SUCCESS;
}
