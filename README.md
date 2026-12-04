Ce projet, développé en C dans le cadre de la 3e année de licence informatique, met en œuvre 
une architecture master / workers / clients basée sur des processus lourds et des mécanismes 
de communication inter-processus (IPC) sous Linux. L'ensemble des valeurs flottantes et de 
leurs cardinalités est stocké dynamiquement dans un arbre binaire de recherche (ABR) non 
équilibré, où chaque nœud correspond à un processus worker créé à la demande.

Architecture et communication
