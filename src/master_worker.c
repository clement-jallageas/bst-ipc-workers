/*
 * étudiants : Tao Guichard, Clément Jallageas
 */

#if defined HAVE_CONFIG_H
#include "config.h"
#endif

//TODO include selon ce qu'il y a dans le .h

#include "utils.h"
#include "myassert.h"

#include "master_worker.h"


//TODO fonctions selon ce qu'il y a dans le .h
void creation_fils(Data *data){
    int ret, retFork;
    int pereToFils[2];
    int filsToPere[2];
    int allWorkersToMaster[2];
    pid_t retFork;

    ret = pipe(pereToFils);             //Creation des tubes anonymes pere - fils
    assert(ret == 0);
    ret = pipe(filsToPere);
    assert(ret == 0);

    ret = pipe(allWorkersToMaster);     //Creation des tubes anonymes workers -> master
    assert(ret == 0);

    retFork = fork();                   //On duplique le processus
    assert(retFork != -1);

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

        char *argv[5];

        sprintf(value, "%f", data->elt);
        sprintf(fatherToWorker, "%d", pereToFils[0]);
        sprintf(workerToFather, "%d", filsToPere[1]);
        sprintf(workersToMaster, "%d", allWorkersToMaster[1]);

        argv[0] = "worker";
        argv[1] = value;
        argv[2] = fatherToWorker;
        argv[3] = workerToFather;
        argv[4] = workersToMaster;

        execv(argv[0], argv);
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
