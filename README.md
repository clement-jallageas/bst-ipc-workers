Ce projet a été réalisé en binôme, dans le cadre d'un cours de Programmation en C par Gilles Subrenat et Rita Zrour.  
Auteurs :  
- Clément Jallageas : cjallage / clement-jallageas  
- Tao Guichard : tguich02  

Ce projet, développé en C dans le cadre de la 3e année de licence informatique, met en œuvre une architecture master / workers / clients basée sur des processus lourds et des mécanismes de communication inter-processus (IPC) sous Linux. L'ensemble des valeurs flottantes et de leurs cardinalités est stocké dynamiquement dans un arbre binaire de recherche (ABR) non équilibré, où chaque nœud correspond à un processus worker créé à la demande.  

**Architecture et communication :**  
 Un processus master reçoit les requêtes, crée les tubes nommés et les sémaphores IPC, et dialogue avec les workers via des tubes anonymes, pour ensuite renvoyer les résultats au client.  
 Des processus clients indépendants et concurrents envoient des ordres en respectant une section critique synchronisée par sémaphore IPC.   
 Chaque worker gère une valeur float et sa cardinalité, communique avec son père et ses fils éventuels par tubes anonymes et remonte les résultats vers le master.   
 Un worker est créé avec un fork-exec, donc le master crée le premier worker lors du premier ordre d'insertion, puis chaque worker crée au plus 2 fils de manière à former un arbre binaire de recherche non équilibré.  

 **Fonctionnalité locale multi-thread :**  
 Un calcul local indépendant permet de compter les occurrences d'une valeur dans un tableau généré aléatoirement en répartissant le travail entre K threads synchronisés par mutex.  

 **Qualité et contraintes système :**  
 Développement en C99 sans fuite mémoire ni erreur sous Valgrind, avec vérification systématique des retours d'appels système.  
 L'ensemble de ce qui a été demandé dans le sujet a été implémenté et testé.  
 
**Liste des ordres :**  
-stop : arrêt du master (et des workers)  
-howmany : demander le nombre d'élements et le nombre d'éléments distincts  
-min : demander le minimum de l'ensemble  
-max : demander le maximum de l'ensemble  
-exist <elt> : tester l'existence d'un élément, avec sa cardinalité  
-sum : demander la somme des éléments  
-insert <elt> : ajouter un élément à l'ensemble  
-insertmany <nb> <min> <max> : ajouter plusieurs éléments aléatoires à l'ensemble, compris entre 2 bornes  
-print : demander aux workers d'afficher leurs éléments (dans l'ordre croissant)  
-local <elt> <nbThreads> <nb> <min> <max> : effectuer la fonctionnalité multi-thread  

**Utilisation :**  
Compilation (cf 0README par Gilles Subrenat) :  
    Un Makefile est fourni, voici quelques exemples pour compiler :  
    - tout compiler :  
        $ make  
        ou  
        $ make all  
    - compiler uniquement le master  
        $ make master  
    - compiler uniquement client_master.c  
        $ make client_master.o  
        attention, c'est bien .o : on précise ce qu'on veut obtenir et pas ce qu'on compile  
    - supprimer les fichiers de compilation  
        $ make clean  
Utilisation :  
    - lancer le master :  
        $ ./master  
    - lancer le client :  
        $ ./client <ordre>  
        ou  
        $ ./client affiche la liste des ordres et leurs utilisations  
Executer le master dans un terminal, et des clients dans un autre terminal, qui vont communiquer avec le master.  
En cas d'interruption imprévue des processus, il faut supprimer à la main les 2 tubes nommés. 
Il faut aussi supprimer les sémaphores créés qui ne sont pas détruits, soit à la main avec ipcrm, soit avec le script rmsempipe.sh.  
    $ ./rmsempipe.sh  

**Répartition du travail :** 
Le master et les workers ont été réalisés par Clément Jallageas.  
Le client et la partie multi-thread locale ont été réalisés par Tao Guichard.  
Le débogage et les tests ont été réalisés ensemble. De même, Tao a aussi contribué à l'implémentation complète de chaque ordre dans worker.c.  
Chaque partie du sujet a été réalisée ensemble, avec une première réflexion commune, et une assistance du binôme si besoin, même si la répartition et l'organisation claire sépare le travail de Clément de celui de Tao.  

**Arborescence :**  
Le répertoire courant contient tous les fichiers du projet. Il correspond au dossier src mentionné dans le sujet.  
Le répertoire Sujet contient le pdf du sujet, ainsi que les fichiers fournis par les enseignants qui encadrent ce projet. On peut donc y trouver le code squelette fourni, avant toute modification par les étudiants.  